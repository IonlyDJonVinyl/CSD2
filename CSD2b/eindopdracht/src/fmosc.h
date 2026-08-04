#ifndef _FMOSC_H_
#define _FMOSC_H_
#include <iostream>
#include <cmath>
#include "synthesizer.h"

class Fmosc:public Synthesizer
{
public:
   Fmosc(Oscillator* oscillator, Oscillator* modulator, float samplerate = 44100);
   void tick() override;
   void setNote(int note) override;


private:
   Oscillator* modulator;
   Oscillator* oscillator;
   float modOffset = 0;

};

#endif