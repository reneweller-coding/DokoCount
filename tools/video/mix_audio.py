#!/usr/bin/env python3
"""Mixes the sound track of a recording offline.

A recording of the app (`DokoCount --record <dir>`) is muted; it writes what the audio would have done into
`<dir>/events.log`: music cues, stingers, voice lines and the synthesized effects, each with its time on the app's
clock. This module reads such logs and mixes the track from assets/music/*.ogg and assets/voices/*.ogg; the effects
(card, deal, chime ...) are synthesized here the same way app/Ui.cpp does it.

The mix follows Audio.cpp: a cue change fades the old loop out and the new one in over a second, the loop is ducked
while a voice or a stinger sounds. Only the levels are those of a video (louder music than in the game: nothing else
is playing).
"""
import math
import re
import subprocess
from pathlib import Path

import numpy as np
from scipy.signal import resample_poly

RATE = 48000

# The levels. The game's music is 0.18 (quiet), voices 0.5, effects 0.6; a video wants the music more present.
MUSIC_GAIN = 0.42
VOICE_GAIN = 0.62
EFFECT_GAIN = 1.0
STING_GAIN = 1.4
DUCK_VOICE = 0.55
DUCK_STING = 0.2
FADE = 1.0

EVENT = re.compile(r"^audio: (?P<t>[0-9.]+) s (?P<kind>cue|sting|voice|effect) (?P<rest>.*)$")


def decode(path, assets):
    """Decodes an ogg under the assets to stereo float32 at RATE (through ffmpeg)."""
    out = subprocess.run(
        ["ffmpeg", "-v", "error", "-i", str(Path(assets) / path), "-f", "f32le", "-ac", "2", "-ar", str(RATE), "-"],
        capture_output=True, check=True).stdout
    return np.frombuffer(out, dtype=np.float32).reshape(-1, 2)


def parse_events(log_path):
    """Reads an events.log: the events with times counted from the first kept frame, and the frame count.

    Returns (events, frames, fps). An event is a dict with t, kind and what goes with it. Cue events from before
    the first kept frame leave their last one at t = 0 (the music was already playing when the camera started).
    """
    start = 0.0
    fps = 30
    frames = 0
    raw = []
    for line in Path(log_path).read_text(encoding="utf-8", errors="replace").splitlines():
        if line.startswith("record: start"):
            start = float(line.split()[2])
        elif line.startswith("record: fps"):
            fps = int(line.split()[2])
        elif line.startswith("record: frames"):
            frames = int(line.split()[2])
        m = EVENT.match(line)
        if m:
            raw.append((float(m["t"]), m["kind"], m["rest"]))
    events = []
    carried = None
    for t, kind, rest in raw:
        e = {"t": t - start, "kind": kind}
        if kind == "cue":  # "table -> music/table_t1.ogg"
            name, _, file = rest.partition(" -> ")
            e.update(cue=name.strip(), file=file.strip())
        elif kind == "sting":  # "win -> music/win_t1.ogg (4.8 s)"
            name, _, file = rest.partition(" -> ")
            e.update(name=name.strip(), file=file.split(" (")[0].strip())
        elif kind == "voice":  # "greta re -> voices/greta_de_re.ogg (1.50 s)"; skipped ones do not match
            if "skipped" in rest:
                continue
            who, _, file = rest.partition(" -> ")
            e.update(who=who, file=file.split(" (")[0].strip())
        else:
            e.update(name=rest.strip())
        if e["t"] < 0:
            if kind == "cue":
                carried = e
            continue
        events.append(e)
    if carried is not None and not any(e["kind"] == "cue" and e["t"] < 0.5 for e in events):
        carried["t"] = 0.0
        events.insert(0, carried)
    return events, frames, fps


# --- the effects, as app/Ui.cpp makes them ---------------------------------------------------------------------

def _finish(mix, volume):
    """Ui.cpp toSound(): 22000/32768 of the volume, the last 30 ms fade out; resampled from 44.1 to 48 kHz."""
    rate = 44100
    n = len(mix)
    end = np.minimum(1.0, (n - np.arange(n)) / (rate * 0.03))
    data = np.clip(22000.0 * volume * end * mix, -32000.0, 32000.0) / 32768.0
    return resample_poly(data, 160, 147).astype(np.float32)


def _synth(notes, seconds, volume, decay):
    rate = 44100
    n = int(rate * seconds)
    mix = np.zeros(n)
    noise = 12345
    for hz, start in notes:
        i0 = int(rate * start)
        i = np.arange(i0, n)
        t = i / rate - start
        attack = np.minimum(1.0, t * 120.0)
        if hz > 0:
            v = (np.sin(6.2831853 * hz * t) * 0.9 + np.sin(6.2831853 * hz * 2 * t) * 0.1) * np.exp(-t * decay)
        else:
            vals = np.empty(len(i))
            low = lower = 0.0
            for k in range(len(i)):
                noise = (noise * 1664525 + 1013904223) & 0xFFFFFFFF
                low += ((noise >> 9) / 8388608.0 - 1.0 - low) * 0.18
                lower += (low - lower) * 0.18
                vals[k] = lower
            v = vals * 2.5 * np.exp(-t * 45.0)
        mix[i0:] += attack * v
    return _finish(mix, volume)


def _brushes(bursts, seconds, volume, swell, decay, tone):
    rate = 44100
    n = int(rate * seconds)
    mix = np.zeros(n)
    noise = 2468
    for start, loud in bursts:
        i0 = int(rate * start)
        count = n - i0
        t = np.arange(count) / rate
        vals = np.empty(count)
        low = lower = 0.0
        for k in range(count):
            noise = (noise * 1664525 + 1013904223) & 0xFFFFFFFF
            low += ((noise >> 9) / 8388608.0 - 1.0 - low) * tone
            lower += (low - lower) * tone
            vals[k] = lower
        rise = np.minimum(1.0, t / max(swell, 0.002))
        mix[i0:] += loud * rise * rise * vals * (0.45 / tone) * np.exp(-t * decay)
    return _finish(mix, volume)


def effects():
    """The seven effects of Ui::load(), at the volume setting 2 (gain 0.6)."""
    gain = 0.6
    packets = [(i * 0.065 + (i % 3) * 0.006, 0.65 + 0.35 * ((i * 5) % 4) / 3.0) for i in range(12)]
    made = {
        "right": _synth([(784.0, 0.0), (1046.5, 0.09)], 0.6, 0.22, 9.0),
        "wrong": _synth([(329.6, 0.0), (261.6, 0.11)], 0.5, 0.16, 11.0),
        "card": _synth([(0.0, 0.0)], 0.1, 0.35, 0.0),
        "deal": _brushes(packets, 1.05, 0.26, 0.004, 55.0, 0.22),
        "collect": _brushes([(0.0, 1.0)], 0.34, 0.26, 0.08, 16.0, 0.1),
        "chime": _synth([(1318.5, 0.0), (1568.0, 0.07), (2093.0, 0.14)], 0.9, 0.1, 6.5),
        "say": _synth([(440.0, 0.0), (587.3, 0.06)], 0.32, 0.12, 16.0),
    }
    return {k: v * gain for k, v in made.items()}


# --- the mix ---------------------------------------------------------------------------------------------------

def _add(track, clip, at, gain=1.0):
    """Lays a stereo clip into the track at a time in seconds (cut off at the end)."""
    i = int(round(at * RATE))
    if i >= len(track) or i + len(clip) <= 0:
        return
    a = max(0, -i)
    b = min(len(clip), len(track) - i)
    track[i + a:i + b] += clip[a:b] * gain


def _mono(clip):
    return np.repeat(clip[:, None], 2, axis=1)


def music_track(plan, length, assets, cache):
    """The loops with their crossfades. plan: [(time, file or None[, seconds into the file])], sorted by time."""
    track = np.zeros((int(length * RATE), 2), dtype=np.float32)
    plan = [(p[0], p[1], p[2] if len(p) > 2 else 0.0) for p in plan]
    for k, (t0, file, skip) in enumerate(plan):
        if file is None:
            continue
        # The loop sounds on for one fade after the next cue starts.
        t1 = min(plan[k + 1][0] + FADE if k + 1 < len(plan) else length, length)
        n = int(round((t1 - t0) * RATE))
        if n <= 0:
            continue
        if file not in cache:
            cache[file] = decode(file, assets)
        loop = cache[file]
        offset = int(skip * RATE)
        reps = (n + offset) // len(loop) + 2
        seg = np.tile(loop, (reps, 1))[offset:offset + n].copy()
        gain = np.ones(n, dtype=np.float32)
        fade = min(n, int(FADE * RATE))
        gain[:fade] = np.linspace(0.0, 1.0, fade, dtype=np.float32)
        if k + 1 < len(plan):
            gain[n - fade:] = np.minimum(gain[n - fade:], np.linspace(1.0, 0.0, fade, dtype=np.float32))
        _add(track, seg * gain[:, None], t0)
    return track


def duck_envelope(length, spans):
    """The loop's duck factor over time: spans (start, end, factor); down fast (0.11 s), back up in a third of a second."""
    n = int(length * RATE)
    target = np.ones(n, dtype=np.float32)
    for a, b, f in spans:
        i, j = max(0, int(a * RATE)), min(n, int(b * RATE))
        if j > i:
            target[i:j] = np.minimum(target[i:j], f)
    # Slew limit: a sample loop is too slow in Python, so smooth in blocks of 10 ms.
    block = RATE // 100
    steps = target[::block]
    env = np.empty_like(steps)
    cur = 1.0
    for k, v in enumerate(steps):
        if cur < v:
            cur = min(v, cur + 3.0 * 0.01)
        else:
            cur = max(v, cur - 9.0 * 0.01)
        env[k] = cur
    full = np.interp(np.arange(n), np.arange(len(env)) * block, env)
    return full.astype(np.float32)


def mix(clips, music_plan, assets, out_wav, fade_out=2.5, voice_scale=1.0, music_scale=1.0):
    """Mixes a whole video.

    clips: [{"start": seconds on the video's timeline, "events": [...] (parse_events)}]. music_plan: None to follow the
    clips' cue events (a cue after the same one is not restarted), or [(time, file[, offset])] for a fixed plan.
    Writes out_wav (stereo, 48 kHz, float32 wav through numpy/ffmpeg) and returns the length in seconds.
    """
    assets = Path(assets)
    length = max(c["start"] + c["length"] for c in clips)
    cache = {}
    fx = effects()
    voices, stings, cues, effs = [], [], [], []
    for c in clips:
        for e in c["events"]:
            t = c["start"] + e["t"]
            if e["kind"] == "cue":
                cues.append((t, e["cue"], e["file"]))
            elif e["kind"] == "voice":
                voices.append((t, e["file"]))
            elif e["kind"] == "sting":
                stings.append((t, e["file"]))
            elif e["name"] in fx:
                effs.append((t, e["name"]))
    if music_plan is None:
        plan, active = [], None
        for t, cue, file in sorted(cues):
            if cue != active:
                plan.append((t, file))
                active = cue
        music_plan = plan
    track_len = length + 1.0
    music = music_track(music_plan, track_len, assets, cache)
    spans = []
    out = np.zeros_like(music)
    for t, file in voices:
        if file not in cache:
            cache[file] = decode(file, assets)
        v = cache[file]
        _add(out, v, t, VOICE_GAIN * voice_scale)
        spans.append((t, t + len(v) / RATE + 0.15, DUCK_VOICE))
    for t, file in stings:
        if file not in cache:
            cache[file] = decode(file, assets)
        s = cache[file]
        _add(out, s, t, MUSIC_GAIN * STING_GAIN)
        spans.append((t, t + len(s) / RATE, DUCK_STING))
    for t, name in effs:
        _add(out, _mono(fx[name]), t, EFFECT_GAIN)
    env = duck_envelope(track_len, spans)
    out += music * (env[:, None] * MUSIC_GAIN * music_scale)
    # The whole track fades in and out a little.
    fin, fout = int(0.5 * RATE), int(fade_out * RATE)
    n = int(length * RATE)
    out = out[:n]
    out[:fin] *= np.linspace(0, 1, fin)[:, None]
    out[-fout:] *= np.linspace(1, 0, fout)[:, None]
    write_wav(out_wav, out)
    return length


def write_wav(path, data):
    """Writes float32 stereo as 16-bit wav (standard library only)."""
    import wave
    pcm = (np.clip(data, -1.0, 1.0) * 32767.0).astype("<i2")
    with wave.open(str(path), "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(pcm.tobytes())
