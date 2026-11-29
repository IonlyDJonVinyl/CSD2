# Irregular Beat Generator — eindopdracht CSD2a

Pepijn de Groot

Een command line programma dat een beat genereert in een onregelmatige maatsoort,
deze afspeelt met drie samples en op verzoek wegschrijft als MIDI-bestand.

## Draaien

Maak eenmalig een virtual environment en installeer de twee benodigde packages:

```
cd src
/usr/bin/python3 -m venv .venv
.venv/bin/python -m pip install -r requirements.txt
```

Daarna starten met:

```
.venv/bin/python main.py
```

Gebruik hiervoor Apple's eigen Python (`/usr/bin/python3`). `simpleaudio` crasht
op nieuwere Python-versies, zoals de 3.12 van Homebrew, tijdens het afspelen.

**Let op:** getest op macOS. Op Windows crasht `simpleaudio` bij het snel achter
elkaar afspelen van samples - dat is een bekend probleem in die library, niet in
dit programma. Op macOS en Linux werkt het zoals bedoeld.

## Gebruiksaanwijzing

Het programma vraagt achter elkaar:

1. **Maatsoort** — keuze uit 5/4, 7/8 of 11/8
2. **Tempo** — BPM tussen 40 en 240
3. **Eigen samples?** — optioneel; bij `n` worden de meegeleverde samples gebruikt

Daarna herhaalt het programma steeds dezelfde cyclus:

- er wordt een nieuwe beat gegenereerd en de opbouw ervan wordt getoond
- de beat wordt **4 keer** achter elkaar afgespeeld
- er wordt gevraagd of je de beat wilt opslaan als MIDI-bestand
- er wordt gevraagd of je nog een beat wilt genereren

Alle vragen blijven herhaald worden tot je een bruikbaar antwoord geeft. Een
verkeerd getal, een typefout of een niet-bestaand bestand laat het programma
niet crashen.

## Opbouw van het programma

De program flow volgt het schema uit de opdracht:

```
genereer een note sequence
        |
transformeer naar events
        |
speel de events af
        |
opslaan?  --ja-->  schrijf MIDI-bestand
        |
   terug naar boven
```

De code is verdeeld over losse scripts, elk met een eigen taak:

| Bestand | Verantwoordelijkheid |
|---|---|
| `main.py` | program flow, samples laden |
| `ui.py` | alle vragen aan de gebruiker en het tonen van de beat |
| `generator.py` | het genereren van de ritmische sequence |
| `sequencer.py` | durations → timestamps → events, en het afspelen |
| `midi_export.py` | het wegschrijven naar een MIDI-bestand |

### Datamodel

Een gegenereerde bar is een dictionary met per layer een **offset** (waar de
eerste noot valt) en een lijst **durations**, allebei uitgedrukt in zestienden:

```python
{"low":  {"offset": 0, "durations": [4, 4, 4, 2]},
 "mid":  {"offset": 8, "durations": [6]},
 "high": {"offset": 0, "durations": [2, 2, 4, 2, 2, 2]}}
```

`sequencer.durations_to_timestamps16()` maakt hier onset-posities van,
`timestamps16_to_seconds()` rekent die om naar seconden met de gekozen BPM, en
`build_events()` maakt er events van:

```python
{"timestamp": 0.75, "instrument": "low"}
```

Een event is een dictionary in plaats van een array, zodat de betekenis van de
velden direct af te lezen is.

### Afspelen op timestamps

Het afspelen gebeurt door de verstreken tijd te vergelijken met de timestamp van
het eerstvolgende event, niet door per noot te wachten met `time.sleep()`. Bij
slapen stapelt de afrondingsfout van elke noot zich op, waardoor de beat langzaam
uit de maat gaat lopen. Door de klok te vergelijken blijft elke noot op zijn
absolute positie staan.

## Generatie-strategie: groepen van 2 en 3

Een onregelmatige maatsoort wordt niet gevoeld als een rij gelijke tellen, maar
als een **combinatie van groepen van 2 en 3 pulsen**. 7/8 wordt geteld als
3+2+2 of 2+2+3, 5/4 als 3+2 of 2+3. Dat is de muzikale kern van zo'n maatsoort:
de groepering bepaalt waar het zwaartepunt ligt.

Het algoritme doet daarom eerst dat:

1. **`make_groups()`** verdeelt het aantal pulsen willekeurig in groepen van 2 en
   3. Bij een rest van 4 wordt bewust een 2 gekozen, anders zou er een groep van
   1 overblijven en die bestaat niet in dit systeem.
2. De **low** layer (kick) speelt op het begin van elke groep. Daarmee máákt de
   kick de groepering hoorbaar. In een groep van 3 komt er soms een extra kick
   halverwege bij.
3. De **mid** layer (snare) accentueert het begin van één van de latere groepen.
   De eerste groep wordt overgeslagen, omdat de kick daar al staat — zo ontstaat
   een backbeat in plaats van een verdubbeling.
4. De **high** layer (hihat) speelt de onderverdeling, in stappen van een hele of
   een halve puls, met af en toe een weggelaten noot.

De willekeur zit in de groepering, de stapgrootte van de hihat en de weggelaten
noten. Daardoor is elke beat anders, terwijl de maatsoort altijd herkenbaar
blijft — de groepering wordt immers letterlijk uitgespeeld door de kick.

De drie samples zijn bewust over het spectrum verdeeld: kick (laag), snare
(midden) en hihat (hoog).

## MIDI-export

Het opslaan gebeurt met `midiutil`. De noten gaan naar kanaal 10, het
drumkanaal, met de General MIDI drumnoten 36 (kick), 38 (snare) en 42 (hihat),
zodat het bestand in een DAW meteen goed klinkt. De maatsoort wordt in het
bestand meegeschreven. Omdat `midiutil` in kwartnoten rekent en de sequence in
zestienden is opgeslagen, wordt alles door vier gedeeld.

## Bronnen

- De opzet van `midi_export.py` is gebaseerd op
  `blok2a/session5/MIDI/duration_lists_to_midi.py` uit de course repository
  <https://github.com/ciskavriezenga/CSD_23-24> (Ciska Vriezenga).
- De manier van afspelen op timestamps volgt
  `blok2a/assignment_3/sample_player/06_oneSampleSequenceTime.py` uit dezelfde
  repository.
- De samples `kick.wav`, `snare.wav` en `hihat.wav` komen uit `blok2a/assets`
  van diezelfde repository.
