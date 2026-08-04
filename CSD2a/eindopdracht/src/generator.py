"""
generator.py

Generates a rhythmic sequence for three layers: low, mid and high.

Generation strategy - "groups of 2s and 3s":
An irregular time signature is normally not felt as a row of equal beats, but
as a combination of groups of 2 and 3 pulses. 7/8 is counted as 3+2+2 or
2+2+3, 5/4 as 3+2 or 2+3. The generator first builds such a grouping at
random and then places the three layers in relation to that grouping:

  - low  (kick)  marks the start of each group, so the grouping is audible
  - mid  (snare) accents one later group, which creates a backbeat
  - high (hihat) fills in the subdivision and keeps the pulse going

Because the grouping and the omissions are chosen randomly, every generated
bar is different, while the result stays musically logical.
"""

import random

# names of the three layers, from low to high in the spectrum
LOW = "low"
MID = "mid"
HIGH = "high"
LAYERS = [LOW, MID, HIGH]

# chance that a hihat note is left out, to keep the pattern from sounding static
HIGH_OMIT_CHANCE = 0.15
# chance that an extra kick is added inside a group of 3
LOW_EXTRA_CHANCE = 0.4


def make_groups(num_pulses):
    """
    Split the pulses of one bar into a random combination of groups of 2 and 3.
    E.g. 7 -> [3, 2, 2]   5 -> [2, 3]
    Returns a list of group sizes.
    """
    groups = []
    remaining = num_pulses
    while remaining > 0:
        if remaining <= 3:
            # 2 and 3 are valid groups, 1 can only occur in a very short bar
            groups.append(remaining)
            remaining = 0
        elif remaining == 4:
            # avoid leaving a remainder of 1
            groups.append(2)
            remaining = 2
        else:
            size = random.choice([2, 3])
            groups.append(size)
            remaining = remaining - size
    random.shuffle(groups)
    return groups


def group_start_positions(groups, sixteenths_per_pulse):
    """
    Transform a list of group sizes into the onset position of each group,
    expressed in sixteenth notes.
    E.g. [3, 2, 2] with 2 sixteenths per pulse -> [0, 6, 10]
    """
    positions = []
    position = 0
    for size in groups:
        positions.append(position)
        position = position + size * sixteenths_per_pulse
    return positions


def generate_low(group_starts, groups, sixteenths_per_pulse):
    """The low layer marks the start of every group, so the grouping is heard."""
    onsets = list(group_starts)
    # inside a group of 3 an extra kick can be added, halfway the group
    for i in range(len(groups)):
        if groups[i] == 3 and random.random() < LOW_EXTRA_CHANCE:
            onsets.append(group_starts[i] + 2 * sixteenths_per_pulse)
    return sorted(onsets)


def generate_mid(group_starts):
    """
    The mid layer accents the start of one of the later groups, which gives
    the bar a backbeat. The first group is skipped, because that position is
    already taken by the low layer.
    """
    if len(group_starts) < 2:
        return []
    return [random.choice(group_starts[1:])]


def generate_high(bar_length, sixteenths_per_pulse):
    """
    The high layer plays the subdivision. The step size is either one pulse or
    half a pulse, and single notes are left out at random.
    """
    step = random.choice([sixteenths_per_pulse, max(1, sixteenths_per_pulse // 2)])
    onsets = []
    for position in range(0, bar_length, step):
        if random.random() >= HIGH_OMIT_CHANCE:
            onsets.append(position)
    return onsets


def onsets_to_durations(onsets, bar_length):
    """
    Transform a list of onset positions into a list of note durations.
    The last note lasts until the end of the bar.
    E.g. [0, 6, 10] with bar_length 14 -> [6, 4, 4]
    """
    durations = []
    for i in range(len(onsets) - 1):
        durations.append(onsets[i + 1] - onsets[i])
    if onsets:
        durations.append(bar_length - onsets[-1])
    return durations


def generate_bar(numerator, denominator):
    """
    Generate one bar in the given time signature.

    Returns a dictionary with per layer an offset (the position of the first
    note, in sixteenths) and a list of note durations, also in sixteenths.
    The offset is needed because a layer does not always start on beat one.
    """
    # how many sixteenth notes fit in one pulse of this time signature
    sixteenths_per_pulse = 16 // denominator
    bar_length = numerator * sixteenths_per_pulse

    groups = make_groups(numerator)
    group_starts = group_start_positions(groups, sixteenths_per_pulse)

    onsets_per_layer = {
        LOW: generate_low(group_starts, groups, sixteenths_per_pulse),
        MID: generate_mid(group_starts),
        HIGH: generate_high(bar_length, sixteenths_per_pulse),
    }

    sequence = {}
    for layer in LAYERS:
        onsets = onsets_per_layer[layer]
        offset = onsets[0] if onsets else 0
        sequence[layer] = {
            "offset": offset,
            "durations": onsets_to_durations(onsets, bar_length),
        }
    return sequence, groups, bar_length
