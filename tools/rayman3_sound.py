"""The sounds of Rayman 3's Hoodlum with the hat, from the game's sound banks (used by tools/rayman3_character.py)

The banks (.hxc, described in tools/body_sounds.py) are little-endian. A wave file there is a RIFF file that only says
where its samples are: in Data.hos as they are, or in Data.hst as Ubisoft's ADPCM. What that looks like is known from
vgmstream (https://github.com/vgmstream/vgmstream, src/coding/ubi_adpcm_decoder.c), after Zench, sigsegv and bnnm.
"""
import array
import os
import re
import struct
import sys

import body_sounds
from body_moves import Move
from body_sounds import EVENTS, FOOT, MOST_CHOICES, STEP_LOUD, WAIT, WAIT_LOUD, Bank, SoundList, heard_at, move_events, volume_of
from rayman3_hoodlum import LEVEL
from skin_file import in_folder

FOLDER, BANK = "World/Sound", LEVEL + ".hxc"
SAMPLE_FILES = "Data.hos", "Data.hst"
ENGLISH = b"  ne"           # his cries are there once for each language
PCM, UBI_ADPCM = 1, 2

# What he does: the events of the bank, of which each choice is a sound. His shot is his gun's, he says nothing then;
# what he flies with is a balloon that fills, is quiet and bursts; what is not here, as his landing, is not heard
ACTIONS = {
    "jump": ("Play_VOr_CSniEffort01",), "throw": ("Play_BFr_Shot01",), "hit": ("Play_VOr_CSniPaf01",), "scream": ("Play_VOr_CSniDie01",),
    "swing": ("Play_VOr_CSniCall01",), "fly": ("Play_OVr_BalloonBig01",), "fly_end": ("Play_OVr_BalloonExplode01",),
}
# Rayman's helicopter is soft as it goes on and on
LOUD = {"fly": 2500, "fly_end": 4500}
STEP_NAMES = re.compile(r"_S[WR]_CagGen1[LR]$")
# a click by itself: the game makes his snoring of it
LEFT_OUT = re.compile(r"_CSniSnor")

# Ubisoft's ADPCM with 4 bits a sample, for one voice: after a head of 0x30 bytes, frames of two rows of codes, each
# frame with all that the decoder remembers before it, each row with a byte after it
HEAD = struct.Struct("<12I")
STATE = struct.Struct("<4i18h")
SIGNATURE, STATE_SIGNATURE, ROWS = 8, 2, 2
STEP_CHANGE = -100000000, 8, 269, 425, 545, 645, 745, 850
STEP_GROWTH = -1536, 2314, 5243, 8192, 14336, 25354, 45445, 143626, 0
LEAST_STEP, MOST_STEP = 271, 2560
# 2 to the power of 0/32, 1/32 and so on, times 1024
POWERS = (1024, 1031, 1053, 1076, 1099, 1123, 1148, 1172, 1198, 1224, 1251, 1278, 1306, 1334, 1363, 1393,
          1423, 1454, 1485, 1518, 1551, 1584, 1619, 1654, 1690, 1726, 1764, 1802, 1841, 1881, 1922, 1964)


def half(value):
    """the number that is left of it in 16 bits"""
    return (value + 0x8000 & 0xFFFF) - 0x8000


def within(value, least, most):
    return max(least, min(most, value))


def sign(value):
    return -1 if value < 0 else 1


class Voice:
    """What the decoder remembers from sample to sample."""

    def __init__(self, data, place):
        row = STATE.unpack_from(data, place)
        if row[0] != STATE_SIGNATURE:
            raise ValueError("a sound with a frame that is not one")
        self.step, *self.guesses = row[1:4]
        self.weights = list(row[4:6])           # of the last two samples
        self.change_weights = list(row[8:12])   # of the last four changes
        self.samples = list(row[12:14])
        self.changes = list(row[16:21])

    def next(self, code):
        size = abs(code - 7)
        level = (STEP_CHANGE[size] if size < len(STEP_CHANGE) else 0) + self.step
        change = 0
        if level >= 256:
            change = (POWERS[level >> 3 & 31] << min(31, level >> 8 & 255)) >> 10
            if code < 7:
                change = (-POWERS[level >> 3 & 31] << min(31, level >> 8 & 255)) >> 10
        self.step = within((self.step & 0xFFFF) * 246 + STEP_GROWTH[size] >> 8, LEAST_STEP, MOST_STEP)
        guess = half(sum(weight * before for weight, before in zip(self.change_weights, self.changes)) >> 10)
        sample = half(change + guess + (self.weights[0] * self.samples[0] + self.weights[1] * self.samples[1] >> 10))
        change = half(change)
        first, second = self.weights[0] * 255, self.weights[1] * 254
        if change + guess:
            along, before = (sign(change + guess) * sign(self.changes[i] + self.guesses[i]) for i in range(2))
            pull = within(half((along * 3072 + first >> 6) & ~3), -2048, 2048)
            first += along * 3072
            second += (half(before * 1024) - half(along * pull)) * 2
        second = within(half(second >> 8), -768, 768)
        self.weights = [within(half(first >> 8), second - 960, 960 - second), second]
        self.samples = [sample, self.samples[0]]
        self.guesses = [guess, self.guesses[0]]
        self.changes = [change] + self.changes[:4]
        self.change_weights = [within(weight * 255 + 2048 * sign(change) * sign(older), -32768, 32767) >> 8
                               for weight, older in zip(self.change_weights, self.changes[1:])]
        return sample


def decoded(data):
    """the samples of Ubisoft's ADPCM"""
    signature, count, rows, last, codes, of_frame, _, _, _, bits, _, channels = HEAD.unpack_from(data)
    if (signature, of_frame, bits, channels) != (SIGNATURE, ROWS, 4, 1):
        raise ValueError("a voice of another kind than expected")
    samples, place = [], HEAD.size
    for row in range(rows):
        if row % ROWS == 0:
            voice = Voice(data, place)
            place += STATE.size
        own = last if row == rows - 1 else codes
        for i in range(0, own, 8):
            word = int.from_bytes(data[place + i // 2:place + i // 2 + 4], "little")
            samples += [voice.next(word >> 28 - 4 * k & 15) for k in range(min(8, own - i))]
        place += own // 2 + 1
    if len(samples) < count:
        raise ValueError("a sound that is cut short")
    return samples[:count]


class GameBank(Bank):
    def __init__(self, folder):
        super().__init__(in_folder(folder, BANK))
        self.folder = folder

    @staticmethod
    def wanted(versions):
        spoken = [number for language, number in versions if language == ENGLISH]
        return spoken or [number for _, number in versions]

    def waves(self, number, seen=None):
        """a step has a sound for each kind of ground, of which there is one that counts where nothing is known of it"""
        kind, start, _, _ = self.resources.get(number, ("", 0, 0, []))
        if kind != "CSwitchResData":
            return super().waves(number, seen)
        place = start + 4 + struct.unpack_from("<I", self.data, start)[0]
        *_, usual, count = struct.unpack_from("<7I", self.data, place)
        grounds = {ground: own for ground, *own in struct.iter_unpack("<3I", self.data[place + 28:place + 28 + 12 * count])}
        return self.waves(tuple(grounds[usual]), seen)

    def wave(self, number):
        """the rate, the samples, whether it goes round"""
        _, start, size, _ = self.resources[number]
        entry = self.data[start:start + size]
        riff = entry.index(b"RIFF")
        kind, channels, rate = struct.unpack_from("<2HI", entry, riff + 20)
        place = riff + 20 + struct.unpack_from("<I", entry, riff + 16)[0]
        name = next((name for name in SAMPLE_FILES if name.upper().encode() in entry[:riff].upper()), None)
        if name is None or entry[place:place + 4] != b"datx" or channels != 1 or kind not in (PCM, UBI_ADPCM):
            raise ValueError("a voice that is not in %s or %s, or with more than a channel" % SAMPLE_FILES)
        length, first = struct.unpack_from("<2I", entry, place + 8)
        with open(in_folder(self.folder, name), "rb") as file:
            file.seek(first)
            data = file.read(length)
        if len(data) < length:
            raise ValueError("%s is cut short" % name)
        if kind == UBI_ADPCM:
            return rate, decoded(data), False
        samples = array.array("h", data)
        if sys.byteorder == "big":
            samples.byteswap()
        return rate, samples.tolist(), False


def files_read():
    return [os.path.join(FOLDER, name) for name in (BANK, *SAMPLE_FILES)]


class Sounds:
    def __init__(self, data, level, moves):
        self.level, self.moves = level, moves
        self.bank = GameBank(in_folder(data, FOLDER))
        self.events = self.bank.events()
        self.names = {own: name for name, own in self.events.items()}
        self.heard = {}

    def of_move(self, number):
        """his own move's events: (frame, name)"""
        if number not in self.heard:
            head = Move(self.moves, number).told_by(number)
            lists = [[(frame, self.named(sound)) for frame, sound in rows] for rows in move_events(self.level, head, Bank.ORDER)] if head[3] else []
            self.heard[number] = [row for row in max(lists, key=lambda rows: sum(name is not None for _, name in rows), default=[]) if row[1]]
        return self.heard[number]

    def named(self, sound):
        return next((name for own, name in self.names.items() if own[1] == sound and name.startswith("Play_")), None)

    def of_body(self, body):
        """
        The sounds as (samples, goes round), for each of EVENTS the number, the volume to 127 and its sounds, and what is
        heard at the frames of his moves
        """
        sounds, places = SoundList(), {}
        for action, names in ACTIONS.items():
            places[action] = [place for name in names for place in sounds.of(self.bank, self.events[name])]
            if not 0 < len(places[action]) <= MOST_CHOICES:
                raise ValueError("no sounds for %s, or too many" % action)
        table = [(number, volume_of(LOUD.get(action, loud)) if action in places else 0, places.get(action, [])) for number, action, loud in EVENTS]
        return sounds.list, table, self.of_moves(sounds, body)

    def of_moves(self, sounds, body):
        """(move, frame, FOOT or WAIT, volume, sounds)"""
        table = []
        for move, (name, *_) in enumerate(body.moves):
            waits, first = [], 0
            for number, frames in runs(body.sources[move]):
                for frame, event in self.of_move(number):
                    if event not in self.events or LEFT_OUT.search(event) or not (name == "wait" or STEP_NAMES.search(event)):
                        continue
                    own = sounds.of(self.bank, self.events[event])
                    waits += [(move, first + at, own) for at in heard_at(frame, frames, Move(self.moves, number).frames)]
                first += len(frames)
            loud = [max(sounds.raw[place] for place in own) for _, _, own in waits]
            table += [(move, at, WAIT if name == "wait" else FOOT, volume_of(WAIT_LOUD * own_loud / max(loud) if name == "wait" else STEP_LOUD), own)
                      for (_, at, own), own_loud in zip(waits, loud)]
        if not any(kind == FOOT for _, _, kind, _, _ in table):
            raise ValueError("no steps in his moves")
        return sorted(table)


def runs(source):
    """the frames of a move, (number, frame), as rows of frames of one of his own moves after the other"""
    found = []
    for number, frame in source:
        if not found or found[-1][0] != number:
            found.append((number, []))
        found[-1][1].append(frame)
    return found


def sections(sounds):
    heard, events, in_moves = sounds
    return ((b"SNDS", body_sounds.sound_section(heard)), (b"SEVT", body_sounds.event_section(events)), (b"MSND", body_sounds.move_sound_section(in_moves)))
