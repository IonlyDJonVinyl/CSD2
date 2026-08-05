#ifndef _STEREOCHORUS_H_
#define _STEREOCHORUS_H_

#include <vector>

#include "effect.h"
#include "sine.h"

/*
 * Chorus: a short delay whose delay time is moved back and forth by an LFO.
 * That moving delay time shifts the pitch a little, and mixed with the dry
 * signal it sounds like more than one instrument.
 *
 * Because the delay time lands between two samples, the buffer is read with
 * interpolation, otherwise the movement would step instead of glide.
 *
 * It is made stereo by giving every channel its own instance and starting the
 * LFO of each instance at a different point. The two channels then move apart
 * from each other, which is what makes the image wide.
 */
class StereoChorus : public Effect {
public:
  StereoChorus(float lfoPhaseOffset = 0.0f, float sampleRate = 44100.0f);

  void prepare(float sampleRate) override;
  void setRate(float hertz);
  void setDepth(float milliseconds);

protected:
  void applyEffect(const float *input, float *output) override;

private:
  std::vector<float> buffer;
  int writeIndex = 0;
  Sine lfo;
  float lfoPhaseOffset = 0.0f;
  float baseDelayMs = 15.0f;
  float depthMs = 5.0f;

  void resizeBuffer();
  void startLfoAtOffset();
};

#endif
