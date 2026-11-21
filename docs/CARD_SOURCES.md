# Herkunft der Kartenbilder

Die Bilder in `assets/cards/` macht `tools/make_cards.py` aus Scans eines Blatts im Berliner Bild.

| | |
|---|---|
| Blatt | Berliner Bild (Norddeutsches Bild), Joh. Müller, Schaffhausen, zwischen 1863 und 1873 |
| Original | Bibliothèque nationale de France, Gallica, ark:/12148/btv1b105232922 |
| Scans | Wikimedia Commons, Kategorie „Berlin Pattern (Single Cards)“, Dateien „Walet/Dama/Król/As … z Wzoru Berlińskiego.png“ und „Niebieska Koszulka z Wzoru Berlińskiego.png“ |
| Lizenz | gemeinfrei (Public Domain, PD-old-70-expired und vor 1931 veröffentlicht); auf jeder Dateiseite geprüft am 21.11.2026 |

Verwendet werden die zwölf Hofkarten (Bube, Dame, König je Farbe) und die Rückseite. Die alten Asse zeigen
Schweizer Stadtansichten und werden nicht verwendet.

Was `make_cards.py` daran ändert:

- Ausschnitt innerhalb der gedruckten Rahmenlinie; der Stempel der Bibliothek liegt außerhalb und fällt weg.
- Papierton auf einen einheitlichen Ton gebracht.
- Das große alte Eckzeichen oben links und unten rechts mit Papier übermalt; an seine Stelle tritt ein Index nach
  Art des heutigen Doppelkopfblatts (B, D, K, A, 10, 9 über einem kleinen Farbzeichen).
- Ass, Zehn und Neun sowie alle Farbzeichen sind im Skript selbst gezeichnet, nicht aus einer Vorlage.

Die Zeichnungen heutiger Blätter (etwa von ASS Altenburger) sind nicht verwendet. Die Scans selbst liegen nur
lokal in `work/cards_src/` (nicht im Repository); die Liste mit Adressen und Lizenzangaben steht in
`work/cards_src/sources.json`.

Index-Schrift beim Erzeugen: Georgia Bold aus Windows; sie ist nur in die Bilder gerendert, nicht mitgeliefert.
