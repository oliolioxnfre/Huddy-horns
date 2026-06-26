#!/usr/bin/env python3
"""Generate small test Standard MIDI Files for Huddy Horns — no dependencies.

Writes into ../data so they get flashed to LittleFS with `pio run -t uploadfs`.

  test_scale.mid  : Type 0, C major scale up + down (one octave).
  test_chords.mid  : Type 1, two tracks, a tempo change, plus a drum note on
                     channel 10 that the firmware MUST ignore.
"""
import os
import struct

OUT = os.path.join(os.path.dirname(__file__), "..", "data")


def vlq(n: int) -> bytes:
    """Variable-length quantity encoding for delta times."""
    out = bytearray([n & 0x7F])
    n >>= 7
    while n:
        out.insert(0, (n & 0x7F) | 0x80)
        n >>= 7
    return bytes(out)


def track_chunk(events: bytes) -> bytes:
    events += vlq(0) + b"\xFF\x2F\x00"  # end-of-track
    return b"MTrk" + struct.pack(">I", len(events)) + events


def header(fmt: int, ntrks: int, division: int) -> bytes:
    return b"MThd" + struct.pack(">IHHH", 6, fmt, ntrks, division)


def note_on(delta, ch, pitch, vel):
    return vlq(delta) + bytes([0x90 | ch, pitch, vel])


def note_off(delta, ch, pitch):
    return vlq(delta) + bytes([0x80 | ch, pitch, 0])


def tempo(delta, us_per_qn):
    return vlq(delta) + b"\xFF\x51\x03" + us_per_qn.to_bytes(3, "big")


def make_scale():
    PPQN = 480
    ev = bytearray(tempo(0, 500000))            # 120 BPM
    scale = [60, 62, 64, 65, 67, 69, 71, 72]    # C D E F G A B C
    seq = scale + scale[::-1][1:]               # up then back down
    for p in seq:
        ev += note_on(0, 0, p, 100)             # note on
        ev += note_off(PPQN // 2, 0, p)         # note off after an eighth
    data = header(0, 1, PPQN) + track_chunk(bytes(ev))
    open(os.path.join(OUT, "test_scale.mid"), "wb").write(data)


def make_chords():
    PPQN = 480
    # Track 0: tempo map only.
    t0 = bytearray(tempo(0, 500000))            # start 120 BPM
    t0 += tempo(PPQN * 4, 300000)               # speed up to 200 BPM mid-tune

    # Track 1: a I-IV-V-I chord progression + one drum hit (ch 10) to ignore.
    t1 = bytearray()
    t1 += note_on(0, 9, 38, 120)                # ch10 snare — MUST be ignored
    t1 += note_off(PPQN, 9, 38)
    chords = [(60, 64, 67), (65, 69, 72), (67, 71, 74), (60, 64, 67)]
    for (a, b, c) in chords:
        t1 += note_on(0, 0, a, 90)              # strike all three together
        t1 += note_on(0, 0, b, 90)
        t1 += note_on(0, 0, c, 90)
        t1 += note_off(PPQN, 0, a)              # hold a quarter, release together
        t1 += note_off(0, 0, b)
        t1 += note_off(0, 0, c)
    data = header(1, 2, PPQN) + track_chunk(bytes(t0)) + track_chunk(bytes(t1))
    open(os.path.join(OUT, "test_chords.mid"), "wb").write(data)


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    make_scale()
    make_chords()
    print("Wrote test_scale.mid and test_chords.mid to", os.path.normpath(OUT))
