#include "synthesizer.h"
#include <cmath>

// The note member does not exist yet while the base class is being constructed,
// so start at A4 here. setNote() retunes the synth afterwards.
Synthesizer::Synthesizer(float sampleRate) : Oscillator(a4Frequency, sampleRate) {

}

void Synthesizer::setAmplitude(float amp) {
    amplitude = amp;
}

void Synthesizer::setNote(int note) {
    this->note = note;
}

float Synthesizer::getSample() {
    return sample;
}

void Synthesizer::setFrequency(float frequency) {
    this->frequency = frequency;
    this->setNote(this->calcNote(frequency));
}

float Synthesizer::getFrequency(){
    return this->calcFrequency(note);
}

void Synthesizer::setSampleRate(float sampleRate) {
    this->sampleRate = sampleRate;
}