"""Measures assets/music/*.ogg and says what looks wrong; writes work/music_check.txt.

    G:\\Tools\\PythonSkripts\\AudioGenerator\\venv\\Scripts\\python.exe tools\\music\\check_music.py [--clap]

Per piece: length, integrated loudness (BS.1770), true-ish peak (sample peak), clipped samples, the longest stretch
more than 30 dB under the piece's own loudness (a hole), the loop seam (the jump from the last to the first sample and
the loudness of the last against the first second), onsets a second (how busy it is). --clap adds a second pair of
machine ears (LAION CLAP on the CPU, cached locally, as in GravePrix): which cue description of tools/music/music.json
fits the piece best, and how likely it is calm and instrumental.
"""
import argparse
import glob
import json
import os
import sys

import numpy as np
import soundfile as sf

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import make_music  # noqa: E402

CLAP = "laion/clap-htsat-unfused"
PAIRS = [
    ("calm", "calm, quiet, gentle, slow music", "intense, loud, aggressive, fast music"),
    ("instr", "instrumental music without any vocals", "a song with a singer and vocals"),
    ("acoustic", "acoustic music with piano, guitar and double bass", "electronic music with synthesizers"),
]


def onsets(mono, sr):
    hop, size = 512, 2048
    frames = (len(mono) - size) // hop
    win = np.hanning(size)
    prev, flux = None, []
    for i in range(frames):
        mag = np.abs(np.fft.rfft(mono[i * hop:i * hop + size] * win))
        if prev is not None:
            flux.append(np.maximum(0.0, mag - prev).sum())
        prev = mag
    flux = np.array(flux)
    thr = np.median(flux) + 1.5 * flux.std()
    peaks = np.sum((flux[1:-1] > thr) & (flux[1:-1] >= flux[:-2]) & (flux[1:-1] >= flux[2:]))
    return peaks / (len(mono) / sr)


def measure(path):
    x, sr = sf.read(path, dtype="float64", always_2d=True)
    mono = x.mean(axis=1)
    loud = make_music.lufs(x, sr)
    peak = make_music.peak_db(x)
    clipped = int(np.sum(np.abs(x) >= 0.999))
    win = int(0.1 * sr)
    n = len(mono) // win
    rms = 20 * np.log10(np.sqrt(np.mean(mono[:n * win].reshape(n, win) ** 2, axis=1)) + 1e-9)
    quiet = rms < loud - 30.0
    hole, run = 0, 0
    for q in quiet[2:-2]:   # the stingers' last fade is no hole
        run = run + 1 if q else 0
        hole = max(hole, run)
    sec = sr
    edge = 20 * np.log10(np.sqrt(np.mean(mono[-sec:] ** 2)) + 1e-9) - 20 * np.log10(
        np.sqrt(np.mean(mono[:sec] ** 2)) + 1e-9)
    jump = float(np.max(np.abs(x[-1] - x[0])))
    return {"seconds": len(x) / sr, "lufs": loud, "peak": peak, "clipped": clipped, "hole": hole / 10.0,
            "seam_jump": jump, "end_vs_start_db": edge, "onsets": onsets(mono, sr), "mono": mono, "sr": sr}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--clap", action="store_true")
    a = ap.parse_args()
    spec = json.load(open(os.path.join(HERE, "music.json"), encoding="utf-8"))
    cues = {c["id"]: c for c in spec["cues"]}
    paths = sorted(glob.glob(os.path.join(ROOT, "assets", "music", "*.ogg")))
    clap = None
    if a.clap:
        import torch
        from transformers import ClapModel, ClapProcessor
        torch.set_num_threads(max(1, (os.cpu_count() or 4) // 2))
        model = ClapModel.from_pretrained(CLAP).eval()
        proc = ClapProcessor.from_pretrained(CLAP)

        def text(t):
            with torch.no_grad():
                e = model.get_text_features(**proc(text=t, return_tensors="pt", padding=True))
            return torch.nn.functional.normalize(e, dim=-1)

        ids = list(cues)
        clap = (torch, model, proc, ids, text([cues[i]["style"] for i in ids]), [text([p, q]) for _, p, q in PAIRS])
    lines = []
    for path in paths:
        name = os.path.basename(path)[:-4]
        cue = name.rsplit("_t", 1)[0]
        m = measure(path)
        warn = []
        loop = cues.get(cue, {}).get("type") == "loop"
        if m["clipped"]:
            warn.append("clipped")
        if m["hole"] >= 1.0:
            warn.append("hole %.1f s" % m["hole"])
        if loop and (m["seam_jump"] > 0.05 or abs(m["end_vs_start_db"]) > 6.0):
            warn.append("seam")
        line = ("%-12s %6.1f s  %6.1f LUFS  peak %5.1f dB  hole %.1f s  seam %.3f / %+.1f dB  onsets %.1f/s"
                % (name, m["seconds"], m["lufs"], m["peak"], m["hole"], m["seam_jump"], m["end_vs_start_db"],
                   m["onsets"]))
        if clap:
            torch, model, proc, ids, cue_emb, pair_emb = clap
            mono, sr = m["mono"], m["sr"]
            if sr != 48000:
                t = np.arange(0, len(mono) / sr, 1.0 / 48000)
                mono, sr = np.interp(t, np.arange(len(mono)) / sr, mono), 48000
            n = int(10 * sr)
            starts = np.linspace(0, max(0, len(mono) - n), 3).astype(int)
            wins = [mono[s:s + n].astype(np.float32) for s in starts]
            with torch.no_grad():
                e = model.get_audio_features(**proc(audios=wins, sampling_rate=sr, return_tensors="pt"))
            e = torch.nn.functional.normalize(torch.nn.functional.normalize(e, dim=-1).mean(0, keepdim=True), dim=-1)
            order = torch.argsort((e @ cue_emb.T)[0], descending=True).tolist()
            probs = ["%s %.0f%%" % (lab, 100 * torch.softmax(100 * (e @ pe.T)[0], 0)[0].item())
                     for (lab, _, _), pe in zip(PAIRS, pair_emb)]
            line += "  nearest %s  %s" % (",".join(ids[i] for i in order[:2]), "  ".join(probs))
        if warn:
            line += "  <- " + ", ".join(warn)
        lines.append(line)
        print(line, flush=True)
    total = sum(os.path.getsize(p) for p in paths)
    lines.append("%d files, %.1f MB" % (len(paths), total / 1e6))
    print(lines[-1])
    os.makedirs(os.path.join(ROOT, "work"), exist_ok=True)
    with open(os.path.join(ROOT, "work", "music_check.txt"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
