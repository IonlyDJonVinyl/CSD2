# Unconventional Control — eindopdracht CSD2c

Pepijn de Groot

Deze opdracht is normaal een duo-opdracht. In overleg met Ciska is deze
individueel uitgewerkt; de opdracht is daar ook op ingericht.

## Conceptueel ontwerp

**Ontwerpkader:** Toegepast — een effect-manipulator voor een performer.

**Wat kun je ermee.** Je speelt of zingt ergens in, en het geluid komt bewerkt
weer naar buiten. Wat de bewerking doet bepaal je niet met knoppen, maar met
hoe hard je speelt.

**Hoe werkt het.** Het programma luistert naar het niveau van het inkomende
signaal en zet daar de effectparameters mee. Hard spelen maakt het geluid
viezer en het tremolo dieper; zacht spelen maakt het schoon en laat de delay
juist opengaan, zodat stiltes zich vullen met herhalingen.

**Waarom.** Daardoor ontstaat er een spel tussen speler en systeem. Je speelt
harder, het systeem vervormt, dat verandert hoe je verder speelt. Het systeem
is geen effect dat je instelt, maar een medespeler die op je reageert — precies
de extra laag die het ontwerpkader vraagt.

**Voor wie.** Voor een muzikant of vocalist die live speelt en zijn handen niet
vrij heeft om aan een effect te draaien.

## Technologisch ontwerp

### Systeemdiagram met audio flow

```
   audio in (BlackHole / microfoon)
            |
            +-----------------------------> EnvelopeFollower   (analyse, audio rate)
            |                                      |
            |                                      | level 0..1
            |                                      v
            |                                   MAPPING         (1x per buffer)
            |                                      |
            v                                      | zet parameters
   +--------------------------------------+        |
   |  per kanaal (L en R):                | <------+
   |                                      |
   |   Delay  ->  StereoChorus  ->  Tremolo  ->  WaveShaper
   |                                      |
   +--------------------------------------+
            |
            v
       audio out (speakers)
```

De audio loopt links naar rechts op audio rate. De aansturing loopt via de
rechterkant terug de keten in, en gebeurt één keer per buffer — niet op audio
rate, maar wel snel genoeg om direct te horen.

### Class diagram

```
              +----------------+
              |     Effect     |   (abstract)
              +----------------+
              | processFrame() |   regelt dry/wet en bypass
              | setDryWet()    |
              | setBypass()    |
              | applyEffect()  |   = 0, ingevuld door de subclasses
              +----------------+
                      ^
        +-------------+-------------+---------------+
        |             |             |               |
   +---------+  +-----------+  +----------+  +--------------+
   |  Delay  |  |  Tremolo  |  |WaveShaper|  | StereoChorus |
   +---------+  +-----------+  +----------+  +--------------+
   | buffer  |  |    lfo  <>|  |  table   |  |  buffer      |
   | feedback|  | modDepth  |  |  drive   |  |  lfo      <> |
   +---------+  +-----------+  +----------+  +--------------+
                      |                             |
                      +--------- has a -------------+
                                    |
                                    v
                              +-----------+
                              |   Sine    | ---is a---> Oscillator
                              +-----------+

   +--------------------+        +--------------+
   | EnvelopeFollower   |        | AudioModule  |
   +--------------------+        +--------------+
   | process()          |        | init()       |
   | getLevel()         |        +--------------+
   +--------------------+               |
                                        | roept aan
                                        v
                                 +----------------+
                                 | AudioCallback  |
                                 +----------------+
                                        ^
                                        | is a
                                 +----------------+
                                 | EffectCallback |  (in main.cpp)
                                 +----------------+
```

`Tremolo` en `StereoChorus` hebben een `Sine` als LFO — dat is een *has a*
relatie. De vier effecten zijn *is a* `Effect`. `EnvelopeFollower` staat
bewust buiten de `Effect`-hiërarchie, want het bewerkt geen geluid; het meet
alleen.

### De vier effecten

| Effect | Wat het doet |
|---|---|
| **Delay** | Circular buffer met instelbare tijd in samples én milliseconden, en feedback |
| **StereoChorus** | Korte delay waarvan de tijd door een LFO heen en weer wordt bewogen, met interpolatie omdat de delaytijd tussen twee samples in valt. Stereo doordat elk kanaal zijn eigen instantie heeft met de LFO een kwart cyclus verschoven |
| **Tremolo** | Amplitude gemoduleerd door een LFO, met instelbare diepte |
| **WaveShaper** | Arctangens-curve in een wavetable, uitgelezen met lineaire interpolatie |

### De aansturing

`EnvelopeFollower` gelijkricht het signaal en maakt het glad met een one-pole
filter: snel omhoog (10 ms) zodat een aanslag niet gemist wordt, langzaam
omlaag (200 ms) zodat de waarde niet flikkert op het ritme van de golf.

De mapping van niveau naar parameters:

| Parameter | Formule | Muzikaal effect |
|---|---|---|
| WaveShaper drive | `1 + level * 15` | harder spelen = meer vervorming |
| Delay dry/wet | `0.5 * (1 - level)` | zachter spelen = meer delay |
| Tremolo diepte | `level * 0.8` | harder spelen = dieper tremolo |

Met het commando `amount` regel je hoe sterk het niveau doorwerkt, zodat je van
subtiel naar extreem kunt gaan.

## Bouwen en draaien

```
cd src
make
./effects
```

Commando's: `amount <0-1>` · `level` · `delay` · `chorus` · `tremolo` ·
`shaper` · `q`

De laatste vier zetten dat effect in bypass, zodat je tijdens de demo kunt
laten horen wat elk effect afzonderlijk doet.

**Audio-input.** Het programma neemt het standaard input device. Met
BlackHole als default input kun je het geluid van een andere applicatie erdoor
sturen; met de ingebouwde microfoon als default input speel of zing je er
direct in.

## Audio backend

Tijdens de lessen werd `jack_module.h` gebruikt. JACK staat niet op de machine
waarop dit gebouwd is, daarom is er een eigen `audio_module.h` bijgeschreven
met dezelfde interface, op CoreAudio. Input en output hebben elk hun eigen
queue met een ring buffer ertussen, zodat ze niet op elkaar hoeven te wachten.

## Wat wel en niet is uitgewerkt

- Wel: vier effecten, dry/wet en bypass per effect, delaytijd in samples en in
  milliseconden, interpolatie in chorus en waveshaper, stereo chorus, analyse
  op audio rate met aansturing op buffer rate.
- Niet: het "diehard" onderdeel van de delay, waarbij de read head bij een
  nieuwe delaytijd langzaam naar zijn nieuwe plek schuift. De delaytijd springt
  hier direct.

## Bronnen

- De opzet van de `Effect` base class met `processFrame` en `applyEffect` komt
  uit mijn eigen eerdere effect-opdracht van dit blok.
- `oscillator.*` en `sine.*` komen uit mijn CSD2b-project en zijn gebaseerd op
  de voorbeelden uit <https://github.com/ciskavriezenga/CSD_23-24>.

## Tijdsbesteding

<!-- IN TE VULLEN - geef aan of het inclusief of exclusief lestijd is. -->

## Reflectie en take-aways

<!-- IN TE VULLEN - schrijf dit zelf.
     Omdat dit individueel is uitgewerkt is er geen samenwerking om op te
     reflecteren; benoem dat en reflecteer in plaats daarvan op je eigen proces:
     - hoe ben je te werk gegaan?
     - wat ging goed, wat niet?
     - wat neem je hieruit mee?
-->
