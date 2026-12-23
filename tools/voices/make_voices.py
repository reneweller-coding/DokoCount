"""Speaks the table calls of DokoCount's eight invented players with Qwen3-TTS, locally (G:\\Tools\\VoiceLab), in German
(the language has its own slot in the file names, should another one come later):

    design   each player's voice from a description of his or her character (VoiceDesign 1.7B, German reference
             sentence), a few candidates, the one nearest the middle of the player's pitch range kept
             -> tools/voices/ref/<char>.flac and .txt (kept: everything after is cloned from it, so the voice stays)
    speak    every line cloned from that reference (Base 1.7B), TAKES takes each
             -> work/voices/<lang>/<char>_<line>_<take>.wav
    check    (tools/voices/check_voices.py, faster-whisper on the CPU) writes work/voices/asr.json: what was heard
    retry    lines whose best take was not understood get RETRY_TAKES more takes (new seeds)
    encode   the best take (heard right, short enough), trimmed, levelled, OGG Vorbis mono
             -> assets/voices/<char>_<lang>_<line>.ogg and assets/voices/voices.json (texts and lengths)

    set PYTHONNOUSERSITE=1
    python G:\\Tools\\Games\\gpu_card.py run --label "DokoCount [Stimmen]" --below-normal --
        G:\\Tools\\VoiceLab\\env-qwen\\python.exe tools\\voices\\make_voices.py [--only greta anton] [--force]
    G:\\Tools\\PythonSkripts\\TextFromVideo\\venv\\Scripts\\python.exe tools\\voices\\check_voices.py
    ... make_voices.py --retry          (GPU again, only lines that were misheard)
    G:\\Tools\\VoiceLab\\env-qwen\\python.exe tools\\voices\\make_voices.py --encode-only

Seeds are fixed (SEED, the player and the take), so a run makes the same takes again.
"""
import argparse
import json
import os
import sys
import zlib

import numpy as np
import soundfile as sf

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools", "music"))
import make_music  # noqa: E402  (loudness and encoding)

MODELS = r"G:\Tools\VoiceLab\models"
REFS = os.path.join(ROOT, "tools", "voices", "ref")
WORK = os.path.join(ROOT, "work", "voices")
OUT = os.path.join(ROOT, "assets", "voices")
LANGS = {"de": "German"}
SEED = 2611
CANDIDATES = 6         # voice design candidates per player
TAKES = 3              # takes per line
RETRY_TAKES = 4
GOOD = 0.8             # heard-text similarity that counts as understood
VOICE_LUFS = -18.0     # over the music (-22 .. -23.5), like the card sounds
PEAK_DB = -1.5
QUALITY = 3            # mono 24 kHz

# The calls of the game. Per line: (written, spoken); the spoken form writes numbers out. The line ids are English
# for the file names only.
CALLS = {
    "de": {
        "re": ("Re!", "Re!"),
        "kontra": ("Kontra!", "Kontra!"),
        "no90": ("Keine 90!", "Keine Neunzig!"),
        "no60": ("Keine 60!", "Keine Sechzig!"),
        "no30": ("Keine 30!", "Keine Dreißig!"),
        "black": ("Schwarz!", "Schwarz!"),
        "wedding": ("Hochzeit!", "Hochzeit!"),
        "solo": ("Solo!", "Solo!"),
        "pigs": ("Schweine!", "Schweine!"),
        "poverty": ("Armut!", "Armut!"),
        "take": ("Ich nehme mit.", "Ich nehme mit."),
        "hyper": ("Hyperschweine!", "Hyperschweine!"),
    },
}
ADDED = {"poverty", "take", "hyper"}   # the calls of the house rules of 1.5, spoken along with --talk

# The players (all invented). describe: the voice design prompt; pitch: the range the kept voice should sit in (Hz);
# ref: the German sentence the design speaks; cheer/grumble: their table remarks when their party wins/loses.
CHARS = {
    "greta": {
        "trait": "sagt gern an",
        "describe": "A woman in her early forties with a bright, lively mezzo-soprano voice, confident and outgoing, "
                    "speaking at a quick, cheerful pace with a smile in her voice, clear diction.",
        "pitch": (170.0, 260.0),
        "ref": "So, Leute, aufgepasst! Ich sage Re, und keine Neunzig obendrauf. Das wird ein schönes Spiel!",
        "cheer": {"de": "Hab ich doch gesagt!"},
        "grumble": {"de": "Na, das war nichts."},
    },
    "anton": {
        "trait": "vorsichtig",
        "describe": "A calm man in his early seventies with a low, soft, slightly husky baritone voice, unhurried, "
                    "careful and kind, speaking slowly and thoughtfully.",
        "pitch": (85.0, 140.0),
        "ref": "Na, nun mal langsam. Ich schaue mir das erst in Ruhe an, und dann spiele ich meine Karte.",
        "cheer": {"de": "Schön ruhig gewonnen."},
        "grumble": {"de": "Hm, schade."},
    },
    "ilse": {
        "trait": "zieht gern Trumpf",
        "describe": "A brisk woman in her late fifties with a low, slightly husky alto voice, energetic, decisive and "
                    "practical, speaking quickly in short punchy phrases in a low register.",
        "pitch": (160.0, 250.0),
        "ref": "Zack, Trumpf! Und gleich noch einen hinterher. Wer hat noch was? Weiter geht's!",
        "cheer": {"de": "Trumpf gewinnt!"},
        "grumble": {"de": "Zu wenig Trumpf!"},
    },
    "bruno": {
        "trait": "spielt gern Solo",
        "describe": "A heavy-set man in his late fifties with a very deep, low, resonant bass voice, loud and hearty, "
                    "jovial and warm, speaking with gusto in a low register.",
        "pitch": (80.0, 140.0),
        "ref": "Na, meine Herrschaften, dann wollen wir mal. Das wird ein Solo, und das Spiel gehört mir.",
        "cheer": {"de": "Ha! Wunderbar!"},
        "grumble": {"de": "Na, so was!"},
    },
    "frieda": {
        "trait": "nach Lehrbuch",
        "describe": "A friendly woman in her late thirties with a clear, warm, precise soprano voice, like a patient "
                    "teacher, careful articulation, even pace, encouraging.",
        "pitch": (180.0, 270.0),
        "ref": "Also, ganz genau gezählt: einundsechzig Augen gewinnen. Das merken wir uns, ja?",
        "cheer": {"de": "Genau nach Plan."},
        "grumble": {"de": "Das üben wir noch."},
    },
    "konrad": {
        "trait": "vorsichtig, zieht Trumpf",
        "describe": "A dry, gruff man in his late sixties with a gravelly, low, rough voice, terse and laconic, "
                    "speaking flatly with dry understatement.",
        "pitch": (80.0, 130.0),
        "ref": "Hm. Trumpf. Noch einer. Und jetzt redet nicht so viel, spielt lieber.",
        "cheer": {"de": "Na also."},
        "grumble": {"de": "Tja, Pech gehabt."},
    },
    "wilma": {
        "trait": "wagt Ansagen und Soli",
        "describe": "A bold, cheeky woman in her mid forties with a warm, slightly throaty voice that often breaks "
                    "into laughter, daring, playful and loud, speaking with relish.",
        "pitch": (160.0, 240.0),
        "ref": "Haha, ich wag's einfach! Kontra, und keine Sechzig. Wer nichts riskiert, gewinnt auch nichts!",
        "cheer": {"de": "Ha! Gewagt, gewonnen!"},
        "grumble": {"de": "Na, nächstes Mal!"},
    },
    "henning": {
        "trait": "selten Solo",
        "describe": "A shy young man in his early twenties with a soft, light tenor voice, quiet, gentle and a little "
                    "hesitant, speaking softly.",
        "pitch": (105.0, 170.0),
        "ref": "Oh, äh, bin ich dran? Ich, ich glaube, ich spiele einfach mal die hier.",
        "cheer": {"de": "Oh, das ging ja gut."},
        "grumble": {"de": "Oh, tut mir leid."},
    },
}
REMARKS = ("cheer", "grumble")
# The talk of the lesson „Am lauten Tisch“ (A11), per player p1..p3 harmless, n1..n3 with numbers, q1, q2 questions; the
# same words as talk.<player>.<line> in assets/text/de.txt.
TALK = json.load(open(os.path.join(ROOT, "tools", "voices", "talk.json"), encoding="utf-8"))
LIMIT = {"call": 1.3, "remark": 1.6, "talk": 4.5}   # seconds after trimming; a longer take only when nothing shorter is understood


def lines(char, lang):
    """{line: (written, spoken)} of one player in one language."""
    out = dict(CALLS[lang])
    for r in REMARKS:
        out[r] = (CHARS[char][r][lang], CHARS[char][r][lang])
    if lang == "de":
        out.update({l: (t, t) for l, t in TALK[char].items()})
    return out


def limit_of(char, line):
    """The longest a line of this kind may last, in seconds."""
    return LIMIT["remark" if line in REMARKS else "talk" if line in TALK[char] else "call"]


def seed_of(char, lang, take):
    return (SEED + zlib.crc32(("%s/%s" % (char, lang)).encode()) + 1009 * take) % (2**31 - 1)


def below_normal():
    if os.name == "nt":
        import ctypes
        ctypes.windll.kernel32.SetPriorityClass(ctypes.windll.kernel32.GetCurrentProcess(), 0x00004000)


def pitch(wav, sr):
    import librosa
    x = librosa.resample(np.asarray(wav, dtype=np.float32), orig_sr=sr, target_sr=16000)
    f0, _, _ = librosa.pyin(x, fmin=60, fmax=500, sr=16000, frame_length=1024)
    return float(np.nanmedian(f0)) if np.any(np.isfinite(f0)) else 1.0


def design(chars):
    need = [c for c in chars if not os.path.exists(os.path.join(REFS, "%s.flac" % c))]
    if not need:
        return
    import torch
    from qwen_tts import Qwen3TTSModel
    model = Qwen3TTSModel.from_pretrained(os.path.join(MODELS, "Qwen3-TTS-12Hz-1.7B-VoiceDesign"), device_map="cuda:0",
                                          dtype=torch.bfloat16, attn_implementation="sdpa")
    os.makedirs(REFS, exist_ok=True)
    for char in need:
        c = CHARS[char]
        seed = SEED + zlib.crc32(char.encode()) % 100000
        torch.manual_seed(seed)
        wavs, sr = model.generate_voice_design(text=[c["ref"]] * CANDIDATES, instruct=[c["describe"]] * CANDIDATES,
                                               language=["German"] * CANDIDATES)
        lo, hi = c["pitch"]
        fit = len(c["ref"]) / 22.0
        heard = [(pitch(w, sr), len(w) / sr, i, w) for i, w in enumerate(wavs)]
        sane = [h for h in heard if 0.5 * fit <= h[1] <= 2.0 * fit] or heard
        f0, secs, pick, wav = min(sane, key=lambda h: abs(np.log(h[0] / np.sqrt(lo * hi))))
        if not lo <= f0 <= hi:
            print("  WARNING %s: no candidate in %.0f-%.0f Hz" % (char, lo, hi), flush=True)
        print("  %-8s f0 %s Hz, kept #%d (%.0f Hz, %.1f s)" % (char, " ".join("%.0f" % h[0] for h in heard), pick, f0,
                                                               secs), flush=True)
        sf.write(os.path.join(REFS, "%s.flac" % char), wav, sr)
        with open(os.path.join(REFS, "%s.txt" % char), "w", encoding="utf-8") as f:
            f.write(c["ref"] + "\n")
        with open(os.path.join(REFS, "%s.json" % char), "w", encoding="utf-8") as f:
            json.dump({"seed": seed, "candidates": CANDIDATES, "kept": pick, "f0": round(f0, 1),
                       "f0_all": [round(h[0], 1) for h in heard]}, f, indent=1)
    del model
    torch.cuda.empty_cache()


def raw_path(lang, char, line, take):
    return os.path.join(WORK, lang, "%s_%s_%d.wav" % (char, line, take))


def speak(chars, langs, takes, only_lines=None, force=False):
    """takes: the take numbers to make; only_lines: {(char, lang): {line, ...}} or None for all."""
    todo = []
    for char in chars:
        for lang in langs:
            os.makedirs(os.path.join(WORK, lang), exist_ok=True)
            want = [l for l in lines(char, lang) if only_lines is None or l in only_lines.get((char, lang), ())]
            for take in takes:
                batch = [l for l in want if force or not os.path.exists(raw_path(lang, char, l, take))]
                if batch:
                    todo.append((char, lang, take, batch))
    if not todo:
        return
    import torch
    from qwen_tts import Qwen3TTSModel
    model = Qwen3TTSModel.from_pretrained(os.path.join(MODELS, "Qwen3-TTS-12Hz-1.7B-Base"), device_map="cuda:0",
                                          dtype=torch.bfloat16, attn_implementation="sdpa")
    prompts = {}
    for n, (char, lang, take, batch) in enumerate(todo):
        if char not in prompts:
            ref = os.path.join(REFS, "%s.flac" % char)
            prompts[char] = model.create_voice_clone_prompt(
                ref_audio=ref, ref_text=open(ref[:-5] + ".txt", encoding="utf-8").read().strip())
        said = [lines(char, lang)[l][1] for l in batch]
        torch.manual_seed(seed_of(char, lang, take))
        wavs, sr = model.generate_voice_clone(text=said, language=[LANGS[lang]] * len(said),
                                              voice_clone_prompt=prompts[char] * len(said), max_new_tokens=80)
        for l, wav in zip(batch, wavs):
            sf.write(raw_path(lang, char, l, take), wav, sr)
        print("%d/%d  %s %s take %d" % (n + 1, len(todo), char, lang, take), flush=True)
    del model
    torch.cuda.empty_cache()


def trim(x, sr):
    """Cuts the silence before and after (40 dB under the loudest 10 ms), keeps 30 ms before and 120 ms after."""
    hop = int(0.01 * sr)
    frames = np.array([np.sqrt(np.mean(x[i:i + hop] ** 2) + 1e-12) for i in range(0, max(1, len(x) - hop), hop)])
    loud = np.where(20.0 * np.log10(frames / frames.max()) > -40.0)[0]
    if not len(loud):
        return x
    y = x[max(0, loud[0] * hop - int(0.03 * sr)):min(len(x), (loud[-1] + 1) * hop + int(0.12 * sr))].copy()
    k = int(0.01 * sr)
    y[:k] *= np.linspace(0.0, 1.0, k)
    y[-k:] *= np.linspace(1.0, 0.0, k)
    return y


def limit(x, sr, ceiling):
    from scipy.ndimage import maximum_filter1d, minimum_filter1d, uniform_filter1d
    w = int(0.02 * sr) | 1
    gain = np.minimum(1.0, 10.0 ** (ceiling / 20.0) / np.maximum(maximum_filter1d(np.abs(x), size=w), 1e-9))
    return x * uniform_filter1d(minimum_filter1d(gain, size=w), size=w)


def load_asr():
    path = os.path.join(WORK, "asr.json")
    return json.load(open(path, encoding="utf-8")) if os.path.exists(path) else {}


def takes_of(lang, char, line):
    d = os.path.join(WORK, lang)
    if not os.path.isdir(d):
        return []
    pre = "%s_%s_" % (char, line)
    return sorted(int(f[len(pre):-4]) for f in os.listdir(d) if f.startswith(pre) and f[len(pre):-4].isdigit())


def choose(lang, char, line, asr):
    """The best take: understood (similarity), then within the length limit, then the shorter. Returns (take, score,
    seconds) or None."""
    limit_s = limit_of(char, line)
    best = None
    for take in takes_of(lang, char, line):
        key = "%s/%s_%s_%d" % (lang, char, line, take)
        h = asr.get(key, {})
        score = h.get("score", 0.0)
        secs = h.get("seconds")
        if secs is None:
            x, sr = sf.read(raw_path(lang, char, line, take))
            secs = len(trim(x, sr)) / sr
        rank = (min(score, GOOD) >= GOOD, secs <= limit_s, score, -secs)
        if best is None or rank > best[0]:
            best = (rank, take, score, secs)
    return None if best is None else best[1:]


def misheard(chars, langs):
    asr = load_asr()
    out = {}
    for char in chars:
        for lang in langs:
            for line in lines(char, lang):
                pick = choose(lang, char, line, asr)
                limit_s = limit_of(char, line)
                if pick is None or pick[1] < GOOD or pick[2] > limit_s:
                    out.setdefault((char, lang), set()).add(line)
    return out


def encode(chars, langs):
    asr = load_asr()
    os.makedirs(OUT, exist_ok=True)
    # Lines without takes in work/voices keep their file and their entry (the takes are not in git).
    old = os.path.join(OUT, "voices.json")
    index = json.load(open(old, encoding="utf-8")) if os.path.exists(old) else {}
    total, weak = 0, []
    for char in chars:
        for lang in langs:
            for line, (written, spoken) in lines(char, lang).items():
                pick = choose(lang, char, line, asr)
                if pick is None:
                    continue
                take, score, _ = pick
                x, sr = sf.read(raw_path(lang, char, line, take), dtype="float64")
                x = trim(x, sr)
                for _ in range(2):
                    x = limit(x * 10.0 ** (min(18.0, VOICE_LUFS - make_music.lufs(x[:, None], sr)) / 20.0), sr,
                              PEAK_DB)
                name = "%s_%s_%s.ogg" % (char, lang, line)
                make_music.encode(x.astype(np.float32), sr, os.path.join(OUT, name), QUALITY)
                total += os.path.getsize(os.path.join(OUT, name))
                index.setdefault(char, {}).setdefault(lang, {})[line] = {
                    "file": name, "text": written, "seconds": round(len(x) / sr, 2), "take": take,
                    "seed": seed_of(char, lang, take), "heard": asr.get("%s/%s_%s_%d" % (lang, char, line, take),
                                                                         {}).get("text", "")}
                if score < GOOD:
                    weak.append("%s %s %s (%.2f)" % (char, lang, line, score))
    with open(os.path.join(OUT, "voices.json"), "w", encoding="utf-8", newline="\n") as f:
        json.dump(index, f, indent=1, ensure_ascii=False)
        f.write("\n")
    print("voices: %d files, %.2f MB" % (sum(len(l) for c in index.values() for l in c.values()), total / 1e6))
    if weak:
        print("not understood: " + ", ".join(weak))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", nargs="*", default=[], help="only these players")
    ap.add_argument("--lang", nargs="*", default=list(LANGS))
    ap.add_argument("--force", action="store_true", help="speak the takes again")
    ap.add_argument("--retry", action="store_true", help="more takes for the lines asr.json found misheard")
    ap.add_argument("--encode-only", action="store_true")
    ap.add_argument("--talk", action="store_true", help="only the talk of the lesson A11 and the calls added in 1.5")
    a = ap.parse_args()
    chars = a.only or list(CHARS)
    below_normal()
    if a.encode_only:
        encode(chars, a.lang)
        return
    design(chars)
    if a.retry:
        bad = misheard(chars, a.lang)
        if a.talk:
            bad = {k: v & (set(TALK[k[0]]) | ADDED) for k, v in bad.items() if v & (set(TALK[k[0]]) | ADDED)}
        print("retry: %d lines" % sum(len(v) for v in bad.values()))
        have = max([0] + [t for c in chars for l in a.lang for ln in lines(c, l) for t in takes_of(l, c, ln)])
        speak(chars, a.lang, range(have + 1, have + 1 + RETRY_TAKES), bad)
    else:
        only = {(c, "de"): set(TALK[c]) | ADDED for c in chars} if a.talk else None
        speak(chars, a.lang, range(1, TAKES + 1), only, a.force)


if __name__ == "__main__":
    main()
