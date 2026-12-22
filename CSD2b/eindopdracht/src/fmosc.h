#ifndef _FMOSC_H_
#define _FMOSC_H_
#include <iostream>
#include <cmath>
#include "synthesizer.h"

class Fmosc:public Synthesizer
{
public:
   // ratio = frequency of the modulator compared to the carrier,
   // the amplitude of the modulator is the depth of the modulation
   Fmosc(Oscillator* oscillator, Oscillator* modulator, float ratio = 2, float samplerate = 44100);
   void tick() override;
   void setNote(int note) override;


private:
   Oscillator* modulator;
   Oscillator* oscillator;
   float ratio;

};

#endif
