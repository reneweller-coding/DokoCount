<!-- Titelbild: hier kommt art/github/... hin (wird getrennt ergänzt). -->

# DokoCount

Ein Doppelkopf-Lerntrainer für Windows, Linux (auch Steam Deck) und Android. DokoCount bringt dir bei, beim
Doppelkopf mitzuzählen: erst die Augen, dann die Karten, dann wer mit wem spielt und was dein Blatt wert ist. Jede
Stufe ist kurz, und es wird erst schwerer, wenn das Vorige sitzt. Es gibt keine Uhr, keine Leben und keine Strafen.
Der Name „DokoCount“ ist ein Arbeitstitel.

<p>
<img src="docs/manual/shots/home.jpg" width="240" alt="Startseite">
<img src="docs/manual/shots/free.jpg" width="240" alt="Freies Spiel">
<img src="docs/manual/shots/freeresult.jpg" width="240" alt="Ergebnis eines Spiels">
</p>

## Was drin ist

- **Sechs Lehrgänge** mit 52 Lektionen: Augen, Karten, Partner, Blatt, Spielführung und Merktechniken. Stufen werden
  schwerer oder leichter, je nachdem, wie sicher du bist; eine Einstufung lässt dich Bekanntes überspringen.
- **Freies Spiel** gegen drei Computergegner (fünf Stufen) mit eigenem Charakter, auch als Turnier mit 24 Spielen.
  Dazu Tipp mit Begründung, Spickzettel, Zurücknehmen, Zählfragen und eine Auswertung jeder Partie mit
  „Von hier neu spielen“.
- **Meine Fehler**, Fehlerbild und Spielstatistik zeigen, was dich im Spiel Punkte kostet.
- **Spiel des Tages**, Zählprobe, Wiederholen, Kladde und Abzeichen.
- **Am echten Tisch:** Abendprotokoll und „Blatt eingeben“ (die App bewertet dein Blatt gegen ihre Bots).
- Bedienung mit Touch, Maus, Tastatur und Gamepad (Steam Deck).
- Französisches Blatt im Berliner Bild, Musik und Stimmen für die erfundenen Mitspieler (abschaltbar), Oberfläche auf
  Deutsch.

Das ausführliche Handbuch liegt als PDF bei: [docs/manual/DokoCount-Handbuch.pdf](docs/manual/DokoCount-Handbuch.pdf).

## Download

Fertige Pakete gibt es unter **Releases** auf GitHub:

- **Windows:** `DokoCount-<Version>-windows-x64.zip` entpacken und `DokoCount.exe` starten (der Ordner `assets` bleibt
  daneben).
- **Linux / Steam Deck:** `DokoCount-<Version>-linux-x86_64.tar.gz` entpacken und `DokoCount` starten.
- **Android:** `DokoCount-<Version>-android.apk` herunterladen und auf dem Telefon öffnen. Das ist eine direkte Installation
  (Sideloading): Android fragt nach, ob Installationen aus dieser Quelle erlaubt sein sollen.

### Steam Deck

Das tar.gz auf das Deck kopieren und entpacken. Im Desktopmodus in Steam „Spiel hinzufügen“, „Nicht-Steam-Spiel
hinzufügen“ und die Datei `DokoCount` wählen. Das Spiel lässt sich ganz mit dem Pad bedienen; der Touchscreen geht
gleichzeitig.

## Aus dem Quelltext bauen

Voraussetzungen: C++20, CMake; die Bibliotheken (raylib, doctest, nlohmann/json) liegen in `third_party`.

- **Windows (Visual Studio):** `.\build.ps1` baut nach `bin\msvc`; `.\build.ps1 -Test` führt danach die Tests aus,
  `-Run` startet das Programm.
- **Android:** Android-SDK und NDK (Standard `C:\Android-Buildtools\sdk`, `ANDROID_HOME` überschreibt es) und das Java
  von Android Studio; dann `.\build.ps1 android`. Die APK liegt in `bin\android`.
- **Linux:** `wsl sh tools/build_linux.sh` (Ubuntu 22.04, GCC 12) baut nach `bin/linux`.
- **Pakete:** `python tools/package.py` schreibt Zip, tar.gz und APK nach `dist/`.
- **Handbuch:** `py -3 tools/manual/make_shots.py` nimmt die Bilder mit der App auf,
  `py -3 tools/manual/make_manual.py` baut daraus `docs/manual/DokoCount-Handbuch.pdf` (Edge oder Chrome nötig).

`src/doko_core` (Regeln, Bots) und `src/trainer_core` (Lehrgänge, Fortschritt) kommen ohne raylib aus und sind
getestet. Der Aufbau ist in `docs/PLAN.md` beschrieben.

## Regeln

Die Regeln folgen den Turnier-Spielregeln des Deutschen Doppelkopf-Verbands (Stand 21.02.2026). Vorgegeben sind
Hausregeln: ohne Neunen, die zweite Dulle sticht die erste, Schweine verdeckt ausspielbar. Die Turnierregeln (mit
Neunen, erste Dulle gewinnt, Schweine aus) lassen sich in den Einstellungen wählen.

DokoCount ist ein unabhängiges Projekt und steht in keiner Verbindung zum Deutschen Doppelkopf-Verband.

## Herkunft und Lizenzen

Kartenbilder (nach einem gemeinfreien Blatt im Berliner Bild), Musik, Stimmen, Schrift und Bibliotheken samt
Lizenzen stehen in [docs/CREDITS.txt](docs/CREDITS.txt). Die Schrift Barlow steht unter der SIL Open Font License 1.1.
Alle Figuren der App sind erfunden.
