#ifndef _DELAY_H_
#define _DELAY_H_

#include <vector>

#include "effect.h"

/*
 * Delay with a circular buffer.
 *
 * The delay time can be set in samples or in milliseconds. The read position
 * is placed behind the write position in the buffer; both walk forward and
 * wrap around at the end, so nothing has to be shifted.
 */
class Delay : public Effect {
public:
  Delay(float maxDelaySeconds = 2.0f, float sampleRate = 44100.0f);

  void prepare(float sampleRate) override;
  void setDelayInSamples(int samples);
  void setDelayInMilliseconds(float milliseconds);
  void setFeedback(float value);

protected:
  void applyEffect(const float *input, float *output) override;

private:
  std::vector<float> buffer;
  int writeIndex = 0;
  int delayInSamples = 11025;
  float feedback = 0.4f;
  float maxDelaySeconds = 2.0f;

  void resizeBuffer();
};

#endif
