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

## Bereiche

Die Startseite hat fünf Bereiche (quer als Leiste links, hoch als Leiste unten): **Lernen** („Weiter lernen“ mit der
nächsten Lektion oder Wiederholung, freies Spiel, Spiel und Rätsel des Tages, Meine Fehler, Zählprobe und
Fehlertraining, wenn sie anstehen, die sieben Lehrgänge mit dem Einstieg zuerst), **Spielen** (freies Spiel mit
Gegnerstufe, Spielart und Zählfrage, Spiel und Rätsel des Tages, Code eingeben, Meine Fehler), **Kladde** (Trefferquote
je Lektion, Überblick, Abzeichen), **Statistik** (Wertung, Zählquote, Rückblick, Fehlerbild, Bilanz gegen die Figuren,
alle Spiele) und **Mehr** (Abendprotokoll, Blatt eingeben, Profile, Handbuch, Herkunft, Begriffe und Regeln,
Einstellungen, Tempo messen).

Beim ersten Start bietet die letzte Erklärseite die Einstufung, die Kartenwerte oder „Ich kenne Doppelkopf noch
nicht“ an; dann führt „Weiter lernen“ durch den Einstieg (E1–E5) und danach ohne Einstufung zu den Kartenwerten. Wer
Doppelkopf kennt, bekommt den Einstieg nie empfohlen.

**Tagesziel:** Am Fuß von „Weiter lernen“ steht unter „Heute“, was ansteht: die fälligen Wiederholungen, die
Einstufung oder eine neue Stufe, das Tagesspiel (ab drei geschafften Augen-Lektionen) und eine Runde „Meine Fehler“.
Erledigtes bekommt einen grünen Haken; ist alles erledigt: „Für heute geschafft – alles Weitere ist Zugabe.“ Offenes
verfällt ohne Folgen. Regeln in `src/trainer_core/Goal.h`.

**Rätsel des Tages:** Endspiel mit offenen Karten aus der Tageszahl, für alle gleich, mit den voreingestellten Regeln:
drei Stiche (Montag bis Mittwoch) oder vier, am Wochenende drei Entscheidungen statt zwei; je Entscheidung rettet genau
eine Karte das Spiel (`src/trainer_core/Puzzle.h`).

**Partie teilen:** Code aus zwanzig Zeichen mit Blatt, Figuren, Stufe, Regeln und Ergebnis
(`src/trainer_core/ShareCode.h`); eingegeben unter Spielen, gespielt ohne Punkteliste und Statistik, danach Vergleich.

**Profile:** bis zu acht, jedes mit eigener Fortschrittsdatei; nur das gemessene Tempo gilt für alle.

**Auswertung:** Auch die Karten der anderen lassen sich antippen („Warum diese Karte?“, Texte `other.*` in
`assets/text/de.txt`); „Stiche ansehen“ blättert durch jede Partie.

**Tempo messen** (Mehr, „Dieses Gerät“): etwa 30 Sekunden Messlauf mit Ring, abbrechbar; je teurer Lektion (S1,
S4–S7, B8, B9, K9) die Zeit je Aufgabe und je Stufe der starken Figuren die Zeit je Zug, typisch und längste, mit
Urteil flüssig/spürbar/langsam. Auf langsamen Geräten rechnen diese Lektionen danach mit weniger Stichproben (Faktor
0,4 bis 1, je Gerät; schnelle Geräte bleiben bei 1). Startwerte und Regeln in `src/trainer_core/Tempo.h`.

## Steuerung

Jede Bedienart reicht allein. Im Querformat nennt die Zeile unten die Tasten der zuletzt benutzten Art. Ein laufendes
Spiel, eine angefangene Lektion und das Beenden von der Startseite fragen vor dem Verlassen nach.

| Eingabe | Wirkung |
|---|---|
| Tippen, Linksklick | Karten, Knöpfe, Stiche, Rasterfelder (knapp daneben trifft den nächsten) |
| Karte der Hand antippen, nochmal antippen (Touch) | Karte heben (sie liegt dann ganz frei), spielen |
| Karte nach oben ziehen / lange halten (Touch) | sofort spielen / groß ansehen, ohne zu spielen |
| Wischen zur Seite (erster Start) | Seite vor oder zurück |
| Wischen, Mausrad | Listen rollen (mit Schwung, federn an den Enden; ein Tipp hält an) |
| Rechtsklick, Esc, Zurück-Taste (Android), Pfeil oben links | einen Schritt zurück |
| Pfeiltasten, Tab, Umschalt+Tab | goldenen Rahmen bewegen |
| Enter, Leertaste | Knopf mit Rahmen, sonst die goldene Hauptaktion |
| Strg+1–5 / Bild auf, Bild ab | Bereich wechseln / seitenweise rollen |
| Ziffern, Rücktaste, R | Zahlen und Wahlkacheln (1, 2, 3 …), löschen, Nachzählen |
| 1–9, 0, Q, W; T, S, Z, A; N (am Tisch) | Karte wählen (nochmal: spielen); Tipp, Spickzettel, Zurücknehmen, Ansage; nächstes Spiel |
| F11, Alt+Enter (Computer) | Vollbild (randlos) ein und aus |
| Steuerkreuz oder linker Stick | zum nächsten Knopf; „runter“ führt immer in die Hand |
| A / B / Start | drücken, Karte spielen / zurück / Pause (Spiel, Lektion) bzw. Startseite |
| X / Y / View | Tipp, Ziffer löschen / Spickzettel, Nachzählen / Zurücknehmen |
| L1, R1 / L2, R2 | Karte links, rechts oder Bereich wechseln / seitenweise rollen |

## Lehrgänge

Einstieg E1–E5 (Doppelkopf von null: die Karten, Bedienen, wer den Stich bekommt, Re und Kontra, ein erstes Spiel
mit offenen Karten), Augen A0–A11, Karten K1–K9, Partner P1–P9 (P9 nur mit
eingeschaltetem „Nachspiel“), Blatt B1–B9, Spiel S1–S7, Techniken T1–T8. Neun von
zehn richtig macht eine Stufe schwerer, unter sieben von zehn oder zwei Fehler in Folge machen sie leichter (`StepUp`
0,9, `StepDown` 0,7 in `src/trainer_core/Course.h`); E5 schaut auf ein Spiel je Stufe (`LessonT::m_window`).

## Nachschlagen

**Begriffe und Regeln** unter Mehr: 22 Karten in fünf Gruppen (Trumpf, Fehl, Dulle, Augen, Volle, Lusche, Schweine,
Hyperschweine; Bedienen, Stich, Schmieren; Re und Kontra, Ansage und Absage; Vorbehalt, Hochzeit, Solo, Pflichtsolo,
Armut; Spielwert und Wertung, Doppelkopf, Fuchs, Karlchen), je mit TSR-Abschnitt und, wo die Hausregeln abweichen, deren
Stand in den Einstellungen. Erklärungen in Lektionen und der Tipp im freien Spiel zeigen für ihre Fachwörter Marken mit
Fragezeichen, die die Karte öffnen. Texte: `gl.*` in `assets/text/de.txt`.

## Einstellungen (Vorgabe)

Hausregeln: ohne Neunen, zweite Dulle sticht die erste, Schweine verdeckt ausspielbar, Sonderpunkte an. Turnierregeln
nach dem DDV: mit Neunen, erste Dulle gewinnt, Schweine aus (`RulesT::tournament()`). Weitere Hausregeln (alle aus, nur
im freien Spiel): Karlchen fangen, Hyperschweine, Pflichtsolo in der freien Runde, Armut. Konventionen: Zeichen der
Figuren nach Stufe, Nachspiel aus. Klänge, Musik, Stimmen, Schriftgröße 100–140 %, große Indizes, vier Farben (aus),
Spickzettel, Tischdecke, Kartenrücken, Fortschritt sichern und laden (`DokoCount-Fortschritt.json`).

## Regeln

Turnier-Spielregeln des Deutschen Doppelkopf-Verbands (Stand 21.02.2026), mit den Hausregeln als Vorgabe. Herkunft der
Bestandteile: `CREDITS.txt`.
