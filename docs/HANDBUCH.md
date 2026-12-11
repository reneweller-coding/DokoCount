# DokoCount – Kurzübersicht

Das ausführliche Handbuch für Spieler ist `docs/manual/DokoCount-Handbuch.pdf` (auch als `.html`; es liegt dem Zip und
dem tar.gz bei). Der Text steht in `tools/manual/chapters_de.txt`, die Bilder nimmt die App selbst auf
(`tools/manual/make_shots.py`), gebaut wird mit `py -3 tools/manual/make_manual.py`. Diese Datei ist nur die
Kurzübersicht; bei Änderungen an der App zuerst das Handbuch nachführen.

„DokoCount“ ist ein Arbeitstitel.

## Starten

- **Windows:** Zip entpacken, `DokoCount.exe` starten (der Ordner `assets` liegt daneben). Fortschritt:
  `%APPDATA%\DokoCount\progress.json`.
- **Linux, Steam Deck:** tar.gz entpacken, `DokoCount` starten (auf dem Deck als Nicht-Steam-Spiel eintragen).
  Fortschritt: `~/.local/share/DokoCount/progress.json` (oder `$XDG_DATA_HOME/DokoCount`); ältere Stände aus
  `assets/DokoCount` werden beim ersten Start übernommen.
- **Android:** `DokoCount-<Version>-android.apk` installieren (Installation aus unbekannten Quellen erlauben).

## Steuerung

| Eingabe | Wirkung |
|---|---|
| Tippen, Linksklick | Karten, Knöpfe, Stiche, Rasterfelder |
| Zifferntasten, Enter, Rücktaste (Computer) | Zahlen eingeben, bestätigen, korrigieren |
| Escape, Zurück-Taste (Android), Pfeil oben links | einen Schritt zurück |
| F11, Alt+Enter (Computer) | Vollbild (randlos) ein und aus |
| Steuerkreuz oder linker Stick | zum nächsten Knopf in dieser Richtung |
| A / B / Start | Knopf antippen / zurück / Startseite |
| L1 und R1 | durch die spielbaren Karten der Hand |

## Lehrgänge

Augen A0–A10, Karten K1–K9, Partner P1–P8, Blatt B1–B9, Spiel S1–S7, Techniken T1–T8. Neun von zehn richtig macht eine
Stufe schwerer, unter sieben von zehn oder zwei Fehler in Folge machen sie leichter (`StepUp` 0,9, `StepDown` 0,7 in
`src/trainer_core/Course.h`).

## Einstellungen (Vorgabe)

Hausregeln: ohne Neunen, zweite Dulle sticht die erste, Schweine verdeckt ausspielbar, Sonderpunkte an. Turnierregeln
nach dem DDV: mit Neunen, erste Dulle gewinnt, Schweine aus (`RulesT::tournament()`). Klänge, Musik, Stimmen,
Schriftgröße 100–140 %, große Indizes, Spickzettel, Tischdecke, Kartenrücken, Fortschritt exportieren/importieren.

## Regeln

Turnier-Spielregeln des Deutschen Doppelkopf-Verbands (Stand 21.02.2026), mit den Hausregeln als Vorgabe. Herkunft der
Bestandteile: `CREDITS.txt`.
