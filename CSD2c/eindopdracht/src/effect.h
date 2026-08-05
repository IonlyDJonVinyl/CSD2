#ifndef _EFFECT_H_
#define _EFFECT_H_

/*
 * Base class for all effects in this project.
 *
 * processFrame() handles the things every effect needs: bypassing and mixing
 * the dry and the wet signal. Each subclass only has to fill in applyEffect(),
 * which is the actual processing.
 *
 * One instance handles one channel, because every effect keeps its own state
 * (buffers, phase). For stereo two instances are used, one per channel.
 */
class Effect {
public:
  Effect() = default;
  virtual ~Effect() = default;

  // process one sample
  void processFrame(const float *input, float *output);

  // 0.0 = only the dry signal, 1.0 = only the processed signal
  void setDryWet(float value);
  void setBypass(bool value);

  virtual void prepare(float sampleRate);

protected:
  // filled in by every subclass
  virtual void applyEffect(const float *input, float *output) = 0;

  float sampleRate = 44100.0f;

private:
  float dryWet = 1.0f;
  bool bypassed = false;
};

#endif
