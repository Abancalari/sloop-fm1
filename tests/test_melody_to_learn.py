#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Unit checks for tools/melody_to_learn.py (skyline, chords, text tokens, header output)."""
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
    trk += b"\x00\xFF\x51\x03\x07\xA1\x20"  # 120 BPM, 480 tpqn
    trk += vlq(0) + bytes([0x90, 48, 100])   # bass C3 (dropped by split-note 60)
    trk += vlq(5) + bytes([0x90, 60, 100])   # C4
    trk += vlq(5) + bytes([0x90, 64, 100])   # E4
    trk += vlq(5) + bytes([0x90, 67, 100])   # G4
    trk += vlq(225) + bytes([0x80, 48, 0])
    trk += vlq(0) + bytes([0x80, 60, 0])
    trk += vlq(0) + bytes([0x80, 64, 0])
    trk += vlq(0) + bytes([0x80, 67, 0])
    # Grace note A4 (dropped by min-ms 80)
    trk += vlq(100) + bytes([0x90, 69, 100])
    trk += vlq(20) + bytes([0x80, 69, 0])
    # Single melody note A5
    trk += vlq(100) + bytes([0x90, 81, 100])
    trk += vlq(240) + bytes([0x80, 81, 0])
    trk += b"\x00\xFF\x2F\x00"

    hdr = b"MThd" + struct.pack(">IHHH", 6, 0, 1, 480)
    body = b"MTrk" + struct.pack(">I", len(trk)) + bytes(trk)
    Path(path).write_bytes(hdr + body)


def main():
    with tempfile.TemporaryDirectory() as td:
        mid = Path(td) / "chord.mid"
        txt = Path(td) / "motif.txt"
        out_sky = Path(td) / "learn_sky.h"
        out_chd = Path(td) / "learn_chd.h"
        write_test_midi(mid)
        txt.write_text("Ab4 C4+E4+G4 R [Ab4 C5 Eb5]\n", encoding="utf-8")

        events = m2l.parse_midi(mid)
        # Skyline keeps top pitch of each onset group
        sky = m2l.filter_notes(events, split_note=60, skyline=True, window_ms=40.0, min_ms=80.0)
        assert [n for _s, _d, n in sky] == [67, 81], f"expected skyline [67, 81], got {sky}"

        # Chords keeps all notes >= split_note in each onset group
        chd = m2l.group_steps(events, split_note=60, chords=True, window_ms=40.0, min_ms=80.0)
        assert [ns for _s, _d, ns in chd] == [[60, 64, 67], [81]], f"unexpected chords: {chd}"

        shift, oor = m2l.suggest_transpose(chd, 53, 79)
        assert shift < 0 and oor == 0, f"expected negative transpose with 0 oor, got ({shift}, {oor})"

        assert m2l.main([
            f"{mid}:SKY TEST",
            "--out", str(out_sky),
            "--split-note", "60",
            "--skyline",
            "--auto-transpose",
        ]) == 0
        assert "LN1(" in out_sky.read_text(encoding="utf-8")

        assert m2l.main([
            f"{mid}:CHORD MID",
            f"{txt}:CHORD TXT",
            "--out", str(out_chd),
            "--split-note", "60",
            "--chords",
            "--window-ms", "40",
            "--min-ms", "80",
            "--auto-transpose",
        ]) == 0
        c = out_chd.read_text(encoding="utf-8")
        assert "CHORD MID" in c and "CHORD TXT" in c
        assert "LN3(" in c and "LNR(" in c and "LEARN_SONG_COUNT" in c
    print("melody_to_learn: all checks passed")


if __name__ == "__main__":
    main()
