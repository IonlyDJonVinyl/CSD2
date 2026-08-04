"""
ui.py

All functions that talk to the user through the console.

Every question keeps asking until the answer can be used, so a typing mistake
never crashes the program.
"""

import os

from generator import LAYERS

# the time signatures the user can choose from, all irregular
TIME_SIGNATURES = {
    "1": (5, 4),
    "2": (7, 8),
    "3": (11, 8),
}

MIN_BPM = 40
MAX_BPM = 240


def print_header():
    """Show the title and a short explanation of what the program does."""
    print()
    print("=" * 60)
    print("            IRREGULAR BEAT GENERATOR")
    print("=" * 60)
    print("Generates a beat in an irregular time signature, using a low, a")
    print("mid and a high sound. Every generated beat is different.")
    print()


def ask_time_signature():
    """Let the user pick one of the irregular time signatures."""
    print("Choose a time signature:")
    for key in sorted(TIME_SIGNATURES):
        numerator, denominator = TIME_SIGNATURES[key]
        print("  " + key + " = " + str(numerator) + "/" + str(denominator))

    while True:
        answer = input("Your choice: ").strip()
        if answer in TIME_SIGNATURES:
            return TIME_SIGNATURES[answer]
        print("Please type one of: " + ", ".join(sorted(TIME_SIGNATURES)))


def ask_bpm():
    """Ask for a tempo in BPM and check that it is a usable number."""
    while True:
        answer = input("Tempo in BPM (" + str(MIN_BPM) + "-" + str(MAX_BPM) + "): ").strip()
        try:
            bpm = int(answer)
        except ValueError:
            print("That is not a whole number, please try again.")
            continue
        if MIN_BPM <= bpm <= MAX_BPM:
            return bpm
        print("Please stay between " + str(MIN_BPM) + " and " + str(MAX_BPM) + " BPM.")


def ask_yes_no(question):
    """Ask a yes / no question."""
    while True:
        answer = input(question + " (y/n): ").strip().lower()
        if answer in ("y", "yes"):
            return True
        if answer in ("n", "no"):
            return False
        print("Please answer with y or n.")


def ask_sample_paths(default_paths):
    """
    Optionally let the user choose their own sample files. The file is only
    accepted when it actually exists, otherwise the default sample is kept.
    """
    if not ask_yes_no("Do you want to use your own samples?"):
        return default_paths

    paths = {}
    for layer in LAYERS:
        answer = input("Path to the " + layer + " sample (enter = keep default): ").strip()
        if answer == "":
            paths[layer] = default_paths[layer]
        elif os.path.isfile(answer):
            paths[layer] = answer
        else:
            print("File not found, the default " + layer + " sample is used.")
            paths[layer] = default_paths[layer]
    return paths


def ask_filename():
    """Ask for the name of the MIDI file to write."""
    while True:
        answer = input("File name (enter = beat.mid): ").strip()
        if answer == "":
            return "beat.mid"
        if not answer.lower().endswith(".mid"):
            answer = answer + ".mid"
        # a file name with a path separator in it would end up somewhere else
        if os.path.basename(answer) != answer:
            print("Please enter a name without a folder.")
            continue
        return answer


def print_sequence(groups, sequence):
    """Show how the bar was divided and which layer plays where."""
    print()
    print("Grouping of this bar: " + " + ".join(str(size) for size in groups))
    for layer in LAYERS:
        durations = sequence[layer]["durations"]
        offset = sequence[layer]["offset"]
        print("  " + layer.ljust(5) + " offset " + str(offset) +
              ", durations " + str(durations))
    print()
