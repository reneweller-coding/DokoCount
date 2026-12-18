# DokoCount 1.4: neues Aussehen, Querformat, Bedienarten, Ausbau

Stand 18.12.2026, nach Renes Probe auf dem Steam Deck. Drei Befunde von ihm:

1. Im Breitbild sieht das Programm nicht gut aus.
2. Nicht alles passt zu jeder Bedienart (Touch am Telefon, Maus am PC, Stick am Steam Deck).
3. Das Programm wirkt altbacken: eckige, zahlreiche Knöpfe, langweilige Farben.

Dieser Plan ist die Grundlage für die Umsetzung mit Opus 5.5. Es gelten `CLAUDE.md` und `docs/PLAN.md`; Zahlen
hier sind Startwerte. Der Entwurf zum Aussehen liegt als Bild in `docs/design/mockup_1.4.png` (Quelle
`mockup_1.4.html`, im Browser zu öffnen; die Maße und Farben darin sind die Vorlage).

## 1. Befund (Bilder in 1280 × 800, `docs/design/before/`)

Das Querformat ist bisher ein zerschnittenes Hochformat: Die Leinwand 720 × 1280 wird an einer Naht geteilt, der
obere Teil steht links, der untere rechts. Daraus folgt fast alles, was im Breitbild stört:

| Nr. | Wo | Was stört |
|---|---|---|
| B1 | überall | Zwei Kästen nebeneinander: jede Hälfte hat ihre eigene Randabdunklung, die Naht ist als Kante sichtbar. Auf 16:10 bleiben oben und unten Filzstreifen. |
| B2 | Lektionen | Während die Stiche laufen, ist die rechte Hälfte leer; die Karten links sind klein. Das Zahlenfeld erscheint erst zur Frage. |
| B3 | Spieltisch | Der Tisch ist auf die linke Hälfte gequetscht, das eigene Blatt liegt rechts oben, getrennt vom Tisch. |
| B4 | Spieltisch | Kleine Schrift: Namen und Partei an den Medaillons, Schalter „Spickzettel“, Tippzeilen, Ansagezeile. |
| B5 | Ergebnis, Vorbehalt | Die Tafeln füllen ihre Hälfte nicht; viel leerer Filz. |
| B6 | Einstellungen | Schmale Zeilen (44 hoch), für Finger zu flach; „Zurück“ steht weit weg. |
| B7 | Statistik, Kladde | Links voll, rechts halb leer; Listen sind gekappt statt rollbar. |
| B8 | Blatt eingeben | Karten in Sechserreihen mit viel Luft; Ergebnistext klein. |

Aussehen:

| Nr. | Was stört |
|---|---|
| A1 | Startseite: sechs Reiter, neun gleich große Knöpfe und eine lange Liste – nichts sagt, was als Nächstes dran ist. |
| A2 | Alle Knöpfe sehen gleich aus (cremefarbene Kästen mit Kante); Haupt- und Nebensache sind nicht zu unterscheiden. |
| A3 | Ein einziges flaches Grün, dazu Creme und Gold; keine Tiefe, kein Licht. |
| A4 | Eine Schrift in einer Stärke; Titel und Fließtext unterscheiden sich nur in der Größe. |
| A5 | Kaum Zeichen (Icons); fast alles ist Text. |

Bedienarten, Stand heute:

| Bedienart | Geht | Fehlt oder hakt |
|---|---|---|
| Touch | alles erreichbar | Ziele teils unter 48 dp (Spickzettel-Schalter, Reiter, Einstellungszeilen quer); kein Wischen mit Schwung; Zurück-Taste von Android ungeprüft; Karte nur per Tipp; kein Vergrößern einer Karte; Aussparungen (Notch) nicht beachtet. |
| Maus | alles erreichbar | Kaum Tastatur (keine Ziffern für Antworten und Karten, Enter/Leertaste nur teilweise); Rechtsklick ohne Funktion; Alt+Enter startet auf dem Titel zugleich das Spiel. |
| Gamepad | Fokus, A, B, Start, L1/R1 für Karten | Keine Tastenhinweise; B und Start verlassen ein laufendes Spiel ohne Nachfrage; Reiter nicht mit L1/R1; kein direkter Knopf für Tipp, Spickzettel, Zurücknehmen; „runter“ trifft manchmal einen Knopf statt der Hand; Fokus erscheint erst nach dem ersten Druck. |

## 2. Ziel

- **Neues Aussehen** (Abschnitt 3): warm und ruhig wie ein Kartenabend bei Lampenlicht; runde Formen, drei klar
  unterscheidbare Ränge von Knöpfen, eine Empfehlung statt vieler gleicher Knöpfe, Zeichen neben den Wörtern.
- **Echtes Querformat** (Abschnitt 4) statt der Naht: jeder Bildschirm ist für die Breite gesetzt. Das Hochformat
  bleibt, bekommt aber dasselbe neue Aussehen.
- **Jede Bedienart für sich bequem** (Abschnitt 6), mit Hinweisen in ihrer Sprache (Tippen, Tasten, Knöpfe).

Nicht-Ziele: neue Spielregeln, Online-Spiel. Kein Zeitdruck, keine Strafen (CLAUDE.md). Das Kartenbild (Berliner
Bild) und die Figuren bleiben.

## 3. Neues Aussehen („Kartenabend“)

Vorlage: `docs/design/mockup_1.4.png`. Sie zeigt Startseite (quer und hoch), Spieltisch, Lektion und die Bausteine.

### Farben

| Name | Wert | Wofür |
|---|---|---|
| Filz dunkel / mittel / hell | `#08241d` / `#124337` / `#1f6b57` | Grund: Verlauf vom hellen Lampenlicht oben in der Mitte zum dunklen Rand (eine Textur je Fenstergröße, einmal berechnet, darüber die Filzkörnung wie bisher) |
| Creme / Papier | `#f7f0e0` / `#fffaf0` | Text auf Filz; Sprechblasen, Karten |
| Gold / Gold dunkel | `#edbb4c` / `#c9952c` | Hauptaktion, Titel (heller: `#ffe2a3`), Fortschritt, Re |
| Kontra-Blau | `#74b0e3` | Kontra |
| Minze / Bernstein | `#6fd0a0` / `#f0a646` | richtig / daneben (kein Rot) |
| Beere | `#c8506b` | Akzent einer Figur; sparsam |
| Glas | Weiß mit 6,5 % bzw. 11 % Deckkraft, Rand Weiß 12 % | Tafeln und Nebenknöpfe: der Filz scheint durch |
| Nebentext | `#b9cfc6`, schwächer `#86a79b` | Erläuterungen, Abschnittsüberschriften |

Die Einstellung „Tischdecke“ (Grün, Blau, Weinrot) wählt künftig die drei Filzwerte; alles andere bleibt.

### Schrift

- **Fraunces** (SIL Open Font License) in halbfett für Titel und Überschriften – gibt dem Ganzen einen eigenen Ton.
- **Barlow** in drei Stärken (Regular, Medium, SemiBold; OFL) für alles andere.
- Größen quer: Titel 40, Überschrift 28 bis 32, Text 20 bis 22, Nebentext 16 bis 18; im Spiel nie unter 18, was man
  zum Spielen lesen muss, nie unter 22. Hochformat entsprechend. Die Einstellung „Schriftgröße“ skaliert alles.
- Technik: beide Schriften als Dateien nach `assets/fonts` mit Lizenztext, in `CREDITS.txt`; je Stärke ein Atlas in
  zwei Größen (oder SDF), damit nichts unscharf wird.

### Formen und Bausteine

| Baustein | Aussehen | Regel |
|---|---|---|
| Hauptaktion | goldene Pille (ganz rund), dunkle Schrift, weicher Schatten | höchstens eine je Bildschirm |
| Nebenaktion | Glas-Pille, cremefarbene Schrift | beliebig, aber sparsam |
| Werkzeug | runder Glasknopf (56 bis 60) mit Zeichen, kleines Wort darunter | Tipp, Spickzettel, Zurücknehmen, Zurück |
| Tafel | Glas, Ecken 22, feiner heller Rand | gruppiert Inhalt; ersetzt die dunklen Kästen |
| Kachel | wie Tafel, mit Zeichen, Titel, Fortschrittsbalken | Lehrgänge, Lektionen |
| Marke (Chip) | kleine Pille (34 hoch) | Zustände: „Re angesagt“, Serie, Abzeichen |
| Fortschritt | Ring (Stufe 3 von 5) oder Balken, gold | statt Punktreihen |
| Zifferntaste | runder Glasknopf 76 | Zahlenfeld |
| Rückmeldung | Marke in Minze bzw. Bernstein, kurzer weicher Schein | richtig / daneben |
| Drücken | Knopf wird 120 ms lang 3 % kleiner und etwas dunkler | alle Knöpfe |

Schatten als vorgerechnete weiche Textur (Neun-Felder-Raster), keine harten Kanten mehr unter Knöpfen und Karten.

### Zeichen (Icons)

Vorschlag: **Tabler Icons** (MIT-Lizenz, im Entwurf verwendet), etwa 40 Stück, von `tools/make_icons.py` zu einem
Atlas `assets/icons/atlas.png` gerastert und eingecheckt (der Build braucht das Werkzeug nicht); Eintrag in
`CREDITS.txt`. Alternative, falls Rene nur Eigenes will: selbst gezeichnete Zeichen im gleichen Strichstil.
**Renes Entscheidung vor P1.**

### Aufbau und Navigation

Fünf Bereiche statt neun Knöpfen und sechs Reitern:

| Bereich | Inhalt |
|---|---|
| Lernen | Begrüßung mit Rang, **„Weiter lernen“** (eine Empfehlung: fällige Wiederholung, sonst die angefangene Lektion, sonst die nächste freie), Karte „Freies Spiel“, kleine Karten für Spiel des Tages, Wiederholen, Meine Fehler, Zählprobe (nur was gerade etwas zu tun hat), darunter die sechs Lehrgänge als Kacheln; eine Kachel öffnet die Lektionen des Lehrgangs |
| Spielen | Freies Spiel (Gegner, Stufe, Liste/Turnier), Spiel des Tages, Übungsstellungen |
| Kladde | Trefferquoten, Abzeichen, Überblick |
| Statistik | Wertung, Zählkurve, Fehlerbild, Bilanz gegen die Figuren, Spiele |
| Mehr | Einstellungen, Abendprotokoll, Blatt eingeben, Handbuch, Herkunft |

Quer als Leiste links (96 breit, Zeichen mit Wort), hoch als Leiste unten (76 hoch). Mit dem Gamepad wechseln L1/R1
den Bereich. Im Spiel und in einer Lektion gibt es die Leiste nicht, nur den runden Zurück-Knopf oben links.

Die Begrüßung nennt keinen Namen, solange keiner eingetragen ist („Guten Abend“); ein Name lässt sich unter „Mehr“
eintragen (freiwillig, bleibt auf dem Gerät).

## 4. Querformat

- `Ui` bekommt zwei Lagen: `PORTRAIT` (720 × 1280) und `LANDSCAPE` (1280 × 720, auf 16:10 wächst die Höhe bis
  1280 × 800, sodass der Filz das Fenster füllt). Quer ab Seitenverhältnis 1,1 wie bisher. Die Naht
  (`beginFrame( split, seam )`, `Ui::seam()`, `App::seamOf()`) entfällt am Ende ganz.
- Bildschirme zeichnen in benannte Rechtecke, die ein Layout je Lage liefert (`Layout.h`, z. B. `table().hand`,
  `table().trick`, `table().tools`). Die Zeichenlogik gibt es einmal, nur die Rechtecke unterscheiden sich.
- Eine Randabdunklung über die ganze Fläche.
- Zielgrößen: jede Schaltfläche mindestens 64 × 64 Einheiten im Hochformat, 56 hoch im Querformat; Abstand
  mindestens 8.
- Eine Eingabeschicht in `Ui`: welche Bedienart zuletzt benutzt wurde (Touch, Maus, Tastatur, Pad); danach richten
  sich Fokusring, Überfahr-Effekte und die Hinweiszeile unten.

Bildschirme quer (Maße aus dem Entwurf):

| Bildschirm | Aufteilung |
|---|---|
| Spieltisch | Tisch in der Mitte mit hellerem Lichtfleck; Gegner oben, links, rechts mit Medaillon (64), Name (20) und Kartenzahl; der Stich groß in der Mitte (Karten 112 breit, leicht gedreht, die führende mit Goldrand); das eigene Blatt unten als Fächer über die Breite (Karten 128 bis 150, spielbare hell und angehoben, übrige abgedunkelt); links oben die Tafel „Spickzettel“ (nur wenn an); rechts die Ansage als Hauptaktion und drei runde Werkzeuge; oben rechts Marken für Ansagen und Spielart; Tipptext als Tafel über den Werkzeugen |
| Vorbehalt | drei Spalten: Figuren am Tisch, eigenes Blatt groß, Wahl (Gesund als Hauptaktion, Soli als Nebenaktionen) |
| Ergebnis | links Augenbalken und Wertung, Mitte Punkteliste mit Medaillons, rechts Aktionen („Nächstes Spiel“ als Hauptaktion) |
| Lektion | links zwei Drittel für Karten und Stich (Karten 166 breit), rechts dauerhaft die Antworttafel (Frage, Eingabe, Zahlenfeld oder Wahlkacheln, Hauptaktion „Prüfen“/„Weiter“); oben ein Fortschrittsband je Aufgabe (Minze, Bernstein, Gold für die laufende) |
| Kladde, Statistik | Tafeln in zwei bis drei Spalten, lange Listen rollbar |
| Auswertung | Liste links, die Stelle rechts zugleich |
| Einstellungen | zwei Spalten mit Tafeln; jede Zeile mindestens 56 hoch, Schalter und Stufen als Marken statt Text im Knopf |
| Blatt eingeben | Kartenraster links, Urteil rechts groß |

## 5. Phasen

Reihenfolge wie hier. Jede Phase endet mit Tests, Bildern in 720 × 1280, 1280 × 720, 1280 × 800 und 1920 × 1080
und einem lokalen Commit. Nach P2, P4 und P7 spielt Rene (Deck, PC, Telefon).

| Phase | Inhalt | Fertig, wenn |
|---|---|---|
| P1 | **Bausteine:** Farben, Schriften, Filz mit Lampenlicht, Schatten-Textur, Zeichen-Atlas, die Bausteine aus Abschnitt 3 in `Ui`/`Widgets` (Pille in drei Rängen, Werkzeugknopf, Tafel, Kachel, Marke, Ring, Balken, Zifferntaste, Drück-Bewegung); Querformat-Leinwand und Layout-Rechtecke; ein Musterbildschirm `--screen bausteine` | der Musterbildschirm sieht in allen vier Größen aus wie die Bausteine-Tafel des Entwurfs |
| P2 | **Navigation und Startseite:** fünf Bereiche (Leiste links/unten), Bereich „Lernen“ mit „Weiter lernen“, Lehrgangskacheln und Lektionsliste als Kacheln; Titelbildschirm; „Mehr“ mit Einstellungen im neuen Stil. **Spielprobe Rene** | Startseite wie im Entwurf, quer und hoch; alle alten Ziele erreichbar |
| P3 | **Spieltisch:** quer wie in Abschnitt 4, hoch im neuen Stil; Geben, Sprechblasen, Stichflug auf die neuen Plätze; Vorbehalt und Ergebnis | ein ganzes Spiel im Autoplay in allen Größen, nichts überlappt; `--record` läuft weiter |
| P4 | **Lektionen:** Antworttafel, Fortschrittsband, Rückmeldung in Minze/Bernstein; alle Aufgabentypen, `PlayView`, „Meine Fehler“, Einstufung, Zählprobe, Spiel des Tages. **Spielprobe Rene** | je Aufgabentyp eine Lektion in allen Größen angesehen |
| P5 | **Übrige Bildschirme:** Kladde, Statistik, Auswertung, Abendprotokoll, Blatt eingeben, Einführung. Danach die Naht ausbauen | kein Aufruf von `seam` mehr im Code |
| P6 | **Bedienarten** (Abschnitt 6) | die Prüfliste ist je Bedienart abgehakt |
| P7 | **Abschluss 1.4.0:** Handbuch-Bilder und Titelbilder der README neu, Trailer neu aufgenommen, Steam-Bilder prüfen, Pakete, Deck. **Spielprobe Rene**, dann Veröffentlichung | Tests, drei Builds, Pakete; Renes OK |
| P8 | **Ausbau** nach Wahl aus Abschnitt 7 | je Punkt eigenes Kriterium |

Hinweise für die Umsetzung:

- Die Autoplay-Schalter (`--screen …`, `--lesson …`, `--frames`, `--shot`, `--size`, `--record`, `--pad`) bleiben; sie
  sind die Prüfwerkzeuge. Für jeden neuen Bildschirm ein Bild je Größe ansehen.
- Texte bleiben in `assets/text/de.txt`. Knopftexte kürzen, wo ein Zeichen das Wort trägt.
- Die Handbuch-Werkzeuge (`tools/manual`) und die Video-Werkzeuge (`tools/video`) hängen an Bildschirmnamen und
  Bildzahlen; am Ende von P5 anpassen.
- Android: Atlasgrößen und Texturen klein halten (APK heute 29 MB).

## 6. Bedienarten (P6)

### Touch (Telefon, Deck-Bildschirm)

- Alle Ziele mindestens 48 dp (über die Leinwandgrößen aus Abschnitt 4).
- Listen wischen mit Schwung und sanftem Anschlag; ein Tipp hält das Rollen an.
- Karte spielen: der erste Tipp hebt die Karte (sie liegt dann ganz frei), der zweite spielt sie (seit der Nacharbeit
  nach P7; vorher ein Tipp); nach oben ziehen spielt sofort; lange drücken vergrößert die Karte.
- Android: Zurück-Taste/-Geste = Zurück des Bildschirms; im laufenden Spiel mit Nachfrage. Aussparungen und runde
  Ecken beachten (sichere Ränder).
- Keine Überfahr-Effekte, kein Fokusring.

### Maus und Tastatur (PC)

- Überfahren hellt auf; spielbare Karten heben sich beim Überfahren leicht.
- Tastatur: Ziffern tippen Zahlen ein und wählen Antwort 1 bis 4; Karten der Hand mit 1 bis 0 (Q, W für elfte,
  zwölfte); Enter/Leertaste = Hauptaktion; Esc = zurück; T = Tipp, S = Spickzettel, Z oder Rücktaste =
  Zurücknehmen; Pfeile bewegen den Fokus; Strg+1 bis 5 wechselt den Bereich.
- Rechtsklick = zurück (im Spiel mit Nachfrage). Mausrad rollt die Liste unter dem Zeiger.
- F11 und Alt+Enter Vollbild; Alt+Enter darf nicht zugleich „Enter“ auslösen (heutiger Fehler auf dem Titel).
- Die Hinweiszeile unten zeigt die wichtigsten Tasten, solange zuletzt die Tastatur benutzt wurde.

### Gamepad (Steam Deck)

- Fokus ist sofort sichtbar, wenn ein Pad zuletzt benutzt wurde (auf dem Deck von Anfang an); goldener Ring.
- Hinweiszeile unten mit farbigen Knopfzeichen (A, B, X, Y, L1, R1), wie im Entwurf.
- Feste Belegung im Spiel: A spielen/bestätigen, B zurück, X Tipp, Y Spickzettel, Auswahl-Taste Zurücknehmen,
  L1/R1 Karte links/rechts; hoch/runter wechselt zwischen Hand und Knöpfen und trifft von den Knöpfen aus immer
  die Hand.
- Bereiche und Reiter mit L1/R1, Listen seitenweise mit L2/R2.
- B und Start verlassen ein laufendes Spiel oder eine Lektion nur nach Nachfrage („Spiel verlassen? Es wird
  gespeichert und geht später weiter.“); die Nachfrage ist ein kleiner Dialog im neuen Stil, auch für Touch und
  Maus.
- Zahlenfeld: Steuerkreuz wählt Ziffern, X löscht, Y zeigt den Stich noch einmal.

### Prüfliste (je Bedienart einmal ganz durchgehen)

Start bis Startseite · Bereiche wechseln · eine Lektion mit Zahlenfeld · eine mit Wahlkacheln · eine
Spiel-Lektion · freies Spiel mit Vorbehalt, Ansage, Tipp, Spickzettel, Zurücknehmen, Ergebnis · Auswertung mit
„Von hier neu spielen“ · Kladde, Statistik · Einstellungen (jede Zeile) · Blatt eingeben · Abendprotokoll ·
Verlassen mit Nachfrage.

## 7. Weitere Ideen (P8, nach Renes Wahl)

Nach Nutzen fürs Lernen geordnet:

| Nr. | Idee | Nutzen | Aufwand |
|---|---|---|---|
| I1 | **Doppelkopf von null:** kurzer Einstieg für Leute, die das Spiel noch nicht kennen (Trumpf und Fehl, Bedienen, Parteien, ein geführtes erstes Spiel mit offenen Karten) | öffnet die App für Anfänger | mittel |
| I2 | **Tagesziel:** „Heute: 2 Wiederholungen, 1 neue Lektion, 1 Spiel“ als Ausbau von „Weiter lernen“; ohne Druck, ohne Drohung mit der Serie | Orientierung, Regelmäßigkeit | gering |
| I3 | **Nachschlagen:** Regeln und Begriffe (Dulle, Fuchs, Karlchen, Absagen, Wertung) als Karteikarten, von jeder Erklärung aus erreichbar; Quelle TSR mit Abschnitt | weniger Rätseln bei Fachwörtern | gering |
| I4 | **Mehr Hausregeln:** Armut, Karlchen fangen, Hyperschweine, Pflichtsolo-Runde – nur was Renes Runde spielt; einzeln schaltbar | Übung passt zum echten Tisch | mittel je Regel |
| I5 | **Rückblick:** Verlauf der Wertung und der Zählquote als Kurve, „vor vier Wochen / heute“ | sichtbarer Fortschritt | gering |
| I6 | **Mehrere Profile** auf einem Gerät (Familie, Stammtisch) | Deck/Tablet teilen | gering |
| I7 | **Partie teilen:** eine Partie als kurzer Text-Code; ein anderer spielt dasselbe Blatt gegen dieselben Figuren und vergleicht | Gesprächsstoff am Stammtisch | mittel |
| I8 | **Figuren lebendiger:** mehr Sprüche je Figur (zum Fuchs, zum verlorenen Solo), kleine Mimik am Medaillon, gemalte Gesichter statt Emblemen (lokal mit FLUX, erfundene Figuren) | Stimmung | gering bis mittel (Grafikkarte) |
| I9 | **Farbenblind-Hilfe:** Vier-Farben-Blatt (Karo orange, Kreuz grün) als Einstellung | Zugänglichkeit | gering |
| I10 | **Telefon-Tempo messen:** eingebauter Messlauf (Zeit je Aufgabe und je Bot-Zug); danach Stichproben und Suchtiefe der teuren Lektionen (S5, S7) anpassen | keine Hänger am Telefon | gering |
| I11 | **Englische Oberfläche** | von Rene zurückgestellt (11.12.2026) | – |

Empfehlung für P8: I2, I3 und I10 zuerst (klein, hoher Nutzen), dann I1.

## 8. Entscheidungen für Rene vor dem Start

1. Gefällt die Richtung des Entwurfs (`docs/design/mockup_1.4.png`)? Was soll anders sein (Farben, Rundungen,
   Serifenschrift in den Titeln)?
2. Zeichen: Tabler Icons (MIT) oder eigene?
3. Veröffentlichung: 1.3.0 jetzt veröffentlichen und 1.4.0 als großes Update nachschieben – oder mit der ersten
   Veröffentlichung auf 1.4.0 warten?
4. Welche Ideen aus Abschnitt 7 sollen in P8?

## 9. Offene Punkte aus 1.3.0, die mit erledigt werden

- Musik und Stimmen sind noch nicht angehört (Lautstärken in `Audio.cpp` sind Schätzwerte).
- Symbol der Steam-Verknüpfung auf dem Deck fehlt (Steam muss dafür geschlossen sein).
- Veröffentlichung (GitHub-Release, itch.io, YouTube) wartet auf Renes OK (Entscheidung 3).

## 10. Stand der Umsetzung

### P1 Bausteine (18.12.2026)

Fertig: `--screen bausteine` zeigt alle Bausteine in 720 × 1280, 1280 × 720, 1280 × 800, 1920 × 1080 und
2560 × 1080 (dort mittig, der Filz füllt das ganze Fenster). Die alten Bildschirme laufen unverändert weiter, tragen
aber schon das neue Aussehen (Knöpfe als Pillen, Tafeln aus Glas, Filz mit Lampenlicht, Tafel-Überschriften in
Fraunces, weiche Schatten unter Karten).

Für die nächsten Phasen:

- **Farben** in `src/app/Theme.h` (`theme::…`, `theme::feltOf( Tischdecke )`); die alten Namen `colours::…` zeigen
  auf die neuen Werte.
- **Querformat:** ein Bildschirm meldet sich in `App::canvasOf()` mit `CanvasE::LANDSCAPE` an; `frame()` ruft dann
  `Ui::beginFrame( CanvasE::LANDSCAPE )` statt `beginFrame( true, seamOf() )`. Die Leinwand ist 1280 × 720 bis 800
  auf breiten Fenstern, sonst 720 × 1280 (`Ui::layer()`, `Ui::canvasWidth()`, `Ui::canvasHeight()`, `Ui::fit()`).
- **Layouts:** je Bildschirm ein Struct benannter `RectT` und eine Funktion in `Layout.h`, die es aus `Ui::fit()`
  füllt (Muster: `bausteineLayout()`); Hilfen `inset`, `takeTop`, `takeBottom`, `columns`, `rows` in `Canvas.h`,
  ohne raylib und getestet (`tests/test_canvas.cpp`).
- **Bausteine** in `Ui`: `pill( box, text, PillE::PRIMARY|SECONDARY, IconE )`, `toolButton( mitte, IconE, Wort, an )`,
  `glass( box, 22, GlassE::PLAIN|HIGH|GOLDEN|FLOATING )`, `tile( box, IconE, Titel, Zeile, Anteil )`,
  `chip( x, y, Text, IconE, ChipE::NEUTRAL|GOLDEN|MINT|AMBER, Ausrichtung )`, `progressRing`, `progressBar`,
  `progressBand( box, { BandE… } )`, `numberKey( mitte, Ziffer, IconE, Akzent )`, `feedbackGlow( box, Radius, richtig,
  Alter )`, `hintLine( { HintT{ { PadE::A }, { "Enter" }, Wort } … } )`, `heading()` für Abschnittsüberschriften,
  `icon( IconE, mitte, Größe, Farbe )`, `shadow()`, `fillRounded()` für Verläufe. Drück-Bewegung, Überfahren (nur nach
  Mausbenutzung) und der Fokusring in der Form des Knopfs sind eingebaut. `Ui::input()` sagt, welche Bedienart zuletzt
  benutzt wurde (auf dem Deck von Anfang an Pad).
- **Schrift:** `draw`, `width`, `drawWrapped`, `measureWrapped` haben einen weiteren Parameter `FontE`
  (`TEXT` Vorgabe, `MEDIUM`, `SEMIBOLD`, `TITLE`); `fitted()` verkleinert bis zur Breite.

Abweichungen vom Plan:

- **Schärfe:** statt zweier Atlanten je Stärke gibt es Atlanten in fünf festen Pixelgrößen (36 bis 180), jeweils erst
  bei Bedarf erzeugt; gezeichnet wird aus dem kleinsten, der mindestens so groß ist wie der Text in der
  Leinwand-Textur. Die Leinwand-Textur hat jetzt die doppelte Pixelzahl des Fensters (statt fest 1440 × 2560;
  höchstens 4096, am Telefon 2560) und wird beim Zeigen verkleinert: Schrift und runde Kanten bleiben in jeder Größe
  scharf und glatt. Kein SDF (bräuchte einen Shader je GL-Version und zeichnet kleine Schrift schlechter).
- **Filz für alle Bildschirme:** der Filz wird über das ganze Fenster gelegt und jede Hälfte der geteilten Ansicht
  zeigt den Teil, der unter ihr liegt; damit sind auch die alten Bildschirme quer ohne Kanten und ohne doppelte
  Randabdunklung (B1 ist schon behoben, nicht erst ab P5).
- **Schlechtes Ergebnis in Bernstein:** `colours::Bad` ist jetzt Bernstein (kein Rot), wie im Plan für „daneben“.
- **Zeichen:** 57 statt etwa 40 (die Liste des Auftrags und ein paar Reserven: Pfeile, Pause, Uhr, Pokal, Ton aus).
  Gerastert mit Inkscape (`tools/make_icons.py`), Zellen 128, Zeichen 120 Pixel, Atlas 1024 × 1024 mit Mipmaps.
- **Fraunces** als feste Stufe aus der variablen Datei geschnitten (Gewicht 600, optische Größe 72, SOFT 0, WONK 0)
  und auf Latin-1 gekürzt: `tools/make_fonts.py` (braucht fontTools).
- **Tischdecke:** Blau und Weinrot sind eigene Werte in denselben drei Stufen (`theme::feltOf`).

Offen:

- Die Hinweiszeile erscheint nur auf dem Musterbildschirm; die Einträge je Bildschirm kommen mit P2 bis P6.
- Tastatur und Rechtsklick (P6) sind noch nicht belegt; `Ui::input()` erkennt die Tastatur aber schon.
- Die Titel der alten Bildschirme sind noch Barlow; sie wechseln mit ihrer Umstellung.
- APK nach P1: 30,9 MB (vorher 29 MB; Schriften, Zeichen-Atlas).

### P2 Navigation und Startseite (18.12.2026)

Fertig: Die Startseite (`ScreenE::HOME`, neu in `src/app/Home.cpp`) hat fünf Bereiche – Lernen, Spielen, Kladde,
Statistik, Mehr – quer als Leiste links (96 breit, App-Zeichen oben, Mehr unten), hoch als Leiste unten; der Bereich
ist gold markiert. L1/R1 und Strg+1 bis 5 wechseln ihn (auch aus Kladde und Statistik heraus). Titel, Startseite,
Lektionsliste, Spielen und Mehr zeichnen auf der Querformat-Leinwand. Angesehen in 720 × 1280, 1280 × 720,
1280 × 800, 1920 × 1080 und 2560 × 1080, mit neuem, halbem und ganz geschafftem Fortschritt.

- **Lernen:** Begrüßung nach Tageszeit, Rang (Titel · Ort), Marken für Serie und Abzeichen (nur wenn über 0);
  „Weiter lernen“ mit Ring und Hauptaktion „Weiter“; Karte „Freies Spiel“ mit den drei Medaillons, Stufe und
  Wertung („Weiterspielen“, sobald eine Runde liegt); kleine Karten nur für das, was etwas zu tun hat; die sechs
  Lehrgänge als Kacheln („n von m“ bzw. „neu“, Balken). Eine Kachel öffnet die Lektionen des Lehrgangs: je Lektion
  eine Tafel mit Ring (Stufe, Haken, Schloss), Marke (neu, läuft, Prüfung läuft, geschafft, gesperrt), Name und
  einer Zeile; gesperrte nennen, wonach sie sich öffnen. Zurück (Knopf, B, Esc) führt zu Lernen.
- **Empfehlung** (`trainer::recommend`, `src/trainer_core/Recommend.h`, Tests in `tests/test_recommend.cpp`):
  1. Einstufung, solange sie fehlt und noch keine Lektion gespielt wurde; 2. Wiederholen, wenn etwas fällig ist
  (höchstens 10 Aufgaben, wie `reviewTasks`); 3. die angefangene, nicht geschaffte Lektion, zuerst die zuletzt
  gespielte (`m_choices["last.lesson"]`, gesetzt in `startSession`); 4. die nächste offene, noch nicht begonnene
  Lektion in der Reihenfolge der Lehrgänge; 5. alles geschafft: Spiel des Tages, wenn heute offen, sonst freies
  Spiel. `trainer::todo` liefert die kleinen Karten, `trainer::courseCount` die Kacheln.
- **Spielen:** freies Spiel mit Gegnerstufe, Spielart (freie Runde / Turnier) und Zählfrage als Wahlleisten und der
  Hauptaktion; Spiel des Tages; „Meine Fehler“. Der Vorbehalt bietet dieselben Schalter weiter an.
- **Mehr:** „Weiteres“ (Abendprotokoll, Blatt eingeben, Handbuch, Herkunft – die beiden letzten als Textseiten),
  dann die Einstellungen in vier Tafeln: Regeln, Ton und Musik, Anzeige, Fortschritt. Jede Zeile 64 hoch (hoch 80),
  Werte als Wahlleiste (`Ui::segmented`); Tischdecke und Kartenrücken als Knopf mit dem Wert, der weiterschaltet,
  darunter die Vorschau. Alle bisherigen Einstellungen samt Export/Import sind da; der alte Bildschirm
  `settings()` ist entfernt, `--screen settings` öffnet Mehr.
- **Titel:** Bild links (quer) bzw. oben (hoch), das in den Filz ausläuft, Logo, Zeile, Hauptaktion „Los geht's“,
  Hinweiszeile. Alt+Enter startet nicht mehr zugleich.
- **Bausteine dazu:** `Ui::beginScroll`/`endScroll` (Mausrad, Ziehen, der Fokus des Pads rollt mit; Boxen außer Sicht
  nur fürs Pad), `Ui::segmented`, `Ui::card` (Glas zum Antippen), `Ui::preferFocus` (wo der Fokus beginnt: auf
  „Weiter“), `Ui::shoulder`, `Ui::padPressed`, `hintLine( …, links )`; `areaLayout()` in `Layout.h`.
- **Prüfhaken:** `--screen holdspielen`, `holdmehr`, `holdmanual`, `holdcredits`, `holdcourseA` … `holdcourseT`,
  `holdscrollA` … `holdscrollT` und `holdscrollM` (ans Ende gerollt). `holdhome`, `settings`, `title`, `--lesson`,
  `--screen free…`, `kladde`, `stats`, `log`, `handentry` laufen wie zuvor; der Autoplay-Lehrgang startet weiter
  von der Startseite (Bereich Lernen). `tools/manual/shots.txt` und `tools/video/make_video.py` brauchten keine
  Änderung (Namen gleich; „home“ und „settings“ zeigen nun Lernen und Mehr).

Abweichungen vom Plan:

- **Leiste hoch 112 statt 76:** Die Hochformat-Leinwand ist 720 breit, der Entwurf 405 (× 1,78); 76 Einheiten wären
  am Telefon unter 48 dp. Schrift dort entsprechend größer (Wörter 20, Nebentext 21 bis 22).
- **Hinweiszeile nur quer** (hoch läge sie über der Leiste; am Telefon gibt es weder Pad noch Tastatur). Für die
  Tastatur zeigt sie nur, was schon geht: Strg+1–5 und Esc; Enter und Pfeile bewegen den Fokus erst mit P6.
  Y öffnet auf Lernen das freie Spiel (wie im Entwurf).
- **Einstufung** wird nur empfohlen, solange noch nichts gespielt wurde (wer mit A1 begann, soll nicht zurück).
- **Keine Doppelung:** Was „Weiter lernen“ schon anbietet (Wiederholen, Spiel des Tages), fehlt unter den kleinen
  Karten.
- **Zählprobe „fällig“** ist neu festgelegt: ab 3 geschafften Augen-Lektionen und 14 Tage nach der letzten
  (`ProbeAfter`, `ProbeEvery`, Startwerte).
- **Spielen:** Die Spielart zu wechseln beginnt sofort eine neue Liste und gibt neu (wie im Vorbehalt); während
  eines laufenden Spiels sind Spielart und Gegnerstufe gesperrt („erst nach dem Spiel“).
- **Fokus:** Links/rechts bleiben in ihrer Reihe, solange dort etwas liegt (`Focus.cpp`, gilt für alle
  Bildschirme; Test ergänzt). Ein Loslassen nach Ziehen (über 14 Einheiten) zählt nirgends mehr als Tippen.
- **Kacheln:** Schrift der Kachel 22/17 statt 21/15 (nie unter 16); quer wachsen die Lehrgangskacheln in den Platz
  darunter (130 bis 166 hoch, z. B. auf 1280 × 800).
- **Layout:** `Layout.h` liefert den Rahmen der Bereiche (`areaLayout`: Leiste, rollbarer Bereich, Seite,
  Hinweiszeile); die Seiten teilen ihn mit `columns()` selbst auf, weil ihre Höhe vom Inhalt abhängt (Karten, die
  wegfallen; Schriftgröße).
- **Name in der Begrüßung** (Abschnitt 3) ist nicht gebaut; die Begrüßung nennt keinen Namen.

Offen für Renes Spielprobe (Deck, PC, Telefon):

- Reihenfolge der Empfehlung, Abstand der Zählprobe, welche kleinen Karten erscheinen.
- B auf „Lernen“ beendet das Programm wie bisher auf der Startseite (ohne Nachfrage; die Nachfrage kommt mit P6).
- Auf Fenstern breiter als 16:9 (2560 × 1080) steht die Leinwand mittig: die Leiste liegt dann nicht am Fensterrand.
- Kladde und Statistik sind noch die alten Bildschirme (P5); ihr Zurück führt in den Bereich, aus dem man kam.
- Handbuch und Herkunft sind kurze Texte; das Handbuch selbst (Bilder, Kapitel) wird erst mit P7 neu gemacht.
- APK nach P2: 30 578 KB (Android-Build ohne Installation).

### P3 Spieltisch, Vorbehalt, Ergebnis (18.12.2026)

Fertig: Das freie Spiel (`ScreenE::FREE`) zeichnet auf der Querformat-Leinwand: Spieltisch, Vorbehalt und Ergebnis
quer wie im Entwurf, hoch mit denselben Bausteinen. Angesehen in 720 × 1280, 1280 × 720, 1280 × 800 und
1920 × 1080: Geben, Vorbehalt (auch mit Hochzeit), erster Stich, Stich mit Sprechblase, Karte im Flug, Stich auf dem
Weg zum Gewinner, Tipp (`freetip`), Spickzettel (`freeaids`), Zählfrage (mit `--record`, Frage und Antwort), Ergebnis,
Übungsstellung; mit Neunen (12 Karten, Hochzeit) und mit einem Solo einer Figur.

- **Layouts** in `Layout.h`: `fanLayout()` (n Karten in einer Fläche: Breite nach Anzahl 150 bis 128 quer, 112 bis
  100 hoch, Überlappung, Bogen, äußere Karten bis 6° gedreht), `tableLayout()`, `reserveLayout()`,
  `resultLayout()`, je für beide Lagen; Tests in `tests/test_canvas.cpp` (Fächer mit 1 bis 12 Karten in allen
  Größen: in der Fläche, geordnet, mittig, Streifen zum Tippen mindestens 40; Rechtecke des Tisches, des Vorbehalts
  und des Ergebnisses auf der Leinwand und überschneidungsfrei).
- **Spieltisch quer:** links oben der runde Zurück-Knopf, „Freies Spiel“ und „Spiel n · Stich k von m“; rechts oben
  Marken für die Ansagen („Re angesagt · Greta“, „Re: keine 90 · …“; gold für Re), Schweine und die Spielart; Gegner
  oben, links, rechts mit Medaillon (64), Name (20, halbfett; wer dran ist, gold mit atmendem Ring), Partei (wenn
  bekannt, in ihrer Farbe) und „n Karten“ als Text; der Stich groß in der Mitte (112 breit, 120 auf 16:10, je Platz
  leicht gedreht, die führende Karte mit Goldrand, die gewinnende leuchtet); die Hand als Fächer zwischen den
  Seitenspalten; darüber die Zeile „Du bist dran · du spielst mit Greta“ (bzw. „Anton ist dran · du bist Kontra“,
  „du spielst allein“); links die Tafel „Spickzettel“, rechts die Ansage als goldene Pille (nur wenn erlaubt), drei
  runde Werkzeuge Tipp, Zettel (gold, wenn an), Zurück, darunter der Tipp mit Grund als Tafel; unten die
  Hinweiszeile (Pad: A Spielen, L1 R1 Karte wählen, B Zurück; Tastatur: Esc Zurück).
- **Hand:** spielbare Karten hell, die übrigen abgedunkelt (62 %); die Karte unter der Maus bzw. am Cursor des Pads
  hebt sich, bekommt einen Goldrand und liegt obenauf; die Karte des Tipps ist angehoben. Getippt wird der sichtbare
  Streifen jeder Karte. Schweine-Sortierung wie bisher (`handOrder`).
- **Bewegung:** Geben (Päckchen vom Geber, die Hand fächert und dreht sich auf), Karte aus der Hand oder vom Platz in
  den Stich (dreht sich dabei in ihre Lage), Stich zum Gewinner, Leuchten der Gewinnkarte, „Fuchs!“, „Karlchen!“,
  „Doppelkopf!“, Klänge und Stimmen, das Tempo unter `--record` – alles an den neuen Plätzen. Neu in `Ui`:
  `turn()`/`unturn()` (gedreht zeichnen).
- **Sprechblasen** aus Papier mit Goldrand: quer an der inneren oberen Ecke der seitlichen Medaillons, links neben dem
  gegenüber, für den Spieler über der Hand links; hoch über den seitlichen Medaillons.
- **Zählfrage:** Glastafel mit runden Zifferntasten (`numberKey`), Löschen und OK; quer in der rechten Spalte (Ansage,
  Werkzeuge und Tipp weichen solange), hoch über Hand und Werkzeugen. Ergebnis als Marke in Minze bzw. Bernstein,
  dann „Weiter“. Ziffern, Rücktaste und Enter auf der Tastatur.
- **Spickzettel:** Inhalt wie bisher (hohe Trümpfe draußen, Trumpf draußen/gespielt/bei dir mit den Freien,
  Fehlfarben), als Glastafel; die Einträge fließen in neue Zeilen; Schrift 16 bis 18 (hoch ein Zehntel größer).
  Der Schalter ist jetzt das Werkzeug „Zettel“.
- **Vorbehalt quer** in drei Spalten: Figuren (Medaillon, Name, „gibt“ als Marke, Spielweise, Liste,
  „Pflichtsolo offen“ als Marke), das eigene Blatt groß (Karten 160 bis 130) mit Gegner/Spielart darüber und
  Zählfrage darunter als Wahlleisten, die Wahl (Gesund bzw. „Hochzeit ansagen“ als Hauptaktion, stille Hochzeit und
  die sieben Soli als Nebenaktionen). Hoch dieselben Teile untereinander.
- **Ergebnis quer:** links Augenbalken (Re gold von links, Kontra blau von rechts, 30/60/90, 120 | 121) und Wertung,
  Mitte die Punkteliste mit Medaillons, rechts „Nächstes Spiel“ und die Nebenaktionen „Partie auswerten“, „Als
  Text“, „Spielstatistik“, „Zurück“. Übungsstellungen: „Neues Spiel“, „Zur Auswertung“, „Zurück“ und der Hinweis
  „Übungsstellung – zählt nicht“ (auch in der Kopfzeile).
- **Prüfhaken:** `--screen free`, `freedeal`, `freetip`, `freeaids`, `freereview`, `freestelle`, `freepractice`,
  `freelist`, `--record`, `--pad` laufen wie zuvor; die Zeitpunkte des Ablaufs sind unverändert, daher brauchten
  `tools/manual/shots.txt` und `tools/video/make_video.py` keine Änderung. Auswertungsliste und „Stelle“ sind noch
  die geteilte Ansicht von 1.3 (P5).

- **Nachbesserung Zeile über der Hand:** Sie liegt nun mit Abstand zwischen Stich und Hand (quer 40 statt 30 über
  der angehobenen Hand, die eigene Stichkarte endet 12 darüber; hoch entsprechend) und auf einer dunklen Pille,
  lesbar auch unter einer Karte im Flug. Test: Die Zeile schneidet weder die (gedrehten) Stichplätze noch eine
  angehobene Karte der Hand (1 bis 12 Karten, alle Größen).

Abweichungen vom Entwurf:

- **Hand nur im mittleren Band** (quer 272 bis 1008): So bleiben Spickzettel und Tipp links und rechts bis zur
  Hinweiszeile frei; bei 12 Karten liegen sie dafür enger (Streifen 57).
- **Hinweiszeile quer immer eingeplant:** Der Fächer endet über ihr, auch wenn sie (Touch, Maus) nicht erscheint; im
  Entwurf liegen die Karten unter ihr.
- **Ansage-Pille** so breit wie die rechte Spalte (236) statt nach Textbreite – gleiche Kante wie die Werkzeuge.
- **Keine X/Y-Hinweise:** Die Hinweiszeile nennt nur, was heute geht (X Tipp, Y Zettel kommen mit P6).
- **Kartenzahl als Text** („7 Karten“) statt des kleinen Fächers aus Rücken.
- **Hochformat:** keine Hinweiszeile (wie P2); Stichkarten 104 breit, Hand 112 bis 100, Schrift größer als quer
  (Namen 24, Zeile über der Hand 26, Tipp 24/26, Spickzettel 20); Tipp und Spickzettel teilen sich den Platz unter
  den Werkzeugen.
- **Zeile über der Hand** nennt auch, wer dran ist, wenn es nicht der Spieler ist, und den Partner, sobald er
  bekannt ist (Entwurf: nur „Du bist dran · du spielst mit Greta“).

Offen für Renes Spielprobe:

- Größe der Hand und des Stichs auf dem Deck; ob die gedrehten Karten beim Tippen am Rand stören (getippt wird der
  ungedrehte Streifen).
- Mit dem Pad landet der Fokus zu Beginn auf dem Zurück-Knopf, solange keine Karte spielbar ist; L1/R1 springen in
  die Hand, sobald der Spieler dran ist (Feinschliff mit P6). Das Handbuchbild `padfree` zeigt deshalb den
  Zurück-Knopf mit Fokus.
- Spickzettel und Tipp zugleich im Hochformat: Bei langen Gründen wird der Spickzettel unten abgeschnitten (selten).
- Ein eigenes Solo des Spielers ließ sich im Autoplay nicht herbeiführen; Solo einer Figur und Hochzeit sind
  angesehen.

### P4 Lektionen (18.12.2026)

Fertig: Jede Sitzung (Lektion, Einstufung, Zählprobe, Spiel des Tages, Wiederholen, Fehlertraining, „Meine Fehler“)
und ihr Ergebnis zeichnen auf der Querformat-Leinwand (`ScreenE::SESSION`, `RESULT`), neu in `src/app/Lesson.cpp`.
Der Ablauf (`startTask`, `advance`, `answer`, `finishTask` in App.cpp) und die Zeitpunkte des Autoplays sind
unverändert. Angesehen in 1280 × 800 und 720 × 1280 je Aufgabentyp, dazu 1280 × 720 und 1920 × 1080 je Eingabeart,
Schriftgröße 140 % in beiden Lagen, Gamepad-Fokus und Hinweiszeile.

- **Layout** (`Layout.h`): `lessonLayout()` (Zurück-Knopf, Titel mit Zeile, Fortschrittsband, „Aufgabe n von m“,
  Bühne, Antworttafel, Einführungs-/Ergebnisfläche, Hinweiszeile; quer Bühne 832 breit links, Tafel 372 rechts wie im
  Entwurf; hoch Bühne oben 472, Tafel darunter), `crossLayout()` (ein Stich um die vier Plätze mit den Namen),
  `rowLayout()` (Karten in einer Reihe, bei Platzmangel überlappend), `gridLayout()` (Karten in Reihen),
  `keypadLayout()`/`keypadHeight()` (Zahlenfeld 4 × 3). Tests in `tests/test_canvas.cpp`.
- **Kopf:** runder Zurück-Knopf, Titel und Beschreibung der Lektion (bzw. der Sitzungsart), Band mit einem Segment je
  Aufgabe (Minze richtig, Bernstein nicht richtig, Gold die laufende); bei einer Sitzung aus einer einzigen Aufgabe
  mit vielen Fragen (Einstufung, Spiel des Tages) ein Segment je Frage. Rechts „Aufgabe n von m“ und während der
  Prüfung die goldene Marke „Prüfung“.
- **Bühne:** Karten in einer Reihe (eine Karte 210, zwei 190, drei/vier 166 breit, leicht gedreht), ein Stich um die
  Plätze (Karten bis 150 breit, Namen als Glasmarken mit Partei in ihrer Farbe, gezählte Seite gold, Gewinnkarte mit
  Rand und weichem Schein), das eigene Blatt klein am Fuß (Karten- und Partner-Lektionen), der Stapel (A3), das Blatt
  als großer Fächer mit seiner Zeile bzw. den Fakten zu K9, Situationen mit der Tischansicht (PlayView) und den Karten
  zur Wahl. Über der Bühne Marken: „Stich k von n“, „Parteien noch unbekannt“, „Solo von …“, Hinweise auf Stufenwechsel
  und Prüfungsbeginn (3,5 s). Am Fuß die Hilfen: Kartenwerte (A1) als Marken, Trumpfreihe (K1, B1), „von links nach
  rechts gespielt“ (K1, wer sticht).
- **Antworttafel** (Glas, immer gefüllt): beim Zeigen „ZÄHLE MIT“ / „DEIN BLATT“ / „SCHAU HIN“ mit dem, was gezählt
  oder beobachtet wird und was gleich gefragt wird, bei Kiebitz und „Wir und die“ die gezählten Plätze als Marken,
  das Werkzeug der Technik und die Hauptaktion („Umdrehen“, „Nächster Stich“, „Weiter“). Bei der Frage: Überschrift
  („FRAGE 2 VON 3“), Frage in Fraunces, darunter die Worte der Situation (Spielführung, „Meine Fehler“), dann die
  Eingabe: Zahlenfeld mit runden Tasten (1 2 3 ⌫ / 4 5 6 0 / 7 8 9 ✓, Feld mit goldener Schreibmarke, „Prüfen“ als
  Hauptaktion; Tastatur: Ziffern, Rücktaste, Enter), Wahlkacheln (bis fünf untereinander, ab sechs in zwei Spalten),
  Plätze zum Markieren als Umschaltkacheln mit „Prüfen“; Karten zur Wahl liegen groß auf der Bühne (antippen; unter
  der Maus heben sie sich), Karten zum Markieren (große Sechs, Füchse/Karlchen) ersetzen den Stich auf der Bühne, auch
  im selbst gespielten Spiel (K8). Nach der Antwort: Marke in Minze („Richtig!“, „Gut geschätzt!“ nur bei Spanne und
  Wette) oder Bernstein mit der richtigen Antwort, „Deine Antwort: …“, die Erklärung, die Probe auf 240 als Marke, die
  Stichverteilung (B2) als Balken; „Nachzählen“ neben „Weiter“. Weicher Schein um die Tafel und die angetippte Antwort.
  Auf der Bühne: richtige Karte mit Minzrand, falsche Wahl mit Bernsteinrand. Lange Texte werden kleiner (bis zu einer
  Untergrenze) und rollen dann in der Tafel.
- **Selbst spielen** (A7, K8, P5, T3, Zählprobe, Spiel des Tages): Stich und Plätze auf der Bühne, die Hand als
  Fächer darunter (spielbare hell), in der Tafel wer dran ist, die eigene Partei, nach welchem Stich die nächste Frage
  kommt, die Hilfen der Stufe 7 als Marken, „Re/Kontra sagen“ als Hauptaktion, „Merkzeichen“ (T3) als Schalter. Bei
  einer Frage bleibt der letzte Stich liegen; die Parteien stehen dann nicht an den Namen (wie bisher).
- **Nachzählen:** die Stiche als Zeilen (Karten, Wert, laufende Summe; nicht gezählte abgedunkelt), quer in zwei
  Spalten ab acht Stichen; in der Tafel, wer gezählt wird, die Summe und „Zur Antwort“.
- **Einführung** (Techniken, Spielführung): breite Tafel mit Ring der Stufe bzw. Zeichen, „Stufe n von m“ bzw. Name
  der Technik, der Text (rollt bei Bedarf), „Los geht's“.
- **Ergebnis:** links Augen und Wertung (Fraunces), Spruch, Gewohnheit, Wettwertung (P4), am Fuß die Aufgaben als
  Band („11 von 12 richtig“); rechts „WIE ES WEITERGEHT“ mit Ring der Stufe (Haken, wenn geschafft), Zustand, die
  Meldungen (Prüfung, Stufe geschafft in Minze, schwerer/leichter, Abzeichen, Einstufung samt „zu langsam“), dann
  „Partie auswerten“, „Weiter üben“ (Hauptaktion) bzw. „Zurück“. Zählprobe, Einstufung, Wiederholen, Training,
  „Meine Fehler“: „n von m“ mit Ring. Spiel des Tages: der Text zum Teilen und „Ergebnis kopieren“. Die Feier beim
  Bestehen einer Stufe: Farbzeichen fallen über die ganze Breite (Beere, Creme, Gold), die rechte Tafel ist golden und
  leuchtet kurz.
- **Hinweiszeile** quer (Pad/Tastatur): A Drücken bzw. Spielen, L1 R1 Karte wählen, 0–9 Ziffer, Enter Prüfen, B/Esc
  Zurück – nur was heute geht.
- **Techniken** im neuen Stil in der Tafel: Zählwerk (Kacheln je Schlüsselkarte), Was fehlt mir (Balken je Farbe),
  Porzellanladen (zwei Reihen), Waage (Balken und runde Tasten −5 −1 +1 +5), Umstecken (Schalter).
- **Prüfhaken:** `--lesson <ID>`, `probe`, `daily`, `mine`, `--screen holdask|holdplay|minehand|mineask|minedone`,
  `--record`, `--pad` laufen wie zuvor. Neu: `--lesson repeat`, `--lesson drill:<Art>` (z. B. `drill:carry`) und
  `--screen holdintro|holdshow|holddone|holdwrong|holdrecount|holdresult` (Einführung, erster gezeigter Schritt, erste
  Rückmeldung, eine absichtlich falsche Antwort, Nachzählen, Ergebnis). Der Autoplay-Lehrgang von der Startseite
  schafft mit frischem Profil in 5000 Bildern dieselben Lektionen wie vorher (A0–A3, K1; 323 Aufgaben).
  `tools/manual/shots.txt` und `tools/video/make_video.py` brauchten keine Änderung (Namen und Zeitpunkte gleich;
  die Handbuchbilder zeigen nun das neue Aussehen).

Abweichungen vom Entwurf und vom Auftrag:

- **Zwölfte Taste ✓ statt 👁:** „Stich noch einmal zeigen“ gibt es während der Frage bisher nicht; es neu
  einzuführen hätte die Lektionen leichter gemacht. Die Taste bestätigt (wie „Prüfen“); das Auge kann mit P6 kommen
  (Plan: Y zeigt den Stich noch einmal). Nachzählen bleibt nach einer falschen Zählantwort.
- **Karten zur Wahl auf der Bühne statt als Kacheln in der Tafel** (Spielführung, K1, Kartenwerte vergleichen,
  „Meine Fehler“): große echte Karten zum Antippen; die Tafel sagt „Tippe die Karte an“. Ebenso die Karten zum
  Markieren.
- **Worte der Situation in der Tafel** (unter der Frage), nicht unter den Karten: so bleibt die Bühne für Tisch und
  Karten, und die rechte Hälfte ist nie leer.
- **Situation ohne Karten** (B5 „Du hast Re gesagt“): das Blatt des vorigen Schritts steht darüber (vorher nur Text).
- **Parteien im selbst gespielten Spiel** werden während einer Frage nicht an die Namen geschrieben (vorher gab es
  dann gar keine Namen), sonst wäre „Wer ist dein Partner?“ (P5) abzulesen.
- **„Gut geschätzt!“** nur noch bei Spanne und Wette; bei Karten mit mehreren richtigen („Meine Fehler“, S-Lektionen)
  heißt es jetzt „Richtig!“.
- **Texte:** `q.big_six` und `q.void` ohne „Antippen, dann OK.“ (das sagt jetzt die Tafel, der Knopf heißt
  „Prüfen“); `msg.easier` neu (Stufe zurück, auch als Hinweis über der Bühne).
- **Hochformat beim Spielen und Nachzählen:** die Bühne wächst über den größten Teil der Tafel (Tafel 434 bzw. 266
  hoch), sonst wären Hand und Stich zu klein.
- **Schriftgröße** wirkt auf Frage, Texte und Kachelbeschriftungen der Tafel, nicht auf Marken und Ziffern.

Offen für Renes Spielprobe (Deck, PC, Telefon):

- Größe der Karten auf der Bühne (Stich bis 150, Reihe 166) und der Zifferntasten (quer 72, hoch 92) auf dem Deck.
- Mit dem Pad beginnt der Fokus auf der „1“ bzw. der ersten Kachel/Karte; zwischen Bühne und Tafel geht es mit dem
  Steuerkreuz (Feinschliff P6). B in einer Lektion geht wie bisher ohne Nachfrage zur Startseite (Nachfrage P6).
- Beim Zeigen bleibt in der Tafel quer Raum frei, wenn kein Werkzeug da ist; ob dort mehr stehen soll.
- Kartenwahl auf der Bühne statt als Kacheln: ob das am Telefon (kleinere Karten) gut zu treffen ist.
- APK nach P4: 31 070 KB (Android-Build ohne Installation).

### P5 Übrige Bildschirme, Naht ausgebaut (18.12.2026)

Fertig: Alle Bildschirme zeichnen auf der Leinwand von 1.4 (`Ui::beginFrame( CanvasE::LANDSCAPE )`: quer 1280 × 720
bis 800 auf breiten Fenstern, sonst 720 × 1280) in die Rechtecke ihres Layouts. Die geteilte Ansicht von 1.3 gibt es
nicht mehr. Angesehen in 1280 × 800 und 720 × 1280 mit frischem, mittlerem und reichem Profil (alle Lektionen
angefangen, zehn Abzeichen, sieben Zählproben, vierzehn Abende, fünf Regel-Einstellungen, drei Turniere, acht
Fehlerarten, alle acht Figuren), oben und ans Ende gerollt; Kladde, Statistik, Auswertung und Blatt eingeben dazu in
1280 × 720 und 1920 × 1080, Statistik und Auswertung in 2560 × 1080; Gamepad-Fokus auf Kladde, Statistik und
Auswertung.

- **Kladde** (`AreaE::KLADDE`, neu in `src/app/Notebook.cpp`) ist eine Seite der Startseite wie Lernen: Leiste
  bzw. Bar bleiben, L1/R1 und Strg+1–5 wechseln, die Seite rollt (Rad, Ziehen, Fokus). Oben „Trefferquote je
  Lektion“: je Lehrgang eine Zeile mit Zeichen, Name und „n von m geschafft“, je Lektion eine Kachel (Kennung,
  Anteil richtig, Tönung und Balken in Minze, Goldrand wenn geschafft, Schloss wenn gesperrt); ein Tipp öffnet die
  Lektionen des Lehrgangs. Darunter quer drei Tafeln nebeneinander (gleich hoch), hoch untereinander: Überblick
  (häufigste Fehlerart mit Anzahl, die letzten fünf Zählproben, „am echten Tisch“), „Schätzung und Ausgang“ (je
  Einschätzung ein Balken mit Raster 0/50/100 %) und „Spiel des Tages“ (Balken der richtigen Zahlen, Punkte der
  Sekunden, Achse 0–2, erstes und letztes Datum, Legende). Zuletzt die zwölf Abzeichen als Medaillen mit Namen
  (verdiente gold, offene blass); ein Tipp oder der Fokus zeigt über den Medaillen, wofür es eins gibt, mit Marke
  „verdient“ bzw. „noch offen“.
- **Statistik** (`AreaE::STATS`, Notebook.cpp): quer zwei Spalten. Links die Wertung groß mit vier kleinen Zahlen
  (Spiele, Turniere, bester Platz, zuletzt), die Zählquote je Woche als zwei Kurven (gold Lektionen, hell freies
  Spiel) mit Raster 0–100 % in Viertelschritten, Datum jeder zweiten Woche und Legende, das Fehlerbild mit allen
  Gründen (Marke „n× · x Pkt“, Rat darunter). Rechts die Bilanz gegen die Figuren (alle, Medaillon, Spiele,
  zusammen, gegen, Punkte in Minze/Bernstein) und alle Spiele nach Regeln und Gegnern. Nichts ist mehr gekappt; jeder
  Eintrag und die beiden oberen Tafeln sind Plätze für den Fokus, so rollt die Seite auch mit dem Pad. Wartende
  Spiele fürs Fehlerbild werden wie bisher eines je Bild nachgerechnet.
- **Auswertung** (neu in `src/app/Review.cpp`, `reviewLayout()`): quer links die Liste (je Zug eine Glaskarte: gelegte
  und bessere Karte klein, „STICH n“, Preis als Bernstein-Marke, „X statt Y“, der Grund; der gezeigte Zug golden;
  darunter, wie gerechnet wurde; die Liste rollt), in der Mitte die Stelle mit den P3-Bausteinen (Medaillons mit
  Name und Partei wie damals bekannt, der Stich gedreht mit Goldrand der ersten Karte bzw. Schein der Gewinnkarte,
  die Hand als Fächer mit angehobenen besseren Karten, nicht erlaubte abgedunkelt), rechts „DEINE ENTSCHEIDUNG“
  (gelegt/besser als Karten, „fast so gut“, Kosten, Grund in Gold), „Stich zurück“/„Stich weiter“ und „Von hier neu
  spielen“ als Hauptaktion. Vor einer Wahl zeigt die Stelle den ersten Zug; der Fokus des Pads auf einer Zeile zeigt
  deren Stelle sofort. Hoch: die Liste als Seite, die Stelle als eigene Seite (Zurück-Knopf und B führen zur Liste,
  ohne Runde „Zur Liste“ unten). Warten: Glastafel mit drehendem Goldbogen; ohne teure Karten: Tafel mit Minzring und
  Haken, Erklärung und „Zurück“. Übungsstellungen laufen wie bisher (`freepractice`).
- **Abendprotokoll** (`logLayout()`): links „Bisherige Spiele“ (neueste oben, rollt, je Abend Datum, „gezählt ·
  ausgezählt“ und Marke „exakt“ in Minze bzw. „±n daneben“ in Bernstein, oben „n von m exakt“), rechts „Neues Spiel“
  mit zwei Feldern (Goldrand und Schreibmarke im aktiven), runden Zifferntasten (⌫ und ✓: ins nächste Feld bzw.
  eintragen), „Eintragen“ (Hauptaktion) und „Letzten löschen“. Tastatur: Ziffern, Rücktaste, Tab, Enter.
- **Blatt eingeben** (`handEntryLayout()`): links alle Karten so groß wie möglich (`bestGrid()`), gewählte mit Goldrand
  und goldener Zahl; rechts „Wer kommt heraus?“ als Wahlleiste, „Auswerten“ (Hauptaktion) und „Leeren“, darunter das
  Urteil groß in Fraunces („OHNE SOLO“ bzw. „MIT HOCHZEIT“, „SOLO“, „DEIN BLATT“, Zahlen und Hinweis klein; rollt bei
  Bedarf) bzw. das Durchspielen mit drehendem Bogen.
- **Einführung** (`introLayout()`): quer links das Bild (Seite 1 die vier Karten als Fächer, Seite 2 und 3 ein Ring
  mit Zeichen und Marken), rechts „SCHRITT n VON 3“, Titel, Text, Punkte der Seiten (antippbar), „Weiter“ bzw. „Zur
  Einstufung“ (Hauptaktion) und „Mit Kartenwerten beginnen“; ab Seite 2 der runde Zurück-Knopf, B geht eine Seite
  zurück.
- **Sonst:** Die kurze Meldung (Export, Text gespeichert, neue Liste) ist eine schwebende Pille über der Hinweiszeile
  bzw. der Bar. Die übrigen Bildschirme (Titel, Startseite, Spieltisch, Vorbehalt, Ergebnis samt Turnierende,
  Lektionen samt Spiel des Tages zum Teilen) waren schon umgestellt.
- **Naht ausgebaut:** `beginFrame( split, seam )`, `Ui::seam()`, `Ui::split()`, `App::seamOf()`, `App::canvasOf()`,
  `SplitAt`, `CanvasE::SPLIT`, `CanvasW`/`CanvasH`, das Aufklappen der Hälften für Zeiger, Fokus, Fokusring,
  `present()` und Filz sind entfernt; ebenso die alten Bausteine `Ui::button()` (`pillWith` ist in `pill()`
  aufgegangen), `drawTrick()`, `drawHand()`, `trickPlace()`, `labelPlace()` und die Bildschirme `ScreenE::KLADDE`,
  `ScreenE::STATS`. `grep -rn "seam\|SplitAt" src` findet nur noch ein Wort in einem Kommentar („seams“ der Farbzeichen).
- **Hinweiszeile** quer: Kladde/Statistik wie die Startseite (A Öffnen, L1 R1/Strg+1–5 Bereich, B/Esc Zurück);
  Auswertung A Öffnen, B Zurück; Abendprotokoll A, 0–9, Enter Eintragen, B; Blatt eingeben A, B; Einführung A, B
  (auf Seite 1 „Überspringen“).
- **Layouts und Tests** (`Layout.h`, `tests/test_canvas.cpp`): `tileRow()`, `bestGrid()`, `chartLayout()`,
  `slotMiddle()`, `reviewLayout()`, `handEntryLayout()`, `logLayout()`, `introLayout()`; geprüft in allen fünf
  Größen: auf der Leinwand, überschneidungsfrei, Mindestgrößen (Stichkarten ab 90, Hand mit angehobenen Karten,
  Karten von Blatt eingeben ab 78 quer / 70 hoch, Zahlenfeld mit Tasten von 64).
- **Prüfhaken** neu: `--screen kladdeend`, `statsend` (ans Ende gerollt), `logtyped` (Ziffern in den Feldern),
  `handfresh` (leer), `handbusy` (hält beim Durchspielen), `freewait` (hält die Auswertung beim Rechnen); alle alten
  Namen laufen weiter (`kladde`, `stats`, `log`, `handentry`, `intro…`, `free…`). Der Autoplay-Lehrgang schafft mit
  frischem Profil in 5000 Bildern dasselbe wie das Programm vor P5 (A0–A3, K1; 323 Aufgaben); `--record` läuft.
- **Werkzeuge:** `tools/manual/shots.txt` mit `freelist` und `badges` (Kladde ans Ende gerollt), `handentry` nach 240
  Bildern (das Urteil statt des Durchspielens); in `tools/video/make_video.py` zeigt der Clip „kladde“ die Medaillen
  (`kladdeend`). Nicht ausgeführt (P7).

Abweichungen vom Plan und vom Auftrag:

- **Kladde und Statistik sind keine eigenen Bildschirme mehr**, sondern Seiten der Startseite (`ScreenE::KLADDE`,
  `ScreenE::STATS` entfallen). „Spielstatistik“ im Ergebnis eines freien Spiels öffnet den Bereich mit einem runden
  Zurück-Knopf; er und B führen zurück zum Spiel.
- **Kachelfüllung:** Der Anteil richtig zeigt sich als Tönung und Balken der Kachel, nicht als steigender Füllstand
  (der sähe bei kleinen Anteilen wie ein Fleck aus). Hoch steht in der Kachel nur die Zahl ohne „%“ (Kacheln 50 breit).
- **Abzeichen-Text über den Medaillen**, damit er auch sichtbar ist, wenn der Fokus in der letzten Reihe steht.
- **Fokus auf ganzen Tafeln** (Wertung, Zählquote) und auf Einträgen der Statistik, obwohl ein Tipp dort nichts tut:
  nur so rollt die Seite mit dem Pad.
- **Auswertung:** Esc/B gehen jetzt dorthin zurück, woher die Auswertung kam (vorher Startseite), hoch von der Stelle
  zur Liste. „Stich zurück/weiter“ sind Nebenaktionen als Pillen (Texte ohne „<“ „>“, dafür Zeichen).
- **Abendprotokoll:** kein Knopf mehr zu „Blatt eingeben“ (beide stehen unter „Mehr“ und kehren dorthin zurück).
- **Blatt eingeben:** Zurück geht auch während des Durchspielens; es läuft weiter und das Urteil steht beim nächsten
  Öffnen da.
- **Texte:** neu u. a. `kladde.sub`, `kladde.ov.*`, `stats.tile.*`, `stats.legend.*`, `review.row`,
  `review.decision`, `log.list`, `log.new`, `hand.head.*`, `intro.step`, `intro.chip.*`; geändert `kladde.lessons`
  („je Lektion“), `stats.curve`, `log.own`/`log.actual` und `hand.leader` (Großbuchstaben als Überschrift),
  `review.prev`/`review.next`; dreizehn nicht mehr benutzte Schlüssel entfernt.

Offen für Renes Spielprobe (Deck, PC, Telefon):

- Kladde am Telefon: Lektionskacheln 50 breit (gut zu treffen?), Prozentzahl klein.
- Statistik mit dem Pad: Fokusring um ganze Tafeln und Einträge – angenehm oder störend?
- Auswertung quer: Stichkarten 91 bis 110 breit, Hand 100; ob der erste Zug vor einer Wahl gezeigt werden soll.
- Blatt eingeben hoch: Karten 72 bis 84 breit, das Urteil rollt bei langen Texten.
- Einführung: die Bilder der Seiten 2 und 3 (Ring mit Zeichen) – reicht das, oder lieber echte Szenen?
- APK nach P5: 31 398 KB (Android-Build ohne Installation).

### P6 Bedienarten (18.12.2026)

Fertig: Jede Bedienart reicht allein für alle Bildschirme. Die Prüfliste aus Abschnitt 6 ist je Bedienart mit
Skripten durchgegangen (Tastatur und Pad in 1280 × 800, Touch in 720 × 1280, Bilder angesehen); was ohne Gerät offen
bleibt, steht unten.

- **Eingabeschicht** (`Ui`, neu `src/app/Input.h/.cpp` ohne raylib-Funktionen, getestet in `tests/test_input.cpp`):
  Zeiger, Tasten und Pad-Knöpfe werden je Bild einmal gelesen – echt oder aus einem Skript – und nur noch über `Ui`
  abgefragt (`key()`, `typed()`, `ctrl()`, `padPressed()`, `pointerDown/Pressed/Released()`, `held()`,
  `backRequested()`, `startPressed()`, `fullscreenKey()`). Kein Bildschirm ruft mehr `IsKeyPressed`,
  `GetCharPressed` oder `IsMouseButton…` selbst. Alt+Enter und F11 schalten nur das Vollbild; `key( KEY_ENTER )` ist
  bei gedrückter Alt-Taste falsch (gilt für jeden Bildschirm).
- **Nachfrage-Dialog** (`App::confirmDialog()`): Glastafel über abgedunkeltem Bildschirm, Titel in Fraunces, eine Zeile,
  Neben- und Hauptpille; Enter/A bestätigt, Esc/B/Rechtsklick/Tipp daneben bleibt. Solange er offen ist, steht die Uhr
  des Spiels (Bots warten, nichts bewegt sich) und der Bildschirm darunter nimmt keine Eingabe an
  (`Ui::setBlocked()`). Fragen: „Spiel verlassen?“ (laufendes freies Spiel; die Runde wird gespeichert und geht beim
  nächsten Öffnen an derselben Stelle weiter – geprüft), „Lektion verlassen?“ bzw. „Übung/Zählprobe/Spiel des Tages
  verlassen?“ (nur wenn etwas auf dem Spiel steht: ein Schritt gezeigt, eine Antwort gegeben, gespielt; wahrheitsgemäß
  „Fertige Aufgaben sind gespeichert, die angefangene zählt nicht.“, bei Zählprobe und Spiel des Tages „Sie zählt erst,
  wenn sie fertig ist.“), „DokoCount beenden?“ (Zurück auf „Lernen“ und auf dem Titel), „Keine 90 ansagen?“ (Taste A
  am Tisch). Alles Zurück (Esc, Android-Zurück, B, Rechtsklick, runder Zurück-Knopf) läuft über `App::goBack()`.
  Start auf dem Pad: im Spiel und in der Lektion die Nachfrage als Pause, sonst zur Startseite (nie beenden).
- **Fokus** (Tastatur und Pad gemeinsam): Pfeile wie das Steuerkreuz (der erste Druck zeigt den Rahmen nur),
  Tab/Umschalt+Tab der Reihe nach (`tabFocus()`), Enter/Leertaste drücken den Knopf mit Rahmen, ohne Rahmen die
  Hauptaktion (`pill( PRIMARY )` meldet sich selbst, `markPrimary()` für die ✓-Taste des Zahlenfelds, `notPrimary()`
  für die Ansage, damit Enter nie versehentlich ansagt). Ziffern tippen verbirgt den Rahmen (Enter prüft dann die Zahl).
  Erster Fokus: neuer Bildschirm, Bereich, Seite, Phase oder Dialog setzen ihn neu (`App::focusContext()`); solange
  der Spieler ihn nicht bewegt hat, folgt er dem Bildschirm: bevorzugter Knopf (`preferFocus()`), sonst die erste
  spielbare Karte, die Hauptaktion, der erste Knopf der Seite – nie von selbst der runde Zurück-Knopf. Beginnt der Zug
  des Spielers, springt er in die Hand. A/Enter drücken einen von selbst gesetzten Rahmen nur auf dem, was der
  Bildschirm anbietet (nicht auf Zurück oder „Zurücknehmen“, wo er nur gelandet ist). Der Hinweis aus P3 ist damit
  erledigt: `padfree` zeigt den Cursor in der Hand. „Runter“ von einem Knopf ohne etwas darunter führt in die Hand
  (`nextFocus()`).
- **Tastatur am Tisch:** 1–9, 0, Q, W wählen die 1. bis 12. Karte (`requestFocus()`), dieselbe Taste oder Enter spielt;
  T Tipp, S Spickzettel, Z/Y/Rücktaste Zurücknehmen (Y, weil raylib die Tasten nach der englischen Lage benennt:
  die deutsche Z liegt dort), A Ansage mit Nachfrage, N nächstes Spiel; bei der Zählfrage tippen die Ziffern.
  Lektionen: Ziffern tippen bzw. wählen Kachel/Karte 1–n (`typedChoice()`), Rücktaste löscht, Enter prüft/weiter,
  R „Nachzählen“. Strg+1–5, Bild auf/ab seitenweise.
- **Pad:** A, B, X Tipp (im Zahlenfeld: Ziffer löschen), Y Spickzettel (Lektion: Nachzählen), View Zurücknehmen,
  Start Pause, L1/R1 Karte bzw. Bereich (Auswertung: Stich zurück/weiter), L2/R2 seitenweise. Stick-Wiederholung
  0,22 s (`StickRepeat`).
- **Touch:** Ein Tipp knapp neben einem Ziel trifft das nächste innerhalb von 24 Einheiten (`touchTarget()`, auch auf
  dem Deck-Bildschirm). Karte nach oben aus dem Fächer ziehen spielt sie (losgelassen über der Hand: zurück); 0,4 s
  halten zeigt sie groß über der Hand, ohne zu spielen (`App::drawLifted()`). Listen und Seiten gleiten mit Schwung
  (`glideScroll()`), geben über die Enden halb nach (`dragScroll()`, höchstens 90) und federn zurück; ein Tipp auf
  eine gleitende Liste hält sie nur an. Keine Überfahr-Effekte und kein Rahmen nach Touch (wie bisher).
- **Maus:** Rechtsklick = Zurück, Rad rollt die Liste unter dem Zeiger (wie bisher), Überfahren hellt auf.
- **Hinweiszeile** quer auf jedem Bildschirm in der Sprache der zuletzt benutzten Art (Pad-Zeichen bzw. Tastenkappen;
  View statt Select), hoch keine.
- **Android:** Zurück-Taste/-Geste kommt als `KEY_BACK` (raylib schluckt sie) und läuft über `goBack()`; die App
  schließt nur über „DokoCount beenden?“. Sichere Ränder: der Inhaltsbereich des Systems (`android_app::contentRect`)
  und mindestens 2,5 % der kurzen Seite an jeder Kante, an die die Leinwand sonst reichen würde (`safeInsets()`,
  `fitCanvas( …, InsetsT )`; Aussparungen hält Android im Vollbild mit `LAYOUT_IN_DISPLAY_CUTOUT_MODE_DEFAULT` schon
  frei, runde Ecken liegen bei 20:9 im Rand neben der 16:9-Leinwand).
- **Zielgrößen, Regel:** 48 dp auf dem schmalsten Telefon (360 dp über die kurze Leinwandseite von 720 Einheiten,
  0,5 dp je Einheit) sind 96 Einheiten Trefferfläche; sichtbar mindestens 48 (`MinVisibleTarget`), die 24 Einheiten
  Spielraum ringsum ergänzen den Rest. Geprüft: Zurück-Knöpfe, Werkzeuge, Ansage, Auswertung, Blatt eingeben,
  Leiste/Bar, Zahlenfeld in seiner kleinsten Größe (Test „the layouts' buttons are large enough for a finger“).
  Vergrößert: Segmente der Wahlleisten treffen über die ganze Höhe (48 statt 40), Wahlkacheln quer mindestens 48
  (vorher 44).
- **Automatisierung** (main.cpp): `--pad` kennt zusätzlich `b x y v s [ ]` und `.`; neu `--keys "1,enter,ctrl+2,
  shift+tab,alt+enter,…"` und `--taps "t:x,y;d:x0,y0,x1,y1,n;h:x,y,n;w:x,y,ticks;r:x,y;p:n"` (vorn `mouse` für die
  Maus); „@n “ vorn startet ein Skript bei Bild n. Ohne `--autoplay` ist das ein Skriptlauf: verstecktes Fenster,
  feste Zeit (1/60 s), feste Deals und Aufgaben, kein simulierter Lerner, Start auf dem Titel. Automatische Läufe
  exportieren neben das Profil und lassen die Zwischenablage in Ruhe.
- **Rückwärts geprüft:** Autoplay-Lehrgang mit frischem Profil in 5000 Bildern wie vorher (A0–A3, K1; 323 Aufgaben),
  `--record` läuft, die Handbuch-Haken `home`, `padhome`, `free`, `freeresult`, `values`, `settings`, `freetip`,
  `stats` pixelgleich mit dem Stand vor P6; `padfree` zeigt jetzt den Cursor in der Hand (gewollt). `shots.txt` und
  `make_video.py` brauchten keine Änderung.

Abweichungen vom Plan und vom Auftrag:

- **Ansage per Taste A fragt immer:** „Zurücknehmen“ nimmt eine Ansage nur zusammen mit der letzten eigenen Karte
  zurück und vor der ersten Karte gar nicht; die Nachfrage sagt das. Per Tipp/Klick/A auf die Pille geht sie ohne
  Nachfrage (ein bewusster Druck).
- **Y am Pad im Zahlenfeld** zeigt den Stich nicht noch einmal (gibt es während der Frage nicht, siehe P4), sondern
  ist „Nachzählen“ nach einer falschen Zählung.
- **Touch-Ziele** (behoben in der Nacharbeit nach P7): Die Punkte der Einführung (28 × 28, 30 auseinander; „Weiter“
  daneben tut dasselbe), die Streifen einer Hand mit 11–12 Karten (ab 40 breit; dafür Ziehen, Taste und langes
  Halten) und die Kacheln der Kladde hoch (50 breit, eng) erreichen die 96 nicht ganz; nicht jedes Feld der
  Technik-Widgets ist vermessen.
- **Hinweiszeile im Dialog** ersetzt die des Bildschirms (eigene dunkle Zeile).

Offen (ohne Gerät nicht prüfbar):

- Android: Zurück-Taste und -Geste (Android 13/14 mit Gesten-Navigation), sichere Ränder und runde Ecken, echtes
  Wischen mit Schwung, langes Drücken, Ziehen und der Spielraum neben den Knöpfen mit dem Finger.
- Steam Deck unter Steam Input: Belegung von View/Start/L2/R2 (Steam kann sie umlegen), Stick-Wiederholung,
  Touchscreen als Maus mit Spielraum.
- Die Datei `C:\Users\Rene\Documents\DokoCount-Fortschritt.json` wurde am 18.12.2026 um 10:50 von einem Skriptlauf
  dieser Phase mit einem Testprofil geschrieben (Knopf „Sichern“ per Pad), bevor die Umleitung der Exporte eingebaut
  war; eine ältere Datei dort wäre ersetzt.

### P7 Abschluss 1.4.0, vorbereitet (18.12.2026)

Fertig (nichts veröffentlicht, nichts gepusht):

- **Version 1.4.0** in `CMakeLists.txt`, `docs/CREDITS.txt` und `android/AndroidManifest.xml` (versionCode 140);
  `aapt2 dump badging` zeigt `versionCode='140' versionName='1.4.0'`. APK 31 738 KB (Android-Build ohne Installation).
- **Versionshinweise:** `## 1.4.0` ist die erste öffentliche Version (was DokoCount bietet, dazu „Neu in 1.4“);
  `## 1.3.0` bleibt darunter, als nicht veröffentlicht markiert. Zahlen aus dem Code geprüft (52 Lektionen in sechs
  Lehrgängen, acht Figuren, zwölf Abzeichen).
- **Handbuch** neu geschrieben, wo es die alte Oberfläche beschrieb: fünf Bereiche mit „Weiter lernen“, Spielen,
  der Lektionsbildschirm (Bühne, Antworttafel, Fortschrittsband), Tisch mit Werkzeugen, Tipp- und Spickzettel-Tafel,
  Vorbehalt, Ergebnis, Auswertung (quer Liste und Stelle nebeneinander), Kladde, Statistik, Mehr mit den
  Einstellungen in vier Tafeln, Abendprotokoll und Blatt eingeben (beide unter Mehr), Herkunft (Fraunces, Tabler
  Icons, Titelbild). Steuerung aus P6 gegengelesen, Pad-Bilder jetzt quer mit Hinweiszeile. 51 Bilder (30 hoch,
  21 quer in 1280 × 800, Namen auf `_q`); `make_shots.py` nimmt `--size` aus der Zeile. `make_manual.py` setzt
  Querformat-Bilder breiter (einzeln 128 mm in der Mitte, neben anderen 80 mm), Titelseite mit Startseite quer und
  hoch, Inhalt auf einer Seite, Abschnittsüberschriften beginnen unter einem schwebenden Bild. PDF: 33 Seiten,
  alle Seiten als Bild angesehen; `docs/HANDBUCH.md` mit einem Abschnitt „Bereiche“.
- **README:** Titelbild `art/github/social.png` oben, Startseite quer groß, Tisch mit Tipp und eine Lektion quer,
  vier Telefonbilder; Liste und Bedienung nach 1.4; Downloads mit den Dateinamen von `package.py` und
  `publish_release.ps1` (Zip, tar.gz, APK, Handbuch-PDF), verlinkt nur die Releases-Seite und itch.io.
- **Videos** (`tools/video`): Untertitel in Fraunces auf einer dunklen Pille im Streifen der Hinweiszeile am Fuß
  (quer immer frei, deckt nichts vom Spiel ab); neue Untertitel für die Startseite („Weiter lernen: immer der
  nächste Schritt“) und den Tisch („Am Tisch mit drei Figuren“); Ausschnitte der Vorschaubilder für das Querformat;
  Text in `youtube.json` mit den Links auf die Releases-Seite und itch.io. `make_video.py all` gelaufen: Trailer 1:30
  (18,4 MB), Gameplay 5:07 (46,4 MB), je zwölf Bilder daraus angesehen; Kopien samt Vorschaubildern und
  `youtube.json` im Hauptarbeitsbaum unter `work/video/`.
- **Bilder für itch.io:** fünf Bilder 1920 × 1080 in `art/itch/shots/` (Startseite, Tisch mit Tipp, Kiebitz-Frage,
  Auswertung, Kladde), aufgenommen mit `make_shots.py --itch` aus `tools/manual/itch_shots.txt`.
- **Prüfungen:** `build.ps1 -Test` (unit und doccheck, 100 %), `build.ps1 android`, `package.py` (Zip und APK; kein
  Linux-Build im Arbeitsbaum), `publish_release.ps1 -DryRun` (Abschnitt „## 1.4.0“ gefunden, README ohne Links
  auf andere Versionen, Arbeitsbaum sauber; bricht wie erwartet bei
  `dist\DokoCount-1.4.0-linux-x86_64.tar.gz` ab, weil hier kein Linux-Build liegt).

Nicht geprüft:

- Echte Geräte: Telefon (Zurück-Geste, sichere Ränder, Finger), Steam Deck unter Steam Input, PC mit echtem Pad.
- Ton nach Gehör: Lautstärken von Musik, Stimmen und Klängen (Schätzwerte aus 1.3), die Mischung der Videos.

Aufgefallen, nicht geändert:

- Die Kladde nennt als häufigste Fehlerart „Leider nicht.“, wenn falsche Wahlantworten am häufigsten sind
  (`err.wrong_choice` ist der Text der Rückmeldung, keine Fehlerart); zu sehen im Trailer (Kladde) einen Moment lang.
- Die APK dieses Arbeitsbaums ist mit einem eigenen, neu erzeugten Debug-Schlüssel signiert; die Pakete für die
  Veröffentlichung kommen aus dem Hauptarbeitsbaum.

Bis zur Veröffentlichung (nach Renes Spielprobe und OK):

- Im Hauptarbeitsbaum: `build.ps1 -Test`, `build.ps1 android`, Linux-Build (`wsl sh tools/build_linux.sh`),
  `python tools/package.py`, dann `Deploy\publish_release.ps1 -DryRun` und ohne `-DryRun` (Tag v1.4.0, Release).
- itch.io-Seite anlegen bzw. füllen (Titelbild `art/itch/cover.png`, Bilder aus `art/itch/shots/`, Pakete).
- YouTube: Trailer und Gameplay mit Vorschaubildern und dem Text aus `work/video/youtube.json` hochladen.
- Symbol der Steam-Verknüpfung auf dem Deck (offen aus 1.3.0).

### P8: Tagesziel und Tempo (18.12.2026)

Fertig: I2 und I10 aus Abschnitt 7. Angesehen in 720 × 1280, 1280 × 720 und 1280 × 800: Lernen mit frischem,
mittlerem (`work/video/profile_base.json`) und reichem Profil (alle Lehrgänge bis auf drei S-Lektionen geschafft,
drei Stellen unter „Meine Fehler“), das Tagesziel offen, teilweise und ganz erledigt; „Tempo messen“ vor der
Messung, während der Messung, abgebrochen, mit dem Ergebnis dieses PCs und mit einem nachgestellten langsamen Gerät;
„Mehr“ ans Ende gerollt mit der Tafel „Dieses Gerät“.

- **Tagesziel** (`trainer::dayGoal`, `src/trainer_core/Goal.h`, Tests in `tests/test_goal.cpp`): am Fuß von „Weiter
  lernen“ unter einer feinen Linie „HEUTE“ und die Punkte, je mit einem runden Zeichen (offen ein Ring, erledigt
  Minze mit Haken und der Text in Minze). Die Punkte fließen in Zeilen; vier Punkte brauchen quer und hoch zwei
  Zeilen, die Karte wächst um eine Zeile. Ist alles erledigt, steht statt der Liste „Für heute geschafft – alles
  Weitere ist Zugabe.“ Keine Serie, keine Drohung; was offen bleibt, verfällt ohne Folgen. Die Regeln:
  1. **Wiederholungen:** die fälligen und die heute erledigten, höchstens 10; abgehakt, wenn so viele erledigt sind
     (eine falsche Antwort zählt mit, die Karte kommt an einem späteren Tag wieder).
  2. **Einstufung**, solange „Weiter lernen“ zu ihr führt oder wenn sie heute gemacht wurde; sonst **1 neue Stufe**,
     solange eine Lektion offen ist: abgehakt, sobald heute eine Stufe erreicht wurde (eine Stufe höher, die Prüfung
     begonnen oder bestanden, eine Lektion zum ersten Mal begonnen; `trainer::stageReached`).
  3. **Tagesspiel**, sobald `ProbeAfter` (3) Augen-Lektionen geschafft sind (wie bei der Zählprobe), alles geschafft
     ist oder es heute gespielt wurde; abgehakt nach dem Spiel des Tages.
  4. **Meine Fehler (n):** die heute noch nicht gefragten und die heute gefragten Stellen, höchstens 5 (eine Runde);
     abgehakt, wenn so viele gefragt wurden, richtig oder nicht.

  Gezählt wird in `ProgressT::m_today` (Tag, Wiederholungen, Stufen, Stellen, Einstufung; `trainer::noteToday` in
  `App::finishTask`, im Fortschritt als „today“); ein neuer Tag beginnt bei null.
- **Empfehlung:** `trainer::nextLesson()` liefert die Schritte 1, 3 und 4 der Empfehlung ohne die Wiederholung (für
  das Tagesziel); `recommend()` benutzt sie, die Reihenfolge ist dieselbe. Neu `trainer::dueTasks()`: nur fällige
  Einträge, aus denen eine Aufgabe wird. Der Wert einer Neun, solange ohne Neunen gespielt wird, zählt nicht mehr
  (vorher blieb „Wiederholen“ dann stehen, und „Weiter“ tat nichts).
- **Tempo messen** (`src/trainer_core/Tempo.h`, Seite in `src/app/TempoView.cpp`, Tests in `tests/test_tempo.cpp`):
  unter Mehr die Tafel „Dieses Gerät“ mit dem Eintrag (Zeile: Gesamturteil und Datum der letzten Messung) und
  darunter, was die Messung bewirkt. Die Seite: links ein Ring (Anteil in %; vorher die Uhr, danach ein Haken), was
  gerade gemessen wird, „noch etwa n Sekunden“ und „Abbrechen“; danach das Gesamturteil als Marke, das Datum, die
  Wirkung und „Noch einmal messen“. Rechts (hoch darunter) „Ergebnis“: je Punkt die typische (Median) und die längste
  Zeit und das Urteil als Marke (Minze flüssig, Gold spürbar, Bernstein langsam); der Punkt, der gerade läuft, gold
  mit drehendem Bogen; bei den Figuren die Stichproben je Zug bzw. „gekürzt auf n von m Stichproben“ in Bernstein.
  - **Messlauf** (`trainer::TempoRun`) auf eigenem Thread; je Punkt 2,5 s, mindestens 3 Läufe; die Lektionen S1, S4,
    S5, S6, S7, B8, B9, K9 (Aufgaben nacheinander, die Stufen reihum, feste Seeds, also auf allen Geräten dieselben
    Aufgaben), dann je ein Zug der starken Figuren auf den Stufen 2, 3, 4 (Bot-Spiele, alle Plätze auf der Stufe, die
    Stichproben mit dem Zeitbudget wie am Tisch: `trainer::budgetSamples`, `BotBudgetMs` 400, mindestens 6 – die
    Regel aus `FreePlay.cpp`, jetzt gemeinsam). Der Lauf rechnet mit voller Genauigkeit (`EffortScope`), damit der
    Faktor nicht auf seine eigene Messung zurückwirkt. Wer die Seite verlässt, bricht ab; abgebrochen wird nichts
    gespeichert. In automatischen Läufen schläft jedes Bild 15 ms, damit der Messlauf die Kerne hat.
  - **Urteil** (Startwerte): eine Aufgabe flüssig bis 400 ms typisch und unter 1,2 s längste, spürbar bis 1,5 s und
    unter 4 s, sonst langsam; ein Zug flüssig bis 250 ms und unter 600 ms, spürbar bis 600 ms und unter 1,5 s.
  - **Faktor je Gerät** (`trainer::effortFor`, Test der Zuordnung): 1, solange die langsamste Lektion typisch höchstens
    1 s braucht; sonst 1 s durch ihre Zeit, abgerundet auf 5 %, nie unter 0,4. Gespeichert in `ProgressT::m_tempo`
    („tempo“) mit der Zeit je Stichprobe der Stufe Profi; beim Start gesetzt (`trainer::setEffort`), und die Zeit je
    Stichprobe gibt das Zeitbudget der Figuren schon für den ersten Zug vor (vorher erst ab dem zweiten). Beim Laden
    eines Fortschritts von einem anderen Gerät bleibt die eigene Messung.
  - **Wirkung** (`trainer::scaled( Zahl, Untergrenze )`): S1, S4, S5, S6 (Stichproben 40 und 300, 180 bei vielen
    Karten, 40 Partien), S7 (14 Hände, 40 und 160 Stichproben, 12 Partien), B8 (12 Hände, 100 und 400), B9 (14 Stellen,
    80 und 300), K9 (4000 Verteilungen, 300 Partien); jede Zahl mit eigener Untergrenze (Stichproben die Hälfte,
    Suchen ein Drittel). Bei Faktor 1 genau die bisherigen Zahlen; die Aufgaben auf dem PC sind unverändert.
- **Prüfhaken:** `--screen tempo` (misst und beendet den Lauf, sobald das Ergebnis steht), `temporun` (misst; Bild
  während des Laufs), `holdtempo` (die Seite mit dem gespeicherten Ergebnis).

Messung auf diesem PC (18.12.2026, Release, 1280 × 800, gut 27 s), Faktor 1,0, Zeit je Stichprobe (Profi) 1,5 ms,
also 150 von 150 Stichproben im Zeitbudget:

| Punkt | typisch | längste | Läufe | Urteil |
|---|---|---|---|---|
| S1 Schmieren oder sparen | 23 ms | 77 ms | 93 | flüssig |
| S4 Was spiele ich aus? | 55 ms | 134 ms | 42 | flüssig |
| S5 Gegen das Solo | 71 ms | 312 ms | 26 | flüssig |
| S6 Abwerfen | 40 ms | 131 ms | 50 | flüssig |
| S7 Hochzeit | 36 ms | 135 ms | 57 | flüssig |
| B8 Ansage-Trainer | 76 ms | 170 ms | 29 | flüssig |
| B9 Ansagen im Spiel | 90 ms | 266 ms | 25 | flüssig |
| K9 Läuft die Farbe? | 0,3 ms | 1,4 ms | 400 | flüssig |
| Stufe Mittel (8 Stichproben) | 7 ms | 49 ms | 287 Züge | flüssig |
| Stufe Stark (60) | 53 ms | 235 ms | 41 Züge | flüssig |
| Stufe Profi (150) | 245 ms | 414 ms | 15 Züge | flüssig |

Abweichungen vom Auftrag:

- **Tagesspiel erst ab drei Augen-Lektionen** im Ziel: ein ganzes Spiel zu zählen ist für Anfänger kein Tagesziel.
  „Tagesspiel“ statt „1 Spiel“, damit klar ist, welches Spiel es abhakt (ein freies Spiel tut es nicht).
- **Die Punkte des Ziels sind keine Knöpfe:** starten tun „Weiter“ und die kleinen Karten; so bleibt es eine Zeile
  der Karte und kein zweiter Hauptknopf.
- **Eigene Tafel „Dieses Gerät“** am Ende von Mehr (quer links unten, hoch ganz unten) statt eines fünften Eintrags
  unter „Weiteres“: die Messung gehört zum Gerät und reist nicht mit dem Fortschritt.
- **Messzeit je Punkt fest** (2,5 s) statt einer festen Zahl von Läufen: auf jedem Gerät etwa eine halbe Minute.
- **Zug „flüssig“ bis 250 ms** (zuerst 200 ms): Profi braucht auf diesem PC typisch 245 ms, das Zeitbudget erlaubt
  400 ms.

Offen für Renes Spielprobe:

- Messung auf Telefon und Deck: die Zahlen, ob der Lauf dort auch etwa eine halbe Minute dauert, ob der Faktor greift
  und ob die gekürzten Lektionen noch klare Aufgaben finden. Die Schwellen (Urteil, 1 s, 0,4) sind Startwerte.
- Tagesziel: ob „1 neue Stufe“ (auch für eine neu begonnene Lektion) und „Meine Fehler (n)“ die richtigen Worte sind
  und ob das Tagesspiel früher dazugehören soll.
- APK nach P8: 32 074 KB (Android-Build ohne Installation).
### Nacharbeit nach P7 (18.12.2026)

Die offenen Punkte aus P1 bis P7, soweit sie ohne Gerät, ohne Ohren und ohne Veröffentlichung zu lösen sind.

- **Zielgrößen** (Regel aus P6: 96 Einheiten Trefferfläche auf der Hochformat-Leinwand, sichtbar mindestens 48):
  - Einführung: Jeder Punkt hat eine eigene Fläche von 96 × 96 (die Punkte sind keine Knöpfe und haben daher keinen
    Spielraum), die Punkte stehen 96 auseinander auf einer zarten Linie (`IntroLayoutT::m_dot`). Dazu blättert ein
    Wischen zur Seite über Bild, Text oder Punkten (`swipeOf()`: ab 80 Einheiten und deutlich mehr seitwärts als
    hoch oder runter); die Wahl auf der letzten Seite bleibt ein Tipp.
  - Hand: Mit dem Finger hebt der erste Tipp eine spielbare Karte (Goldrand, obenauf), und der Fächer öffnet sich um
    sie (`openFan()`, `handStrips()`): Sie liegt ganz frei, mindestens 96 breit, die anderen behalten Streifen von
    mindestens 48. Der zweite Tipp auf sie spielt sie, ein Tipp auf eine andere spielbare Karte hebt diese. Über der
    Hand bzw. in der Tafel steht dann „Nochmal antippen: Karte spielen“. Nach oben ziehen spielt weiter sofort,
    langes Halten zeigt die Karte groß. Maus (Überfahren hebt, Klick spielt), Tastatur (Ziffer wählt, dieselbe Ziffer
    spielt) und Pad (Cursor, A) bleiben, wie sie sind; das ist überall dieselbe Folge „heben, dann spielen“. Dafür
    ist die Hand am Tisch hoch 680 statt 664 breit und eine Karte der Hand in Lektionen hoch ab 96 statt 90
    (`LessonLayoutT::m_handWidest`, `m_handNarrowest`).
  - Kladde hoch: höchstens sechs Kacheln je Reihe, darunter eine zweite (`courseTiles()`); 95 × 70 statt 50 × 66,
    mit „%“. Quer unverändert in einer Reihe.
  - Technik-Widgets vermessen und angeglichen (`widgetBody()`, `widgetCells()`, von Widgets.cpp gezeichnet):
    Zählwerk quer vorher 59 breit, jetzt drei je Reihe (104 × 88, die zweite Reihe mittig), hoch fünf (118 × 112);
    „Was fehlt mir“ vorher Zeilen von 36 bzw. 46 Höhe, jetzt drei Spalten nebeneinander mit Name, Zahl und Balken
    (quer 104 × 88, hoch 203 × 96); Porzellanladen quer Reihen 96 statt 84 hoch; Waage Tasten 96 von Mitte zu Mitte
    (hoch Abstand 30 statt 24, quer reichen sie 7 Einheiten in den Rand der Tafel). Der Schalter von „Umstecken“ war
    groß genug.
  - Tests in `tests/test_input.cpp`: „dots, a picked card, the Kladde's tiles and the widgets are large enough for a
    finger“ (Trefferfläche je Ziel mit dem Spielraum bzw. dem halben Abstand zum Nachbarn; alle fünf Größen, Hand
    mit 1 bis 12 Karten und jeder gehobenen) und „a swipe turns a page“.
- **Ansage in den selbst gespielten Spielen (A7, K8, P5, T3, Zählprobe):** kein Fehler. Die Pille „Re/Kontra sagen“
  steht da, solange `Game::mayCall()` es erlaubt: vor der ersten und der zweiten eigenen Karte, solange die eigene
  Partei nichts gesagt hat (TSR 6.2.2, 6.4.7). Der Autoplay beginnt mit dem Seed 1, und in diesem Blatt sagt der
  Partner (Rechts) vor der ersten Karte des Spielers Re an; A7, K8, P5 und T3 geben ihre erste Aufgabe aus demselben
  Blatt. Deshalb fehlte die Pille in P4. Das Spiel des Tages ist ein zugeschautes Spiel (A9), dort legt der Spieler
  keine Karte. Belege: neuer Prüfhaken `--screen holdcall` (hält den Autoplay am Zug des Spielers, sobald er ansagen
  darf): A7, K8, P5 und T3 in der zweiten Aufgabe und die Zählprobe in der vierten zeigen „Kontra sagen“, hoch und
  quer angesehen. Test „play tasks: the player may announce up to his second card while his party has said nothing“
  (`tests/test_trainer.cpp`: A7, K8, P5, T3 mit je 30 Blättern und die Zählprobe, Haus- und Turnierregeln). Der Zug
  der Figuren dieser Spiele ist dafür als `trainer::botTurn()` aus Lesson.cpp herausgezogen (unverändert).
  - Dazu: Die Ansagen stehen jetzt als Marken über der Bühne („Re angesagt · Rechts“, wie am Tisch des freien
    Spiels), außer während einer Frage. Vorher war die Ansage des Partners nur an den Parteien bei den Namen zu
    erkennen und das Fehlen der Pille nicht zu verstehen.
- **Weitere kleine Fehler:**
  - Enter ohne Rahmen sagte in einer selbst gespielten Lektion Re oder Kontra an (die Pille war die Hauptaktion).
    Sie ist dort jetzt wie am Tisch keine Hauptaktion für Enter (`notPrimary()`); Enter zeigt den Rahmen in der Hand.
  - Spickzettel unter einem langen Tipp im Hochformat unten abgeschnitten (P3; nachgestellt mit Schriftgröße 140 %):
    Fehlt der Platz, entfällt zuerst die Überschrift „Spickzettel“ (das goldene Werkzeug „Zettel“ sagt, was es ist),
    dann wird die Schrift kleiner bis auf die Größen des Querformats (nie unter 16).
  - Die Kladde mit „Leider nicht.“ als häufigster Fehlerart (P7, aufgefallen) war schon behoben (abd3934).
- **Rückwärts geprüft:** Autoplay-Lehrgang mit frischem Profil in 5000 Bildern wie vorher (A0–A3, K1; 323 Aufgaben);
  `build.ps1 -Test` (unit und doccheck, 100 %); `build.ps1 android` (APK 31 770 KB, nicht installiert). Bilder in
  720 × 1280 und 1280 × 800 (Einführung auch 1280 × 720) von Einführung (Tipp auf einen Punkt, Wischen vor und
  zurück), Tisch mit zwölf Karten (heben, spielen), A7 (heben, spielen, Klick mit der Maus spielt sofort), Kladde
  (oben, am Ende, Tipp auf eine Kachel), den vier Widgets, Tipp mit Spickzettel und den Ansagen in A7, K8, P5, T3
  und der Zählprobe.

Abweichungen vom Plan und vom Auftrag:

- **Zwei Tipps je Karte bei jeder Kartenzahl**, nicht nur bei 11–12 Karten: Nach der Regel liegen hoch schon die
  Streifen jeder Hand ab zwei Karten unter 96 (51 bis 87), und eine Bedienung, die mitten im Spiel wechselt, wäre
  verwirrender. Abschnitt 6 ist nachgeführt. Handbuch (Steuerung) und Versionshinweise sagen es.
- **Kladde quer** bleibt eine Reihe je Lehrgang (Kacheln ab 74 breit, 82 von Mitte zu Mitte); auf dem Deck sind das
  rund 61 dp.

Offen für Renes Spielprobe (Telefon):

- Zwei Tipps je Karte: angenehm, oder lieber ein Tipp, wo die Streifen breit genug sind?
- Die Punkte der Einführung 96 auseinander auf einer Linie: passt das Bild?

### P8: Einstieg und Nachschlagen (18.12.2026)

Fertig: I1 („Doppelkopf von null“) als Lehrgang **Einstieg** (Buchstabe E, erste Kachel) und I3 als **Begriffe und
Regeln** unter „Mehr“, von den Erklärungen aus erreichbar. Wahrheit überall aus doko_core, Regeln nach den TSR
(`work/rules/tsr.pdf`, Stand 21.02.2026) mit den Hausregeln der Einstellungen.

- **Einstieg** (`trainer_core/LessonsBasics.cpp`, Aufgabentyp `BASICS`; Sätze in `trainer_core/Basics.h/.cpp`). Jede
  Stufe beginnt wie in „Spiel“ mit ihrer Regel (`intro.E<n>.<Stufe>`), auch wenn mitten in der Sitzung die Stufe
  wechselt; nach jeder Antwort ein Satz mit TSR-Abschnitt. Nichts setzt den Einstieg voraus.
  | Lektion | Stufen | Prüfung | Wahrheit |
  |---|---|---|---|
  | E1 Die Karten | Karte finden („Tippe den Kreuz-Buben an“, zwei der drei anderen teilen Farbe oder Bild); Trumpf oder Fehl mit Trumpfreihe; welche von zwei Karten höher ist (Trumpf gegen Trumpf oder gegen Fehl) mit Trumpfreihe; beides gemischt ohne Reihe | 9 von 10 auf Stufe 4 | `isTrump`, `beats`, `trumpOrder` (TSR 2.2.1, 2.3.3, 2.3.4) |
  | E2 Bedienen | Was fordert die ausgespielte Karte (Kreuz, Pik, Herz, Trumpf; Damen, Buben, Dullen und Karo fordern Trumpf); alle erlaubten Karten markieren, fünf Karten des Blatts, dann das ganze Blatt (Moment aus einem Bot-Spiel, zwei von fünf ohne Bedienpflicht) | 9 von 10 auf Stufe 3 | `followGroup`, `legalCards` (TSR 5.2.2, 5.2.3) |
  | E3 Wer bekommt den Stich? | gebaute Stiche, in Spielreihenfolge: alle bedienen; gestochen, überstochen, abgeworfen; gemischt mit derselben Karte zweimal (die erste gewinnt, zwei Dullen nach Hausregel die zweite) | 9 von 10 auf Stufe 3 | `trickWinner` (TSR 5.3.3) |
  | E4 Re und Kontra | eigene Partei aus dem Blatt; nach ein bis drei Stichen „Wer spielt sicher mit dir?“ (Links, Gegenüber, Rechts, noch offen; nur nach den Kreuz-Damen, etwa die Hälfte sicher); gemischt | 8 von 10 auf Stufe 3 | `Game::partyOf`, `trainer::queensTell` (TSR 2.4.4, 5.5.1) |
  | E5 Ein erstes Spiel | ganzes Spiel mit offenen Händen der Figuren (Tischansicht aus PlayView), ohne Ansagen, Augen beider Parteien als Marke; Stufe 1 sagt, welche Karten erlaubt sind, Stufe 2 nicht (eine falsche Karte wird mit „Du musst … bedienen“ abgelehnt); nach jedem Stich ein Satz, warum er an wen ging; Fragen: dreimal „Wer bekommt den n. Stich?“, am Ende „Welche Partei hat gewonnen?“; richtig mit 3 von 4 | ein Spiel (`LessonT::m_window` 1: ein Spiel je Stufe, dann die Prüfung mit einem dritten) | `trickWinner`, `Game::score` (TSR 5.3.3, 7.1.1, 7.1.2) |
- **Anfänger-Pfad:** Die dritte Seite der Einführung bietet „Ich kenne Doppelkopf noch nicht“ (dritter Knopf; Wahl
  `beginner` = 1, startet E1). `trainer::beginnerPath()`: die Wahl, oder E-Lektionen gespielt und sonst nichts (auch
  keine Einstufung). „Weiter lernen“ (`recommend`): für Anfänger zuerst der Einstieg (die zuletzt gespielte, eine
  angefangene, die nächste offene E-Lektion), danach ohne Einstufung die Kartenwerte; sonst wie bisher, aber die
  Einstufung zählt E-Lektionen nicht als „schon gespielt“, und angefangene oder neue Lektionen kommen ohne den Einstieg
  (eine E-Lektion nur, wenn sie zuletzt gespielt wurde). Die Einstufung beendet den Anfänger-Pfad (`Course::place`).
- **Begriffe und Regeln** (`trainer_core/Glossary.h/.cpp`, `app/Glossary.cpp`; Texte `gl.*` in `assets/text/de.txt`):
  zwanzig Karten in fünf Gruppen – Karten: Trumpf, Fehl, Dulle, Augen, Volle, Lusche, Schweine; Spielen: Bedienen,
  Stich, Schmieren; Parteien und Ansagen: Re und Kontra, Ansage und Absage; Spielarten: Vorbehalt, Hochzeit, Solo,
  Pflichtsolo; Wertung und Sonderpunkte: Spielwert und Wertung, Doppelkopf, Fuchs, Karlchen. Je zwei bis vier Sätze,
  der TSR-Abschnitt (Dulle, Volle, Lusche, Schmieren: Wort der Spielpraxis bzw. der DDV-Konventionen; Schweine: nicht
  in den TSR) und bei Trumpf, Fehl, Dulle, Augen, Schweine, Stich, Ansage, Fuchs die Hausregel mit ihrem Stand in den
  Einstellungen („bei dir eingeschaltet“). Die Seite unter „Mehr“ (eigene Tafel „Nachschlagen“, quer oben rechts)
  zeigt die Gruppen als Kacheln mit dem ersten Satz; ein Tipp öffnet die Karte als Glastafel über dem Bildschirm
  (die Uhr steht, Esc/B/Tipp daneben schließen), „Siehe auch“ führt zu den Begriffen, die die Karte benutzt.
- **Von den Erklärungen aus:** `trainer::findTerms` sucht die Wörter einer Erklärung (`gl.<id>.words`, nur ganze
  Wörter; Anführungszeichen und Bindestrich trennen, Umlaute nicht); bis zu vier Marken „? Begriff“ unter der
  Erklärung der Antworttafel (alle Lektionen) und bis zu drei unter dem Tipp im freien Spiel.
- **Sonst:** Kachel „Einstieg“ zuerst (quer sieben in einer Reihe, hoch breit über den sechs anderen); Kladde mit
  Zeile Einstieg; `argText` kennt Karten mit Artikel (`the.CQ` „die Kreuz-Dame“, `acc.CJ` „den Kreuz-Buben“) und
  Texte `e.*`; PlayView kann Namen ohne Partei zeigen (E2) und lange offene Hände verkleinern bzw. in zwei Zeilen
  legen; im ersten Spiel nennt die Marke den Stich, der gerade liegt.
- **Prüfhaken** (main.cpp): `--lesson E1` … `E5`, `--screen holdterm` (erste Rückmeldung mit der Karte des ersten
  Begriffs geöffnet), `holdguide` (E5 an der eigenen Karte, sobald ein Stich erklärt ist), `holdglossary`,
  `gl:<id>` (z. B. `gl:dulle`); `holddone` hält im selbst gespielten Spiel jetzt auch richtige Antworten.
- **Tests:** `tests/test_basics.cpp` (jede Antwort aus doko_core, alle Fragearten und Stichgründe kommen vor, E2 mit
  und ohne Bedienpflicht, Sätze zu Stich und Bedienen, Kreuz-Damen, E5 mit Bot gespielt, Prüfungen erreichbar, E5
  ein Spiel je Stufe, Begriffssuche), `tests/test_recommend.cpp` (Anfänger-Pfad, Einstufung beendet ihn, Erfahrene
  ohne Einstieg), `test_canvas` (drei Knöpfe der Einführung). `build.ps1 -Test`: unit und doccheck 100 %.
- **Angesehen** in 1280 × 800 und 720 × 1280: Startseite mit Kachel, jede E-Lektion mit Einführung, Frage und
  Erklärung (E1 alle Stufen, E2 Wahl und Markieren, E3, E4 Blatt und Partner, E5 Spiel, Frage, Erklärung, Stufe 2),
  Begriffe (Liste, Karten Dulle, Ansage, Schweine mit ausgeschalteter Hausregel, aus einer Erklärung geöffnet), Mehr,
  Einführung Seite 3, Kladde, Tipp mit Marken. `task_dump` je E-Lektion (75 Aufgaben gelesen), je Aufgabe unter 3 ms.
- **Autoplay** mit frischem Profil in 5000 Bildern: geht jetzt zuerst durch E1 bis E5 (173 Aufgaben), dann
  Einstufung (A1–A3 übersprungen), K1, A4, A5 begonnen; 364 Aufgaben. APK 32 270 KB (Android-Build ohne
  Installation).
- **Zusammengeführt mit „Tagesziel und Tempo“ und „Nacharbeit nach P7“:** `nextLesson()` enthält den Einstieg für
  Anfänger (das Tagesziel zeigt dann eine Stufe des Einstiegs), `recommend()` stellt ihn wie die Einstufung vor die
  Wiederholung; `botTurn()` sagt im ersten Spiel nicht an; die Einführung hat drei Knöpfe und die großen Punkte mit
  Wischen; die Kladde hat die Zeile Einstieg in den Kacheln von `courseTiles()`; unter „Mehr“ stehen „Nachschlagen“
  und „Dieses Gerät“. E5 am Telefon mit Zwei-Tipp-Spiel angesehen (erste Karte hebt sich, eine nicht erlaubte wird
  auf Stufe 2 mit Hinweis abgelehnt). `build.ps1 -Test` 100 %, Autoplay unverändert (364 Aufgaben, gleiche
  Lektionen), APK 32 646 KB.

Abweichungen vom Plan und vom Auftrag:

- **E5 eine Stufe je Spiel:** Ein ganzes Spiel als Aufgabe mit dem Fenster von zehn Ergebnissen hätte über 20 Spiele
  gebraucht; `LessonT::m_window` (neu, Vorgabe `WindowSize`) ist für E5 eins. Zwei Stufen, Prüfung ein Spiel.
- **Die Einstufung markiert den Einstieg nicht als geschafft:** Er wird Erfahrenen nie empfohlen und sperrt nichts;
  so zählen nur echte E-Lektionen für Titel, Ort am Tisch und Freischaltungen.
- **Volle und Lusche** zusätzlich im Glossar (die Erklärungen von S1, S6 und dem Tipp benutzen sie).
- **Einführung mit drei Knöpfen** (`introLayout` höher, Test angepasst); „Nachschlagen“ als eigene Tafel unter „Mehr“
  statt als fünfter Eintrag unter „Weiteres“ (kleinere Naht zur gleichzeitigen Arbeit an „Mehr“).
- **E1 mit vier Stufen**, E2 bis E4 mit drei; die Prüfungen 9 von 10 (E4 8 von 10) sind Startwerte.

Offen für Renes Spielprobe:

- Ob ein Anfänger mit den Texten der Einführungen zurechtkommt (Länge, Ton) und ob die Stufen zu lang sind
  (mindestens zehn Aufgaben je Stufe).
- E5 am Telefon: offene Hände klein (Ecken bis 51 hoch), Kreuz der Stichkarten kleiner als in A7.
- Marken „? Begriff“: Treffen am Telefon (44 bzw. 52 hoch), ob „Stich“ und „Augen“ zu oft erscheinen.
- Titel, Ort am Tisch und Freischaltungen zählen die geschafften E-Lektionen mit (nach dem Einstieg „Mitzähler“ am
  Stammtisch, die zweite Tischdecke); ob das für Anfänger passt oder der Einstieg dort herausbleiben soll.
- Handbuch-PDF nicht neu gebaut (Text und vier Bilder in `docs/manual/shots` sind da, `shots.txt` hat die Zeilen).
