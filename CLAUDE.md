# DokoCount: Arbeitsregeln

Doppelkopf-Lerntrainer für Android und Windows. Der vollständige Plan steht in `docs/PLAN.md`; er ist die
Grundlage jeder Sitzung. Vor der Arbeit die betroffene Phase dort lesen.

## Vorgehen

- Phasen in der Reihenfolge aus Abschnitt 8 des Plans. Eine Phase ist fertig, wenn ihr Kriterium aus der Tabelle
  erfüllt ist.
- Nach den Phasen 4, 6, 8, 11 und 12 spielt Rene selbst. Dort anhalten, kurz sagen, was zu prüfen ist, und auf
  seine Rückmeldung warten.
- Keine Subagenten und keine Workflows; alle Arbeit direkt.
- Tests einmal je Phase vor dem Commit, nicht nach jeder kleinen Änderung. Einfache Schritte zügig erledigen,
  keine ungefragten Polierrunden.
- Am Ende einer Phase lokal committen. Kein Remote anlegen und nichts pushen, ohne dass Rene es sagt.
- Rene installiert selbst. Nicht ans Installieren erinnern und es nicht anbieten.
- Weicht die Umsetzung vom Plan ab, den Plan in derselben Phase nachführen und die Abweichung im Abschluss nennen.
- Zahlen im Plan (Bestehensgrenzen, Zeiten, Schwellen) sind Startwerte. Nach einer Spielprobe anpassen, nicht
  vorher auf Verdacht.

## Technik

- C++20, CMake, raylib. `src/doko_core` und `src/trainer_core` ohne raylib-Abhängigkeit.
- Aufbau wie Renes andere Repos: `build.ps1` mit Voreinstellungen, Ausgabe in `bin/<preset>`, Pakete in `dist/`,
  Zwischenstände in `work/`. Benennung, Doxygen und clang-format (120 Spalten) nach `docs/STYLE.md`; die Vorlage
  liegt in einem seiner Spiele unter `G:\Tools\Games` (zum Beispiel `DarkConcordance` oder `GravePrix`).
- Android-SDK unter `C:\Android-Buildtools\sdk`; `adb` liegt in `platform-tools` und ist nicht im PATH. Vor dem
  ersten Aufspielen aufs Telefon fragen.
- Regeln nur nach den Turnierspielregeln des DDV (PDF lesen, Abschnitt angeben), nicht aus dem Gedächtnis.
  Abweichend davon sind Renes Hausregeln die Vorgabe (21.11.2026): ohne Neunen, zweite Dulle sticht die erste,
  Schweine verdeckt ausspielbar; die Turnierregeln sind über die Einstellungen (und `RulesT::tournament()`) wählbar.
- raylib unter Android: erst die aktuelle Anleitung lesen, dann bauen.
- Jeder automatische Lauf der App mit `--mute` und mit festem Zeitlimit; übrig gebliebene Prozesse beenden.
- Lange Läufe (Simulationen) mit niedriger Priorität und höchstens drei gleichzeitig.
- Windows PowerShell 5.1: kein `&&`, `Set-Content` schreibt ohne `-Encoding utf8` falsche Umlaute, cmake-Warnungen
  auf stderr gelten bei Umleitung als Fehler. Textdateien mit Umlauten über die Datei-Werkzeuge schreiben.

## Gestaltung

- Kein Zeitdruck als Standard: keine Countdowns, keine Leben, keine Strafen für Fehler.
- Nur erfundene Figuren, keine realen Personen.
- Französisches Blatt im Berliner Bild mit Indizes B, D, K, A. Keine Pokerkarten. Zeichnungen von ASS Altenburger
  nicht kopieren.
- Vor Bildern aus Cloud-Diensten oder bezahlten Schnittstellen fragen.
- Oberfläche auf Deutsch. Der Name „DokoCount“ ist nur ein Arbeitstitel.
