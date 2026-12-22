#include "fmosc.h"
#include "math.h"

Fmosc::Fmosc(Oscillator* oscillator, Oscillator* modulator, float ratio, float samplerate):
        Synthesizer(samplerate), modulator(modulator), oscillator(oscillator), ratio(ratio) {
}

void Fmosc::tick() {
  if (paused) return;
  modulator->tick();

  // the modulator pushes the frequency of the carrier up and down around the note
  oscillator->setFrequency(calcFrequency(note) * (1 + modulator->getSample()));

  oscillator->tick();
  this->sample = oscillator->getSample() * amplitude; //Multiply by amplitude of synthesizer
}

void Fmosc::setNote(int note) {
    Synthesizer::setNote(note); //Set note of synthesizer
    oscillator->setFrequency(calcFrequency(note)); //Carrier follows the note
    modulator->setFrequency(calcFrequency(note) * ratio); //Modulator stays in tune with the carrier
}
