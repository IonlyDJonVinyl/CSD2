#include "stereochorus.h"

StereoChorus::StereoChorus(float lfoPhaseOffset, float sampleRate)
    : lfo(0.5f, sampleRate), lfoPhaseOffset(lfoPhaseOffset) {
  this->sampleRate = sampleRate;
  resizeBuffer();
  startLfoAtOffset();
}

void StereoChorus::prepare(float rate) {
  Effect::prepare(rate);
  lfo.setSamplerate(rate);
  resizeBuffer();
  startLfoAtOffset();
}

void StereoChorus::resizeBuffer() {
  // room for the longest delay this effect can reach, plus a little margin
  int size = (int)(((baseDelayMs + depthMs) * 0.001f * sampleRate) + 4);
  if (size < 4) size = 4;
  buffer.assign(size, 0.0f);
  writeIndex = 0;
}

void StereoChorus::startLfoAtOffset() {
  // The Sine class always starts at phase 0, so the LFO is ticked forward to
  // put this channel at a different point in its cycle than the other one.
  float frequency = lfo.getFrequency();
  if (frequency <= 0.0f) return;
  int stepsAhead = (int)((lfoPhaseOffset / frequency) * sampleRate);
  for (int i = 0; i < stepsAhead; i++) {
    lfo.tick();
  }
}

void StereoChorus::setRate(float hertz) {
  if (hertz < 0.01f) hertz = 0.01f;
  lfo.setFrequency(hertz);
}

void StereoChorus::setDepth(float milliseconds) {
  if (milliseconds < 0.0f) milliseconds = 0.0f;
  depthMs = milliseconds;
  resizeBuffer();
  startLfoAtOffset();
}

void StereoChorus::applyEffect(const float *input, float *output) {
  buffer[writeIndex] = *input;

  lfo.tick();
  // the LFO runs from -1 to 1, so the delay swings around the base delay
  float delayMs = baseDelayMs + lfo.getSample() * depthMs;
  float delaySamples = delayMs * 0.001f * sampleRate;

  float readPosition = (float)writeIndex - delaySamples;
  while (readPosition < 0.0f) readPosition += (float)buffer.size();

  int index = (int)readPosition;
  float fraction = readPosition - (float)index;
  int nextIndex = index + 1;
  if (nextIndex >= (int)buffer.size()) nextIndex = 0;

  // interpolate, because the delay time falls between two samples
  *output = buffer[index] * (1.0f - fraction) + buffer[nextIndex] * fraction;

  writeIndex++;
  if (writeIndex >= (int)buffer.size()) writeIndex = 0;
}
