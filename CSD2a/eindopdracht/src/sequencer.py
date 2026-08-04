"""
sequencer.py

Transforms a generated sequence into events and plays those events.

An event is a dictionary with a time stamp and a payload. The time stamp says
when something has to happen, the payload says what has to happen - in this
case which layer has to sound:

    {"timestamp": 0.75, "instrument": "low"}

Playback is done by comparing the elapsed time to the time stamp of the next
event, instead of sleeping for the length of every note. Sleeping accumulates
a small error on every note, checking the clock does not.
"""

import time

from generator import LAYERS


def durations_to_timestamps16(offset, durations):
    """
    Transform a list of note durations into onset positions, both expressed in
    sixteenth notes. The offset is the position of the first note.
    E.g. offset 2 with durations [4, 4] -> [2, 6]
    """
    timestamps = []
    position = offset
    for duration in durations:
        timestamps.append(position)
        position = position + duration
    return timestamps


def timestamps16_to_seconds(timestamps16, bpm):
    """
    Transform onset positions in sixteenth notes into time values in seconds.
    A quarter note lasts 60 / bpm seconds, so a sixteenth lasts a quarter of that.
    """
    sixteenth_duration = (60.0 / bpm) / 4.0
    return [stamp * sixteenth_duration for stamp in timestamps16]


def build_events(sequence, bar_length, bpm, repeats):
    """
    Transform the generated sequence into one list of events, sorted by time.
    The bar is repeated 'repeats' times, so the listener can hear the pattern.
    """
    events = []
    for repeat in range(repeats):
        # every repeat shifts the whole bar one bar length further in time
        bar_offset = repeat * bar_length
        for layer in LAYERS:
            layer_data = sequence[layer]
            timestamps16 = durations_to_timestamps16(
                layer_data["offset"], layer_data["durations"]
            )
            # the last duration runs to the end of the bar, it is not a new note
            timestamps16 = [stamp + bar_offset for stamp in timestamps16]
            for timestamp in timestamps16_to_seconds(timestamps16, bpm):
                events.append({"timestamp": timestamp, "instrument": layer})

    events.sort(key=lambda event: event["timestamp"])
    return events


def handle_event(event, samples):
    """Event handler: plays the sample that belongs to this event."""
    samples[event["instrument"]].play()


def play_events(events, samples):
    """
    Play a list of events by checking the clock against the next time stamp.
    """
    if not events:
        print("Nothing to play.")
        return

    # work on a copy, so the caller keeps the original list for the MIDI export
    remaining = list(events)
    start_time = time.time()

    while remaining:
        event = remaining[0]
        if time.time() - start_time >= event["timestamp"]:
            handle_event(event, samples)
            remaining.pop(0)
        else:
            # short wait, so we do not keep the processor busy for nothing
            time.sleep(0.001)

    # let the last sample ring out before returning to the menu
    time.sleep(0.5)
