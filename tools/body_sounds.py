"""The sounds of a body in a skin file: those of Ubisoft's later games, such as Rayman Arena, made ready for Rayman 2.

A bank starts with the place of its index: "INDX", version, count, and for every resource its class, identifier (two
words), place, size, a zero, its links (identifiers), its versions per language (language, identifier). An event has a
name; what it can play are the wave files its links lead to. The file is described in tools/skin_file.py.
"""
import array
import math
import struct

RATE = 22050            # of Rayman 2's own sounds, and of its mixer
LOUDEST = 8500          # what the loudest moment of a sound becomes; the volumes below are relative to it
MOMENT = RATE // 20
MOST_CHOICES = 6
TAPS = 24
SILENT = None
FOOT, WAIT = 1, 2

# Rayman's sound events that are his voice, his helicopter or his ball: number, action (None: silence), how loud
# Rayman's own is. Steps, water, the energy ball and what he touches are not his body's and stay
EVENTS = (
    (0x5B0013, "jump", 6600), (0x5B000F, "jump", 5900),
    # small efforts: climbing, pulling himself up, rolling, swimming, letting go
    (0x5A000A, "jump", 1400), (0x5A000C, "jump", 6600), (0x5A000D, "jump", 5900), (0x5A0009, "jump", 6600), (0x5A0004, "jump", 4300),
    (0x5A0002, "jump", 5900), (0x5B000A, "jump", 4900), (0x5B000D, "jump", 6600),
    (0x3B0003, "jump", 6600), (0x3B0007, "jump", 6600), (0x3B000E, "jump", 6600),
    (0x3B0017, "throw", 6200), (0x5B0012, "hit", 7000), (0x5B001C, "scream", 7400), (0x5B0026, "swing", 7500),
    (0x3F0000, "fly", 840), (0x3F0002, "fly_end", 1850),
    (0x3E0000, "land", 1500),
    # the ball he bounces when he is left alone
    (0x3E000B, None, 0),
    # his steps, for which the body's own moves have theirs
    (0x3D0001, None, 0), (0x3D0006, None, 0), (0x3D0008, None, 0), (0x3D0009, None, 0), (0x3D000A, None, 0), (0x3D0012, None, 0),
)
STEP_LOUD = 1500        # as his on grass and wood
WAIT_LOUD = 4500


class Bank:
    """what the banks of both games have in common; the rest is how each has its wave files"""
    ORDER, INDEX = "<", b"INDX"
    LANGUAGE = "8x2I"           # a version: the identifier is at its end
    WAVE = "CPCWaveFileIdObj"

    def __init__(self, path):
        with open(path, "rb") as file:
            self.data = data = file.read()
        place, = struct.unpack_from(self.ORDER + "I", data)
        if data[place:place + 4] != self.INDEX:
            raise ValueError("%s is not a sound bank" % path)
        count, = struct.unpack_from(self.ORDER + "I", data, place + 8)
        place += 12
        self.resources = {}
        for _ in range(count):
            length, = struct.unpack_from(self.ORDER + "I", data, place)
            kind = data[place + 4:place + 4 + length].rstrip(b"\0").decode("latin-1")
            place += 4 + length
            *number, start, size, _, links = struct.unpack_from(self.ORDER + "6I", data, place)
            place += 24
            linked = [struct.unpack_from(self.ORDER + "2I", data, place + 8 * i) for i in range(links)]
            place += 8 * links
            languages, = struct.unpack_from(self.ORDER + "I", data, place)
            form = self.ORDER + self.LANGUAGE
            size_of_one = struct.calcsize(form)
            linked += self.wanted([(data[place + 4 + size_of_one * i:][:4], struct.unpack_from(form, data, place + 4 + size_of_one * i)) for i in range(languages)])
            place += 4 + size_of_one * languages
            self.resources[tuple(number)] = kind, start, size, linked

    @staticmethod
    def wanted(versions):
        """the identifiers of the versions, (language, identifier), that count"""
        return [number for _, number in versions]

    def events(self):
        """name: its number"""
        found = {}
        for number, (kind, start, _, _) in self.resources.items():
            if kind == "CEventResData":
                place = start + 16 + struct.unpack_from(self.ORDER + "I", self.data, start)[0]
                length, = struct.unpack_from(self.ORDER + "I", self.data, place)
                found[self.data[place + 4:place + 4 + length].rstrip(b"\0").decode("latin-1")] = number
        return found

    def waves(self, number, seen=None):
        """the wave files a resource leads to, each once"""
        seen = set() if seen is None else seen
        if number in seen or number not in self.resources:
            return []
        seen.add(number)
        kind, _, _, linked = self.resources[number]
        if kind.startswith(self.WAVE):
            return [number]
        return [wave for link in linked for wave in self.waves(link, seen)]


def at_rate(samples, rate, loops):
    """the sound with RATE samples a second and an even number of them, as the mixer wants it"""
    count = max(2, round(len(samples) * RATE / rate / 2) * 2)
    step = len(samples) / count if loops else rate / RATE
    cut = min(1.0, 1 / step)
    reach = TAPS / 2 / cut
    out = []
    for i in range(count):
        middle, total, weight = i * step, 0.0, 0.0
        for j in range(math.ceil(middle - reach), math.floor(middle + reach) + 1):
            x = (j - middle) * cut
            factor = (math.sin(math.pi * x) / (math.pi * x) if x else 1.0) * (0.5 + 0.5 * math.cos(math.pi * x / (TAPS / 2)))
            weight += factor
            if loops or 0 <= j < len(samples):
                total += factor * samples[j % len(samples)]
        out.append(total / weight)
    return out


def loudness(samples):
    """of its loudest twentieth of a second"""
    return max(math.sqrt(sum(x * x for x in samples[i:i + MOMENT]) / MOMENT) for i in range(0, len(samples), MOMENT))


def levelled(samples):
    """as loud as LOUDEST, or as loud as it can be without a sample that is cut off"""
    factor = min(LOUDEST / max(1.0, loudness(samples)), 32767 / max(1.0, max(map(abs, samples))))
    return [round(x * factor) for x in samples]


def move_events(level, head, order):
    """
    For every list of events in a level that fits a move: (frame, number of its sound). head: the move's frames,
    channels, number and events; order: of the bytes. A level has such a list for each move of each character, after that and the rate
    """
    frames, channels, number, count = head
    found = set()
    for place, events in level.pointers.items():
        if place < 4 or place + 12 > len(level.data):
            continue
        own_frames, _, own_channels, _, _, own_number, own_count, _ = struct.unpack_from(order + "HBBIIHBB", level.data, place - 4)
        if (own_frames, own_channels, own_number, own_count) != (frames, channels, number, count) or events + 12 * count > len(level.data):
            continue
        rows = []
        for i in range(count):
            event = events + 12 * i
            sound = level.pointers.get(event)
            if sound is None or sound + 4 > len(level.data):
                break
            rows.append((level.half(event + 6), struct.unpack_from(order + "I", level.data, sound)[0]))
        else:
            found.add(tuple(rows))
    return found


def heard_at(event, shown, length):
    """the places in a row of frames of a move of that length where it gets to an event's frame, or past it"""
    places = []
    for i, frame in enumerate(shown):
        steps = (frame - (shown[i - 1] if i else frame - 1)) % length
        behind = (frame - event) % length
        # a step back, as in a move that is shown backwards, skips nothing
        if steps and (behind == 0 or (steps <= length // 2 and behind < steps)):
            places.append(i)
    return places


class SoundList:
    """the sounds of a file, each once"""

    def __init__(self):
        self.list, self.places, self.raw = [], {}, {}

    def of(self, bank, event, goes_round=False):
        """the places of an event's sounds"""
        places = []
        for wave in bank.waves(event):
            key = bank, wave, goes_round
            if key not in self.places:
                rate, samples, loops = bank.wave(wave)
                loops = loops or goes_round
                samples = at_rate(samples, rate, loops)
                self.raw[len(self.list)] = loudness(samples)
                self.add(key, levelled(samples), loops)
            places.append(self.places[key])
        return places[:MOST_CHOICES]

    def silence(self):
        return [self.add((SILENT,), [0, 0], False)]

    def add(self, key, samples, loops):
        if key not in self.places:
            self.places[key] = len(self.list)
            self.list.append((samples, loops))
        return self.places[key]


def volume_of(loud):
    return max(1, min(127, round(127 * loud / LOUDEST)))


def sound_section(sounds):
    out = [struct.pack("<I", len(sounds))]
    for samples, loops in sounds:
        data = array.array("h", samples)
        if struct.pack("=H", 1) != struct.pack("<H", 1):
            data.byteswap()
        out += [struct.pack("<2I", len(samples), loops), data.tobytes()]
    return b"".join(out)


def event_section(table):
    return struct.pack("<I", len(table)) + b"".join(
        struct.pack("<3I%dI" % MOST_CHOICES, number, volume, len(places), *places, *[0] * (MOST_CHOICES - len(places))) for number, volume, places in table)


def move_sound_section(table):
    return struct.pack("<I", len(table)) + b"".join(
        struct.pack("<5I%dI" % MOST_CHOICES, move, frame, flags, volume, len(places), *places, *[0] * (MOST_CHOICES - len(places)))
        for move, frame, flags, volume, places in table)
