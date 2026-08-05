#include "delay.h"

Delay::Delay(float maxDelaySeconds, float sampleRate)
    : maxDelaySeconds(maxDelaySeconds) {
  this->sampleRate = sampleRate;
  resizeBuffer();
}

void Delay::prepare(float rate) {
  Effect::prepare(rate);
  resizeBuffer();
}

void Delay::resizeBuffer() {
  int size = (int)(maxDelaySeconds * sampleRate);
  if (size < 1) size = 1;
  buffer.assign(size, 0.0f);
  writeIndex = 0;
  if (delayInSamples >= size) delayInSamples = size - 1;
}

void Delay::setDelayInSamples(int samples) {
  if (samples < 1) samples = 1;
  if (samples >= (int)buffer.size()) samples = (int)buffer.size() - 1;
  delayInSamples = samples;
}

void Delay::setDelayInMilliseconds(float milliseconds) {
  setDelayInSamples((int)(milliseconds * 0.001f * sampleRate));
}

void Delay::setFeedback(float value) {
  if (value < 0.0f) value = 0.0f;
  // keep it below 1, otherwise the delay keeps growing louder
  if (value > 0.95f) value = 0.95f;
  feedback = value;
}

void Delay::applyEffect(const float *input, float *output) {
  // read position lies delayInSamples behind the write position
  int readIndex = writeIndex - delayInSamples;
  if (readIndex < 0) readIndex += (int)buffer.size();

  float delayed = buffer[readIndex];

  // write the input plus a part of the delayed signal, that is the feedback
  buffer[writeIndex] = *input + delayed * feedback;

  writeIndex++;
  if (writeIndex >= (int)buffer.size()) writeIndex = 0;

  *output = delayed;
}
