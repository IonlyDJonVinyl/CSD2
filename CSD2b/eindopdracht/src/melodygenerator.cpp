#include "melodygenerator.h"
#include <iostream>
#include <algorithm>
#include <cstdlib>
#include <ctime>

// steps of the major scale in semitones
const static int majorScale[7] = {0, 2, 4, 5, 7, 9, 11};
// note lengths the rhythm is built from (in seconds)
const static float noteLengths[4] = {0.125f, 0.25f, 0.25f, 0.5f};

MelodyGenerator::MelodyGenerator(float sampleRate) : sampleRate(sampleRate) {
    std::srand(std::time(nullptr));
}

void MelodyGenerator::addNote(int note, float duration, float amplitude) {
    std::lock_guard<std::mutex> guard(lock);
    notes.push_back(note);
    durations.push_back(duration);
    amplitudes.push_back(amplitude);
}

void MelodyGenerator::generate(int rootNote, int numNotes) {
    std::lock_guard<std::mutex> guard(lock);
    notes.clear();
    durations.clear();
    amplitudes.clear();

    // start on the root, then take small steps up or down the scale (two octaves range)
    int degree = 0;
    for (int i = 0; i < numNotes - 1; i++) {
        int octave = degree / 7;
        notes.push_back(rootNote + octave * 12 + majorScale[degree % 7]);
        durations.push_back(noteLengths[std::rand() % 4]);
        // accent on every fourth note
        amplitudes.push_back(i % 4 == 0 ? 1.0f : 0.6f);

        degree += (std::rand() % 5) - 2; // step between -2 and +2
        if (degree < 0) degree = 1;
        if (degree > 13) degree = 12;
    }

    // end on the root with a long note so it sounds finished
    notes.push_back(rootNote);
    durations.push_back(1.0f);
    amplitudes.push_back(1.0f);
    time = 0;
}

void MelodyGenerator::reverse() {
    std::lock_guard<std::mutex> guard(lock);
    std::reverse(notes.begin(), notes.end());
    std::reverse(durations.begin(), durations.end());
    std::reverse(amplitudes.begin(), amplitudes.end());
}

void MelodyGenerator::invert() {
    std::lock_guard<std::mutex> guard(lock);
    if (notes.empty()) return;
    // mirror every note around the first note: a step up becomes a step down
    int axis = notes[0];
    for (int i = 0; i < (int) notes.size(); i++) {
        notes[i] = axis - (notes[i] - axis);
    }
}

bool MelodyGenerator::play() {
    std::lock_guard<std::mutex> guard(lock);
    time = 0;
    currentNote = -2;
    return !notes.empty();
}

void MelodyGenerator::playTour() {
    const struct { int note; float duration; } tour[] = {
        {72, 0.5f}, {60, 0.5f}, {63, 0.5f}, {65, 1.5f},
        {65, 0.25f}, {63, 0.25f}, {67, 0.5f}, {68, 0.5f},
        {70, 0.25f}, {68, 0.5f}, {67, 0.25f}, {67, 0.25f},
        {65, 0.25f}, {63, 0.25f}, {65, 0.25f}, {60, 0.25f},
        {60, 0.25f}, {63, 0.5f}, {65, 0.5f}, {65, 0.5f},
        {65, 0.25f}, {63, 0.25f}, {67, 0.25f}, {68, 0.25f},
        {68, 0.25f}, {68, 0.25f}, {67, 0.25f}, {67, 0.25f},
        {67, 0.25f}, {65, 0.25f}, {65, 1.5f},
        {72, 0.5f}, {60, 0.5f}, {63, 0.5f}, {65, 1.5f},
        {65, 0.25f}, {63, 0.25f}, {67, 0.5f}, {68, 0.5f},
        {70, 0.25f}, {68, 0.5f}, {67, 0.25f}, {67, 0.25f},
        {65, 0.25f}, {63, 0.25f}, {65, 0.25f}, {60, 0.25f},
        {60, 0.25f}, {63, 0.5f}, {65, 0.5f}, {65, 0.5f},
        {65, 0.25f}, {63, 0.25f}, {67, 0.25f}, {68, 0.25f},
        {68, 0.25f}, {68, 0.25f}, {67, 0.25f}, {67, 0.25f},
        {67, 0.25f}, {65, 0.25f}, {65, 0.25f}
    };

    std::lock_guard<std::mutex> guard(lock);
    notes.clear();
    durations.clear();
    amplitudes.clear();
    for (const auto &n : tour) {
        notes.push_back(n.note);
        durations.push_back(n.duration);
        amplitudes.push_back(0.6f);
    }
    time = 0;
    currentNote = -2;
}

void MelodyGenerator::clear() {
    std::lock_guard<std::mutex> guard(lock);
    time = 0;
    notes.clear();
    durations.clear();
    amplitudes.clear();
}

void MelodyGenerator::print() {
    std::lock_guard<std::mutex> guard(lock);
    if (notes.empty()) std::cout << "No notes. Use midi or generate." << std::endl;
    for (int i = 0; i < (int) notes.size(); i++) {
        std::cout << "  midi " << notes[i] << " " << durations[i] << " " << amplitudes[i] << std::endl;
    }
}

void MelodyGenerator::tick(Synthesizer* synth, Synthesizer* synth2) {
    // if the user is changing the melody right now, skip this sample instead of waiting
    std::unique_lock<std::mutex> guard(lock, std::try_to_lock);
    if (!guard.owns_lock()) return;
    time += tempo / sampleRate;

    // find the note that should sound at this time
    int playing = -1;
    float startAt = 0;
    for (int i = 0; i < (int) notes.size(); i++) {
        float endAt = startAt + durations[i];
        if (startAt <= time && endAt > time) {
            playing = i;
            break;
        }
        startAt = endAt;
    }

    // only tell the synths something when the note changes
    if (playing != currentNote) {
        currentNote = playing;
        if (playing == -1) {
            synth->setAmplitude(0);
            synth2->setAmplitude(0);
        } else {
            synth->setNote(notes[playing]);
            synth2->setNote(notes[playing]);
            synth->setAmplitude(amplitudes[playing] * amplitude);
            synth2->setAmplitude(amplitudes[playing] * amplitude);
        }
    }
}

void MelodyGenerator::setBpm(int bpm) {
    std::lock_guard<std::mutex> guard(lock);
    this->tempo = bpm / 120.0f;
}

void MelodyGenerator::setSampleRate(float sr) {
    sampleRate = sr;
}

void MelodyGenerator::setAmplitude(float amp) {
    std::lock_guard<std::mutex> guard(lock);
    amplitude = amp;
    currentNote = -2; // make tick() apply the new volume
}
