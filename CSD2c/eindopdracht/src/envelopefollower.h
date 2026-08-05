#ifndef _ENVELOPEFOLLOWER_H_
#define _ENVELOPEFOLLOWER_H_

/*
 * Envelope follower: measures how loud the incoming signal is at this moment.
 *
 * This is the analysis part of the project. It is not an effect, it does not
 * change the sound. It only listens and hands a value between 0 and 1 to the
 * mapping, which then sets the parameters of the effects.
 *
 * How it works: the sample is rectified (the sign is dropped, because for
 * loudness it does not matter whether the wave is above or below zero) and
 * then smoothed. Rising is followed quickly so an attack is not missed,
 * falling is followed slowly so the value does not flicker between periods
 * of the wave.
 */
class EnvelopeFollower {
public:
  EnvelopeFollower(float sampleRate = 44100.0f);

  void prepare(float sampleRate);
  // give it one sample and get the current level back
  float process(float input);
  float getLevel() const;

private:
  float sampleRate = 44100.0f;
  float level = 0.0f;
  float attackCoefficient = 0.0f;
  float releaseCoefficient = 0.0f;

  void calculateCoefficients();
};

#endif
