#include "tremolo.h"

Tremolo::Tremolo(float modFrequency, float sampleRate)
    : lfo(modFrequency, sampleRate) {
  this->sampleRate = sampleRate;
}

void Tremolo::prepare(float rate) {
  Effect::prepare(rate);
  lfo.setSamplerate(rate);
}

void Tremolo::setModDepth(float depth) {
  if (depth < 0.0f) depth = 0.0f;
  if (depth > 1.0f) depth = 1.0f;
  modDepth = depth;
}

void Tremolo::setModFrequency(float frequency) {
  if (frequency < 0.0f) frequency = 0.0f;
  lfo.setFrequency(frequency);
}

void Tremolo::applyEffect(const float *input, float *output) {
  lfo.tick();
  // the sine runs from -1 to 1, map it to 0 to 1
  float modSignal = lfo.getSample() * 0.5f + 0.5f;
  // with depth 0 the multiplier stays 1, with depth 1 it swings from 0 to 1
  modSignal = (1.0f - modDepth) + modDepth * modSignal;
  *output = *input * modSignal;
}
