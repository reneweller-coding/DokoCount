"""Makes DokoCount's music: tools/music/music.json -> the AudioGenerator's soundtrack mode (ACE-Step 1.5, local on the
GPU) -> work/music, then every take levelled (BS.1770) and written as OGG Vorbis, the format raylib streams:
assets/music/<cue>_t1.ogg and <cue>_t2.ogg (two takes; the game may pick either or play them in turn).

    G:\\Tools\\PythonSkripts\\AudioGenerator\\venv\\Scripts\\python.exe tools\\music\\make_music.py [--encode-only]
        [--only menu,table] [--force]

Generation needs the GPU: run it through the card (one GPU user at a time, no game instance beside it):

    python G:\\Tools\\Games\\gpu_card.py run --label "DokoCount [Musik]" --below-normal -- <the command above>

--encode-only needs no GPU. The loops come from the generator already cut to whole bars with a crossfaded seam; only
where a piece faded out before the cut are the quiet last bars dropped (mend_tail). Needs numpy, scipy, soundfile (the AudioGenerator's venv has them) and ffmpeg with
libvorbis on the PATH. tools/music/check_music.py measures the result.
"""
import argparse
import json
import os
import subprocess
import sys
import tempfile

import numpy as np
import soundfile as sf
from scipy.signal import lfilter

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SPEC = os.path.join(ROOT, "tools", "music", "music.json")
WORK = os.path.join(ROOT, "work", "music")
OUT = os.path.join(ROOT, "assets", "music")
AUDIOGEN = r"G:\Tools\PythonSkripts\AudioGenerator"

# The music stays well under the card sounds and the voices (-18 LUFS): it must never pull the ear from counting.
LUFS = {"menu": -22.0, "table": -23.0, "table_2": -23.0, "lesson": -23.5, "win": -20.0, "tournament": -20.0}
LUFS_DEFAULT = -22.0
PEAK_DB = -1.0
QUALITY_LOOP = 2      # ~96 kbit/s stereo: soft acoustic music, keeps the APK small
QUALITY_STING = 4


def kweight(x, fs):
    """BS.1770 K-weighting: a high shelf (+4 dB above ~1.7 kHz) and a high pass at ~38 Hz."""
    g, q, fc = 3.999843853973347, 0.7071752369554196, 1681.974450955533
    a = 10.0 ** (g / 40.0)
    w0 = 2.0 * np.pi * fc / fs
    alpha = np.sin(w0) / (2.0 * q)
    c, s = np.cos(w0), 2.0 * np.sqrt(a) * alpha
    b1 = [a * ((a + 1) + (a - 1) * c + s), -2 * a * ((a - 1) + (a + 1) * c), a * ((a + 1) + (a - 1) * c - s)]
    a1 = [(a + 1) - (a - 1) * c + s, 2 * ((a - 1) - (a + 1) * c), (a + 1) - (a - 1) * c - s]
    q, fc = 0.5003270373238773, 38.13547087602444
    w0 = 2.0 * np.pi * fc / fs
    alpha = np.sin(w0) / (2.0 * q)
    b2 = [1.0, -2.0, 1.0]
    a2 = [1.0 + alpha, -2.0 * np.cos(w0), 1.0 - alpha]
    return lfilter(b2, a2, lfilter(b1, a1, x, axis=0), axis=0)


def lufs(x, fs):
    """Integrated loudness (BS.1770-4: 400 ms blocks, 75 % overlap, absolute and relative gate). x: (n, channels)."""
    y = kweight(np.asarray(x, dtype=np.float64), fs)
    block, hop = int(0.4 * fs), int(0.1 * fs)
    if len(y) < block:
        block = hop = len(y)
    power = np.array([np.mean(y[i:i + block] ** 2, axis=0).sum() for i in range(0, len(y) - block + 1, hop)])
    loud = -0.691 + 10.0 * np.log10(np.maximum(power, 1e-12))
    power = power[loud > -70.0]
    if not len(power):
        return -70.0
    rel = -0.691 + 10.0 * np.log10(power.mean()) - 10.0
    gated = power[-0.691 + 10.0 * np.log10(power) > rel]
    return -0.691 + 10.0 * np.log10(gated.mean())


def peak_db(x):
    return 20.0 * np.log10(max(1e-9, float(np.max(np.abs(x)))))


def encode(data, fs, path, quality):
    """Writes OGG Vorbis through ffmpeg."""
    os.makedirs(os.path.dirname(path), exist_ok=True)
    fd, tmp = tempfile.mkstemp(suffix=".wav")
    os.close(fd)
    try:
        sf.write(tmp, np.asarray(data, dtype=np.float32), fs, subtype="FLOAT")
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", tmp, "-c:a", "libvorbis", "-q:a", str(quality),
                        path], check=True, creationflags=0x08000000 if os.name == "nt" else 0)
    finally:
        os.remove(tmp)


def mend_tail(x, fs, bars, beats=4):
    """A loop whose piece faded out or stopped before the cut (ACE-Step likes to end a piece): drops the quiet whole
    bars at the end (6 dB under the typical bar, at most four) and blends what followed the new end into the start over half a
    beat, as the generator does at its own seam. Returns (loop, bars dropped)."""
    bar = len(x) / bars
    mono = x.mean(axis=1)
    level = np.array([20 * np.log10(np.sqrt(np.mean(mono[int(i * bar):int((i + 1) * bar)] ** 2)) + 1e-9)
                      for i in range(bars)])
    typical = float(np.median(level))
    drop = 0
    while drop < min(4, bars // 4) and level[bars - 1 - drop] < typical - 6.0:
        drop += 1
    if not drop:
        return x, 0
    end = int(round((bars - drop) * bar))
    k = int(round(bar / beats / 2))
    t = np.linspace(0.0, 1.0, k, dtype=np.float32)[:, None]
    y = x[:end].copy()
    y[:k] = x[:k] * np.sin(t * np.pi / 2) + x[end:end + k] * np.cos(t * np.pi / 2)
    return y, drop


def trim_sting(x, fs):
    """A stinger whose piece ended before its length: cut 0.4 s after the last sound (40 dB under its loudest 50 ms),
    the last 0.3 s faded."""
    w = int(0.05 * fs)
    mono = x.mean(axis=1)
    n = len(mono) // w
    level = 20 * np.log10(np.sqrt(np.mean(mono[:n * w].reshape(n, w) ** 2, axis=1)) + 1e-9)
    last = int(np.nonzero(level > level.max() - 40.0)[0][-1])
    end = min(len(x), (last + 1) * w + int(0.4 * fs))
    y = x[:end].copy()
    k = int(0.3 * fs)
    y[-k:] *= np.linspace(1.0, 0.0, k, dtype=np.float32)[:, None]
    return y


def generate(only, force):
    """Runs the AudioGenerator's soundtrack mode below normal priority, its output into work/music/gen.log."""
    cmd = [os.path.join(AUDIOGEN, "venv", "Scripts", "python.exe"), "main.py", "--soundtrack", SPEC,
           "--soundtrack-out", WORK]
    if only:
        cmd += ["--only", only]
    if force:
        cmd.append("--force")
    env = dict(os.environ, PYTHONUTF8="1")
    flags = 0x08004000 if os.name == "nt" else 0   # BELOW_NORMAL_PRIORITY_CLASS | CREATE_NO_WINDOW
    log = os.path.join(WORK, "gen.log")
    with open(log, "a", encoding="utf-8") as out:
        r = subprocess.run(cmd, cwd=AUDIOGEN, env=env, stdout=out, stderr=subprocess.STDOUT, creationflags=flags)
    if r.returncode:
        sys.exit("generator failed (%d), see %s" % (r.returncode, log))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--encode-only", action="store_true", help="only level and encode what work/music holds")
    ap.add_argument("--only", default="", help="generate only these cues (comma list)")
    ap.add_argument("--force", action="store_true", help="generate the chosen cues again even if unchanged")
    args = ap.parse_args()
    os.makedirs(WORK, exist_ok=True)
    if not args.encode_only:
        generate(args.only, args.force)
    src = os.path.join(WORK, "dokocount")
    manifest = os.path.join(src, "manifest.json")
    if not os.path.isfile(manifest):
        sys.exit("no manifest.json in " + src)
    total = 0
    for cue in json.load(open(manifest, encoding="utf-8"))["cues"]:
        shown = []
        for t, f in enumerate(cue["levels"][0]["files"][:2]):
            x, fs = sf.read(os.path.join(src, f), dtype="float32", always_2d=True)
            loop = cue["type"] == "loop"
            drop = 0
            if loop:
                x, drop = mend_tail(x, fs, int(cue["takes"][t]["bars"]), int(cue.get("timesig") or 4))
            else:
                x = trim_sting(x, fs)
            if loop and float(np.max(np.abs(x[-1] - x[0]))) > 0.05:
                # A seam that does not meet: a 3 ms dip on both sides instead of a click.
                k = int(0.003 * fs)
                ramp = (0.5 - 0.5 * np.cos(np.linspace(0.0, np.pi, k)))[:, None].astype(np.float32)
                x = x.copy()
                x[:k] *= ramp
                x[-k:] *= ramp[::-1]
            gain = min(LUFS.get(cue["id"], LUFS_DEFAULT) - lufs(x, fs), PEAK_DB - peak_db(x))
            path = os.path.join(OUT, "%s_t%d.ogg" % (cue["id"], t + 1))
            encode(x * 10.0 ** (gain / 20.0), fs, path, QUALITY_LOOP if loop else QUALITY_STING)
            total += os.path.getsize(path)
            shown.append("t%d %.1f s %+.1f dB%s" % (t + 1, len(x) / fs, gain, " (-%d bars)" % drop if drop else ""))
        print("%-11s %s" % (cue["id"], ", ".join(shown)))
    print("music: %.1f MB in %s" % (total / 1e6, OUT))


if __name__ == "__main__":
    main()
