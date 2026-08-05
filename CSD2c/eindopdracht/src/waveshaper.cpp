#include "waveshaper.h"

#include <cmath>

WaveShaper::WaveShaper(float drive) {
  table.resize(tableSize);
  fillTable(drive);
}

void WaveShaper::setDrive(float drive) {
  if (drive < 1.0f) drive = 1.0f;
  fillTable(drive);
}

void WaveShaper::fillTable(float drive) {
  // atan(drive * x) / atan(drive) keeps the output between -1 and 1
  float normalise = std::atan(drive);
  for (int i = 0; i < tableSize; i++) {
    // position i stands for an input value between -1 and 1
    float x = -1.0f + 2.0f * ((float)i / (float)(tableSize - 1));
    table[i] = std::atan(drive * x) / normalise;
  }
}

void WaveShaper::applyEffect(const float *input, float *output) {
  float sample = *input;
  // the table only covers -1 to 1, so keep the sample inside that range
  if (sample > 1.0f) sample = 1.0f;
  if (sample < -1.0f) sample = -1.0f;

  // map the sample onto a position in the table
  float position = (sample + 1.0f) * 0.5f * (float)(tableSize - 1);
  int index = (int)position;
  if (index >= tableSize - 1) {
    *output = table[tableSize - 1];
    return;
  }

  // the position lies between two entries, so interpolate between them
  float fraction = position - (float)index;
  *output = table[index] * (1.0f - fraction) + table[index + 1] * fraction;
}
