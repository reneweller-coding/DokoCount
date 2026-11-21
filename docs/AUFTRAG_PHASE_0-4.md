# Auftrag: Phasen 0 bis 4

Setze den Doppelkopf-Lerntrainer nach `docs/PLAN.md` um, Phasen 0 bis 4 (Abschnitt 8 des Plans). Lies zuerst
`CLAUDE.md` und `docs/PLAN.md` vollständig. Der Ordner enthält sonst noch nichts, auch kein Git-Repo: lege es in
Phase 0 an (nur lokal, kein Remote).

## Hintergrund

Rene will eine App für Android und Windows, mit der man beim Doppelkopf das Mitzählen der Augen und der Karten
sowie „Partner finden“ und „Blatt einschätzen“ spielerisch und in kleinen Stufen lernt, ohne überfordert zu
werden. Der Plan ist aus Forenberichten und didaktischer Literatur entstanden und von Rene abgenommen. Version 1
umfasst 15 Phasen; dieser Auftrag baut nur die ersten fünf, damit Rene bei der ersten Spielprobe prüfen kann, ob
Stufenaufbau und Bedienung tragen, bevor der Rest darauf aufsetzt.

Ungeprüft und deshalb zuerst zu klären: ob der Android-Bau mit raylib auf diesem Rechner gelingt (Ersatz laut
Plan: SDL3, betrifft nur `src/app`).

## Reihenfolge

- **Phase 0:** Werkzeuge prüfen (Compiler, CMake, Android-NDK, Java, Android-SDK unter
  `C:\Android-Buildtools\sdk`), Repo und CMake-Gerüst, `build.ps1`, `docs/STYLE.md` (Vorlage aus einem von Renes
  Spielen unter `G:\Tools\Games`, z. B. `DarkConcordance` oder `GravePrix`), dann der Android-Beweis mit raylib:
  Fenster, eine Karte, Touch, Ton, Pausieren, Drehen. Fehlt ein Werkzeug, nicht selbst installieren, sondern Rene
  sagen, was fehlt, und mit den Phasen 1 bis 3 (reine Logik, nur Windows nötig) weitermachen. Vor dem ersten
  Aufspielen aufs Telefon fragen.
- **Phase 1:** `doko_core` nach den DDV-Turnierspielregeln (PDF lesen, Abschnitte angeben), ohne Neunen als
  Standard, mit Neunen als Einstellung.
- **Phase 2:** Bots, Spielgenerator, Stichstatistik für beide Varianten.
- **Phase 3:** `trainer_core` mit simulierten Lernenden.
- **Phase 4:** App mit Kartenbildern, Tisch, Eingabe, Lektionsablauf, Stufen 0 bis 3 des Augen-Lehrgangs und K1.
  Die Kartenbilder (Berliner Bild, Indizes B, D, K, A) zuerst als Bogen aller Karten zeigen und Renes Abnahme
  abwarten; gibt es keine brauchbaren gemeinfreien Vorlagen für die Hofkarten, Rene fragen, bevor ein anderer
  Weg gewählt wird.

## Je Phase

Kriterium aus der Plantabelle erfüllen, Tests einmal laufen lassen, lokal committen, in zwei bis drei Sätzen
sagen, was fertig ist und was offen blieb.

## Ende

Nach Phase 4 anhalten: Das ist Spielprobe 1. Rene sagen, wie er die App auf Windows und auf dem Telefon startet
und worauf er achten soll (Stufenlänge, Bedienung der Eingabe, Lesbarkeit der Karten). Die Phasen 5 und folgende
nicht beginnen.

Fertig ist der Auftrag, wenn die Stufen 0 bis 3 und K1 auf Windows spielbar sind (und auf dem Telefon, sofern
der Android-Bau gelingt), alle Tests der Phasen 1 bis 3 grün sind und der Stand committet ist.
