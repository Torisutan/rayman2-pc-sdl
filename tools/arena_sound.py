"""The sounds of Rayman Arena's characters, from the disc's sound banks (used by tools/arena_skin.py)

The banks (.hxd, described in tools/body_sounds.py) are big-endian. A wave file is a RIFF file in the console's byte
order, with a DSP ADPCM channel in it.
"""
import re
import struct

import arena_body
from body_sounds import EVENTS, FOOT, MOST_CHOICES, SILENT, STEP_LOUD, WAIT, WAIT_LOUD, Bank, SoundList, heard_at, move_events, volume_of
from skin_file import in_folder

# The banks of the battles have the voices, those of the races the steps and the waits; a bank is named by its
# character's number
BANKS = {arena_body.GLOBOX: 0, arena_body.HENCHMAN_800: 1, arena_body.HENCHMAN_1000: 2, arena_body.RAZORBEARD: 3, arena_body.RAZORWIFE: 5,
         arena_body.TEENSIES: 6, arena_body.TILY: 7, arena_body.DARK_GLOBOX: 8}


def actions(prefix, scream, fly=None, fly_end=None, throw="TirVoix", hit="Paf_Hi"):
    found = {"jump": ("Jump",), "throw": (throw, SILENT), "hit": (hit,), "scream": (scream,), "swing": ("TarzanOut",)}
    found.update({action: (name,) for action, name in (("fly", fly), ("fly_end", fly_end)) if name})
    return {action: tuple(name and "Play_%s_%s" % (prefix, name) for name in names) for action, names in found.items()}


# What the character does: the events of the bank, of which each choice is a sound. Rayman says nothing at one
# throw of three. What a character has no sound for keeps Rayman's: Arena has no propeller for the Razorwife.
# Dark Globox has Globox's for what he has not
ACTIONS = {
    # the one cry of his throw is long, and is heard at every throw
    arena_body.GLOBOX: actions("Gb", "PafElec_Out", "Heli", "HeliOut", throw="React"),
    arena_body.HENCHMAN_800: actions("Hm", "Paf_Elec", "Heli", "HeliOut"),
    arena_body.HENCHMAN_1000: actions("Hf", "PafElec_Out", "Heli", "HeliOut"),
    arena_body.RAZORBEARD: actions("Rb", "PafElec1", "Heli", "HeliOut"),
    arena_body.RAZORWIFE: actions("Ms", "PafElec"),
    arena_body.TEENSIES: {**actions("Pt", "PafElec", "Heli"), "scream": ("Play_PtC_PafElec", "Play_PtP_PafElec")},
    arena_body.TILY: actions("Ty", "PafElec1", "Heli"),
    # his own cry when he jumps is as long as the jump
    arena_body.DARK_GLOBOX: {**actions("Dk", "PafElec_Rand", hit="Paf"), "jump": ("Play_Gb_Jump",), "fly": ("Play_Gb_Heli",), "fly_end": ("Play_Gb_HeliOut",)},
}

# What the feet are heard with: left and right foot. Arena has them per kind: the Globoxes' and the Teensies' soft
# ones, Tily's, the robots' iron. Its moves say at which frames
FEET = {
    arena_body.GLOBOX: (arena_body.BATTLE, "Play_Gb_PasL", "Play_Gb_PasR"), arena_body.DARK_GLOBOX: (arena_body.BATTLE, "Play_Gb_PasL", "Play_Gb_PasR"),
    arena_body.TEENSIES: (arena_body.BATTLE, "Play_Pt_PasL", "Play_Pt_PasR"), arena_body.TILY: (arena_body.BATTLE, "Play_TyStpL", "Play_TyStpR"),
    arena_body.HENCHMAN_800: (arena_body.BATTLE, "Play_RoStpL", "Play_RoStpR"), arena_body.HENCHMAN_1000: (arena_body.BATTLE, "Play_RoStpL", "Play_RoStpR"),
    arena_body.RAZORBEARD: (arena_body.RACE, "Play_BotStepL", "Play_BotStepR"), arena_body.RAZORWIFE: (arena_body.RACE, "Play_BotStepL", "Play_BotStepR"),
}
LANDS = {
    arena_body.GLOBOX: (arena_body.BATTLE, "Play_GloLnd"), arena_body.DARK_GLOBOX: (arena_body.BATTLE, "Play_GloLnd"),
    arena_body.TEENSIES: (arena_body.BATTLE, "Play_Pt_Land"), arena_body.TILY: (arena_body.RACE, "Play_HumanLand"),
    arena_body.HENCHMAN_800: (arena_body.BATTLE, "Play_RoLnd"), arena_body.HENCHMAN_1000: (arena_body.BATTLE, "Play_RoLnd"),
    arena_body.RAZORBEARD: (arena_body.RACE, "Play_RobotLand"), arena_body.RAZORWIFE: (arena_body.RACE, "Play_RobotLand"),
}
# which events of a move are a foot's
STEP_NAMES = re.compile(r"Step|Run[LR]$|Strf[LR]$|[Pp]as[LR]$|_Pas[LR]$|HmLand$")
LEVELS = {arena_body.RACE: "1Shrine", arena_body.BATTLE: "lagoon1"}


class ArenaBank(Bank):
    ORDER, INDEX = ">", b"XDNI"
    LANGUAGE = "4x2I"
    WAVE = "CGCWaveFileIdObj"

    def wave(self, number):
        """the rate, the samples, whether it goes round"""
        _, start, size, _ = self.resources[number]
        file = self.data[start:start + size]
        riff = file.index(b"FFIR")
        channels, = struct.unpack_from(">H", file, riff + 22)
        if file[riff + 36:riff + 40] != b"atad" or channels != 1:
            raise ValueError("a voice that is not in the bank itself, or with more than a channel")
        length, = struct.unpack_from(">I", file, riff + 40)
        return decoded(file[riff + 44:riff + 44 + length])


def decoded(channel):
    """a DSP ADPCM channel: a header of 96 bytes, then 14 samples in every 8 bytes"""
    count, _, rate, loops = struct.unpack_from(">3IH", channel)
    factors = struct.unpack_from(">16h", channel, 28)
    samples, last, before = [], 0, 0
    for place in range(96, len(channel) - 7, 8):
        pair = 2 * (channel[place] >> 4 & 7)
        scale = 1 << (channel[place] & 15)
        for i in range(14):
            step = channel[place + 1 + i // 2] >> (0 if i % 2 else 4) & 15
            value = ((step - 16 if step > 7 else step) * scale * 2048 + 1024 + factors[pair] * last + factors[pair + 1] * before) >> 11
            last, before = max(-32768, min(32767, value)), last
            samples.append(last)
    if len(samples) < count:
        raise ValueError("a sound that is cut short")
    return rate, samples[:count], bool(loops)


class Sounds(SoundList):
    def __init__(self, disc, character):
        super().__init__()
        lender = arena_body.LENDERS.get(character, character)
        self.banks = {key: ArenaBank(in_folder(disc, "%sbin/World/Sound/%d.hxd" % (key[0], BANKS[key[1]])))
                      for key in ((arena_body.RACE, lender), (arena_body.BATTLE, lender), (arena_body.BATTLE, character))}
        self.events = {mode: {name: (bank, event) for (of, _), bank in self.banks.items() if of == mode for name, event in bank.events().items()}
                       for mode in (arena_body.RACE, arena_body.BATTLE)}

    def named(self, mode, name, goes_round=False):
        """the places of the sounds of an event with a name"""
        if name is SILENT:
            return self.silence()
        places = self.of(*self.events[mode][name], goes_round)
        if not places:
            raise ValueError("no sounds for %s" % name)
        return places


def move_sounds(sounds, levels, character, body):
    """what is heard at the frames of a body's moves: (move, frame, FOOT or WAIT, volume, sounds)"""
    mode_of_feet, *feet = FEET[character]
    feet = [sounds.named(mode_of_feet, name) for name in feet]
    table = []
    for move, (name, _, poses, _) in enumerate(body.moves):
        source = body.sources[move]
        if source is None:
            continue
        mode, number, head, shown = source
        names = {own[1]: event for event, (_, own) in sounds.events[mode].items()}
        lists = [[(frame, names.get(sound)) for frame, sound in rows] for rows in move_events(levels[mode], head, ArenaBank.ORDER)] if head[3] else []
        lists = [rows for rows in lists if any(event for _, event in rows)]
        heard = max(lists, key=lambda rows: sum(event is not None for _, event in rows), default=())
        if name == "wait":
            places = [(frame, sounds.named(mode, event)) for frame, event in heard if event]
            loud = {frame: max(sounds.raw[place] for place in own) for frame, own in places}
            table += [(move, frame, WAIT, volume_of(WAIT_LOUD * loud[frame] / max(loud.values())), own) for frame, own in places]
            continue
        steps = [(frame, event) for frame, event in heard if event and STEP_NAMES.search(event)]
        for i, (frame, event) in enumerate(steps):
            right = event.endswith("R") if event[-1] in "LR" else i % 2
            table += [(move, at, FOOT, volume_of(STEP_LOUD), feet[right]) for at in heard_at(frame, shown, head[0])]
    if not any(kind == FOOT for _, _, kind, _, _ in table):
        raise ValueError("no steps of character %d in the levels" % character)
    return table


def character_sounds(disc, character, levels, body):
    """
    The sounds as (samples, goes round), for each of EVENTS he has sounds for (number, volume to 127, its sounds), and
    those of his moves. levels: one of the races and one of the battles
    """
    sounds = Sounds(disc, character)
    places = {"land": sounds.named(*LANDS[character])}
    for action, names in ACTIONS[character].items():
        # the Teensies' is not marked so in the battles, it is in the races
        places[action] = [place for name in names for place in sounds.named(arena_body.BATTLE, name, action == "fly")]
        if len(places[action]) > MOST_CHOICES:
            raise ValueError("too many sounds for %s" % action)
    table = [(number, volume_of(loud) if action else 0, places[action] if action else [])
             for number, action, loud in EVENTS if action is None or action in places]
    return sounds.list, table, move_sounds(sounds, levels, character, body)
