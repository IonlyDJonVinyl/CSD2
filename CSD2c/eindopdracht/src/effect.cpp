#include "effect.h"

void Effect::processFrame(const float *input, float *output) {
  if (bypassed) {
    *output = *input;
    return;
  }

  float wet = 0.0f;
  applyEffect(input, &wet);
  *output = wet * dryWet + *input * (1.0f - dryWet);
}

void Effect::setDryWet(float value) {
  if (value < 0.0f) value = 0.0f;
  if (value > 1.0f) value = 1.0f;
  dryWet = value;
}

void Effect::setBypass(bool value) {
  bypassed = value;
}

void Effect::prepare(float rate) {
  sampleRate = rate;
}
