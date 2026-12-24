#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Convert MIDI (.mid) or text note/chord lists into firmware/src/learn_songs.h.

Pure Python 3 stdlib (zero ML or third-party dependencies).
Supports:
  - Standard MIDI files (SMF type 0 and 1), including polyphonic piano MIDIs
  - Monophonic (--skyline) or multi-note chord (--chords, up to 4 notes/step) output
  - Text note lists (e.g., "Ab4 Eb5 Eb5 F5 R Ab5" or chords "C4+E4+G4 [Ab4 C5 Eb5]")
"""
import argparse
import re
import struct
import sys
from pathlib import Path

LEARN_REST = 255
LEARN_MAX_CHORD = 4
FM1_WIN_LO = 53  # F3
FM1_WIN_HI = 79  # G5

NOTE_PC = {
    "C": 0, "C#": 1, "DB": 1, "D": 2, "D#": 3, "EB": 3,
    "E": 4, "FB": 4, "E#": 5, "F": 5, "F#": 6, "GB": 6,
    "G": 7, "G#": 8, "AB": 8, "A": 9, "A#": 10, "BB": 10,
    "B": 11, "CB": 11, "B#": 0,
}
SHARP_NAMES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
NOTE_RE = re.compile(r"^([A-Ga-g][#bB]?)(-?\d)$")


def midi_name(note):
    if note == LEARN_REST:
        return "REST"
    return f"{SHARP_NAMES[note % 12]}{note // 12 - 1}"


def parse_note_token(tok):
    t = tok.strip()
    if not t:
        return None
    if t.upper() in ("R", "REST", "-", "."):
        return LEARN_REST
    m = NOTE_RE.match(t)
    if not m:
        raise ValueError(f"Invalid note token: {tok!r}")
    name = m.group(1).upper()
    octv = int(m.group(2))
    if name not in NOTE_PC:
        raise ValueError(f"Unknown pitch class: {tok!r}")
    midi = (octv + 1) * 12 + NOTE_PC[name]
    if not (0 <= midi <= 127):
        raise ValueError(f"MIDI note out of range 0..127: {tok!r} -> {midi}")
    return midi


def read_vlq(data, pos):
    val = 0
    while True:
        if pos >= len(data):
            raise ValueError("Truncated MIDI VLQ")
        b = data[pos]
        pos += 1
        val = (val << 7) | (b & 0x7F)
        if not (b & 0x80):
            return val, pos


def parse_midi(path, track_filter=None):
    """Parse SMF type 0/1 file into list of (start_ms, dur_ms, midi_note, track_idx)."""
    data = Path(path).read_bytes()
    if len(data) < 14 or data[:4] != b"MThd":
        raise ValueError(f"{path}: not a standard MIDI file")
    hdr_len, _fmt, ntracks, division = struct.unpack(">IHHH", data[4:14])
    if division & 0x8000:
        raise ValueError(f"{path}: SMPTE time division not supported")
    tpqn = division or 480
    pos = 8 + hdr_len
    tempo_events = [(0, 500000)]  # (tick, us_per_quarter), default 120 BPM
    raw_notes = []

    for trk in range(ntracks):
        if pos + 8 > len(data) or data[pos:pos + 4] != b"MTrk":
            break
        tlen = struct.unpack(">I", data[pos + 4:pos + 8])[0]
        end = min(len(data), pos + 8 + tlen)
        p = pos + 8
        tick = 0
        running = 0
        active = {}
        while p < end:
            delta, p = read_vlq(data, p)
            tick += delta
            if p >= end:
                break
            status = data[p]
            if status & 0x80:
                p += 1
                if status < 0xF0:
                    running = status
            else:
                status = running
            if status == 0xFF:
                if p >= end:
                    break
                mtype = data[p]
                p += 1
                mlen, p = read_vlq(data, p)
                mdata = data[p:p + mlen]
                p += mlen
                if mtype == 0x51 and len(mdata) == 3:
                    us_pq = (mdata[0] << 16) | (mdata[1] << 8) | mdata[2]
                    tempo_events.append((tick, us_pq))
            elif status in (0xF0, 0xF7):
                slen, p = read_vlq(data, p)
                p += slen
            else:
                kind = status & 0xF0
                ch = status & 0x0F
                if kind in (0xC0, 0xD0):
                    p += 1
                else:
                    if p + 2 > end:
                        break
                    d1, d2 = data[p], data[p + 1]
                    p += 2
                    if track_filter is not None and trk != track_filter:
                        continue
                    if kind == 0x90 and d2 > 0:
                        active.setdefault((ch, d1), []).append(tick)
                    elif kind == 0x80 or (kind == 0x90 and d2 == 0):
                        starts = active.get((ch, d1))
                        if starts:
                            st = starts.pop(0)
                            raw_notes.append((st, max(1, tick - st), d1, trk))
        for (_ch, note), starts in active.items():
            for st in starts:
                raw_notes.append((st, max(1, tick - st), note, trk))
        pos = pos + 8 + tlen

    tempo_events.sort(key=lambda x: x[0])
    segs = []
    cur_tick, cur_us, cur_ms = 0, 500000, 0.0
    for tk, us in tempo_events:
        if tk > cur_tick:
            cur_ms += (tk - cur_tick) * cur_us / (tpqn * 1000.0)
            cur_tick = tk
        cur_us = us
        segs.append((cur_tick, cur_us, cur_ms))

    def tick_to_ms(tk):
        s_tk, s_us, s_ms = segs[0]
        for seg in segs:
            if seg[0] <= tk:
                s_tk, s_us, s_ms = seg
            else:
                break
        return s_ms + (tk - s_tk) * s_us / (tpqn * 1000.0)

    out = []
    for st, dt, note, trk in raw_notes:
        s_ms = tick_to_ms(st)
        e_ms = tick_to_ms(st + dt)
        out.append((s_ms, max(0.0, e_ms - s_ms), note, trk))
    out.sort(key=lambda x: (x[0], -x[2]))
    return out


def parse_text_notes(path):
    """Parse text notes/chords: 'Ab4 Eb5 R C4+E4+G4 [Ab4 C5 Eb5]'."""
    text = Path(path).read_text(encoding="utf-8")
    out = []
    t = 0.0
    # Strip # comments per line (preserving F#4 sharps inside note tokens)
    cleaned_lines = []
    for line in text.splitlines():
        s = line.strip()
        if s.startswith("#") or not s:
            continue
        cleaned_lines.append(s)
    blob = " ".join(cleaned_lines)
    # Match bracketed chords [...] or single whitespace/comma-separated tokens
    for m in re.finditer(r"\[([^\]]+)\]|([^\s,;]+)", blob):
        if m.group(1) is not None:
            for sub in re.split(r"[\s,+]+", m.group(1).strip()):
                if sub:
                    note = parse_note_token(sub)
                    if note is not None:
                        out.append((t, 250.0, note, 0))
            t += 250.0
        else:
            tok = m.group(2)
            if "+" in tok:
                for sub in tok.split("+"):
                    note = parse_note_token(sub)
                    if note is not None:
                        out.append((t, 250.0, note, 0))
            else:
                note = parse_note_token(tok)
                if note is not None:
                    out.append((t, 250.0, note, 0))
            t += 250.0
    return out


def group_steps(events, split_note=60, skyline=False, chords=False, window_ms=40.0, min_ms=80.0,
                max_chord=LEARN_MAX_CHORD):
    """Filter raw (start_ms, dur_ms, midi_note, trk) events into LearnStep tuples:
    list of (start_ms, dur_ms, [sorted unique midi notes], empty list = rest)."""
    kept = []
    for s_ms, dur_ms, note, _trk in events:
        if note == LEARN_REST:
            kept.append((s_ms, dur_ms, note))
            continue
        if dur_ms < min_ms:
            continue
        if split_note is not None and note < split_note:
            continue
        kept.append((s_ms, dur_ms, note))
    kept.sort(key=lambda x: (x[0], -x[2]))
    if not kept:
        return []

    if not skyline and not chords:
        return [(s, d, [] if n == LEARN_REST else [n]) for s, d, n in kept]

    groups = []
    for ev in kept:
        if not groups or (ev[0] - groups[-1][0][0]) > window_ms:
            groups.append([ev])
        else:
            groups[-1].append(ev)

    steps = []
    for grp in groups:
        non_rest = [e for e in grp if e[2] != LEARN_REST]
        if not non_rest:
            steps.append((grp[0][0], grp[0][1], []))
            continue
        if chords:
            uniq = sorted(set(e[2] for e in non_rest))
            if len(uniq) > max_chord:
                # Keep top pitches (melody + upper harmony) if chord exceeds max_chord
                uniq = uniq[-max_chord:]
            dur = max(e[1] for e in non_rest)
            steps.append((non_rest[0][0], dur, uniq))
        else:
            top = max(non_rest, key=lambda e: e[2])
            steps.append((top[0], top[1], [top[2]]))
    return steps


def filter_notes(events, split_note=60, skyline=False, window_ms=40.0, min_ms=80.0):
    """Backward-compatible monophonic helper returning list of (start_ms, dur_ms, midi_note)."""
    steps = group_steps(events, split_note=split_note, skyline=skyline, chords=False,
                        window_ms=window_ms, min_ms=min_ms)
    return [(s, d, notes[0] if notes else LEARN_REST) for s, d, notes in steps]


def suggest_transpose(steps, win_lo=FM1_WIN_LO, win_hi=FM1_WIN_HI):
    pitches = []
    for item in steps:
        n = item[2]
        if isinstance(n, list):
            pitches.extend(n)
        elif n != LEARN_REST:
            pitches.append(n)
    if not pitches:
        return 0, 0
    best = (0, -1, 0)
    for shift in range(-24, 25):
        in_rng = sum(1 for p in pitches if win_lo <= p + shift <= win_hi)
        cand = (in_rng, -abs(shift))
        if cand > (best[1], best[2]):
            best = (shift, in_rng, -abs(shift))
    return best[0], len(pitches) - best[1]


def dur_to_units(dur_ms):
    return max(1, min(255, int(round(dur_ms / 125.0))))


def sanitize_song_name(raw, fallback):
    s = re.sub(r"[^A-Za-z0-9 #+\-]", " ", raw).upper().strip()
    s = re.sub(r"\s+", " ", s)
    return (s or fallback)[:20]


def generate_header(songs):
    lines = [
        "/* SPDX-License-Identifier: GPL-3.0-only */",
        "/* Generated by tools/melody_to_learn.py (const flash arrays, zero heap). */",
        "#ifndef FELUCCA_LEARN_SONGS_H",
        "#define FELUCCA_LEARN_SONGS_H",
        "",
        "#include <stdint.h>",
        "",
        "#define LEARN_REST 255u",
        "#define LEARN_MAX_CHORD 4u",
        "",
        "typedef struct {",
        "    uint8_t notes[LEARN_MAX_CHORD]; /* 0..127 sorted low->high; unused slots = LEARN_REST */",
        "    uint8_t count;                  /* 0 = rest, 1 = single note, 2..4 = chord */",
        "    uint8_t dur_units;              /* compact quantized length for display only */",
        "} LearnStep;",
        "",
        "typedef struct {",
        "    const char *name;          /* short LCD title */",
        "    uint8_t base_octave_midi;  /* default lowest key pitch (e.g., F3 = 53) */",
        "    uint16_t count;",
        "    const LearnStep *steps;",
        "} LearnSong;",
        "",
        "#define LN1(a, d)             {{(a), LEARN_REST, LEARN_REST, LEARN_REST}, 1u, (d)}",
        "#define LN2(a, b, d)          {{(a), (b), LEARN_REST, LEARN_REST}, 2u, (d)}",
        "#define LN3(a, b, c, d)       {{(a), (b), (c), LEARN_REST}, 3u, (d)}",
        "#define LN4(a, b, c, e, d)    {{(a), (b), (c), (e)}, 4u, (d)}",
        "#define LNR(d)                {{LEARN_REST, LEARN_REST, LEARN_REST, LEARN_REST}, 0u, (d)}",
        "",
    ]
    for i, (name, base_midi, steps) in enumerate(songs):
        lines.append(f"static const LearnStep LEARN_SONG_{i}_STEPS[] = {{")
        for _s, dur_ms, notes in steps:
            du = dur_to_units(dur_ms)
            if not notes:
                lines.append(f"    LNR({du}u), /* REST */")
            else:
                cnt = len(notes)
                args = ", ".join(f"{n}u" for n in notes)
                names = " ".join(midi_name(n) for n in notes)
                lines.append(f"    LN{cnt}({args}, {du}u), /* {names} */")
        lines.append("};")
        lines.append("")
    lines.append("static const LearnSong LEARN_SONGS[] = {")
    for i, (name, base_midi, steps) in enumerate(songs):
        lines.append(
            f'    {{"{name}", {base_midi}u, '
            f"(uint16_t)(sizeof(LEARN_SONG_{i}_STEPS) / sizeof(LEARN_SONG_{i}_STEPS[0])), "
            f"LEARN_SONG_{i}_STEPS}},"
        )
    lines.append("};")
    lines.append("")
    lines.append("#define LEARN_SONG_COUNT (sizeof(LEARN_SONGS) / sizeof(LEARN_SONGS[0]))")
    lines.append("")
    lines.append("#endif /* FELUCCA_LEARN_SONGS_H */")
    lines.append("")
    return "\n".join(lines)


def main(argv=None):
    ap = argparse.ArgumentParser(description="Convert MIDI or text note/chord lists into learn_songs.h")
    ap.add_argument("inputs", nargs="+", help="Input .mid or .txt files (optional path:TITLE)")
    ap.add_argument("--out", default="firmware/src/learn_songs.h", help="Output C header path")
    ap.add_argument("--track", type=int, default=None, help="Select specific MIDI track index")
    ap.add_argument("--split-note", type=int, default=60, help="Drop notes below MIDI pitch (default: 60 / C4)")
    mode = ap.add_mutually_exclusive_group()
    mode.add_argument("--skyline", action="store_true", help="Keep only highest pitch per onset window")
    mode.add_argument("--chords", action="store_true", help="Group simultaneous hits into 2-4 note chord steps")
    ap.add_argument("--window-ms", type=float, default=40.0, help="Onset grouping window in ms (default: 40)")
    ap.add_argument("--min-ms", type=float, default=80.0, help="Drop notes shorter than ms (default: 80)")
    ap.add_argument("--max-chord", type=int, default=LEARN_MAX_CHORD, help="Max notes per chord step (default: 4)")
    ap.add_argument("--transpose", type=int, default=0, help="Semitone transpose to bake in (default: 0)")
    ap.add_argument("--auto-transpose", action="store_true", help="Apply suggested transpose into F3..G5")
    ap.add_argument("--base-octave-midi", type=int, default=FM1_WIN_LO, help="Default lowest key MIDI (default: 53 / F3)")
    ap.add_argument("--max-steps", type=int, default=256, help="Max steps per song (default: 256)")
    args = ap.parse_args(argv)

    win_lo = args.base_octave_midi
    win_hi = win_lo + 26
    songs = []
    total_bytes = 0
    max_chord = max(1, min(LEARN_MAX_CHORD, args.max_chord))

    for spec in args.inputs:
        if ":" in spec and not Path(spec).exists():
            path_str, raw_name = spec.rsplit(":", 1)
        else:
            path_str, raw_name = spec, Path(spec).stem
        path = Path(path_str)
        name = sanitize_song_name(raw_name, path.stem.upper())
        if path.suffix.lower() in (".mid", ".midi"):
            raw = parse_midi(path, track_filter=args.track)
        else:
            raw = parse_text_notes(path)
        steps = group_steps(
            raw,
            split_note=args.split_note,
            skyline=args.skyline,
            chords=args.chords,
            window_ms=args.window_ms,
            min_ms=args.min_ms,
            max_chord=max_chord,
        )
        sug_shift, _sug_oor = suggest_transpose(steps, win_lo, win_hi)
        shift = sug_shift if args.auto_transpose else args.transpose
        baked = []
        for s_ms, dur_ms, notes in steps[: args.max_steps]:
            if not notes:
                baked.append((s_ms, dur_ms, []))
            else:
                baked.append((s_ms, dur_ms, [max(0, min(127, n + shift)) for n in notes]))

        pitches = [n for _s, _d, ns in baked for n in ns]
        chord_cnt = sum(1 for _s, _d, ns in baked if len(ns) > 1)
        if pitches:
            span = f"{midi_name(min(pitches))}..{midi_name(max(pitches))}"
            oor = sum(1 for n in pitches if n < win_lo or n > win_hi)
        else:
            span = "EMPTY"
            oor = 0
        est_bytes = len(baked) * 6 + 12 + len(name) + 1
        total_bytes += est_bytes
        print(
            f"{name}: {len(baked)} steps ({chord_cnt} chords), ~{est_bytes} B flash, span {span}, "
            f"out-of-range {oor} (vs {midi_name(win_lo)}..{midi_name(win_hi)}), "
            f"suggested --transpose {sug_shift:+d}"
        )
        if not baked:
            raise SystemExit(f"error: {path}: no notes remained after filtering")
        songs.append((name, win_lo, baked))

    out_path = Path(args.out)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(generate_header(songs), encoding="utf-8")
    print(f"Wrote {out_path} ({len(songs)} song(s), ~{total_bytes} B estimated flash)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
