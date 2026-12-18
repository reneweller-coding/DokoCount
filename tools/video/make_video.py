#!/usr/bin/env python3
"""Makes DokoCount's YouTube videos: the trailer, the gameplay video, their thumbnails and the text for the upload.

    python tools/video/make_video.py all                 # everything into work/video
    python tools/video/make_video.py trailer             # trailer.mp4, thumb_trailer.jpg
    python tools/video/make_video.py gameplay            # gameplay.mp4, thumb_gameplay.jpg
    python tools/video/make_video.py trailer --clip table --rerecord   # one clip again
    python tools/video/make_video.py list                # the clips

How it works (docs/PLAN.md, section 13): the app records itself. `DokoCount --record <dir> --seconds N --fps 30`
runs the autoplay in a hidden window on a fixed time step (the app's clock advances exactly 1/fps per frame, with the
pace of a calm player) and writes every frame as a PNG; the sound is not played but logged with its time in
events.log. This script runs the app once per clip, encodes the frames (x264, with a caption and fades), mixes the
sound track offline from the music, the voices and the synthesized effects (mix_audio.py), and joins it all with
ffmpeg (H.264, yuv420p, AAC). Nothing is uploaded; youtube.json holds the text for it.

Needs ffmpeg on the PATH, Python with numpy, scipy and Pillow, and a built bin/msvc/DokoCount.exe.
Everything goes under work/video (not in the repository). The progress file the clips are recorded with is a copy
of work/video/profile_base.json (made once by a fast autoplay through the first lessons), so that the user's own
progress is never touched.
"""
import argparse
import json
import shutil
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import art  # noqa: E402
import mix_audio  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
ASSETS = ROOT / "assets"
OUT = ROOT / "work" / "video"
EXE = ROOT / "bin" / "msvc" / ("DokoCount.exe" if sys.platform == "win32" else "DokoCount")
FPS = 30
SIZE = (1920, 1080)

# The clips: one run of the app each. `args` are the command line; `seconds` the longest the clip may last;
# `choices` are settings put into the progress file the clip is recorded with.
CLIPS = {
    "title": dict(args=["--screen", "title"], seconds=8, needs="title"),
    "home": dict(args=["--screen", "holdhome"], seconds=6),
    "count": dict(args=["--lesson", "A1"], seconds=26),
    "table": dict(args=["--screen", "free"], seconds=28, choices={"free.ask": "often"}),
    "solo": dict(args=["--screen", "free", "--from", "game:2"], seconds=30, choices={"free.ask": "often"}),
    "ask": dict(args=["--screen", "free", "--from", "ask"], seconds=14, choices={"free.ask": "often"}),
    "tip": dict(args=["--screen", "freetip", "--from", "tip"], seconds=16),
    "aids": dict(args=["--screen", "freeaids"], seconds=24),
    "review": dict(args=["--screen", "freepractice", "--from", "review"], seconds=34),
    # the Kladde scrolled to its end: the medals (since 1.4 the Kladde is a page of the home screen that scrolls)
    "kladde": dict(args=["--screen", "kladdeend"], seconds=7),
    # the gameplay video: a whole game played the way a beginner would (so that the review has something to say),
    # its result, the review of the first mistake; then two lessons
    "game": dict(args=["--screen", "freestelle", "--until", "detail:12"], seconds=480, choices={"free.ask": "often"}),
    "lesson1": dict(args=["--lesson", "A1"], seconds=44),
    "lesson2": dict(args=["--lesson", "A3"], seconds=150),
}

# A plan: the clips of a video in order. `caption` is burned in at the start of the clip (position `where`),
# `skip` leaves out the first seconds, `take` cuts the clip short.
# Since 1.4 the screens fill the 16:9 frame; the captions sit in the strip the app keeps for its hint line at the
# foot (art.caption), so they cover nothing of the game.
TRAILER = [
    dict(clip="title", fade_in=0.8, optional=True),
    dict(clip="home", take=3, caption="Weiter lernen: immer der nächste Schritt"),
    dict(clip="count", skip=1.0, take=8, caption="Augen zählen lernen"),
    dict(clip="table", skip=3.5, take=11, caption="Am Tisch mit drei Figuren"),
    dict(clip="solo", skip=3.0, take=11, caption="Gegner mit Charakter"),
    dict(clip="ask", take=8, caption="Mitzählen mitten im Spiel"),
    dict(clip="aids", skip=6, take=6, caption="Spickzettel"),
    dict(clip="tip", take=8, caption="Tipp mit Begründung"),
    dict(clip="game", at="result", offset=-0.5, take=7, caption="Ergebnis in Spielpunkten"),
    dict(clip="review", skip=4, take=11, caption="Auswertung jedes Zugs"),
    dict(clip="kladde", take=4, caption="Medaillen sammeln"),
    dict(clip="endcard", length=5, fade_out=1.2),
]
GAMEPLAY = [
    dict(clip="home", take=4, fade_in=0.8),
    dict(clip="game"),
    dict(clip="lesson1"),
    dict(clip="lesson2", fade_out=1.5),
]
# The trailer's music is chosen by hand: the menu piece first, the table piece from the first game on, then the
# other menu take. (None: from the start.)
TRAILER_MUSIC = [(None, "music/menu_t1.ogg", 0.0), ("table", "music/table_t1.ogg", 6.0),
                 ("review", "music/menu_t2.ogg", 20.0)]


def run(cmd, **kw):
    kw.setdefault("check", True)
    return subprocess.run([str(c) for c in cmd], **kw)


def ffmpeg(*args):
    run(["ffmpeg", "-y", "-v", "error", *args])


# --- recording ---------------------------------------------------------------------------------------------------

def base_profile():
    """The progress file the clips start from: a copy of work/video/profile_base.json (made when missing)."""
    path = OUT / "profile_base.json"
    if not path.exists():
        print("making the base profile: a fast autoplay through the first lessons (4 minutes at most) ...")
        tmp = OUT / "profile_make.json"
        tmp.unlink(missing_ok=True)
        proc = subprocess.Popen([str(EXE), "--mute", "--autoplay", "--profile", str(tmp)],
                                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                                creationflags=getattr(subprocess, "BELOW_NORMAL_PRIORITY_CLASS", 0))
        try:
            proc.wait(timeout=240)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait()
        shutil.copy(tmp, path)
    return path


def wanted(name):
    """Whether an optional clip can be made here (its assets exist: the title screen comes from another branch)."""
    need = CLIPS[name].get("needs")
    return need is None or (ASSETS / need).exists()


def record_clip(name, force=False):
    """Runs the app for a clip (unless it is recorded already); returns its frames folder."""
    spec = CLIPS[name]
    frames = OUT / "frames" / name
    log = frames / "events.log"
    if not force and log.exists() and "record: frames" in log.read_text(encoding="utf-8", errors="replace"):
        return frames
    shutil.rmtree(frames, ignore_errors=True)
    runs = OUT / "runs" / name
    shutil.rmtree(runs, ignore_errors=True)
    runs.mkdir(parents=True)
    profile = json.loads(base_profile().read_text(encoding="utf-8"))
    profile.setdefault("choices", {}).update(spec.get("choices", {}))
    (runs / "profile.json").write_text(json.dumps(profile, indent=1), encoding="utf-8")
    args = spec["args"]
    cmd = [EXE, "--mute", "--profile", runs / "profile.json", "--record", frames, "--seconds", spec["seconds"],
           "--fps", FPS, "--size", f"{SIZE[0]}x{SIZE[1]}", *args]
    print(f"  recording {name}: {' '.join(str(c) for c in args)} ({spec['seconds']} s at most)")
    t0 = time.time()
    proc = subprocess.Popen([str(c) for c in cmd], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                            creationflags=getattr(subprocess, "BELOW_NORMAL_PRIORITY_CLASS", 0))
    try:
        proc.wait(timeout=60 + spec["seconds"] * FPS)  # roughly 1 s of wall time per 30 frames at the very most
    except subprocess.TimeoutExpired:
        proc.kill()
        proc.wait()
        raise SystemExit(f"the app did not finish the clip {name} in time")
    n = len(list(frames.glob("frame_*.png")))
    print(f"    {n} frames ({n / FPS:.1f} s) in {time.time() - t0:.0f} s")
    if n == 0:
        raise SystemExit(f"clip {name}: no frames (did the app reach its place? see {log})")
    return frames


# --- encoding ----------------------------------------------------------------------------------------------------

def encode_clip(entry, index, frames, workdir):
    """Encodes one plan entry to an mp4 (captions and fades burned in). Returns (path, seconds, events)."""
    name = entry["clip"]
    out = workdir / f"{index:02d}_{name}.mp4"
    fade_in, fade_out = entry.get("fade_in", 0.35), entry.get("fade_out", 0.35)
    if name == "endcard":
        art.end_card(ASSETS, workdir / "endcard.png", SIZE)
        length = entry["length"]
        ffmpeg("-loop", "1", "-framerate", FPS, "-t", length, "-i", workdir / "endcard.png",
               "-vf", f"fade=t=in:st=0:d=0.8,fade=t=out:st={length - fade_out}:d={fade_out},format=yuv420p",
               "-c:v", "libx264", "-preset", "medium", "-crf", 17, "-r", FPS, out)
        return out, length, []
    events, total, _ = mix_audio.parse_events(frames / "events.log")
    skip = entry.get("skip", 0.0)
    if "at" in entry:  # from a place the app noted in the log, so many seconds before it
        skip = max(0.0, marks(frames)[entry["at"]] + entry.get("offset", 0.0))
    frames_in = len(list(frames.glob("frame_*.png")))
    first = int(skip * FPS) + 1
    count = frames_in - first + 1
    if "take" in entry:
        count = min(count, int(entry["take"] * FPS))
    length = count / FPS
    # The events shift with the cut: what came before is dropped, the last cue before it stays at 0.
    kept, carried = [], None
    for e in events:
        t = e["t"] - skip
        if t < 0:
            if e["kind"] == "cue":
                carried = dict(e, t=0.0)
            continue
        if t < length:
            kept.append(dict(e, t=t))
    if carried and not any(e["kind"] == "cue" and e["t"] < 0.5 for e in kept):
        kept.insert(0, carried)
    inputs = ["-framerate", FPS, "-start_number", first, "-i", frames / "frame_%06d.png"]
    chain = "[0:v]"
    graph = ""
    if "caption" in entry:
        cap = workdir / f"caption_{index:02d}.png"
        art.caption(ASSETS, entry["caption"], cap, SIZE, entry.get("where", "bottom"))
        cs, ce = 0.6, min(4.6, length - 0.5)
        inputs += ["-loop", "1", "-framerate", FPS, "-t", length, "-i", cap]
        graph = (f"[1:v]format=rgba,fade=t=in:st={cs}:d=0.5:alpha=1,fade=t=out:st={ce - 0.5}:d=0.5:alpha=1[c];"
                 f"[0:v][c]overlay=0:0:eof_action=pass[o];")
        chain = "[o]"
    graph += (f"{chain}fade=t=in:st=0:d={fade_in},fade=t=out:st={length - fade_out}:d={fade_out},format=yuv420p[v]")
    ffmpeg(*inputs, "-frames:v", count, "-filter_complex", graph, "-map", "[v]",
           "-c:v", "libx264", "-preset", "medium", "-crf", 17, "-r", FPS, out)
    return out, length, kept


def build(title, plan, music_plan_spec, workdir, force=False, only=None):
    """Records what is missing, encodes the plan, mixes the sound and joins it. Returns the path of the mp4."""
    workdir.mkdir(parents=True, exist_ok=True)
    plan = [e for e in plan if not (e.get("optional") and not wanted(e["clip"]))]
    for entry in plan:
        if entry["clip"] != "endcard" and (only is None or entry["clip"] in only):
            record_clip(entry["clip"], force=force and only is not None)
    print(f"encoding {title} ...")
    parts, clips, t = [], [], 0.0
    names = {}
    for i, entry in enumerate(plan):
        frames = OUT / "frames" / entry["clip"]
        out, length, events = encode_clip(entry, i, frames, workdir)
        parts.append(out)
        clips.append({"start": t, "length": length, "events": events, "clip": entry["clip"]})
        names.setdefault(entry["clip"], t)
        t += length
    music_plan = None
    if music_plan_spec:
        music_plan = [(0.0 if c is None else names[c], f, skip) for c, f, skip in music_plan_spec
                      if c is None or c in names]
    print(f"mixing the sound of {title} ({t:.1f} s) ...")
    wav = workdir / "mix.wav"
    mix_audio.mix(clips, music_plan, ASSETS, wav)
    # Evened out to YouTube's loudness (about -14 LUFS integrated; -16 is the safe side for a quiet game).
    listing = workdir / "parts.txt"
    listing.write_text("".join(f"file '{p.as_posix()}'\n" for p in parts), encoding="utf-8")
    final = OUT / f"{title}.mp4"
    ffmpeg("-f", "concat", "-safe", "0", "-i", listing, "-i", wav,
           "-af", "loudnorm=I=-16:TP=-1.5:LRA=11", "-c:v", "copy", "-c:a", "aac", "-b:a", "192k",
           "-ar", 48000, "-movflags", "+faststart", "-shortest", final)
    (workdir / "clips.json").write_text(json.dumps([{k: c[k] for k in ("clip", "start", "length")} for c in clips],
                                                   indent=1), encoding="utf-8")
    return final


# --- thumbnails and text -----------------------------------------------------------------------------------------

def still(video, at, out):
    ffmpeg("-ss", at, "-i", video, "-frames:v", 1, out)


def marks(frames):
    """The places the app noted in a clip's log ('record: mark result 123.4'), in seconds from the first kept frame."""
    start, found = 0.0, {}
    for line in (frames / "events.log").read_text(encoding="utf-8", errors="replace").splitlines():
        if line.startswith("record: start"):
            start = float(line.split()[2])
        elif line.startswith("record: mark"):
            _, _, name, t = line.split()
            found.setdefault(name, float(t) - start)
    return found


def thumbs():
    """Two thumbnails of 1280x720 from recorded frames, the name very large.

    The trailer's shows the table at a bubble of Ilse's solo (the middle of the landscape table, all three figures);
    the gameplay video's the result without its buttons (the eyes, the score and the list). They are cut from the PNG
    frames themselves (no captions, no fades), so the frames must still be there.
    """
    solo = OUT / "frames" / "solo" / f"frame_{int(5.6 * FPS):06d}.png"
    result = marks(OUT / "frames" / "game")["result"]
    game = OUT / "frames" / "game" / f"frame_{int((result + 2.5) * FPS):06d}.png"
    for f in (solo, game):
        if not f.exists():
            raise SystemExit(f"{f} is missing: record the clips again (the frames are deleted unless --keep-frames)")
    art.thumbnail(ASSETS, solo, OUT / "thumb_trailer.jpg", "Doppelkopf zählen lernen", crop=(360, 20, 1560, 695))
    art.thumbnail(ASSETS, game, OUT / "thumb_gameplay.jpg", "Ein ganzes Spiel mitzählen", crop=(0, 0, 1480, 832))


YOUTUBE = {
    "note": "Vorschlag für DokoCount 1.4.0, nichts davon ist hochgeladen.",
    "category": "Gaming",
    "language": "de",
    "videos": {},
}

DESCRIPTION_COMMON = """DokoCount bringt dir bei, beim Doppelkopf mitzuzählen: erst die Augen, dann die Karten, dann wer mit wem spielt und was dein Blatt wert ist. Jede Stufe ist kurz und wird erst schwerer, wenn das Vorige sitzt. Keine Uhr, keine Leben, keine Strafen.

Was drin steckt:
• 52 Lektionen in sechs Lehrgängen: vom Kartenwert über Stichbilder und „Mein Stapel“ bis zum Mitzählen am vollen Tisch, dazu Partner finden, Blatt einschätzen und Spielführung
• „Weiter lernen“ auf der Startseite sagt, was als Nächstes dran ist
• Freies Spiel gegen acht Mitspieler mit eigenem Charakter und eigener Stimme (Greta, Anton, Ilse, Bruno, Frieda, Konrad, Wilma, Henning), in fünf Spielstärken
• Zählfragen mitten im Spiel, ein Tipp mit Begründung und ein Spickzettel
• Auswertung jedes Zugs mit „Von hier neu spielen“
• Kladde, Statistik und Medaillen
• Hausregeln (ohne Neunen, zweite Dulle sticht die erste, Schweine verdeckt) und die Turnierspielregeln des DDV zum Umschalten

Für Windows, Linux (auch Steam Deck) und Android: im Querformat am PC und auf dem Deck, im Hochformat am Telefon, ganz mit Touch, mit Maus und Tastatur oder mit dem Gamepad bedienbar.

Download:
• GitHub (Releases): https://github.com/reneweller-coding/DokoCount/releases
• itch.io: https://reneweller-coding.itch.io/dokocount

Alle Figuren sind erfunden.

Musik: lokal erzeugt mit ACE-Step 1.5. Stimmen: lokal erzeugt mit Qwen3-TTS (acht erfundene Stimmen, keine geklonte reale Person). Das Spiel selbst steht unter der AGPL-3.0.
„DokoCount“ ist ein Arbeitstitel."""

TAGS = ["Doppelkopf", "DokoCount", "Doppelkopf lernen", "Kartenspiel", "Karten zählen", "Doppelkopf Strategie",
        "Lernspiel", "Indie Game", "Steam Deck", "Android Spiel", "Windows Spiel", "Linux Spiel", "Gameplay deutsch",
        "Denksport", "Gedächtnistraining"]


def write_youtube(trailer_len, gameplay_len, gameplay_chapters):
    def stamp(s):
        return f"{int(s) // 60}:{int(s) % 60:02d}"

    chap = "\n".join(f"{stamp(t)} {name}" for t, name in gameplay_chapters)
    data = dict(YOUTUBE)
    data["videos"] = {
        "trailer": {
            "file": "trailer.mp4", "thumbnail": "thumb_trailer.jpg", "duration_seconds": round(trailer_len, 1),
            "title": "DokoCount – Doppelkopf zählen lernen (Trailer)",
            "description": "Trailer zu DokoCount, dem Lerntrainer für Doppelkopf.\n\n" + DESCRIPTION_COMMON,
            "tags": TAGS, "category": "Gaming", "language": "de",
        },
        "gameplay": {
            "file": "gameplay.mp4", "thumbnail": "thumb_gameplay.jpg", "duration_seconds": round(gameplay_len, 1),
            "title": "DokoCount – ein ganzes Doppelkopf-Spiel mit Mitzählen, Auswertung und Lektion (Gameplay)",
            "description": ("Ein ganzes freies Spiel in DokoCount, in ruhigem Tempo: Austeilen, die Mitspieler mit "
                            "ihren Ansagen, Zählfragen zwischendurch, das Ergebnis, die Auswertung der eigenen Züge "
                            "und danach eine Lektion zum Mitzählen.\n\nKapitel:\n" + chap + "\n\n" + DESCRIPTION_COMMON),
            "tags": TAGS, "category": "Gaming", "language": "de",
        },
    }
    (OUT / "youtube.json").write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("what", choices=["all", "trailer", "gameplay", "thumbs", "list"])
    ap.add_argument("--clip", action="append", help="only these clips are (re)recorded; others are used as they are")
    ap.add_argument("--rerecord", action="store_true", help="record the chosen clips again")
    ap.add_argument("--keep-frames", action="store_true", help="keep the PNG frames afterwards (large)")
    a = ap.parse_args()
    if a.what == "list":
        for n, c in CLIPS.items():
            print(f"{n:12} {' '.join(c['args'])}  ({c['seconds']} s)")
        return
    if not EXE.exists():
        raise SystemExit(f"{EXE} is missing: build first (build.ps1)")
    if shutil.which("ffmpeg") is None:
        raise SystemExit("ffmpeg is not on the PATH")
    OUT.mkdir(parents=True, exist_ok=True)
    tw, gw = OUT / "work_trailer", OUT / "work_gameplay"
    lengths = {}
    if a.what in ("all", "trailer"):
        f = build("trailer", TRAILER, TRAILER_MUSIC, tw, a.rerecord, a.clip)
        lengths["trailer"] = float(run(["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0",
                                        f], capture_output=True, text=True).stdout)
    if a.what in ("all", "gameplay"):
        f = build("gameplay", GAMEPLAY, None, gw, a.rerecord, a.clip)
        lengths["gameplay"] = float(run(["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0",
                                         f], capture_output=True, text=True).stdout)
    if a.what in ("all", "thumbs"):
        thumbs()
    if a.what == "all":
        clips = json.loads((gw / "clips.json").read_text())
        chapters = []
        game = next(c for c in clips if c["clip"] == "game")
        gm = marks(OUT / "frames" / "game")
        labels = {"home": "Start", "game": "Ein ganzes Spiel und seine Auswertung", "lesson1": "Lektion „Kartenwerte“",
                  "lesson2": "Lektion „Mein Stapel“"}
        for c in clips:
            if c["clip"] in labels and not (chapters and chapters[-1][1] == labels[c["clip"]]):
                chapters.append((c["start"], labels[c["clip"]]))
        chapters[0] = (0, chapters[0][1])
        # the game's own chapters: its result and the review that follows
        chapters += [(game["start"] + gm["result"], "Das Ergebnis"), (game["start"] + gm["review"], "Auswertung: Wo hätte ich anders gespielt?")]
        chapters.sort()
        write_youtube(lengths["trailer"], lengths["gameplay"], chapters)
    if not a.keep_frames and a.what == "all":
        shutil.rmtree(OUT / "frames", ignore_errors=True)
        shutil.rmtree(OUT / "runs", ignore_errors=True)


if __name__ == "__main__":
    main()
