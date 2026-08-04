"""
midi_export.py

Writes a generated beat to a MIDI file.

The structure of this script is based on the example
"blok2a/session5/MIDI/duration_lists_to_midi.py" from the course repository
https://github.com/ciskavriezenga/CSD_23-24 (Ciska Vriezenga).
"""

import math

from midiutil import MIDIFile

from generator import LAYERS, LOW, MID, HIGH
from sequencer import durations_to_timestamps16

# General MIDI drum notes, so the file sounds right in a DAW
MIDI_PITCHES = {LOW: 36, MID: 38, HIGH: 42}

VELOCITY = 80
TRACK = 0
CHANNEL = 9  # channel 10 in a DAW, which is the drum channel


def write_midi(sequence, bpm, numerator, denominator, repeats, filename):
    """
    Write the generated beat to a MIDI file.

    MIDIUtil expects times and durations in quarter notes, while the sequence
    is stored in sixteenth notes, so everything is divided by four.
    """
    midi_file = MIDIFile(1)
    midi_file.addTrackName(TRACK, 0, "Irregular Beat")
    midi_file.addTempo(TRACK, 0, bpm)
    # the denominator has to be given as a power of two: 4 -> 2, 8 -> 3
    midi_file.addTimeSignature(TRACK, 0, numerator, int(math.log2(denominator)), 24)

    bar_length = numerator * (16 // denominator)

    for repeat in range(repeats):
        bar_offset = repeat * bar_length
        for layer in LAYERS:
            layer_data = sequence[layer]
            timestamps16 = durations_to_timestamps16(
                layer_data["offset"], layer_data["durations"]
            )
            for stamp in timestamps16:
                # a drum hit is short, so a fixed sixteenth note is used
                midi_file.addNote(
                    TRACK,
                    CHANNEL,
                    MIDI_PITCHES[layer],
                    (stamp + bar_offset) / 4.0,
                    0.25,
                    VELOCITY,
                )

    with open(filename, "wb") as output_file:
        midi_file.writeFile(output_file)
