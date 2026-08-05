#ifndef _TREMOLO_H_
#define _TREMOLO_H_

#include "effect.h"
#include "sine.h"

/*
 * Tremolo: changes the amplitude of the signal with a slow sine wave (LFO).
 * modDepth says how deep the modulation goes, 0 is no effect and 1 means the
 * signal is turned all the way down at the bottom of the LFO.
 */
class Tremolo : public Effect {
public:
  Tremolo(float modFrequency = 4.0f, float sampleRate = 44100.0f);

  void prepare(float sampleRate) override;
  void setModDepth(float depth);
  void setModFrequency(float frequency);

protected:
  void applyEffect(const float *input, float *output) override;

private:
  Sine lfo;
  float modDepth = 0.5f;
};

#endif
