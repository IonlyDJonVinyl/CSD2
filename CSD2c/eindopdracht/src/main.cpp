/*
 * main.cpp - eindopdracht CSD2c
 * Pepijn de Groot
 *
 * Real time audio input goes through four effects and out again. The player
 * does not set the parameters with knobs: the program listens to how loud the
 * incoming signal is and sets the parameters from that. Playing harder makes
 * the sound dirtier, playing softer opens up the delay. The performer steers
 * the system by playing, and the system steers back by changing the sound.
 *
 * Effect chain per channel:
 *      input -> Delay -> StereoChorus -> Tremolo -> WaveShaper -> output
 *
 * The analysis (EnvelopeFollower) runs at audio rate, but the parameters are
 * only updated once per buffer. That is fast enough for the player to notice
 * it straight away, and it keeps the audio loop cheap.
 */

#include <atomic>
#include <iostream>
#include <string>

#include "jack_module.h"
#include "delay.h"
#include "envelopefollower.h"
#include "stereochorus.h"
#include "tremolo.h"
#include "waveshaper.h"

static const int numChannels = 2;

class EffectCallback : public AudioCallback {
public:
  void prepare(int samplerate) override {
    float rate = (float)samplerate;
    follower.prepare(rate);

    for (int c = 0; c < numChannels; ++c) {
      delay[c].prepare(rate);
      delay[c].setDelayInMilliseconds(350.0f);
      delay[c].setFeedback(0.45f);

      // the second channel starts its LFO a quarter cycle later, that is what
      // makes the chorus stereo
      chorus[c].prepare(rate);
      chorus[c].setRate(0.4f);
      chorus[c].setDepth(4.0f);
      chorus[c].setDryWet(0.5f);

      tremolo[c].prepare(rate);
      tremolo[c].setModFrequency(5.0f);

      waveShaper[c].setDryWet(1.0f);
    }
    std::cout << "samplerate: " << samplerate << "\n";
  }

  void process(AudioBuffer buffer) override {
    // --- analysis: how loud is the input right now ---
    for (int i = 0; i < buffer.numFrames; ++i) {
      follower.process(buffer.inputChannels[0][i]);
    }
    float level = follower.getLevel();
    currentLevel.store(level);

    // --- mapping: the level sets the parameters, once per buffer ---
    float amount = sensitivity.load();
    float driven = level * amount;

    for (int c = 0; c < numChannels; ++c) {
      // playing harder bends the curve further, so it distorts more
      waveShaper[c].setDrive(1.0f + driven * 15.0f);
      // playing softer opens up the delay, so silences fill with repeats
      delay[c].setDryWet(0.5f * (1.0f - driven));
      // playing harder makes the tremolo swing deeper
      tremolo[c].setModDepth(driven * 0.8f);

      delay[c].setBypass(bypassDelay.load());
      chorus[c].setBypass(bypassChorus.load());
      tremolo[c].setBypass(bypassTremolo.load());
      waveShaper[c].setBypass(bypassWaveShaper.load());
    }

    // --- the effect chain ---
    for (int i = 0; i < buffer.numFrames; ++i) {
      for (int c = 0; c < numChannels; ++c) {
        // if the input has fewer channels than the output, reuse channel 0
        int inputChannel = (c < buffer.numInputChannels) ? c : 0;
        float sample = buffer.inputChannels[inputChannel][i];

        delay[c].processFrame(&sample, &sample);
        chorus[c].processFrame(&sample, &sample);
        tremolo[c].processFrame(&sample, &sample);
        waveShaper[c].processFrame(&sample, &sample);

        buffer.outputChannels[c][i] = sample;
      }
    }
  }

  float getLevel() const { return currentLevel.load(); }

  std::atomic<float> sensitivity{1.0f};
  std::atomic<bool> bypassDelay{false};
  std::atomic<bool> bypassChorus{false};
  std::atomic<bool> bypassTremolo{false};
  std::atomic<bool> bypassWaveShaper{false};

private:
  EnvelopeFollower follower;
  Delay delay[numChannels];
  // channel 0 starts at phase 0, channel 1 a quarter cycle later
  StereoChorus chorus[numChannels] = {StereoChorus(0.0f), StereoChorus(0.25f)};
  Tremolo tremolo[numChannels];
  WaveShaper waveShaper[numChannels];

  std::atomic<float> currentLevel{0.0f};
};

void printManual() {
  std::cout << "\n";
  std::cout << "==============================================================\n";
  std::cout << "   UNCONVENTIONAL CONTROL - play louder or softer to steer\n";
  std::cout << "==============================================================\n";
  std::cout << "  The effects are not set with knobs. The program listens to\n";
  std::cout << "  the input level and changes the parameters from that:\n";
  std::cout << "\n";
  std::cout << "    louder  -> more distortion, deeper tremolo, less delay\n";
  std::cout << "    softer  -> clean sound, the delay opens up\n";
  std::cout << "\n";
  std::cout << "  COMMANDS:\n";
  std::cout << "    amount <0-1>   how strongly the level steers the effects\n";
  std::cout << "    level          show the level that is measured now\n";
  std::cout << "    delay          bypass the delay on or off\n";
  std::cout << "    chorus         bypass the stereo chorus on or off\n";
  std::cout << "    tremolo        bypass the tremolo on or off\n";
  std::cout << "    shaper         bypass the waveshaper on or off\n";
  std::cout << "    q              quit\n";
  std::cout << "\n";
}

// switch a bypass and say what happened
void toggle(std::atomic<bool> &flag, const std::string &name) {
  bool value = !flag.load();
  flag.store(value);
  std::cout << name << (value ? " bypassed\n" : " active\n");
}

int main() {
  auto callback = EffectCallback{};
  auto jackModule = JackModule{callback};
  // one input is enough: the second output channel reuses input channel 0
  jackModule.init(1, numChannels);

  printManual();

  bool running = true;
  while (running) {
    std::string line;
    if (!std::getline(std::cin, line)) break;

    if (line == "q") {
      running = false;
    } else if (line == "level") {
      std::cout << "level: " << callback.getLevel() << "\n";
    } else if (line == "delay") {
      toggle(callback.bypassDelay, "delay");
    } else if (line == "chorus") {
      toggle(callback.bypassChorus, "chorus");
    } else if (line == "tremolo") {
      toggle(callback.bypassTremolo, "tremolo");
    } else if (line == "shaper") {
      toggle(callback.bypassWaveShaper, "waveshaper");
    } else if (line.rfind("amount ", 0) == 0) {
      try {
        float value = std::stof(line.substr(7));
        if (value < 0.0f) value = 0.0f;
        if (value > 1.0f) value = 1.0f;
        callback.sensitivity.store(value);
        std::cout << "amount: " << value << "\n";
      } catch (...) {
        std::cout << "amount needs a number between 0 and 1\n";
      }
    } else if (!line.empty()) {
      std::cout << "unknown command, type q to quit\n";
    }
  }

  return 0;
}
