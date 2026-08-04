# SynthSong — eindopdracht CSD2b

Pepijn de Groot

Console synthesizer met een melody generator. Drie oscillator types (sine, saw,
square), twee synthesizers (TripleOsc en een FM synth), en een command line
interface om noten in te voeren en de oscillatoren te wisselen.

Het volledige verslag met concept, reflectie, audio flow diagram en class
diagram staat in `Eindproject CSD 2B.pdf` in deze map.

## Bouwen en draaien

```
cd src
make
./synth
```

## Gebruik

```
osc sine 0 saw -12 square 7    kies de drie oscillatoren met hun offset in halve tonen
midi 60 1 0.8                  voeg een noot toe: MIDI-nummer, duur, amplitude
play                           speel de melodie
clear                          wis de melodie
+ / -                          volume omhoog / omlaag
q                              stoppen
```

## Audio output

Tijdens de lessen werd `jack_module.h` gebruikt. Op de machine waarop dit
project nu gebouwd wordt is JACK niet geïnstalleerd, daarom is er een eigen
`audio_module.h` bijgeschreven die dezelfde interface aanbiedt maar CoreAudio
gebruikt. De synth-code zelf hoefde daardoor niet te veranderen. Het originele
`jack_module.h` staat nog in `src/` voor wie het wel met JACK wil bouwen.

## Bronnen

- `jack_module.h` is van Marc Groenewegen, Wouter Ensink en Daan Schrier (HKU).
- De oscillator-opzet volgt de voorbeelden uit
  <https://github.com/ciskavriezenga/CSD_23-24>.
