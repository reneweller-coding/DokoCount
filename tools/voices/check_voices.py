"""Listens to every take in work/voices with faster-whisper (large-v3-turbo, CPU, int8; no GPU needed) and writes
work/voices/asr.json: per take what was heard, how near it is to the line's text (0..1) and the take's length after
trimming. make_voices.py picks the takes and retries the misheard lines from it.

    G:\\Tools\\PythonSkripts\\TextFromVideo\\venv\\Scripts\\python.exe tools\\voices\\check_voices.py [--all]

Without --all only takes not yet in asr.json are heard. Needs faster_whisper, numpy and scipy (that venv has them).
"""
import argparse
import difflib
import json
import os
import re
import sys
import types
import unicodedata

import numpy as np

try:
    import soundfile as sf
except ImportError:   # the TextFromVideo venv has no soundfile: read the (PCM) takes with scipy instead
    from scipy.io import wavfile

    def _read(path, dtype="float32", **_):
        sr, x = wavfile.read(path)
        if x.dtype.kind in "iu":
            x = x.astype(np.float64) / float(np.iinfo(x.dtype).max)
        return x.astype(dtype), sr

    sf = types.ModuleType("soundfile")
    sf.read = _read
    sys.modules["soundfile"] = sf

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
WORK = os.path.join(ROOT, "work", "voices")
MODEL = "large-v3-turbo"
# Short calls a recogniser writes in more than one way.
SAME = {"reh": "re", "ree": "re", "kontra": "contra", "kontrah": "contra", "zolo": "solo"}
NUMBERS = {"90": "neunzig", "60": "sechzig", "40": "vierzig", "30": "dreissig", "25": "fünfundzwanzig",
           "23": "dreiundzwanzig", "22": "zweiundzwanzig", "21": "einundzwanzig", "20": "zwanzig", "19": "neunzehn",
           "18": "achtzehn", "17": "siebzehn", "15": "fünfzehn", "14": "vierzehn", "13": "dreizehn", "12": "zwölf",
           "11": "elf", "10": "zehn", "9": "neun", "8": "acht", "7": "sieben", "6": "sechs", "5": "fünf", "4": "vier",
           "3": "drei", "2": "zwei"}


def norm(text):
    """Lower case, no punctuation, accents off (umlauts kept), the numbers of the calls as words."""
    t = text.lower().replace("ß", "ss")
    t = "".join(c for c in unicodedata.normalize("NFKD", t.replace("ä", "\0").replace("ö", "\1").replace("ü", "\2"))
                if not unicodedata.combining(c)).replace("\0", "ä").replace("\1", "ö").replace("\2", "ü")
    t = re.sub(r"\d+", lambda m: " %s " % NUMBERS.get(m.group(), m.group()), t)
    t = re.sub(r"[^a-zäöü0-9 ]+", " ", t)
    return " ".join(SAME.get(w, w) for w in t.split())


def similarity(heard, said):
    return difflib.SequenceMatcher(None, norm(heard), norm(said)).ratio()


def trimmed_seconds(x, sr):
    hop = int(0.01 * sr)
    frames = np.array([np.sqrt(np.mean(x[i:i + hop] ** 2) + 1e-12) for i in range(0, max(1, len(x) - hop), hop)])
    loud = np.where(20.0 * np.log10(frames / frames.max()) > -40.0)[0]
    if not len(loud):
        return 0.0
    return ((loud[-1] + 1) * hop + 0.12 * sr - max(0, loud[0] * hop - 0.03 * sr)) / sr


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--all", action="store_true")
    a = ap.parse_args()
    sys.path.insert(0, HERE)
    import make_voices as mv   # only its tables (no model is loaded on import)
    from faster_whisper import WhisperModel

    path = os.path.join(WORK, "asr.json")
    asr = {} if a.all or not os.path.exists(path) else json.load(open(path, encoding="utf-8"))
    model = WhisperModel(MODEL, device="cpu", compute_type="int8", cpu_threads=max(1, (os.cpu_count() or 4) // 2))
    n = 0
    for lang in mv.LANGS:
        for char in mv.CHARS:
            for line, (_, spoken) in mv.lines(char, lang).items():
                for take in mv.takes_of(lang, char, line):
                    key = "%s/%s_%s_%d" % (lang, char, line, take)
                    if key in asr:
                        continue
                    x, sr = sf.read(mv.raw_path(lang, char, line, take), dtype="float32")
                    # Whisper wants 16 kHz; half a second of silence each side keeps it from guessing at the edges.
                    t = np.arange(0, len(x) / sr, 1.0 / 16000)
                    y = np.interp(t, np.arange(len(x)) / sr, x).astype(np.float32)
                    pad = np.zeros(8000, dtype=np.float32)
                    segs, _ = model.transcribe(np.concatenate([pad, y, pad]), language=lang, beam_size=5,
                                               vad_filter=False, condition_on_previous_text=False)
                    heard = " ".join(s.text.strip() for s in segs).strip()
                    asr[key] = {"text": heard, "score": round(similarity(heard, spoken), 3),
                                "seconds": round(trimmed_seconds(x, sr), 2)}
                    n += 1
                    if n % 20 == 0:
                        print(n, flush=True)
                        json.dump(asr, open(path, "w", encoding="utf-8"), indent=1, ensure_ascii=False)
    json.dump(asr, open(path, "w", encoding="utf-8"), indent=1, ensure_ascii=False)
    bad = sorted(k for k, v in asr.items() if v["score"] < mv.GOOD)
    print("heard %d new takes, %d in all, %d below %.2f" % (n, len(asr), len(bad), mv.GOOD))
    for k in bad:
        print("  %-28s %.2f  %r" % (k, asr[k]["score"], asr[k]["text"]))


if __name__ == "__main__":
    main()
