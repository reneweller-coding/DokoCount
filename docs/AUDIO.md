# Musik und Stimmen

Alles hier ist lokal erzeugt: die Musik mit ACE-Step 1.5 (über `G:\Tools\PythonSkripts\AudioGenerator`), die
Stimmen mit Qwen3-TTS (`G:\Tools\VoiceLab`). Keine Cloud, keine realen Vorbilder. Rohdaten und Zwischenstände
liegen unter `work/` (nicht im Repo). Die Kartengeräusche bleiben wie bisher im Code synthetisiert (`app/Ui.cpp`).

GPU-Arbeit nur über die Karte (eine GPU-Nutzung zur Zeit, kein Spiel daneben):

    python G:\Tools\Games\gpu_card.py run --label "DokoCount [Musik]" --below-normal -- <Befehl>

## Musik: `assets/music/<cue>_t1.ogg`, `<cue>_t2.ogg`

Zwei Aufnahmen je Stück; das Spiel kann eine wählen oder sie abwechselnd spielen. Die Schleifen (`loop`) sind auf
ganze Takte geschnitten und an der Naht überblendet (der Generator schneidet ab dem zweiten Takt und blendet das
Folgende in den Anfang), also nahtlos wiederholbar. Die Stinger (`win`, `tournament`) haben ein eigenes Ende und
laufen einmal.

| Datei | Art | Länge | Takte, Tempo | Lautheit | Größe |
|---|---|---|---|---|---|
| menu_t1.ogg | Schleife | 112,9 s | 40, 85 BPM | −22,1 LUFS | 1,25 MB |
| menu_t2.ogg | Schleife | 111,6 s | 40, 86 BPM | −22,1 LUFS | 1,25 MB |
| table_t1.ogg | Schleife | 149,6 s | 48, 77 BPM | −23,0 LUFS | 1,63 MB |
| table_t2.ogg | Schleife | 150,4 s | 47, 75 BPM | −23,1 LUFS | 1,66 MB |
| table_2_t1.ogg | Schleife | 152,9 s | 51, 80 BPM | −23,1 LUFS | 1,71 MB |
| table_2_t2.ogg | Schleife | 153,0 s | 51, 80 BPM | −23,1 LUFS | 1,63 MB |
| lesson_t1.ogg | Schleife | 123,4 s | 36, 70 BPM | −23,6 LUFS | 1,46 MB |
| lesson_t2.ogg | Schleife | 121,7 s | 35, 69 BPM | −23,6 LUFS | 1,29 MB |
| win_t1.ogg | Stinger | 4,8 s | | −20,0 LUFS | 78 KB |
| win_t2.ogg | Stinger | 5,0 s | | −20,0 LUFS | 82 KB |
| tournament_t1.ogg | Stinger | 9,2 s | | −20,0 LUFS | 153 KB |
| tournament_t2.ogg | Stinger | 8,8 s | | −20,0 LUFS | 151 KB |

Zusammen 12,3 MB. Stereo, 48 kHz, OGG Vorbis: Schleifen Qualität 2 (etwa 96 kbit/s), Stinger Qualität 4.
Spitzenpegel überall zwischen −4 und −11 dBFS, nichts übersteuert.

**Lautheit:** Die Schleifen liegen bei −22 (Menü) bis −23,5 LUFS (Lektion), die Stinger bei −20 LUFS, die Stimmen bei
−18 LUFS. Die Musik soll nie vom Zählen ablenken; im Spiel kann sie mit der Musiklautstärke weiter gesenkt werden.

**Nachbearbeitung** (`tools/music/make_music.py`): Wo ein Stück vor dem Schnitt schon ausklang (ACE-Step beendet
Stücke gern), fallen die leisen letzten Takte weg (höchstens vier; betroffen: table_t2, table_2_t1, table_2_t2,
lesson_t2 je ein Takt) und das danach Folgende wird über einen halben Schlag in den Anfang geblendet. Stinger, die
vor ihrer Länge endeten, enden 0,4 s nach dem letzten Klang.

### Vorgaben (`tools/music/music.json`)

Gemeinsamer Stil (steht vor jedem Stück): *instrumental acoustic background music for a cosy evening of cards at a
German kitchen table, warm and homely, soft and unobtrusive, gentle dynamics, no vocals, no lyrics*. Seed der
Vorgabe 4711; der Seed je Stück ist `(4711 + crc32(id)) mod (2^31 − 1)`, die zwei Aufnahmen entstehen in einem
Auftrag (`takes: 2`). Modell `acestep-v15-xl-sft`, Planer `acestep-5Hz-lm-4B` (die Voreinstellung des
AudioGenerators).

| Stück | Seed | Tonart, Tempo | Beschreibung |
|---|---|---|---|
| menu | 2097499386 | F-Dur, 84 | friendly living room jazz trio, warm upright piano melody, soft fingerpicked acoustic guitar, walking double bass, light brushes on a snare, a faint accordion in the background, relaxed and welcoming |
| table | 1982439854 | B-Dur, 76 | very quiet background music at a card table, mellow solo piano chords and soft double bass, barely there brushes, slow and even, nothing in the foreground, like a radio playing softly in the next room |
| table_2 | 1862899046 | C-Dur, 80 | very quiet background music at a card table, gentle nylon string guitar and soft double bass, a light accordion pad now and then, soft brushes, unhurried and cosy, nothing in the foreground |
| lesson | 2020902747 | D-Dur, 70 | very sparse calm music for concentrating, soft felt piano with a few slow notes, quiet sustained double bass, lots of space between the notes, peaceful and still (Hinweis zusätzlich: no drums) |
| win | 818564574 | F-Dur, 96 | short warm happy flourish, a rising piano phrase with acoustic guitar and double bass, ending on a soft major chord, cosy and pleased (5 s) |
| tournament | 1029688129 | B-Dur, 104 | short cheerful celebration after a finished card tournament, lively piano and accordion melody, plucked double bass, light brushes, a little flourish and a warm final chord, festive but gentle (10 s) |

Die Schleifen haben den Hinweis *instrumental background music, loopable, calm and steady, (low energy,) no intro, no
ending, no vocals*, die Stinger *short instrumental stinger, decisive musical phrase with a clear ending, no vocals*.

### Neu machen

    python G:\Tools\Games\gpu_card.py run --label "DokoCount [Musik]" --below-normal --
        G:\Tools\PythonSkripts\AudioGenerator\venv\Scripts\python.exe tools\music\make_music.py [--only lesson --force]
    G:\Tools\PythonSkripts\AudioGenerator\venv\Scripts\python.exe tools\music\make_music.py --encode-only
    G:\Tools\PythonSkripts\AudioGenerator\venv\Scripts\python.exe tools\music\check_music.py --clap

Ein Stück, dessen Beschreibung sich nicht geändert hat, überspringt der Generator. Eine andere Aufnahme bekommt man
nur über eine geänderte Beschreibung (der Seed hängt an der id).

### Prüfung

`tools/music/check_music.py` misst Länge, Lautheit (BS.1770), Spitze, übersteuerte Samples, die längste Stelle 30 dB
unter der eigenen Lautheit (Loch), die Naht (Sprung letztes/erstes Sample, letzte gegen erste Sekunde) und die Dichte
(Einsätze je Sekunde); `--clap` vergleicht zusätzlich mit LAION CLAP (CPU) die Stücke mit den Beschreibungen.
Ergebnis (`work/music_check.txt`): nichts übersteuert, Nahtsprung höchstens 0,008, keine Lücke über 0,2 s außer
table_2_t1 (1,5 s sehr leise Stelle mitten im Stück, ein Atemholen der Gitarre, kein Fehler). CLAP hört alle
Stücke als ruhig (87–100 %) und akustisch; ein Abgleich je 10-s-Fenster mit „a person singing“, „humming voice“,
„choir voices“, „people talking“ fand in keinem Fenster Gesang (höchstens 6 %). Die einfache Gegenüberstellung
„instrumental/with vocals“ von CLAP schwankt bei leiser Klaviermusik stark und taugt dafür nicht.
Angehört hat sie noch niemand; das ist bei der nächsten Spielprobe zu tun (besonders die Nähte von table_t2 und
lesson_t1, deren letzte Sekunde 8–11 dB leiser ist als die erste: dort klingt ein Klavierakkord aus).

## Stimmen: `assets/voices/<figur>_de_<zeile>.ogg`

Acht erfundene Mitspieler, je eine eigene, aus einer Beschreibung gestaltete Stimme (keine geklonte reale Person).
Nur Deutsch (Renes Entscheid); die Sprache steht trotzdem im Dateinamen. `assets/voices/voices.json` listet je Figur
und Zeile Datei, Text, Länge, gewählte Aufnahme, Seed und was die Spracherkennung gehört hat.

Zeilen (ids englisch, nur für die Dateinamen):

| id | Text |
|---|---|
| re | Re! |
| kontra | Kontra! |
| no90 | Keine 90! (gesprochen „Keine Neunzig!“) |
| no60 | Keine 60! |
| no30 | Keine 30! |
| black | Schwarz! |
| wedding | Hochzeit! |
| solo | Solo! |
| pigs | Schweine! |
| cheer | Bemerkung, wenn die eigene Partei gewinnt |
| grumble | Bemerkung, wenn sie verliert |
| poverty | Armut! (Hausregel, seit 1.5) |
| take | Ich nehme mit. (die Armut) |
| hyper | Hyperschweine! |
| p1 bis p3 | Lektion A11 „Am lauten Tisch“: harmloser Satz |
| n1 bis n3 | A11: Satz mit einer Zahl |
| q1, q2 | A11: Frage an den Tisch |

Die Sätze für A11 stehen je Figur in `tools/voices/talk.json`; `--talk` spricht sie und die drei Ausrufe der
Hausregeln.

| Figur | Art | Stimme (Beschreibung für VoiceDesign) | cheer | grumble |
|---|---|---|---|---|
| greta | sagt gern an | A woman in her early forties with a bright, lively mezzo-soprano voice, confident and outgoing, speaking at a quick, cheerful pace with a smile in her voice, clear diction. | Hab ich doch gesagt! | Na, das war nichts. |
| anton | vorsichtig | A calm man in his early seventies with a low, soft, slightly husky baritone voice, unhurried, careful and kind, speaking slowly and thoughtfully. | Schön ruhig gewonnen. | Hm, schade. |
| ilse | zieht gern Trumpf | A brisk woman in her late fifties with a low, slightly husky alto voice, energetic, decisive and practical, speaking quickly in short punchy phrases in a low register. | Trumpf gewinnt! | Zu wenig Trumpf! |
| bruno | spielt gern Solo | A heavy-set man in his late fifties with a very deep, low, resonant bass voice, loud and hearty, jovial and warm, speaking with gusto in a low register. | Ha! Wunderbar! | Na, so was! |
| frieda | nach Lehrbuch | A friendly woman in her late thirties with a clear, warm, precise soprano voice, like a patient teacher, careful articulation, even pace, encouraging. | Genau nach Plan. | Das üben wir noch. |
| konrad | vorsichtig, zieht Trumpf | A dry, gruff man in his late sixties with a gravelly, low, rough voice, terse and laconic, speaking flatly with dry understatement. | Na also. | Tja, Pech gehabt. |
| wilma | wagt Ansagen und Soli | A bold, cheeky woman in her mid forties with a warm, slightly throaty voice that often breaks into laughter, daring, playful and loud, speaking with relish. | Ha! Gewagt, gewonnen! | Na, nächstes Mal! |
| henning | selten Solo | A shy young man in his early twenties with a soft, light tenor voice, quiet, gentle and a little hesitant, speaking softly. | Oh, das ging ja gut. | Oh, tut mir leid. |

### Wie sie entstehen (`tools/voices/make_voices.py`)

1. **Gestalten:** VoiceDesign 1.7B spricht je Figur einen deutschen Satz in ihrer Art (steht in `CHARS[...]["ref"]`
   und in `tools/voices/ref/<figur>.txt`) aus der Beschreibung oben, mehrere Kandidaten mit Seed
   `2611 + crc32(figur) mod 100000`; behalten wird der, dessen Grundton am nächsten an der Mitte des Bereichs der
   Figur liegt. Die Referenz `tools/voices/ref/<figur>.flac` ist eingecheckt: Alles Weitere wird von ihr geklont,
   die Stimme bleibt also gleich, auch wenn später Zeilen dazukommen. `ref/<figur>.json` hält Seed, Kandidaten und
   die gemessenen Grundtöne.
2. **Sprechen:** Base 1.7B klont jede Zeile drei Mal (Seed `2611 + crc32("figur/de") + 1009 · Aufnahme`).
3. **Hören:** `tools/voices/check_voices.py` lässt faster-whisper large-v3-turbo (CPU) jede Aufnahme abhören und
   vergleicht mit dem Text (Ähnlichkeit 0 bis 1; Zahlen, Akzente und „Zolo“ für „Solo“ ausgeglichen).
4. **Nachsprechen:** `--retry` macht für Zeilen ohne verstandene Aufnahme in der Längengrenze vier weitere.
5. **Kodieren:** die beste Aufnahme (verstanden, Rufe höchstens 1,3 s, Bemerkungen höchstens 1,6 s, sonst die
   kürzere), Stille vorn und hinten weg (30 ms vorn, 120 ms hinten bleiben), auf −18 LUFS, Spitze −1,5 dBFS (sanfter
   Begrenzer), OGG Vorbis mono 24 kHz, Qualität 3.

### Ergebnis und Prüfung

88 Dateien (8 Figuren × 11 Zeilen), zusammen 0,71 MB; 0,38 bis 1,58 s lang, −18,9 bis −17,5 LUFS, Spitze höchstens
−0,4 dBFS (Vorbis überschwingt den Begrenzer leicht; nichts übersteuert). Die Spracherkennung hat für jede Zeile
mindestens eine Aufnahme verstanden (Ähnlichkeit fast überall 1,0; Ausnahmen: greta „Re“ als „Rei“ gehört, 0,8,
und bruno „Na, so was!“, 0,94). Einzige Überlänge: wilma „cheer“
mit 1,66 s roh (nach dem Schnitt etwa 1,6 s); ein Nachsprechen dafür war angesetzt, kam aber wegen der belegten
GPU nicht mehr zum Zug.

Stimmen neu gestaltet: bruno klang mit der ersten Beschreibung („booming … full of laughter“) und einem Ausruf-Satz
in allen Kandidaten bei 240–370 Hz (zu hoch, eher eine Frau oder ein Schreien); mit tieferer Beschreibung und
ruhigem Referenzsatz 83 Hz. ilse lag bei 304 Hz, kaum von greta zu unterscheiden; neu bei 256 Hz. Grundtöne der
behaltenen Stimmen: bruno 83, konrad 96, anton 105, henning 140, frieda 233, ilse 256, wilma 266, greta 294 Hz.
Angehört hat sie noch niemand.

**Zeilen aus 1.5 (23.12.2026):** weitere 88 Dateien (8 Figuren × 8 Sätze für A11 und 3 Ausrufe), zusammen 1,18 MB;
0,47 bis 3,34 s lang, Spitze höchstens −0,3 dBFS, im Mittel so laut wie die alten. Alle 264 Aufnahmen hat die
Spracherkennung verstanden (Ähnlichkeit mindestens 0,8), nachgesprochen wurde nichts. Von den gewählten weicht nur
ilse „Armut!“ (gehört „Amut!“) vom Text ab, sonst unterscheiden sich nur Schreibweisen wie „17“ und „hab“/„habe“.
Damit sind es 176 Dateien, 1,9 MB. Spricht noch jemand, wenn der nächste Satz käme (schnelles Weiterblättern), bleibt
der zweite stumm und nur seine Sprechblase steht da. Auch diese Zeilen hat noch niemand angehört.

### Neu machen

    set PYTHONNOUSERSITE=1
    python G:\Tools\Games\gpu_card.py run --label "DokoCount [Stimmen]" --below-normal --
        G:\Tools\VoiceLab\env-qwen\python.exe tools\voices\make_voices.py [--only bruno] [--force]
    G:\Tools\PythonSkripts\TextFromVideo\venv\Scripts\python.exe tools\voices\check_voices.py
    python G:\Tools\Games\gpu_card.py run ... make_voices.py --retry      (nur falls etwas nicht verstanden wurde)
    G:\Tools\PythonSkripts\TextFromVideo\venv\Scripts\python.exe tools\voices\check_voices.py
    G:\Tools\VoiceLab\env-qwen\python.exe tools\voices\make_voices.py --encode-only

Eine neue Stimme: `tools/voices/ref/<figur>.*` löschen, die Aufnahmen unter `work/voices/de/<figur>_*` auch.
