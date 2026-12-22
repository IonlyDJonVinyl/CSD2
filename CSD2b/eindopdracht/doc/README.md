# SynthSong — eindopdracht CSD2b

Pepijn de Groot

Console synthesizer met een melody generator. Drie oscillator types (sine, saw,
square), twee synthesizers (TripleOsc en een FM synth), en een command line
interface om noten in te voeren, een melodie te laten genereren en de
oscillatoren te wisselen.

De MelodyGenerator maakt een melodie in de majeur toonladder: hij begint op de
grondtoon en zet steeds een kleine stap (maximaal twee tonen omhoog of omlaag
in de toonladder), met een willekeurig ritme van achtsten, kwarten en halven
(in seconden: 0.125 / 0.25 / 0.5). Elke vierde noot krijgt een accent en de
melodie eindigt op de grondtoon. Daarna kan de melodie omgedraaid (reverse) of
gespiegeld (invert, rond de eerste noot) worden.

Het volledige verslag met concept, reflectie, audio flow diagram en class
diagram staat in `Eindproject CSD 2B.pdf` in deze map.

## Bouwen en draaien

Het geluid gaat via JACK (`jack_module.h`), dus de JACK server moet eerst
draaien.

```
cd src
make
./synth
```

Op Windows (JACK2 + MinGW): `mingw32-make` en dan `synth.exe`. De Makefile
zoekt JACK in `C:\Program Files\JACK2`.

## Gebruik

```
osc sine 0 saw -12 square 7    kies de drie oscillatoren met hun offset in halve tonen
midi 60 1 0.8                  voeg een noot toe: MIDI-nummer, duur, amplitude
generate 60 16                 genereer een melodie: grondtoon, aantal noten
reverse                        speel de melodie achterstevoren
invert                         spiegel de melodie
show                           laat de noten van de melodie zien
play                           speel de melodie
clear                          wis de melodie
+ / -                          volume omhoog / omlaag
q                              stoppen
```

## Bronnen

- `jack_module.h` is van Marc Groenewegen, Wouter Ensink en Daan Schrier (HKU).
- De oscillator-opzet volgt de voorbeelden uit
  <https://github.com/ciskavriezenga/CSD_23-24>.
