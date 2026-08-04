"""
main.py - Irregular Beat Generator

Eindopdracht CSD2a - Pepijn de Groot

Program flow:
    generate a sequence -> transform to events -> play events
    -> ask the user to store -> if yes write a MIDI file -> generate again

Run from this folder with:   python3 main.py
"""

import os
import sys

import simpleaudio

import ui
from generator import LAYERS, LOW, MID, HIGH, generate_bar
from sequencer import build_events, play_events
from midi_export import write_midi

# how many times the generated bar is repeated, so the beat can be recognised
REPEATS = 4

# default samples, chosen low, mid and high in the spectrum
SAMPLE_FOLDER = os.path.join(os.path.dirname(os.path.abspath(__file__)), "samples")
DEFAULT_SAMPLES = {
    LOW: os.path.join(SAMPLE_FOLDER, "kick.wav"),
    MID: os.path.join(SAMPLE_FOLDER, "snare.wav"),
    HIGH: os.path.join(SAMPLE_FOLDER, "hihat.wav"),
}


def load_samples(paths):
    """
    Load the wave files. If a file is missing or is not a readable wave file,
    the program says so and stops, because without samples there is no beat.
    """
    samples = {}
    for layer in LAYERS:
        path = paths[layer]
        try:
            samples[layer] = simpleaudio.WaveObject.from_wave_file(path)
        except FileNotFoundError:
            print("Could not find the " + layer + " sample: " + path)
            return None
        except Exception:
            print("Could not read the " + layer + " sample: " + path)
            print("Is it a normal .wav file?")
            return None
    return samples


def main():
    ui.print_header()

    numerator, denominator = ui.ask_time_signature()
    bpm = ui.ask_bpm()
    sample_paths = ui.ask_sample_paths(DEFAULT_SAMPLES)

    samples = load_samples(sample_paths)
    if samples is None:
        sys.exit(1)

    print()
    print("Time signature " + str(numerator) + "/" + str(denominator) +
          " at " + str(bpm) + " BPM, every beat is repeated " +
          str(REPEATS) + " times.")

    keep_going = True
    while keep_going:
        # 1. generate a note sequence
        sequence, groups, bar_length = generate_bar(numerator, denominator)
        ui.print_sequence(groups, sequence)

        # 2. transform the sequence to events
        events = build_events(sequence, bar_length, bpm, REPEATS)

        # 3. play the events
        print("Playing...")
        play_events(events, samples)

        # 4. ask the user whether this beat has to be stored
        if ui.ask_yes_no("Do you want to save this beat as a MIDI file?"):
            filename = ui.ask_filename()
            write_midi(sequence, bpm, numerator, denominator, REPEATS, filename)
            print("Saved as " + filename)

        # 5. generate a new beat, or stop
        keep_going = ui.ask_yes_no("Generate another beat?")

    print("Bye!")


if __name__ == "__main__":
    main()
