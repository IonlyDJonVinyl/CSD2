#include "envelopefollower.h"

#include <cmath>

// how long the follower takes to react, in milliseconds
static const float attackMs = 10.0f;
static const float releaseMs = 200.0f;

EnvelopeFollower::EnvelopeFollower(float sampleRate) : sampleRate(sampleRate) {
  calculateCoefficients();
}

void EnvelopeFollower::prepare(float rate) {
  sampleRate = rate;
  calculateCoefficients();
}

void EnvelopeFollower::calculateCoefficients() {
  // standard one pole smoothing: the coefficient says how much of the previous
  // value is kept. A longer time means a coefficient closer to 1.
  attackCoefficient = std::exp(-1.0f / (attackMs * 0.001f * sampleRate));
  releaseCoefficient = std::exp(-1.0f / (releaseMs * 0.001f * sampleRate));
}

float EnvelopeFollower::process(float input) {
  float rectified = std::fabs(input);

  // going up is followed fast, going down slowly
  float coefficient = (rectified > level) ? attackCoefficient : releaseCoefficient;
  level = coefficient * level + (1.0f - coefficient) * rectified;

  if (level > 1.0f) level = 1.0f;
  return level;
}

float EnvelopeFollower::getLevel() const {
  return level;
}
