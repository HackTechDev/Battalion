#!/usr/bin/env python3
"""Fabrique par synthèse les sons de battalion.data/sounds/ propres aux
monstres, aux bonus et aux boss, et des musiques de battalion.data/music/. Les autres sons datent du jeu d'origine.

Usage : tools/makeSounds.py [dossier] [son...]
"""

import math
import random
import struct
import sys
import wave

RATE = 22050
TAU = 2 * math.pi


def envelope(t, length, attack=0.03, release=0.3):
    return min(1, t / attack, (length - t) / (release * length))


def lowpass(samples, cutoff):
    """cutoff : fréquence en Hz, ou fonction du temps"""
    out, y = [], 0
    for i, x in enumerate(samples):
        f = cutoff(i / RATE) if callable(cutoff) else cutoff
        y += (1 - math.exp(-TAU * f / RATE)) * (x - y)
        out.append(y)
    return out


def noise(length, seed):
    r = random.Random(seed)
    return [r.uniform(-1, 1) for _ in range(int(length * RATE))]


def tone(length, pitch, harmonics, vibrato=0, rate=6):
    """pitch : fonction du temps, en Hz ; harmonics : [(multiple, force)]"""
    out, phase = [], 0
    for i in range(int(length * RATE)):
        t = i / RATE
        phase += TAU * pitch(t) * (1 + vibrato * math.sin(TAU * rate * t)) / RATE
        out.append(sum(a * math.sin(phase * m) for m, a in harmonics))
    return out


def mix(*tracks):
    size = max(len(s) for s, _ in tracks)
    return [sum(s[i] * a for s, a in tracks if i < len(s)) for i in range(size)]


def shape(samples, attack=0.03, release=0.3):
    length = len(samples) / RATE
    return [s * max(0, envelope(i / RATE, length, attack, release)) for i, s in enumerate(samples)]


def decay(samples, speed):
    return [s * math.exp(-speed * i / RATE) for i, s in enumerate(samples)]


SAW = [(n, 1 / n) for n in range(1, 12)]
SQUARE = [(n, 1 / n) for n in range(1, 12, 2)]


def googelon():
    """rugissement grave qui monte puis retombe"""
    pitch = lambda t: 75 + 90 * math.sin(math.pi * min(1, t / 1.5)) ** 2
    voice = tone(1.5, pitch, SAW, 0.06, 23)
    return shape(lowpass(mix((voice, 0.8), (noise(1.5, 1), 0.5)), lambda t: 500 + 1500 * math.sin(math.pi * t / 1.5)), 0.08, 0.5)


def vapour():
    """souffle de vapeur"""
    n = noise(1.4, 2)
    low = lowpass(n, 900)
    hiss = [a - b for a, b in zip(n, low)]
    return shape(mix((hiss, 0.5), (tone(1.4, lambda t: 620 - 180 * t, [(1, 1), (1.5, 0.5)], 0.02, 9), 0.25)), 0.25, 0.6)


def techs():
    """suite de bips électroniques"""
    notes = [440, 660, 330, 880, 550, 1100]
    return shape(lowpass(tone(0.9, lambda t: notes[int(t / 0.15) % 6], SQUARE), 4000), 0.01, 0.2)


def flutter():
    """cri strident de rapace"""
    pitch = lambda t: 1500 - 650 * t + 250 * math.sin(math.pi * t)
    return shape(mix((tone(1.1, pitch, [(1, 1), (2, 0.5), (3, 0.4)], 0.05, 31), 0.8), (noise(1.1, 3), 0.15)), 0.04, 0.5)


def mekagon():
    """rugissement métallique"""
    pitch = lambda t: 110 + 60 * math.sin(math.pi * t / 1.4)
    metal = tone(1.4, pitch, [(1, 1), (2.76, 0.8), (5.4, 0.6), (8.93, 0.4)], 0.02, 40)
    return shape(mix((metal, 0.6), (tone(1.4, lambda t: pitch(t) / 2, SQUARE), 0.5)), 0.03, 0.6)


def siren():
    """sirène d'alerte qui monte et descend"""
    pitch = lambda t: 620 + 260 * math.sin(math.pi * t / 0.7) ** 2
    return shape(tone(1.4, pitch, [(1, 1), (2, 0.4), (3, 0.25)]), 0.08, 0.7)


def radio():
    """le grésillement d'une radio qui s'ouvre, puis un bip"""
    crackle = [s * (0.25 + 0.75 * (int(i / RATE * 60) % 3 == 0)) for i, s in enumerate(lowpass(noise(0.16, 41), 3000))]
    return shape(crackle + tone(0.09, lambda t: 1150, [(1, 0.5), (2, 0.1)]), 0.005, 0.03)


def arachna():
    """sifflement et claquements d'araignée"""
    hiss = lowpass(noise(1.2, 8), lambda t: 7000 - 2500 * t)
    clicks = [s * (1 if (i * 14 // RATE) % 2 else 0.25) for i, s in enumerate(tone(1.2, lambda t: 420 - 120 * t, SQUARE))]
    return shape(mix((hiss, 0.7), (clicks, 0.4)), 0.05, 0.5)


def vermis():
    """grondement de la terre et râle du ver"""
    ground = lowpass(noise(1.6, 11), 260)
    growl = lowpass(tone(1.6, lambda t: 62 + 30 * math.sin(math.pi * t / 1.6), SAW, 0.12, 11), 900)
    return shape(mix((ground, 2), (growl, 0.6)), 0.15, 0.4)


def florax():
    """craquements de bois et sifflement humide"""
    creak = [v * (1 if math.sin(40 * (i / RATE) ** 2 + 30 * i / RATE) > 0.2 else 0.15) for i, v in enumerate(tone(1.4, lambda t: 95 + 70 * t, SAW, 0.08, 17))]
    hiss = lowpass(noise(1.4, 13), lambda t: 900 + 2600 * math.sin(math.pi * t / 1.4))
    return shape(mix((creak, 0.6), (hiss, 0.7)), 0.06, 0.5)


def kraken():
    """grondement des profondeurs, avec des bulles"""
    deep = lowpass(tone(1.7, lambda t: 70 + 45 * math.sin(math.pi * t / 1.7) ** 2, SAW, 0.1, 23), 700)
    bubbles = tone(1.7, lambda t: 180 + 260 * ((t * 7) % 1), [(1, 1), (2, 0.2)])
    bubbles = [s * (0.6 if (i / RATE * 7) % 1 < 0.5 else 0.1) for i, s in enumerate(bubbles)]
    return shape(mix((deep, 1), (bubbles, 0.35)), 0.12, 0.5)


def hydrax():
    """trois cris qui se répondent, presque un rire"""
    def cry(base, seed):
        return lowpass(tone(0.55, lambda t: base * (1 + 0.5 * math.sin(math.pi * t / 0.55) + 0.06 * math.sin(70 * t)), SAW, 0.06, seed), 2600)
    out = [0.0] * int(1.7 * RATE)
    for start, base, seed in ((0, 340, 31), (0.3, 430, 32), (0.55, 300, 33), (0.95, 380, 34)):
        for i, s in enumerate(shape(cry(base, seed), 0.04, 0.2)):
            if int(start * RATE) + i < len(out):
                out[int(start * RATE) + i] += 0.5 * s
    return shape(out, 0.02, 0.2)


def kongar():
    """rugissement grave, puis des coups sur la poitrine"""
    growl = lowpass(tone(1.0, lambda t: 105 + 75 * math.sin(math.pi * t), SAW, 0.12, 41), 1100)
    breath = lowpass(noise(1.0, 42), 700)
    out = [0.0] * int(1.8 * RATE)
    for i, s in enumerate(shape(mix((growl, 1), (breath, 0.9)), 0.08, 0.3)):
        out[i] += s
    beat = decay(tone(0.18, lambda t: 120 - 200 * t, [(1, 1), (2, 0.4)]), 16)
    for start in (1.0, 1.13, 1.26, 1.39, 1.52):
        for i, s in enumerate(beat):
            if int(start * RATE) + i < len(out):
                out[int(start * RATE) + i] += 0.9 * s
    return out


def morphax():
    """stridulation d'insecte qui monte, avec un battement d'ailes"""
    chirp = tone(1.5, lambda t: 520 + 380 * t + 40 * math.sin(90 * t), [(1, 1), (2, 0.5), (3, 0.3)], 0.02, 51)
    chirp = [s * (0.5 + 0.5 * math.sin(2 * math.pi * 28 * i / RATE)) for i, s in enumerate(chirp)]
    wings = lowpass(noise(1.5, 52), 900)
    wings = [s * max(0, math.sin(2 * math.pi * 9 * i / RATE)) for i, s in enumerate(wings)]
    return shape(mix((chirp, 0.8), (wings, 1)), 0.1, 0.5)


def medusar():
    """nappe d'eau qui ondule, avec des crépitements d'étincelles"""
    deep = tone(1.7, lambda t: 210 + 60 * math.sin(5 * t), [(1, 1), (1.5, 0.4), (2.02, 0.5)], 0.03, 61)
    sparks = [s * (1 if math.sin(130 * (i / RATE) ** 1.5) > 0.86 else 0) for i, s in enumerate(noise(1.7, 62))]
    return shape(mix((deep, 0.9), (sparks, 0.7)), 0.15, 0.6)


def granitor():
    """éboulement, puis une voix de caverne"""
    stones = [0.0] * int(1.8 * RATE)
    for k in range(14):
        start = 0.08 * k + 0.02 * math.sin(7 * k)
        for i, s in enumerate(decay(lowpass(noise(0.16, 70 + k), 500 + 90 * (k % 5)), 28)):
            if 0 <= int(start * RATE) + i < len(stones):
                stones[int(start * RATE) + i] += 0.8 * s
    voice = lowpass(tone(1.8, lambda t: 62 + 24 * math.sin(math.pi * t / 1.8), SAW, 0.09, 81), 500)
    return shape(mix((stones, 1), (voice, 0.8)), 0.04, 0.5)


def clawstep():
    """pattes griffues"""
    taps = [0.0] * int(0.3 * RATE)
    for start in (0, 0.07, 0.13, 0.2):
        for i, s in enumerate(decay(lowpass(noise(0.08, 9), 3500), 60)):
            if int(start * RATE) + i < len(taps):
                taps[int(start * RATE) + i] += 0.5 * s
    return taps


def step():
    """pas lourd"""
    thud = tone(0.35, lambda t: 70 - 90 * t, [(1, 1), (2, 0.3)])
    return [0.45 * s for s in shape(decay(mix((thud, 1), (lowpass(noise(0.35, 4), 400), 1.5)), 9), 0.005)]


def metalstep():
    """pas métallique"""
    ring = tone(0.35, lambda t: 210, [(1, 1), (2.76, 0.7), (5.4, 0.4)])
    return [0.4 * s for s in shape(decay(mix((ring, 0.5), (step(), 1.5)), 11), 0.004)]


def flap():
    """battement d'ailes"""
    return [0.5 * s for s in shape(lowpass(noise(0.35, 5), lambda t: 200 + 2500 * t), 0.12, 0.5)]


def power():
    """attaque spéciale : charge, puis déflagration"""
    charge = shape(tone(0.4, lambda t: 200 + 2500 * t * t * 6, SAW), 0.05, 0.1)
    blast = decay(lowpass(noise(1.1, 6), lambda t: 2500 * math.exp(-3 * t) + 80), 2.5)
    return shape([0.5 * s for s in charge] + [2.5 * s for s in blast], 0.02, 0.2)


def item():
    """petit arpège montant"""
    notes = [523, 659, 784, 1047]
    return shape(tone(0.5, lambda t: notes[min(3, int(t / 0.09))], [(1, 1), (2, 0.3), (3, 0.1)]), 0.005, 0.5)


def boss():
    """sirène grave"""
    pitch = lambda t: 150 + 70 * abs(math.sin(math.pi * t / 0.9))
    return shape(lowpass(tone(1.8, pitch, SAW), 1800), 0.05, 0.2)


def swipe():
    """coup de queue"""
    n = noise(0.35, 7)
    return shape(lowpass(n, lambda t: 300 + 5000 * math.sin(math.pi * t / 0.35)), 0.08, 0.6)


def place(track, samples, at, gain=1):
    """ajoute un son à une boucle ; ce qui dépasse revient au début"""
    start = int(at * RATE)
    for i, s in enumerate(samples):
        track[(start + i) % len(track)] += s * gain


def calm():
    """musique du monstre caché : quatre accords lents et quelques gouttes"""
    track = [0.0] * (16 * RATE)
    chords = [(110, 164.8, 220, 261.6), (87.3, 174.6, 220, 261.6), (98, 146.8, 196, 246.9), (82.4, 164.8, 196, 246.9)]
    for n, chord in enumerate(chords):
        for note in chord:
            place(track, shape(tone(5, lambda t, f=note: f, [(1, 1), (2, 0.25), (3, 0.08)], 0.004, 4.5), 1.4, 0.4), 4 * n, 0.3)
    for at, note in ((1.5, 880), (3, 659), (5.5, 698), (7.2, 880), (9.5, 784), (11, 587), (13.5, 659), (14.7, 494)):
        for echo in range(3):
            place(track, decay(tone(1.2, lambda t, f=note: f, [(1, 1), (2.01, 0.3)]), 5), at + 0.33 * echo, 0.22 * 0.5 ** echo)
    return lowpass(track, 2500)


def tense():
    """musique de l'alerte et des boss : percussions et basse obstinée"""
    track = [0.0] * (8 * RATE)
    kick = decay(tone(0.3, lambda t: 45 + 110 * math.exp(-30 * t), [(1, 1)]), 11)
    snare = decay(lowpass(noise(0.22, 11), 4000), 18)
    hat = decay(noise(0.05, 12), 80)
    for beat in range(16):
        place(track, kick, beat * 0.5, 1)
        if beat % 2:
            place(track, snare, beat * 0.5, 0.9)
        if beat % 4 == 3:
            place(track, kick, beat * 0.5 + 0.25, 0.8)
        for k in range(2):
            place(track, hat, beat * 0.5 + 0.25 * k, 0.12 + 0.1 * k)
    line = [82.4, 82.4, 87.3, 82.4, 98, 82.4, 87.3, 77.8]
    for n in range(32):
        note = line[n % 8] * (1 if n < 24 else 1.189)
        place(track, shape(lowpass(tone(0.23, lambda t, f=note: f, SAW), 900), 0.01, 0.4), n * 0.25, 0.4)
    for at, note in ((0, 329.6), (2, 349.2), (4, 329.6), (6, 392)):
        place(track, shape(lowpass(tone(1.9, lambda t, f=note: f, SAW, 0.006, 6), 1800), 0.5, 0.4), at, 0.13)
        place(track, shape(lowpass(tone(1.9, lambda t, f=note * 1.06: f, SAW, 0.006, 5), 1800), 0.8, 0.4), at, 0.08)
    return track


# Les thèmes des monstres : huit secondes, comme tense() avec laquelle ils se jouent,
# en mi. Trente-deux croches : "note:durée", en demi-tons depuis le mi, "." = silence.
SQUARE = [(1, 1), (3, 0.33), (5, 0.2), (7, 0.14)]
BELL = [(1, 1), (2.76, 0.5), (5.4, 0.25)]
FLUTE = [(1, 1), (2, 0.2), (3, 0.06)]
ORGAN = [(1, 1), (2, 0.6), (4, 0.4), (8, 0.2)]

# note la plus basse en Hz, harmoniques, filtre, vibrato, sa vitesse, chute, mélodie
THEMES = {
    # une marche lourde
    "googelon": (82.4, SAW, 900, 0, 6, 1.5, "0:3 .:1 0:1 1:1 3:2 1:3 .:1 0:4 0:3 .:1 0:1 1:1 6:2 5:3 .:1 3:2 1:2"),
    # un souffle qui glisse d'une note à l'autre
    "vapour": (329.6, FLUTE, 2000, 0.02, 4, 0.3, "0:6 1:2 3:6 .:2 7:6 6:2 3:4 1:4"),
    # des impulsions de machine
    "techs": (164.8, SQUARE, 2600, 0, 6, 9, "0:1 0:1 12:1 0:1 .:1 0:1 10:1 .:1 0:1 0:1 12:1 0:1 .:1 1:1 13:1 .:1 0:1 0:1 12:1 0:1 .:1 0:1 10:1 .:1 3:1 3:1 15:1 1:1 13:1 0:1 12:1 .:1"),
    # une valse légère et inquiète
    "flutter": (329.6, FLUTE, 4000, 0.008, 7, 2.5, "0:1 3:1 7:1 12:3 11:1 7:1 1:1 5:1 8:1 13:3 12:1 8:1 0:1 3:1 7:1 12:3 15:1 12:1 11:2 8:2 7:2 5:2"),
    # des cuivres de robot, à la quarte
    "mekagon": (123.5, SAW, 1600, 0, 6, 1.2, "0:2 0:1 0:1 5:4 3:2 1:2 0:4 0:2 0:1 0:1 8:4 7:2 5:2 1:4"),
    # des pattes qui courent
    "arachna": (329.6, SQUARE, 3200, 0, 6, 16, "0:1 1:1 0:1 3:1 0:1 1:1 .:2 0:1 1:1 0:1 6:1 5:1 3:1 .:2 0:1 1:1 0:1 3:1 0:1 1:1 .:2 8:1 7:1 6:1 5:1 3:1 1:1 0:1 .:1"),
    # le ver, tout au fond
    "vermis": (41.2, SAW, 420, 0.03, 9, 0.6, "0:5 1:3 0:5 -2:3 0:5 3:3 1:4 0:4"),
    # une boîte à musique vénéneuse
    "florax": (659.3, BELL, 5000, 0, 6, 4, "0:2 3:2 6:2 3:1 1:1 0:4 .:4 0:2 3:2 8:2 6:1 3:1 1:4 .:4"),
    # une houle d'orgue
    "kraken": (82.4, ORGAN, 1100, 0.012, 3, 0.4, "0:4 7:4 8:4 7:4 0:4 6:4 5:2 3:2 1:4"),
    # trois têtes qui se répondent
    "hydrax": (164.8, SAW, 2200, 0.006, 6, 1.6, "0:1 7:1 12:2 0:1 7:1 13:2 0:1 7:1 15:3 .:3 0:1 7:1 12:2 0:1 8:1 13:2 12:2 8:2 7:2 1:2"),
    # des tambours et une voix grave
    "kongar": (61.7, ORGAN, 700, 0, 6, 5, "0:1 0:1 .:1 0:2 .:1 3:1 5:1 0:1 0:1 .:1 0:2 .:3 0:1 0:1 .:1 0:2 .:1 7:1 5:1 3:1 3:1 .:1 1:2 .:3"),
    # la larve, puis les ailes : la mélodie monte
    "morphax": (164.8, FLUTE, 3000, 0.01, 5, 0.8, "0:4 1:4 3:4 5:4 7:3 8:1 12:4 13:2 12:2 15:4"),
    # une nappe qui flotte, avec des éclats de cloche
    "medusar": (329.6, BELL, 3000, 0.012, 4, 1.4, "0:3 7:3 5:2 8:3 7:3 .:2 0:3 7:3 12:2 11:3 8:3 7:2"),
    # des blocs qui tombent, l'un après l'autre
    "granitor": (55, SAW, 520, 0, 6, 3, "0:4 .:2 0:1 1:1 0:4 .:2 -2:2 0:4 .:2 3:1 1:1 0:3 -2:3 -5:2"),
}


def theme(name):
    low, harmonics, cutoff, vibrato, rate, fall, melody = THEMES[name]
    track, at = [0.0] * (8 * RATE), 0
    for word in melody.split():
        note, _, beats = word.partition(":")
        length = int(beats) * 0.25
        if note != ".":
            pitch = low * 2 ** (int(note) / 12)
            # la note dure encore un peu pendant la suivante
            sound = decay(tone(length + 0.12, lambda t: pitch, harmonics, vibrato, rate), fall)
            place(track, shape(lowpass(sound, cutoff), 0.015, 0.25), at)
            # un écho, moins fort
            place(track, shape(lowpass(sound, 0.6 * cutoff), 0.02, 0.4), at + 0.375, 0.28)
        at += length
    assert at == 8, name
    return track


def named(name):
    def sound():
        return theme(name)
    sound.__name__ = "theme_" + name
    return sound


THEMESOUNDS = [named(name) for name in THEMES]
SOUNDS = [googelon, vapour, techs, flutter, mekagon, step, metalstep, flap, power, item, boss, swipe, arachna, clawstep, siren, radio, vermis, florax, kraken, hydrax, kongar, morphax, medusar, granitor, calm, tense] + THEMESOUNDS
VOLUME = {step: 0.5, metalstep: 0.5, flap: 0.35, item: 0.6, swipe: 0.6, siren: 0.4, radio: 0.25, calm: 0.5, tense: 0.95}
MUSIC = {calm: 2, tense: 1, **{sound: 2 for sound in THEMESOUNDS}}     # une boucle calme n'a pas besoin de toute la qualité


def main():
    folder = sys.argv[1] if len(sys.argv) > 1 else "battalion.data/sounds"
    for sound in SOUNDS:
        if sys.argv[2:] and sound.__name__ not in sys.argv[2:]:
            continue
        samples = sound()
        top = max(abs(s) for s in samples)
        gain = 28000 * VOLUME.get(sound, 0.9) / top
        step = MUSIC.get(sound, 1)
        where = f"{folder}/../music" if sound in MUSIC else folder
        with wave.open(f"{where}/{sound.__name__}.wav", "wb") as f:
            f.setnchannels(1)
            f.setsampwidth(2)
            f.setframerate(RATE // step)
            f.writeframes(b"".join(struct.pack("<h", int(s * gain)) for s in samples[::step]))


main()
