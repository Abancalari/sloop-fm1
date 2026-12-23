#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Unit checks for tools/melody_to_learn.py (skyline filter, text/MIDI parsing, header output)."""
import struct
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import melody_to_learn as m2l  # noqa: E402


def write_test_midi(path):
    """Write a minimal SMF type 0 file containing a chord hit (C3, C4, E4, G4) and a grace note."""
    def vlq(n):
        out = [n & 0x7F]
        n >>= 7
        while n:
            out.append((n & 0x7F) | 0x80)
            n >>= 7
        return bytes(reversed(out))

    trk = bytearray()
    # Tempo 500000 us/quarter (120 BPM, 480 tpqn -> 1 tick ~= 1.04 ms)
    trk += b"\x00\xFF\x51\x03\x07\xA1\x20"
    # Chord onset at tick 0: bass C3(48), C4(60), E4(64), G4(67) (+10 ticks apart)
    trk += vlq(0) + bytes([0x90, 48, 100])
    trk += vlq(5) + bytes([0x90, 60, 100])
    trk += vlq(5) + bytes([0x90, 64, 100])
    trk += vlq(5) + bytes([0x90, 67, 100])
    # All off at tick 240 (~250 ms)
    trk += vlq(225) + bytes([0x80, 48, 0])
    trk += vlq(0) + bytes([0x80, 60, 0])
    trk += vlq(0) + bytes([0x80, 64, 0])
    trk += vlq(0) + bytes([0x80, 67, 0])
    # Tiny grace note A4(69), 20 ticks (~21 ms) -> should be dropped by --min-ms 80
    trk += vlq(100) + bytes([0x90, 69, 100])
    trk += vlq(20) + bytes([0x80, 69, 0])
    # Next melody note A5(81), 240 ticks (~250 ms)
    trk += vlq(100) + bytes([0x90, 81, 100])
    trk += vlq(240) + bytes([0x80, 81, 0])
    # End of track
    trk += b"\x00\xFF\x2F\x00"

    hdr = b"MThd" + struct.pack(">IHHH", 6, 0, 1, 480)
    body = b"MTrk" + struct.pack(">I", len(trk)) + bytes(trk)
    Path(path).write_bytes(hdr + body)


def main():
    with tempfile.TemporaryDirectory() as td:
        mid = Path(td) / "chord.mid"
        txt = Path(td) / "motif.txt"
        out_h = Path(td) / "learn_songs.h"
        write_test_midi(mid)
        txt.write_text("Ab4 Eb5 R F5\n", encoding="utf-8")

        events = m2l.parse_midi(mid)
        filtered = m2l.filter_notes(events, split_note=60, skyline=True, window_ms=40.0, min_ms=80.0)
        pitches = [n for _s, _d, n in filtered]
        assert pitches == [67, 81], f"expected skyline [67, 81], got {pitches}"

        shift, oor = m2l.suggest_transpose(filtered, 53, 79)
        assert shift < 0 and oor == 0, f"expected negative transpose with 0 oor, got ({shift}, {oor})"

        rc = m2l.main([
            f"{mid}:SKY TEST",
            f"{txt}:TXT TEST",
            "--out", str(out_h),
            "--split-note", "60",
            "--skyline",
            "--window-ms", "40",
            "--min-ms", "80",
            "--auto-transpose",
        ])
        assert rc == 0
        c = out_h.read_text(encoding="utf-8")
        assert "SKY TEST" in c and "TXT TEST" in c
        assert "LEARN_REST" in c
        assert "LEARN_SONG_COUNT" in c
    print("melody_to_learn: all checks passed")


if __name__ == "__main__":
    main()
