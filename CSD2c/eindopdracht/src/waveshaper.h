#ifndef _WAVESHAPER_H_
#define _WAVESHAPER_H_

#include <vector>

#include "effect.h"

/*
 * Waveshaper: pushes every sample through a curve, which adds distortion.
 *
 * The curve is calculated once and stored in a wavetable, so it does not have
 * to be worked out for every sample. The incoming sample is mapped onto a
 * position in that table, and because that position lands between two entries
 * the value is interpolated between them.
 *
 * The curve is an arctangent, which is a sigmoid: soft around zero and
 * flattening off towards the edges, like tape or a tube going into saturation.
 */
class WaveShaper : public Effect {
public:
  WaveShaper(float drive = 5.0f);

  // how hard the curve bends, 1 is almost straight, higher is more distortion
  void setDrive(float drive);

protected:
  void applyEffect(const float *input, float *output) override;

private:
  static const int tableSize = 512;
  std::vector<float> table;

  void fillTable(float drive);
};

#endif
