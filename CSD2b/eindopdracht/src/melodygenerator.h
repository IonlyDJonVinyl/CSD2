#ifndef _MELODY_GENERATOR_H_
#define _MELODY_GENERATOR_H_

#include <vector>
#include <mutex>
#include "synthesizer.h"

class MelodyGenerator {
public:
    MelodyGenerator(float sampleRate);

    // user input: add a single note (MIDI number, duration in seconds, amplitude)
    void addNote(int note, float duration, float amplitude);

    // generate a melody: random walk through the major scale with a random rhythm
    void generate(int rootNote, int numNotes);

    // variation techniques on the current melody
    void reverse();
    void invert();

    bool play();
    void playTour();
    void clear();
    void print();

    // called every sample from the audio callback, sets note and amplitude of both synths
    void tick(Synthesizer* synth, Synthesizer* synth2);

    void setSampleRate(float sr);
    void setAmplitude(float amp);
    void setBpm(int bpm);

private:
    std::vector<int> notes;
    std::vector<float> durations;
    std::vector<float> amplitudes;

    // the audio thread reads the melody while the user changes it on the main thread
    std::mutex lock;

    float sampleRate;
    float tempo = 1;
    float time = 0;
    float amplitude = 1;
    int currentNote = -1; // index of the note that is playing, -1 = none
};

#endif
