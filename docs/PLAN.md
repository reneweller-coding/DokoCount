# Plan: Doppelkopf-Zähltrainer (Arbeitstitel „DokoCount“)

Stand: 21.11.2026. Dieser Plan ist für die Umsetzung mit Opus 5.5 geschrieben und setzt kein Wissen aus dem
Gespräch voraus, in dem er entstanden ist.

## 1. Ziel

Eine App für Android und Windows, mit der man das Mitzählen der Augen beim Doppelkopf lernt: erst die Augen
einer Partei, später beider Parteien und einzelner Mitspieler. Der Weg dorthin ist in kleine Stufen zerlegt,
jede Stufe ist ein kurzes Spiel, und die App hebt die Schwierigkeit erst an, wenn die vorige Stufe sicher sitzt.

Erfolgskriterium: Wer die App durchgespielt hat, nennt nach einem selbst gespielten Spiel gegen drei Bots ohne
Anzeigehilfen die Augen der Gegenpartei in mindestens 8 von 10 Spielen exakt.

Dazu kommt ein zweiter Lehrgang für das Mitzählen der Karten (hohe Trümpfe, Fehl, wer welche Farbe sticht,
Trumpfzahl), aufgebaut nach demselben Stufenprinzip (Abschnitt 4a). Sein Erfolgskriterium: Nach einem selbst
gespielten Spiel werden die noch ausstehenden Dullen und Damen sowie die Restkarten jeder Fehlfarbe in mindestens
8 von 10 Abfragen richtig genannt.

Ebenfalls in Version 1 (Renes Entscheid 21.11.2026): die Lehrgänge „Partner finden“ und „Blatt einschätzen“
(Abschnitt 4b).

Nicht im Umfang von Version 1: Online-Mehrspieler, Konten, Server, Bots auf Turnierniveau.

Entscheidungen von Rene (21.11.2026): C++ statt Flutter; Kartenzählen gehört dazu; nur französisches Blatt,
möglichst nahe am Altenburger Standard, keine Pokerkarten.

## 2. Was die Recherche ergeben hat

### 2.1 Erfahrungsberichte von Spielern

Es gibt genug Material, vor allem im Fuchstreff-Forum (drei lange Threads 2012 bis 2017), im Wiki doko-wissen.de
und in Skat-Foren. Die Aussagen decken sich weitgehend:

| Befund aus den Berichten | Folge für die App |
|---|---|
| Überforderung ist das Kernproblem. Wer mehrere Zähler gleichzeitig führt (Trumpf, drei Farben, Augen), verliert alle, sobald im Spiel etwas Spannendes passiert. | Immer nur ein neuer Zähler. Zweiter Zähler erst nach nachgewiesener Sicherheit im ersten. |
| Rat der starken Spieler: eine Disziplin nach der anderen; erst weiter, wenn sie auch nach vier bis acht Stunden Spiel noch klappt. | Stufen mit Beherrschungsprüfung; am Ende ein Ausdauer-Abend mit 24 Spielen. |
| Die meisten zählen nur eine Partei, und zwar meist die Gegenpartei: weniger zu zählen, bei Absagen ohnehin die relevante Zahl. Bei Absagen zählt man die Partei, die weniger braucht. | Lehrgang führt über „eigene Stiche“ zu „Gegenpartei“ als Standard; beide Parteien erst spät. |
| Erst grob, dann genau: 30er-, 25er-, 20er-Stiche einschätzen, später exakt. | Schätzmodus vor Exaktmodus. |
| Stichwerte wiederholen sich (oft 19, 20, 21, 25, 29, 30, 31). Bilderkombinationen als feste Größen (Dame + Bube + König = 9). Manche merken sich „Bilder“ für einen 25er oder 36er Stich. | Stiche als Muster lernen, nicht als vier Einzeladditionen. Übungsstiche stammen aus simulierten echten Spielen, damit häufige Muster häufig vorkommen. |
| Bei ungeklärter Partnerschaft können es fast alle nicht; Könner zählen je Spieler und addieren, sobald die Parteien klar sind. | Eigene späte Stufe, in der die Klärung schrittweise später kommt. |
| Wer Augen zählt, schaut jeden Stich genauer an und behält dadurch auch anderes besser. | Augenzählen ist ein brauchbarer Einstieg ins Merken überhaupt. |
| Nutzen: laut einem Spitzenspieler 5 bis 8 % mehr gewonnene Spiele, vor allem durch Endspielentscheidungen („darf ich den Stich durchlassen?“) und Gewinnstufen. Das ist eine Einzelmeinung, keine Messung. | Entscheidungsaufgaben im Endspiel zeigen, wofür man zählt. |
| Warnung: stures Zählen verdrängt das Spielen („mit 117 verloren, aber richtig gezählt“). Fehl und die hohen Trümpfe sind vielen wichtiger als die Augen. | Zählen wird früh mit Zuschauen und Spielen verbunden, nicht nur isoliert gedrillt. Die App sagt ehrlich, dass Augen nur ein Teil sind. |
| Am Bildschirm ist es leichter als am echten Tisch. | Tischmodus ohne Anzeigen; Abendprotokoll für echte Runden. |
| Skat: mit den eigenen Augen beginnen, dann die Gegner; eine feste Reihenfolge beibehalten. Der Zähltrainer von skat-spielen.de lässt Zufallsstiche „Ich“ oder „Du“ zuordnen. | Bestätigt die Stufenfolge; feste Zählroutine wird gelehrt. |
| Ein Spieler merkte nach zwei Jahren, dass er die Kartenwerte nicht sicher kannte. | Einstufung prüft zuerst die Kartenwerte. |

Vorhandene Werkzeuge: Die großen Doppelkopf-Apps (Isar Interactive, Doppelkopf-Palast, Fuchstreff) haben keinen
Zähl-Lehrgang. Das freie Projekt `maorun/doppelkopf-count-training` (PWA) übt das Addieren von Kartenstapeln im
Überlebens- und Zeitmodus, aber ohne Stufenaufbau, ohne Parteien und ohne Zählen im laufenden Spiel. Blackjack-
Zähltrainer zeigen ein bewährtes Muster: erst Kartenwerte, dann laufende Summe, erst Genauigkeit, dann Tempo,
Abfrage in wachsenden Abständen.

### 2.2 Didaktische Literatur

Eine Studie zum Zählen beim Doppelkopf gibt es nicht. Die folgenden Befunde sind auf die Aufgabe übertragen;
das ist eine begründete Ableitung, kein Nachweis.

| Befund | Quelle | Folge für die App |
|---|---|---|
| Wiederkehrende Teilfertigkeiten automatisieren, damit Arbeitsgedächtnis frei wird; Lernaufgaben von einfach nach komplex mit Hilfen, die abgebaut werden. | Cognitive Load Theory; 4C/ID (van Merriënboer u. a. 2002) | Teilübungen für Kartenwerte, Stichsummen, laufende Summe; ganze Spiele in steigender Komplexität. |
| Reines Teilaufgabentraining schadet dem Transfer, wenn die Teile später gleichzeitig ausgeführt werden; steigende Schwierigkeit an der ganzen Aufgabe hilft. | Wickens u. a. 2013, Metaanalyse, Human Factors | Ab Stufe 3 enthält jede Sitzung eine Ganzaufgabe (Stichfolge oder Spiel). Kein Abschluss einer Stufe nur über Drills. |
| Hilfen, die Anfängern nützen, bremsen Fortgeschrittene. | Expertise-Reversal (Kalyuga 2007) | Einstufungstest, Überspringen, Hilfen blenden automatisch aus. |
| Automatisierung entsteht durch viele gleichartige Abrufe; kleine Aufgabenmengen beschleunigen den Übergang zum Abruf. | Logan (Instance Theory); Rickard u. a. 2008. Die Theorie ist umstritten (Review 2021). | Stichmuster in kleinen Sätzen einführen, erst dann mischen. |
| Verteiltes Üben und Abrufübungen wirken stark und breit; Mischen hilft bei Aufgabentypen. | Dunlosky u. a. 2013; Latimier u. a. 2021 (g = 0,74 für Verteilung) | Kurze tägliche Sitzungen, Wiederholungsplan, Abfragen statt Zeigen, gemischte Wiederholung. |
| Lernen ist am schnellsten bei etwa 85 % Erfolgsquote. Hergeleitet für einfache Zwei-Wege-Entscheidungen, also nur ein Richtwert. | Wilson u. a. 2019, Nature Communications | Schwierigkeit wird auf 80 bis 90 % Erfolg geregelt. |
| Allgemeines Arbeitsgedächtnistraining (n-back) überträgt kaum auf andere Aufgaben. | Metaanalysen zu Updating-Training (u. a. De Simoni & von Bastian 2018) | Kein Gehirnjogging; geübt wird ausschließlich an Karten und Stichen. |
| Expertengedächtnis ist bereichsgebunden und beruht auf Mustern. | Chase & Simon 1973; Ericsson & Kintsch 1995 | Stichmuster und Summenanker statt Merktricks ohne Kartenbezug. |
| Gamification wirkt klein bis mittel: kognitiv g = 0,49, motivational g = 0,36, Verhalten g = 0,25; Spielgeschichte und soziale Elemente verstärken die Wirkung auf das Verhalten. Intrinsische Motivation: g = 0,26. | Sailer & Homner 2020; Metaanalyse 2023 (ETR&D) | Spielelemente gezielt und sparsam; eine durchgehende Rahmengeschichte. |
| Serien (Streaks) erhöhen die Rückkehrquote; belegt ist das nur durch Duolingos eigene Zahlen, nicht für den Lernerfolg. Ranglisten wirken uneinheitlich und können Schwächere entmutigen. | Duolingo-Blog; mehrere Einzelstudien | Milde Serie mit Ruhetagen und ohne Strafe; keine Rangliste, nur Vergleich mit sich selbst. |

## 3. Aufgabenanalyse

Das Mitzählen besteht aus sieben Teilfertigkeiten. Jede Stufe des Lehrgangs fügt genau eine hinzu.

| Kürzel | Fertigkeit | Belastung |
|---|---|---|
| F1 | Kartenwert sofort wissen (Ass 11, Zehn 10, König 4, Dame 3, Bube 2, Neun 0) | Abruf |
| F2 | Stichwert auf einen Blick (vier Karten, Muster) | Abruf, etwas Rechnen |
| F3 | Laufende Summe halten und fortschreiben | Arbeitsgedächtnis |
| F4 | Stich der richtigen Seite zuordnen (wer hat gestochen, wessen Stapel) | Regelwissen |
| F5 | Zählen, während man zuschaut oder selbst spielt | Doppelaufgabe |
| F6 | Mit der Zahl etwas anfangen (Schwellen 121, 90, 60, 30; Rest = 240 minus Gezähltes; Endspiel) | Schlussfolgern |
| F7 | Mehrere Zähler bei ungeklärter Partnerschaft; beide Parteien; Ausdauer | Arbeitsgedächtnis |

Feste Zahlen, die die App lehrt: 240 Augen im Spiel, je Farbe 60, im Normalspiel 110 in Trumpf und 130 in Fehl
(Kreuz 50, Pik 50, Herz 30). Das gilt mit und ohne Neunen, weil die Neun nichts zählt.

**Spiel ohne Neunen ist der Standard** (Renes Vorgabe), mit Neunen ist in den Optionen wählbar. Davon hängen ab:

| | ohne Neunen (Standard) | mit Neunen |
|---|---|---|
| Karten, Stiche | 40 Karten, 10 Stiche | 48 Karten, 12 Stiche |
| Augen je Stich im Schnitt | 24 | 20 |
| Trümpfe | 24 | 26 |
| Fehlkarten (Kreuz, Pik, Herz) | 16 (6, 6, 4) | 22 (8, 8, 6) |

Alle Lektionen, Abfragen, Anker und Texte lesen diese Werte aus der Einstellung; nichts davon steht fest im Code.
Fortschritt wird je Variante getrennt geführt, soweit er von den Zahlen abhängt (Stichbilder, Fehlbestand).

## 4. Der Lehrgang

Zehn Stufen. Jede Stufe besteht aus 4 bis 8 Lektionen von 2 bis 4 Minuten und endet mit einer Prüfung. Eine
Tagessitzung dauert 5 bis 10 Minuten: kurze Wiederholung fälliger Inhalte, eine neue Lektion, eine Ganzaufgabe.

| Stufe | Titel | Inhalt | Neu | Bestanden, wenn |
|---|---|---|---|---|
| 0 | Einstufung | 2 Minuten: Kartenwerte, drei Stiche, eine Folge von vier Stichen | – | legt die Startstufe fest (höchstens Stufe 4) |
| 1 | Kartenwerte | Karte sehen, Wert tippen; „welche zählt mehr“; Volle, Bilder, Luschen | F1 | 95 % richtig, mittlere Antwortzeit unter 1,5 s |
| 2 | Stichbilder | Zwei, drei, vier Karten. Erst schätzen (unter 15, um 20, um 25, 30 und mehr), dann exakt. Routine: erst die Vollen, dann die Bilder, Neunen übergehen. Anker: D+B+K = 9, D+B = 5, K+D = 7, K+B = 6, A+10 = 21 | F2 | 90 % exakt bei vier Karten, unter 4 s |
| 3 | Mein Stapel | Folge von Stichen, alle gehören mir. Summe nach jedem Stich, dann nach jedem zweiten, dann nur am Ende. Länge 2 bis 12 Stiche | F3 | 12 Stiche, nur Endabfrage, 8 von 10 exakt |
| 4 | Wir und die | Stiche gehen an zwei Seiten; gezählt wird nur eine. Erst ist der Gewinner markiert, dann nicht mehr. Probe: beide Seiten zusammen ergeben 240 | F4 | 8 von 10 exakt ohne Markierung |
| 5 | Kiebitz | Ein ganzes Spiel der Bots ansehen, Parteien bekannt, Gegenpartei zählen. Abfrage nach Stich 4, 8, 12, später nur am Ende. Tempo steigt in drei Schritten | F5 (zuschauen) | 8 von 10 exakt im mittleren Tempo |
| 6 | Wozu das Ganze | Schwellenfragen („haben die schon 90?“, „wie viel fehlt uns?“), Absagen (welche Partei zählt man), Endspielaufgaben im 10. und 11. Stich („durchlassen oder nehmen?“). Für Soli: Differenz zu 30 je abgegebenem Stich | F6 | 85 % der Entscheidungen richtig |
| 7 | Selbst am Tisch | Selbst spielen gegen drei Bots, Parteien früh geklärt. Anzeigen verschwinden schrittweise. Endabfrage erst mit Toleranz ±5, dann exakt | F5 (spielen) | 8 von 10 exakt ohne Anzeigen |
| 8 | Wer spielt mit wem | Partnerschaft klärt sich erst nach Stich 1, dann 2, 3, 4, später offen. Je Spieler zählen, bei Klärung addieren | F7 | 7 von 10 exakt bei Klärung nach Stich 4 |
| 9 | Beide Seiten | Beide Parteien zählen, mit Probe über 240. Tischmodus: keine Anzeigen, Stiche werden zügig umgedreht | F7 | 7 von 10 beide Zahlen exakt |
| 10 | Turnierabend | 24 Spiele am Stück, freiwillig; misst, ob es bei Ermüdung hält | Ausdauer | 20 von 24 exakt |

Die Stichzahlen in der Tabelle sind für das Spiel mit Neunen geschrieben. Ohne Neunen (Standard) gilt
entsprechend: Folgen bis 10 Stiche, Abfrage nach Stich 3, 6 und 10, Endspielaufgaben im 8. und 9. Stich,
Turnierabend unverändert 24 Spiele.

Regeln für die Steuerung:

- Die Schwierigkeit einer Lektion hat vier Stellgrößen: Länge der Folge, Abfrageabstand, sichtbare Hilfen, Tempo.
  Es ändert sich immer nur eine.
- Ziel sind 80 bis 90 % Erfolg über die letzten 10 Aufgaben. Darüber wird es schwerer, unter 70 % leichter.
- Nach zwei Fehlern in Folge kommt die zuletzt entfernte Hilfe zurück, ohne Kommentar und ohne Punktabzug.
- Genauigkeit vor Tempo: Das Tempo steigt erst, wenn die Stufe ohne Hilfen sitzt.
- Kein Countdown. Tempo heißt, wie schnell die Bots ausspielen („gemütliche Runde“, „Vereinsabend“, „Turnier“).
  Ein Blitzmodus mit Uhr ist abschaltbar und standardmäßig aus.
- Fehlerrückmeldung „Nachzählen“: Das Spiel läuft Stich für Stich noch einmal, mit laufender Summe. Die App
  ordnet den Fehler ein und plant eine passende Wiederholung ein:
  - Abweichung gleich dem Wert eines Stichs: Stich vergessen oder falscher Seite zugeordnet.
  - Abweichung gleich der Zahl der Asse: Ass als 10 gezählt.
  - Abweichung 10 oder 20: Fehler beim Zehnerübergang.
  - sonst: Stichwert falsch, zurück zu den Stichbildern dieses Musters.
- Wiederholung nach einem einfachen Karteikastensystem (fünf Fächer, Abstände 1, 2, 4, 8, 16 Tage) über
  Kartenwerte, Stichmuster und Lektionstypen.

## 4a. Zweiter Lehrgang: Karten mitzählen

Die Berichte nennen eine recht einheitliche Rangfolge dessen, was man sich merken sollte: zuerst die sechs
höchsten Trümpfe und die Fehlfarben (was lief, wer sticht), dann Füchse und Kreuz-Buben, dann die übrigen Damen,
zuletzt die Gesamtzahl der Trümpfe. Der Lehrgang folgt dieser Reihenfolge. Auch hier gilt: immer nur ein neuer
Merkposten, und der nächste erst, wenn der vorige sicher sitzt.

Feste Zahlen im Normalspiel ohne Neunen (Standard): 24 Trümpfe (2 Dullen, 8 Damen, 8 Buben, 6 Karo) und
16 Fehlkarten (Kreuz 6, Pik 6, Herz 4). Mit Neunen: 26 Trümpfe und 22 Fehlkarten (8, 8, 6). Die Beispiele in
der Tabelle nennen die Zahlen mit Neunen; die App setzt die der gewählten Variante ein.

| Stufe | Titel | Inhalt | Bestanden, wenn |
|---|---|---|---|
| K1 | Das Blatt kennen | Trumpfreihenfolge, Bestand je Gruppe, „wer sticht?“ an einzelnen Stichen. Zugleich Voraussetzung für Stufe 4 des Augen-Lehrgangs | 95 % richtig |
| K2 | Die großen Sechs | Dullen, Kreuz-Damen, Pik-Damen. Stichfolge ansehen, dann antippen, welche noch draußen sind. Das eigene Blatt zählt als bekannt | 9 von 10 Folgen richtig |
| K3 | Fehl: was lief | Je Fehlfarbe: wie oft gespielt, sind Ass und Zehn gefallen, wie viele Karten stehen noch aus. Erst nur Kreuz und Pik, dann Herz dazu | 8 von 10 richtig |
| K4 | Wer ist frei | Wer hat welche Farbe gestochen oder abgeworfen. Frage: „Kann ich Pik nachspielen, ohne dass der Gegner sticht?“ | 85 % der Entscheidungen richtig |
| K5 | Füchse, Karlchen, Damen | Karo-Asse und Kreuz-Buben; die übrigen Damen nach der 2-2-2-Merkweise (Herz, Karo, je zwei; jede gefallene Dame senkt die Ziffer) | 8 von 10 richtig |
| K6 | Trumpfzahl | Wie viele Trümpfe haben die anderen noch. Zwei Wege werden gezeigt: herunterzählen, oder aus den gefallenen Fehlkarten zurückrechnen | 8 von 10 exakt |
| K7 | Stehkarten | „Ist meine Karte hoch?“, „Geht das Ass noch durch?“ Entscheidungsaufgaben aus Spielstellungen | 85 % richtig |
| K8 | Alles zusammen | Selbst spielen: erst ein Karten-Merkposten plus Augen der Gegenpartei, dann zwei. Der Spieler wählt, welche Posten; die App empfiehlt je nach Blatt (lange Trümpfe: Damen; Absage: Augen) | 7 von 10 Spiele, alle gewählten Posten richtig |

Ablauf und Regelung wie in Abschnitt 4 (Stellgrößen, Zielband, Rückkehr der Hilfen, Wiederholungsplan). Die
Abfrage erfolgt durch Antippen auf einem Kartenraster („was ist noch draußen?“), durch eine Zahl oder durch eine
Ja-Nein-Entscheidung. „Nachzählen“ zeigt die Folge noch einmal und blendet das Raster mit, auf dem gefallene
Karten verschwinden.

Verzahnung: K1 ist für alle Pflicht. Danach sind beide Lehrgänge frei wählbar und laufen nebeneinander; eine
Tagessitzung mischt sie nicht innerhalb einer Lektion. K8 setzt Stufe 7 des Augen-Lehrgangs und K6 voraus.

## 4b. Lehrgänge „Partner finden“ und „Blatt einschätzen“

Beide Lehrgänge lehren Urteile unter Unsicherheit. Es gibt oft keine eine richtige Antwort, sondern eine
Wahrscheinlichkeit. Darum wird hier nicht „richtig oder falsch“ gewertet, sondern wie gut die Einschätzung zur
Wirklichkeit passt, und die Rückmeldung zeigt immer die Begründung (welche Karte hat was verraten, wie verteilen
sich die Ergebnisse).

Voraussetzung für beide ist die Phase „Bots und Durchspielen“ (Abschnitt 8): Die Bots müssen sich so verhalten,
dass es etwas zu lesen gibt (dem erkannten Partner schmieren, als Re eher Trumpf anspielen, Asse im ersten Lauf
spielen, knapp überstechen), und ein Durchspieler teilt die unbekannten Karten vielfach zufällig aus und lässt
die Bots zu Ende spielen. Alle Zahlen dieser Lehrgänge gelten gegen diese Bots; die App sagt das dazu. Ein Blatt,
das die Bots mit 70 % gewinnen, kann am echten Tisch anders laufen.

### Partner finden

| Stufe | Titel | Inhalt | Bestanden, wenn |
|---|---|---|---|
| P1 | Sichere Zeichen | Kreuz-Dame fällt, Ansage, Hochzeit: wer ist jetzt sicher Re, wer sicher Kontra, wer offen | 95 % richtig |
| P2 | Wer schmiert wem | Volle in den Stich eines anderen: ein starkes Zeichen. Luschen in den Stich: das Gegenteil | 85 % richtig |
| P3 | Stechen und Anspielen | Wer sticht wessen Ass, wer spielt Trumpf an, wer spielt welche Farbe nach | 85 % richtig |
| P4 | Wetten | Spiel ansehen; nach jedem Stich auf jeden Mitspieler Chips setzen (Re oder Kontra, mit Einsatzhöhe als Sicherheit). Früh und richtig bringt am meisten, falsche Sicherheit kostet | im Schnitt Partner nach Stich 3 richtig, Wertung über dem Bot-Vergleichswert |
| P5 | Am Tisch | Selbst spielen; vor jeder eigenen Karte den vermuteten Partner markieren. Dazu der Sonderfall stille Hochzeit | Partner im Schnitt nach Stich 3 richtig, bei 8 von 10 Spielen |

Wertung in P4 und P5 mit einer Regel, die ehrliche Einschätzungen belohnt (quadratische Wertung): Wer bei
unklarer Lage wenig setzt, steht besser da als jemand, der rät. Die Auflösung zeigt Stich für Stich, welches
Zeichen wie stark war.

### Blatt einschätzen

| Stufe | Titel | Inhalt | Bestanden, wenn |
|---|---|---|---|
| B1 | Blatt lesen | Trumpfzahl, hohe Trümpfe, Fehl-Asse, blanke und fehlende Farben, Füchse | 95 % richtig, zügig |
| B2 | Wie viele Stiche | Stichzahl des eigenen Blatts schätzen; Auflösung als Verteilung aus dem Durchspielen | Schätzung im Schnitt höchstens einen Stich daneben |
| B3 | Gewinne ich | Gewinnchance der eigenen Partei in fünf Stufen schätzen (kaum, eher nicht, offen, eher ja, fast sicher) | Einschätzung trifft die Stufe oder die Nachbarstufe in 85 % der Fälle |
| B4 | Ansagen | Re oder Kontra sagen oder nicht. Auflösung: erwartete Punkte mit und ohne Ansage nach der Abrechnung der Turnierregeln | 85 % der Entscheidungen auf der besseren Seite |
| B5 | Absagen | Keine 90, keine 60: wie oft bleiben die Gegner darunter, was kostet das Scheitern | 80 % auf der besseren Seite |
| B6 | Neu einschätzen | Nach drei Stichen dieselbe Frage noch einmal: Was hat sich geändert, lohnt eine späte Ansage | 80 % auf der besseren Seite |

Spielform: „Ansagen am Stammtisch“. Man sagt an oder passt, dann laufen einige der durchgespielten Partien im
Zeitraffer über den Tisch und die Verteilung baut sich als Balken auf. Die Kladde führt eine Kalibrierkurve:
Wie oft hat gewonnen, was ich „eher ja“ genannt habe. Soli und Vorbehalte gehören nicht dazu (Abschnitt 10).

Die Schwellen für B4 und B5 leitet Opus in der Umsetzung aus den Turnierspielregeln und dem Durchspielen her;
hier stehen keine Faustzahlen, weil ich keine belegte Quelle dafür habe.

## 4c. Merktechniken, die die App lehrt

Die Gedächtnisforschung kennt keinen Trick, der das Üben ersetzt. Sie erklärt aber, warum bestimmte Zählweisen
tragen und andere zusammenbrechen. Die App lehrt die folgenden Techniken ausdrücklich, jeweils in einer eigenen
kurzen Lektion an der Stelle, an der sie gebraucht werden. Nachgewiesen sind die Mechanismen dahinter; ihre
Wirkung beim Kartenspiel stützt sich auf Spielerpraxis (Bridge, Skat, Doppelkopf), nicht auf Studien.

| Technik | Hintergrund | Wo in der App |
|---|---|---|
| **Feste Fächer statt loser Zahlen.** Jeder Merkposten hat einen festen Platz in einer immer gleichen Form: Damen als Ziffernfolge 2-2-2, Fehl als 8-8-6, immer in derselben Reihenfolge abgefragt. | Abrufstrukturen im Langzeit-Arbeitsgedächtnis (Ericsson & Kintsch); der Zahlenkünstler SF kam so von 7 auf 80 Ziffern. Skatspieler raten: eine Reihenfolge fürs Leben. | K2, K3, K5 |
| **Nur das Fehlende zählen, und herunter statt hinauf.** Vom eigenen Blatt ausgehen: „Kreuz hat 8, ich halte 2, also 6 draußen“, dann auf null herunterzählen. Die Zahl wird im Spiel kleiner und sagt direkt, worauf es ankommt. | Standardrat der Bridge-Lehrer (Cohen, kwbridge); kleinere Zahlen, weniger Fortschreiben. | K3, K6 |
| **Zwei Zähler in zwei Kanälen.** Die Augen laufen sprachlich mit (innerlich gesprochen), der zweite Posten als Bild oder Handgriff: das Kartenraster vor dem inneren Auge, oder eine Karte im eigenen Blatt umstecken. Zwei gesprochene Zahlenreihen stören sich, Sprache und Bild kaum. | Mehrkomponentenmodell (Baddeley & Hitch; Hitch u. a. 2024): sprachlicher und räumlich-bildlicher Speicher sind weitgehend getrennt. Der Forenbericht mit den vier aufgesagten Zählern scheitert genau daran. | Stufe 9, K8 |
| **Abweichung statt Summe.** Je Stich nur die Abweichung von 20 mitführen (25er Stich: +5, 14er: −6); die Augen sind dann 20 mal Stichzahl plus Abweichung. Beim Solo: Abweichung von 30 je abgegebenem Stich. | Kleine Zahlen um null belasten weniger; dieselbe Idee wie das Ausgleichen beim Blackjack-Zählen. Liegt nicht jedem, daher wählbar. | Stufe 6, als Wahltechnik |
| **Bilder zerstören.** Für wenige Schlüsselkarten (Dullen, Alte, Füchse, Karlchen) ein festes Bild; fällt die Karte, geht das Bild zu Bruch. Später fragt man: welches Bild ist noch heil? | Bildhafte Merktechniken sind gut belegt (Dresler u. a. 2017: sechs Wochen Training, Wirkung nach vier Monaten erhalten). Die Zerstör-Variante stammt aus der Kartenspielpraxis (Lorayne). Nur für wenige Karten sinnvoll; für alle 48 zu langsam. | K2, K5, als Wahltechnik |
| **Der Stich als Geschichte, das Spiel in zwölf Akten.** Wer hat ausgespielt, wer hat gestochen, was fiel hinein. Nach dem Spiel die ersten Stiche aus dem Kopf nacherzählen. | Bedeutung und Abruf festigen besser als Wiederholen; Könner rekonstruieren, statt zu speichern. | Lektionstyp „Rückblick“ ab Stufe 5 |
| **Fester Auslöser.** Gezählt wird immer im selben Augenblick: wenn der Stich umgedreht wird. Erst Stichwert, dann neue Summe, einmal innerlich sagen. | Wenn-dann-Pläne (Gollwitzer) machen aus einem Vorsatz eine Gewohnheit. | ab Stufe 3 |
| **Probe.** Beide Parteien zusammen 240; Trumpf plus Fehl je Farbe gleich Bestand. | Fehler fallen sofort auf, statt sich fortzupflanzen. | Stufe 4, K6 |

Nicht übernommen: Gedächtnispalast und Personen-Handlung-Objekt-Systeme, mit denen Gedächtnissportler ganze
Kartenstapel in Reihenfolge lernen. Sie brauchen Wochen Vorarbeit, binden beim Spielen die Aufmerksamkeit und
lösen eine andere Aufgabe (Reihenfolge behalten statt wissen, was noch draußen ist).

Wahltechniken werden vorgestellt, ausprobiert und dann vom Spieler behalten oder abgewählt; die App merkt sich
die Wahl und formuliert Hilfen und „Nachzählen“ passend dazu.

Abweichung statt Summe: Der Bezugswert ist der Schnitt der Variante, also 24 ohne Neunen und 20 mit. Mit 24
rechnet es sich schlechter; die App sagt das und empfiehlt die Technik ohne Neunen nur für Soli (Abweichung
von 30).

Jede Technik wird als eigenes kleines Spiel eingeführt, nicht als Text. Das Muster ist immer gleich: erst ist
die Merkhilfe sichtbar und wird mit der Hand bedient, dann verblasst sie, dann ist sie nur noch im Kopf.

| Technik | Spielform |
|---|---|
| Feste Fächer | „Zählwerk“: drei Rädchen 2-2-2 (oder die Fehlreihe 6-6-4), die man selbst herunterdreht, wenn eine Karte fällt. Später drehen sie sich unsichtbar; am Ende stellt man sie aus dem Kopf ein. |
| Nur das Fehlende | „Was fehlt mir?“: Vor dem ersten Stich aus dem eigenen Blatt die Startzahlen setzen, dann herunterzählen. Die Leiste je Farbe schrumpft sichtbar, später nicht mehr. |
| Zwei Kanäle | „Umstecken“: Im eigenen Blatt eine Karte verschieben oder hochziehen als Merkzeichen, während die Augenzahl im Kopf läuft. Abgefragt wird beides. |
| Abweichung | „Waage“: eine Balkenwaage, die je Stich nach oben oder unten ausschlägt; man tippt nur den Ausschlag. |
| Bilder zerstören | „Porzellanladen“: Der Spieler wählt für jede Schlüsselkarte ein Bild aus einer Auswahl. Fällt die Karte, zerbricht es. Später zerbricht es unsichtbar; gefragt wird, was noch heil ist. |
| Stich als Geschichte | „Nachlese“: Nach dem Spiel fragt ein Mitspieler am Tisch nach einem Stich („wer hat das Pik-Ass gestochen?“); man baut ihn aus Karten wieder zusammen. |
| Fester Auslöser | Der Spieler dreht den Stich selbst um (Wischen oder Klick). Erst danach erscheint die Eingabe. Die Geste wird so zum Zählmoment. |
| Probe | „Kassensturz“: Am Spielende beide Zahlen nennen; die App legt die Stapel nebeneinander und zählt hoch bis 240. |

## 5. Spielelemente

| Element | Begründung | Ausführung |
|---|---|---|
| Rahmengeschichte | Spielgeschichte verstärkt die Wirkung (Sailer & Homner) | Weg vom Küchentisch über Stammtisch und Vereinsabend zum Turnier; jede Stufe ein Ort mit drei erfundenen Mitspielern, die kommentieren. Keine realen Personen. |
| Lektionswertung in Gewinnstufen | lehrt die Schwellen nebenbei | Jede Lektion vergibt bis zu 240 Augen. Ab 121 gewonnen, ab 151 „keine 90“, ab 181 „keine 60“, ab 211 „keine 30“, 240 „schwarz“. |
| Sonderpunkte als Abzeichen | Kompetenzrückmeldung | „Fuchs gefangen“ (Fehlerart behoben), „Doppelkopf“ (Stich ab 40 Augen richtig gezählt), „Karlchen“ (letzte Aufgabe einer Prüfung richtig) und weitere. |
| Serie | Rückkehr, ohne Druck | Zählt Übungstage; zwei Ruhetage je Woche frei; reißt sie, wird nichts weggenommen. |
| Kladde | Vergleich mit sich selbst statt Rangliste | Statistik: Trefferquote je Stufe, häufigste Fehlerart, Zählprobe im Verlauf. |
| Spiel des Tages | leichte soziale Ebene ohne Server | Ein Spiel mit festem Tagescode, für alle gleich; Ergebnis als Text teilbar. |
| Freischaltungen | Fortschritt sichtbar | Kartenrücken, Tischdecken, Titel. Rein kosmetisch. |

Bewusst weggelassen: Ranglisten, Leben oder Herzen, die das Üben sperren, Strafen für Fehler, Kaufinhalte,
Werbung, Zeitdruck als Standard.

## 6. Übertragung an den echten Tisch und Wirkungskontrolle

- Tischmodus (Stufe 9): keine Zahlen, kein Stichprotokoll, Stiche werden umgedreht wie am Tisch.
- Abendprotokoll: Für echte Runden trägt man nach jedem Spiel die eigene Zählung und das ausgezählte Ergebnis
  ein. Die Kladde zeigt die Trefferquote am echten Tisch neben der in der App.
- Zählprobe: Die Einstufung lässt sich jederzeit wiederholen (drei Spiele zuschauen, drei selbst spielen). Sie
  ist die Messgröße für das Erfolgskriterium aus Abschnitt 1.

## 7. Technik

**C++20 mit CMake**, eine Codebasis für Windows und Android. Oberfläche mit **raylib**, wie in Renes anderen
Spielen: 2D-Zeichnen, Texturen, Schrift, Ton und Touch sind eingebaut, und raylib läuft unter Android als
NativeActivity über das NDK. Die Regel- und Lernlogik liegt in zwei Bibliotheken ohne raylib-Abhängigkeit und
ist damit ohne Oberfläche testbar.

Das größte technische Risiko ist der Android-Bau (NDK, Gradle oder Makefile, Signatur, Verhalten beim Wechsel
in den Hintergrund, Bildschirmgrößen). Darum beweist Phase 0 zuerst genau das: ein leeres Fenster mit einer
Karte, Touch und Ton läuft auf dem Telefon und übersteht Pausieren und Drehen. Scheitert das an raylib, ist
SDL3 der Ersatz (ausgereiftes Android-Gerüst); weil die Logik getrennt liegt, betrifft der Wechsel nur `app/`.

Vor Phase 0 zu prüfen (konnte beim Planen nicht geprüft werden): Android-NDK und Java vorhanden, aktuelle
raylib-Version und deren Android-Anleitung (Dokumentation lesen, nicht aus dem Gedächtnis), Android-SDK unter
`C:\Android-Buildtools\sdk`.

```
DokoCount/
  src/
    doko_core/      Karten, Blatt, Regeln, Stichgewinner, erlaubte Züge, Abrechnung, Bots, Spielgenerator
    trainer_core/   Fertigkeitsmodell, Aufgabengeneratoren, Schwierigkeitsregelung, Wiederholungsplan,
                    Fehlereinordnung, Fortschritt (JSON)
    app/            raylib-Oberfläche: Karte, Tisch, Eingabe, Kartenraster, Lehrgangskarte, Kladde, Einstellungen
  tests/            Unit-Tests (doctest) für doko_core und trainer_core
  tools/            Kommandozeilenprogramme: Stichstatistik, simulierte Lernende, Lehrgangsdurchlauf
  assets/           Kartenbilder, Schrift, Ton, Texte
  android/          Android-Projekt
  docs/             PLAN.md, STYLE.md, Regelquellen
  build.ps1         Bauen nach Voreinstellung; Ausgabe in bin/<preset>, Pakete in dist/, Zwischenstände in work/
```

Aufbau, Benennung, Doxygen und clang-format (120 Spalten) wie in Renes übrigen Repos; `docs/STYLE.md` aus einem
davon übernehmen. Fremdcode nur als Quelltext im Repo: raylib, doctest, eine JSON-Bibliothek (nlohmann/json).
Die Oberfläche rechnet in einer festen Bezugsgröße und skaliert auf das Fenster, Hoch- und Querformat.

Festlegungen:

- Regeln nach den Turnierspielregeln des DDV (Stand 21.02.2026, PDF auf doko-verband.de). Opus liest das PDF in
  Phase 1 und belegt jede Regel mit Abschnittsnummer; nichts aus dem Gedächtnis. Abweichend davon ist das Spiel
  **ohne Neunen der Standard**; mit Neunen ist in den Optionen wählbar. Ebenfalls einstellbar: Regel für die
  zweite Herz-Zehn. Ein Wechsel der Variante gilt ab dem nächsten Spiel; Tests und Simulationen laufen für beide. Version 1 enthält Normalspiel und Hochzeit; Soli folgen in Phase 8.
- Bots regelbasiert und nur so gut, dass die Spiele plausibel aussehen (bedienen, schmieren zum Partner, knapp
  überstechen). Prüfgröße ist die Verteilung der Stichwerte, nicht die Spielstärke.
- Jede Aufgabe ist aus einem Startwert reproduzierbar.
- Speicherung lokal als JSON, kein Konto, kein Netz. Export und Import einer Fortschrittsdatei für den Wechsel
  zwischen Telefon und PC.
- Kartenbild: französisches Blatt im Berliner Bild, so wie man es vom Altenburger Doppelkopfblatt kennt:
  doppelköpfige Hofkarten, deutsche Indizes B, D, K, A, Format 59 × 91 mm, Index in zwei Ecken, klassische
  Farbzeichen. Keine Pokerkarten (kein J/Q/K, keine Jumbo-Indizes). Die Zeichnungen von ASS Altenburger selbst
  sind geschützt und werden nicht kopiert. Vorgehen in Phase 4: Zahlenkarten, Asse und Indizes im Code zeichnen;
  für die zwölf Hofkarten zuerst gemeinfreie historische Vorlagen des Berliner Bilds suchen (Wikimedia Commons,
  Lizenz je Datei prüfen und in `docs/` festhalten) und nachzeichnen. Gibt es keine brauchbaren, Rene fragen,
  bevor ein anderer Weg (lokal erzeugte Bilder) eingeschlagen wird. Rene sieht einen Bogen aller 24 Karten,
  bevor weitergebaut wird. Option in den Einstellungen: große Indizes.
- Eingabe: großes Zahlenfeld; unter Windows Zifferntasten und Enter. Im Schätzmodus vier Schaltflächen.
- Sprache der Oberfläche Deutsch, Texte in einer Sprachdatei. Code, Bezeichner und Kommentare nach `docs/STYLE.md`.
- Schrift mit Umlauten und Kartenzeichen als Datei im Repo (freie Lizenz), nicht die raylib-Standardschrift.
- Ton abschaltbar; alle automatischen Läufe mit `--mute`.

Tests, je Phase einmal vor dem Commit:

- `doko_core`: Stichgewinner gegen eine Tabelle aus den Turnierspielregeln; Invarianten (jedes Spiel 240 Augen,
  12 Stiche, nur erlaubte Züge); 10.000 Bot-Spiele ohne Abbruch.
- `trainer_core`: simulierte Lernende mit einstellbarer Fehlerquote und Lernrate. Geprüft wird, dass die
  Erfolgsquote im Zielband bleibt, dass niemand in einer Stufe festhängt und dass die Fehlereinordnung
  eingestreute Fehlerarten erkennt.
- `app`: Start mit `--autoplay --mute`, ein simulierter Lernender durchläuft beide Lehrgänge ohne Eingriff und
  mit festem Zeitlimit; Bildschirmfotos einzelner Ansichten zur Sichtprüfung.

## 8. Phasen

Jede Phase endet mit Tests, einem Commit und einer kurzen Notiz, was offen blieb. Nach den Phasen 4, 6, 8, 11
und 12 spielt Rene selbst (Spielprobe); erst danach geht es weiter.

| Phase | Inhalt | Fertig, wenn |
|---|---|---|
| 0 | Werkzeuge prüfen, Repo anlegen, CMake-Gerüst, `build.ps1`, `STYLE.md`; Android-Beweis: Fenster, eine Karte, Touch, Ton, Pausieren, Drehen | läuft auf Windows und auf dem Telefon |
| 1 | `doko_core`: Karten, Regeln, Stichgewinner, Abrechnung, Einstellungen | Regeltests grün, jede Regel mit Quelle |
| 2 | Bots, Spielgenerator, Stichkorpus; `tools/trick_stats` gibt die Verteilung der Stichwerte aus | je Variante 10.000 Spiele; Verteilung plausibel (Mittel 24 ohne, 20 mit Neunen) |
| 3 | `trainer_core`: Fertigkeitsmodell, Aufgabentypen der Stufen 0 bis 5, Regelung, Wiederholungsplan, Fehlereinordnung | Simulation: Zielband gehalten, kein Festhängen |
| 4 | App: Kartenbilder (Bogen zur Abnahme), Tisch, Eingabe, Lektionsablauf, Wertung in Gewinnstufen, Stufen 0 bis 3 und K1 spielbar | **Spielprobe 1** auf Telefon und PC |
| 5 | Stufen 4 bis 6: Zuordnung, Kiebitz mit Tempostufen, Schwellen- und Endspielaufgaben, „Nachzählen“ | Durchlauf mit simuliertem Lernenden |
| 6 | Stufen 7 bis 9: selbst spielen, ungeklärte Partnerschaft, beide Seiten, Tischmodus | **Spielprobe 2** |
| 7 | Karten-Lehrgang K2 bis K5: Kartenraster als Eingabe, Aufgabentypen, Regelung | Durchlauf mit simuliertem Lernenden |
| 8 | Karten-Lehrgang K6 bis K8: Trumpfzahl, Stehkarten, Verbindung mit dem Augenzählen | **Spielprobe 3** |
| 9 | Bots und Durchspielen: Bots mit lesbarem Verhalten (schmieren, Trumpfanspiel, Asse im ersten Lauf, Ansagen), Durchspieler mit zufälligen Verteilungen in einem Hintergrundfaden, `tools/rollout` | Zeichen messbar (z. B. Schmieren trifft in über 80 % den Partner); 1.000 Durchläufe eines Blatts in unter 2 s auf dem Telefon; gleiche Ergebnisse bei gleichem Startwert |
| 10 | Lehrgang „Partner finden“ P1 bis P5 mit Wett-Eingabe und Auflösung je Stich | Durchlauf mit simuliertem Lernenden |
| 11 | Lehrgang „Blatt einschätzen“ B1 bis B6 mit Verteilungsanzeige und Kalibrierkurve | **Spielprobe 4** |
| 12 | Rahmengeschichte, Lehrgangskarte für alle vier Lehrgänge, Abzeichen, Serie, Kladde, Spiel des Tages, Ton | **Spielprobe 5** |
| 13 | Abendprotokoll, Turnierabend, Zählprobe, Soli, Regelvarianten | beide Erfolgskriterien messbar |
| 14 | Einstieg für Neulinge, Barrierefreiheit, Handbuch, Pakete (APK, Windows-Zip) | Version 1.0.0 gebaut |

Zu Phase 9: Das ist der unsicherste Teil des Plans. Wie gut einfache Regel-Bots Doppelkopf spielen, ist nicht
geprüft. Sind sie zu schwach, lehrt „Blatt einschätzen“ Zahlen, die am echten Tisch nicht stimmen. Darum prüft
Phase 9 die Bots an bekannten Fällen (ein Blatt mit beiden Alten, beiden Dullen und zwei Assen muss klar
gewinnen; ein Blatt mit drei Trümpfen klar verlieren) und Rene schaut sich vor Phase 11 einige durchgespielte
Partien an. Die Lehrgänge der Phasen 3 bis 8 hängen nicht davon ab.

Aufwand: Phasen 1 bis 3 sind reine Logik und gut automatisch prüfbar. Der Wert der App entscheidet sich in den
Phasen 4 bis 8 an den Spielproben; dort ist mit Nachbesserungen an Stufenlänge und Schwellen zu rechnen. Die
Zahlen in den Abschnitten 4 und 4a (Bestehensgrenzen, Zeiten) sind Startwerte und werden nach den Spielproben
angepasst.

## 9. Offene Entscheidungen für Rene

1. Name. „DokoCount“ ist nur der Ordnername.
2. Weitere Hausregeln der eigenen Runde (zweite Herz-Zehn, Schweinchen, Sonderpunkte); ohne Neunen ist gesetzt.
   Solange Rene nichts anderes sagt, gelten die Turnierregeln des DDV. Das blockiert den Start nicht, weil die
   Regeln als Einstellungen gebaut werden.
3. Privat bleiben oder später veröffentlichen (bestimmt Lizenz, Datenschutztext, Store-Vorgaben).
4. Welche der Lehrgänge aus Abschnitt 10 nach Version 1 gebaut werden sollen, und in welcher Reihenfolge.

## 10. Ausbau nach Version 1: was es beim Doppelkopf sonst zu lernen gibt

Ein Spitzenspieler im Forum nennt drei Säulen: Karteneinschätzung (wann sage ich was an), Spielverständnis
(welche Karten sind noch im Spiel) und Mitzählen. Version 1 deckt die zweite und dritte ab. Die übrigen Themen
eignen sich für dasselbe Stufenprinzip, sind aber eigene Lehrgänge und nicht Teil von Version 1. Geordnet nach
dem, was Aufsteigern nach den Berichten am meisten bringt:

| Lehrgang | Inhalt | Aufgabenform | Aufwand |
|---|---|---|---|
| Fehl behandeln | Welches Ass spielt man zuerst, wann läuft ein Ass noch (erster, zweiter Lauf), Farbe nachspielen oder nicht, Stechen und Abwerfen | Entscheidungsaufgaben aus Stellungen, Auflösung durch Durchspielen | mittel |
| Schmieren und Sparen | Wann Volle zum Partner, wann Luschen; knapp überstechen statt hoch; den Fuchs heimbringen oder fangen | Entscheidungsaufgaben | gering |
| Sitzposition und Endspiel | Wer sitzt hinten; Stich durchlassen, um später hinten zu sitzen; Karlchen und Doppelkopf im Endspiel | Stellungen aus den letzten drei Stichen, exakt lösbar (die App rechnet sie durch) | mittel; exakter Löser für wenige Karten nötig |
| Signale und Konventionen | Zehn oder Lusche im ersten Lauf, Fuchs als Stärkezeichen, Anspielkonventionen (Essener System) | Signal erkennen und deuten | hoch; Konventionen sind je Runde verschieden und müssen wählbar sein |
| Soli und Hochzeit | Wann lohnt ein Solo, welches; Ausspiel im Solo; Verhalten gegen ein Solo; Hochzeit klären | Blatt einschätzen plus Durchspielen | mittel |

„Partner finden“ und „Blatt einschätzen“ sind in Version 1 gewandert (Abschnitt 4b). Die übrigen Lehrgänge mit
Entscheidungsaufgaben nutzen den Durchspieler aus Phase 9. Aus „Schmieren und Sparen“, „Sitzposition und Endspiel“
und „Soli“ ist in 1.3.0 der Lehrgang „Spielführung“ (S1 bis S3) geworden, aus „Fehl behandeln“ K9 (Abschnitt 13).

Sonstiger Ausbau: Duell zu zweit an einem Gerät, englische Oberfläche, Linux und Steam Deck.

## 11. Quellen

Erfahrungsberichte und Praxis

- Fuchstreff-Forum, „Zähltechniken“ (2012): https://www.fuchstreff.de/forum/diskussionen/3923-z-hltechniken/kommentare
- Fuchstreff-Forum, „Wie zählt und merkt ihr euch Karten?“ (2013): https://www.fuchstreff.de/forum/diskussionen/7869-wie-z-hlt-und-merkt-ihr-euch-karten/kommentare
- Fuchstreff-Forum, „Mitzählen“ (2017): https://www.fuchstreff.de/forum/diskussionen/26324-mitz-hlen
- Fuchstreff-Forum, „Merk-Methoden“: https://www.fuchstreff.de/forum/diskussionen/21315-merk-methoden/kommentare
- doko-wissen.de, „Mitzählen“: https://www.doko-wissen.de/index.php?title=Mitz%C3%A4hlen
- skat-spielen.de, Zähltrainer: https://www.skat-spielen.de/zaehltrainer.php
- skatstube.de, „Tricks für Punkte und Karten zu zählen“: https://www.skatstube.de/forum/diskussionen/5165-tricks-f-r-punkten-und-karten-zu-z-hlen/kommentare
- 32karten.de, „Richtig mitzählen“: https://32karten.de/forum/viewtopic.php?f=31&t=5124
- maorun/doppelkopf-count-training: https://github.com/maorun/doppelkopf-count-training
- DDV, Turnierspielregeln: https://doko-verband.de/shared-files/11534/

Literatur

- Sailer & Homner (2020), The Gamification of Learning: a Meta-analysis: https://link.springer.com/article/10.1007/s10648-019-09498-w
- Metaanalyse Gamification und intrinsische Motivation (2023): https://link.springer.com/article/10.1007/s11423-023-10337-7
- Wilson, Shenhav, Straccia & Cohen (2019), The Eighty Five Percent Rule for optimal learning: https://pmc.ncbi.nlm.nih.gov/articles/PMC6831579
- Wickens u. a. (2013), Part-task training and increasing-difficulty training, Metaanalyse: https://journals.sagepub.com/doi/10.1177/0018720812451994
- Leppink & van den Heuvel (2015), The evolution of cognitive load theory: https://link.springer.com/article/10.1007/s40037-015-0192-x
- Kalyuga (2007), Expertise Reversal Effect: https://link.springer.com/article/10.1007/s10648-007-9054-3
- Weinstein u. a. (2018), Teaching the science of learning (Überblick zu Verteilung, Abruf, Mischen; verweist auf Dunlosky u. a. 2013): https://cognitiveresearchjournal.springeropen.com/articles/10.1186/s41235-017-0087-y
- Rickard, Lau & Pashler (2008), Spacing and the transition from calculation to retrieval: https://link.springer.com/article/10.3758/PBR.15.3.656
- De Simoni & von Bastian (2018), Working memory updating and binding training: https://eprints.whiterose.ac.uk/id/eprint/129434/1/DeSimoni_vonBastian.2018.JEPG.pdf
- Ericsson, Superior Working Memory in Experts (Cambridge Handbook of Expertise): https://www.cambridge.org/core/books/cambridge-handbook-of-expertise-and-expert-performance/superior-working-memory-in-experts/8979912B089C15FC7049AC46F940D012
- Duolingo zur Serie (Herstellerangaben): https://blog.duolingo.com/how-duolingo-streak-builds-habit
- Dresler u. a. (2017), Mnemonic training reshapes brain networks: https://pmc.ncbi.nlm.nih.gov/articles/PMC5439266
- Hitch, Allen & Baddeley (2024), The multicomponent model of working memory fifty years on: https://eprints.whiterose.ac.uk/id/eprint/224362/1/hitch-et-al-2024-the-multicomponent-model-of-working-memory-fifty-years-on.pdf
- Larry Cohen, Introduction to Counting as Declarer (Bridge): https://www.larryco.com/bridge-articles/introduction-to-counting-as-declarer
- kwbridge, Counting the hand: https://kwbridge.com/counting-1.htm
- Karten merken durch „zerstörte“ Bilder (nach Lorayne): https://changingminds.org/techniques/memory/remembering_cards.htm

## 12. Stand der Umsetzung und Abweichungen (21.11.2026)

Rene hat nach Phase 4 entschieden, den Rest ohne Halt an den Spielproben 2 bis 5 durchzubauen. Die Spielproben
stehen also noch aus; die Zahlen der Abschnitte 4 bis 4c sind weiter Startwerte.

Abweichungen von den Abschnitten oben:

- **B6** fragt nach dem ersten Stich, nicht nach dem dritten: Nach drei Stichen erlaubt TSR 6.2.2 kein erstes Re
  oder Kontra mehr.
- **A6, Endspiel**: als Rechenentscheidung umgesetzt („Bekommt Re diesen Stich – reicht es dann für 121?“), ohne
  Durchrechnen der letzten Stiche.
- **K8**: die Merkposten sind fest (die großen Sechs zur Hälfte, die Augen der Gegenpartei am Ende); die freie Wahl
  der Posten mit Empfehlung fehlt.
- **P5**: der Partner wird nach jedem Stich erfragt, nicht vor jeder eigenen Karte.
- **Techniken**: als eigene Lektionen T1 bis T8 (Reiter „Techniken“) auf den Aufgaben ihrer Basislektion, nicht
  eingebettet in die Basislektion. Die Waage nimmt die Abweichungen von Hand an, prüft sie aber nicht einzeln.
- **Soli**: nur zum Zusehen (Turnierabend A10 mit etwa 10 % Soli; A6 mit der Solo-Rechnung). Der Spieler selbst
  spielt kein Solo.
- **Freischaltungen**: Tischdecken und Kartenrücken; Titel fehlen (der Ort der Rahmengeschichte steht im Kopf der
  Lektionskarte).
- **Phase 9, Messgröße Schmieren**: gezählt werden Zugaben von 10 Augen und mehr, bei denen eine billigere Karte
  erlaubt war und die den Stich nicht übernommen haben (89 % gehen an den Partner).
- **Simulierte Lernende**: das Modell kennt für alle Urteilsaufgaben (K, P, B, A6) nur eine Fähigkeit; die Quoten
  dieser Lektionen in `sim_learners` sagen nichts über echte Schwierigkeit. Geprüft ist, dass niemand festhängt.
- **Phase 14**: Version 1.0.0 gebaut (`tools/package.py` legt `dist/DokoCount-1.0.0-windows.zip` und
  `dist/DokoCount-1.0.0.apk` an), Handbuch in `docs/HANDBUCH.md`, Herkunft in `docs/CREDITS.txt`. Barrierefreiheit:
  Schriftgröße 100 bis 140 %, große Indizes. Auf einem Telefon ist die App noch nicht gelaufen.

## 13. Ausbau 1.1 (21.11.2026)

Auf Renes Wunsch nach 1.0.0 umgesetzt (ohne Englisch und Duell):

- **Starker Bot** (`doko_core/Strong`): Stichprobensuche über mögliche Kartenverteilungen, die zu allem Bekannten
  passen (Fehlfarben, bekannte Parteien, Schweine) und nach Schlüssen aus dem Spiel gewichtet sind (Idee aus FreeDoko,
  eigene Regeln); die letzten drei Stiche exakt gelöst. `tools/bot_match`: auf denselben Karten +1,3 Spielpunkte je
  Spiel gegen die einfachen Bots (±0,5), seine Partei gewinnt 58 % statt 48 %. Stärke gegen Menschen ist nicht
  gemessen.
- **Freies Spiel** mit vollen Regeln (Vorbehalt, Hochzeit angesagt/still, alle Soli, An- und Absagen bis schwarz,
  Punkteliste) und **Auswertung** eigener Partien (`trainer_core/Analysis`).
- **Hausregeln** wählbar: zweite Dulle sticht die erste, Schweine (offen oder verdeckt ausspielbar), Sonderpunkte.
- **Konventionen** der DDV-Zusammenstellung (V. 10/09/17) in den einfachen Bots; Lektionen P6 bis P8.
- **B7** „Lohnt ein Solo?“, **Wiederholung** fälliger Karteikasten-Einträge, **Fehlertraining** je Fehlerart.
- **Lernermodell**: eigene Fähigkeit je Lehrgang, Vergessen zwischen den Tagen, Ermüdung. Befund: Die Prüfung
  startete bei 9 von 10, verlangte aber 8 von 10; Lernende um 80 % kamen nie hinein. Behoben: Die Prüfung startet,
  sobald das Fenster die Bestehensgrenze der Prüfung erreicht. Mit Vergessen bleiben in der Simulation 5 von 40
  Lernenden in A4 hängen (alle Stiche ohne Seitenmarke) – Kandidat für eine Zwischenstufe nach der Spielprobe.
- **Titel**, Gewohnheiten der erfundenen Mitspieler, **Tageskurve** des Spiels des Tages in der Kladde,
  **Export/Import** des Fortschritts, **Querformat** (Tisch links, Eingabe rechts), **Gamepad** (Steam Deck),
  **Linux-Bau** (`tools/build_linux.sh`, WSL).
- Nicht gebaut: Englisch, Duell an einem Gerät (Renes Entscheid). Der Schalter für die Konventionen der Bots kam
  mit 1.5 (`docs/PLAN_1.5.md`, Phase D).
- **Vorgaben** (Renes Entscheid 21.11.2026): zweite Dulle sticht die erste und Schweine verdeckt ausspielbar sind
  Standard, neben „ohne Neunen“. Die Turnierregeln bleiben wählbar.
- **Spielstatistik** (1.1.2, auf Renes Frage): Jedes freie Spiel zählt dauerhaft je Regeleinstellung und
  Gegnerstärke (`trainer::rulesKey`, `ProgressT::m_gameStats`); Bildschirm aus der Kladde und nach jedem Spiel. Die
  Spiele in den Lektionen zählen nicht mit (dort werden oft nur Teile gespielt).
- **Version 1.2.0** (Renes Auftrag „alles einbauen“, 21.11.2026):
  - Hausregeln in den Lektionen: „Wer macht den Stich?“ (K1) nimmt den Gewinner aus dem Spiel selbst (Schweine);
    „Ist meine Karte die höchste?“ (K7) beachtet Schweine und die zweite Dulle.
  - `doko::Round` (raylib-frei, getestet): Geber, Vorbehalte nach TSR 4.1.5–4.1.7, Turnierrunde 24 Spiele (8.5.1)
    mit Pflichtsolo (8.6, 4.2.2 Solist spielt auf, 4.2.3 Vorführung, 4.2.5 derselbe Geber gibt noch einmal, 4.3.1
    Lustsolo erst nach dem Pflichtsolo), Zugliste für Zurücknehmen und Fortsetzen (Datei `freegame.txt` neben dem
    Fortschritt). Abweichung: Die stille Hochzeit ersetzt kein Pflichtsolo (wie 4.4.3 b für die angemeldete).
  - Fünf Gegnerstufen (`levelSamples` 0/0/8/30/80, Stufe 0 mit 25 % beliebiger Karte), Wertung nach Elo (K = 20,
    Stufen 800/1000/1150/1300/1400 als Startwerte). Statistikschlüssel jetzt mit `L<Stufe>`; alte Schlüssel
    „strong“/„simple“ werden als L3/L1 gelesen.
  - Tipp (`evaluateCards`, 40 Stichproben, Grund aus `trainer::tipFor`), Zurücknehmen, Zählfrage im freien Spiel
    (aus/ab und zu/oft), Zählkurve je Woche (`ProgressT::m_countDays`), Text-Export.
  - Rechenzeit: Der starke Bot misst seine Zeit je Stichprobe und nimmt auf langsamen Geräten weniger, damit ein Zug
    höchstens etwa 0,4 s dauert (mindestens 6 Stichproben).
  - Messlatte `tools/bot_bench`: feste Stellungen, in denen eine einfache Regel und eine tiefe Rechnung
    (300 Stichproben) mit mindestens einem halben Spielpunkt Abstand übereinstimmen. Stand 1.2.0, 25 je Art
    (schmieren/billig/holen/Partner lassen): Stufe 0 87 %, 1 95 %, 2 97 %, 3 99 %, 4 100 %.
- **Version 1.2.1 und 1.2.2** (Renes erste Spielprobe, 22.11.2026):
  - Einstufung: Die Grenze von 2 s je Kartenwert bleibt (Renes Entscheidung), aber die Frage sagt jetzt „So schnell
    wie möglich eintippen“, und wer alle Werte richtig, aber zu langsam hatte, bekommt das mit seiner Zeit gesagt.
    Der letzte Teil sagt vorher, was zu zählen ist („alle vier Stiche zusammen“), und zeigt keine Parteien mehr.
    Das Fenster wird beim Start auf die Bildschirmhöhe verkleinert. Im breiten Fenster (geteilte Ansicht, Schnitt bei
    y = 700) lag „Stich antippen zum Umdrehen“ auf der Schnittkante und wurde zerschnitten; jetzt darüber.
  - Hand im Spiel nach dem Spieltyp sortiert: Trümpfe zuerst (stärkster links, Schweine ganz vorn), dann Kreuz,
    Pik, Herz, Karo.
  - Auswertung: markiert schon ab 0,1 Spielpunkten (statt 0,3), aber nur, was eine zweite Rechnung mit 300
    Verteilungen bestätigt; Renes Wunsch: auch kleine, sichere Verluste zeigen. Nachgeprüft am Fall aus der
    Spielprobe (Pik-Zehn ausgespielt, ein Gegner hinter ihm schon frei in Pik): der kleine Trumpf lag mit 60, 300
    und 1000 Verteilungen und je drei Startwerten stets 0,2 bis 0,3 Spielpunkte vorn. Neuer Grund
    „Volle in eine Farbe ausgespielt, in der ein Gegner schon frei ist“. Die Zeile nennt, ob der Spieler
    ausgespielt hat oder auf welche Karten er gelegt hat.
  - Icon (selbst gezeichnet, `tools/make_icon.py`): Fenster, Windows-Programm, Android, Linux.
- **Version 1.2.3** (Renes Rückfrage zur Pik-Dame, 22.11.2026): Die Auswertung nennt Karten, die weniger als
  0,15 Spielpunkte hinter der besten liegen, als „fast so gut“ („Pik-Zehn statt Pik-Dame (fast so gut:
  Herz-Dame)“, `ReviewMoveT::m_alsoGood`). Grundlage: Die Nachprüfung mit 300 Verteilungen streut um etwa 0,06;
  im Fall aus der Spielprobe lag die Herz-Dame mit 3000 Verteilungen (vier Startwerte) stets 0,08 bis 0,10 hinter
  der Pik-Dame, die Pik-Zehn 0,28 bis 0,34.
- **Version 1.2.4** (Rene: Töne nervig): weichere Klänge (Glockenton mit langsamem Einsatz und abklingendem
  Ende statt gleichbleibender Töne; richtig G5–C6, falsch leise E4–C4; Karte als gedämpftes Wischen) und die
  Lautstärke in vier Stufen (aus, leise, mittel, laut; Vorgabe mittel). Der alte Schalter „Ton an/aus“ wird
  übernommen.
- **Version 1.3.0**, Teil „neue Lektionen“ (Renes Auftrag, 10.12.2026):
  - **K9 „Läuft die Farbe?“** (nach K7; aus „Fehl behandeln“, Abschnitt 10): eigenes Blatt, was von der Farbe
    gefallen ist und wer welche Farbe nicht mehr hat; Frage, wie wahrscheinlich die höchste eigene Karte einer
    Fehlfarbe durchgeht (unter 30, 30 bis 60, 60 bis 85, über 85 %). Stufen: erster Lauf mit Zählfrage, erster Lauf,
    später im Spiel ohne gezeigte Fehlfarben (erster oder zweiter Lauf), mit gezeigten Fehlfarben (Stellungen aus
    Bot-Spielen, bis Stich 5). Prüfung 8 von 10 auf der letzten Stufe. Wahrheit: `trainer::suitRunChance`, 4000
    gleichverteilte Verteilungen der unbekannten Karten passend zu den Fehlfarben (TSR 5.2.2); geprüft gegen
    `suitRunExact` und von Hand gezählte Werte (ohne Neunen erster Lauf: Ass allein 67,9 %, Ass und eine weitere
    49,3 %, drei Karten 24,6 %; mit Neunen 87,6 % und 79,4 %; zweiter Lauf mit Neunen, drei Karten draußen,
    24,4 %). Vereinfachung (in der Lektion genannt): Wer frei ist, sticht (TSR 5.2.3 erlaubt auch Abwerfen), wer
    höher hat, legt es; die gleiche Karte verliert gegen die vorgespielte (TSR 5.3.3). Nahe einer Grenze (±3 Punkte)
    zählen beide Bereiche. Befund: Eine gezeigte Fehlfarbe in einer anderen Farbe senkt die Chance meist leicht (die
    beiden anderen halten dann mehr von jener Farbe und haben weniger Platz für diese). Auf der letzten Stufe ist
    „unter 30 %“ ohne Neunen in etwa drei von vier Aufgaben richtig – so ist es im Spiel; nach der Spielprobe ansehen.
  - **B8 „Ansage-Trainer“** (nach B5): Blatt vor der ersten Karte, Antwort „Nichts“, „Re“/„Kontra“ (je nach
    Kreuz-Dame) oder dazu „keine 90“ (TSR 6.2.2, 6.3.2, 6.3.4: vor der ersten Karte ist alles rechtzeitig).
    Wahrheit: `doko::rollout` mit 400 Verteilungen; gefragt werden nur Blätter, deren beste Antwort 0,6 (Stufen 1
    und 2) bzw. 0,3 Spielpunkte (Stufe 3) vor der zweiten liegt; ein Vorblick mit 100 Verteilungen sortiert unklare
    Blätter aus (höchstens 12 Blätter, sonst das klarste). Etwa 0,08 s je Aufgabe am PC; auf dem Telefon nicht
    gemessen. Abweichung vom Auftrag: B8 steht im Lehrgang „Blatt“ (neben B4 und B5, die dieselbe Rechnung nutzen),
    nicht im Lehrgang „Karten“. Befund: Gegen die Bots ist „keine 90“ bei klaren Blättern fast nie die beste
    Antwort; die Aufgaben verteilen sich auf „Nichts“ und „Re/Kontra“.
  - Das Blatt in den Lektionen (Schritt „Dein Blatt“) ist wie im Spiel sortiert: Trümpfe zuerst.
- **Version 1.3.0 – Auswertung zum Durchgehen und Fehlerbild:**
  - Jeder markierte Zug der Auswertung lässt sich antippen: Tisch zu dem Moment (Stich bis dahin, Parteien wie
    damals bekannt, Hand sortiert, bessere Karten angehoben), die Stiche davor mit „Stich zurück/weiter“
    (`trainer::gameAt()`, `ReviewMoveT::m_card`). Im breiten Fenster geteilt wie der Spieltisch.
  - „Von hier neu spielen“: `doko::Round::practiceFrom()` kürzt die Züge vor der Karte und setzt `m_practice`
    (in freegame.txt gespeichert). Eine Übungsstellung zählt nirgends (`finish()` schreibt nichts auf die Liste,
    kein `countGame`, kein Turnierspiel, nicht ins Fehlerbild). Die laufende Runde liegt so lange in `FreeT::m_original`
    und in freegame-original.txt.
  - Fehlerbild in `ProgressT::m_profile` (je Grund Anzahl und Spielpunkte, „other“ ohne Grund),
    `m_profileGames`, `m_profilePending` (gezählte Spiele als Round-Text, höchstens 12). Nachgerechnet wird beim
    Öffnen der Auswertung oder, ohne die Ergebnisseite aufzuhalten, auf der Spielstatistik ein Spiel je Bild
    (60 Verteilungen wie die Auswertung). Die Statistik zeigt die drei teuersten Gründe mit je einem Rat.
  - Autoplay-Bildschirme `freestelle` und `freepractice` (der Spieler spielt dort wie Stufe 0, damit es etwas
    auszuwerten gibt).
- **Version 1.3.0 – Lehrgang Spielführung** (Renes Auftrag, 11.12.2026; aus Abschnitt 10): eigener Reiter
  „Spielführung“ (Buchstabe S), offen nach K7; S2 und S3 nach S1. Jede Sitzung beginnt mit dem Grundsatz der Stufe,
  auf der sie steht (`intro.S<n>.<Stufe>`). Prüfung je 8 von 10 auf der letzten Stufe. Aufgabentyp `CARD_PLAY`
  (`trainer_core/LessonsPlay.cpp`); die Karten zur Wahl sind die vorhandene Kartenwahl (Situation mit Karten), darüber
  zeigt `app/PlayView.cpp` die drei anderen Plätze (Partei, Ansage, gezeigte Fehlfarben, Karte im laufenden Stich,
  offene Hände oder die Karten, die noch draußen sind).
  - **S1 „Schmieren oder sparen“**: ein laufender Stich aus einem Bot-Spiel (ab Stich 2, mindestens drei Karten auf
    der Hand, alle Parteien für den Spieler erkennbar, keine Schweine), davor das eigene Blatt mit Augenstand.
    Gefragt: welche Karte zugeben (höchstens vier zur Wahl: die richtigen, die nächstbeste falsche, die falsche mit
    den meisten Augen, dann zufällig). Stufen: zuletzt legen mit Hinweis, wer vorn liegt; zuletzt legen ohne; es
    kommt noch jemand; gemischt. Wahrheit: `doko::evaluateCards` (Nutzen = Spielpunkte × 40 + Augen) mit 300
    Verteilungen, die letzten zwei Stiche je Verteilung exakt (der Bot nimmt drei; damit dauert eine Aufgabe am PC
    0,3 bis 0,5 s, mit zwei etwa 0,04 s). Gefragt wird nur, wenn die beste Karte 12 (Stufen 1 und 2) bzw. 10 (Stufen 3
    und 4) Nutzenpunkte vor der nächsten liegt (Karten bis 3 dahinter zählen mit, höchstens zwei richtige), nach
    einem Vorblick mit 40 Verteilungen, und nur, wenn einer der Grundsätze die Karte erklärt: schmieren, früh
    schmieren, sparen, eine Volle behalten, die ein hoher Trumpf ist, Lusche, Fuchs nicht hergeben, Fuchs
    heimbringen, knapp übernehmen, hoch übernehmen, Partnerstich sichern, Kreuz-Buben für Karlchen aufheben,
    Doppelkopf machen (TSR 7.2.3). Die Hälfte der Aufgaben hat den Partner vorn, „knapp übernehmen“ nur jedes zweite
    Mal (sonst wäre es fast immer die Antwort). Geprüft: Bei 12 Stellungen mit 10 Punkten Vorsprung lag die Karte bei
    einer zweiten Zählung mit anderen Verteilungen stets höchstens 3 hinter der besten. Etwa 0,04 s je Aufgabe am
    PC (selten bis 0,15 s).
  - **S2 „Endspiel“**: die letzten zwei, dann drei Stiche aus einem Bot-Spiel mit offenen Karten (der Spieler an
    beliebiger Stelle im Stich), zuletzt verdeckt: Der Spieler kommt zum drittletzten Stich heraus und sieht die
    Karten, die noch draußen sind, und die gezeigten Fehlfarben. Wahrheit: der exakte Löser des starken Bots, ergänzt
    um `doko::solveEndgameScore` (dieselbe Alpha-Beta-Suche; der Wert am Ende sind die Spielpunkte nach TSR 7.1 und
    7.2 mit An- und Absagen und den Sonderpunkten Doppelkopf, Fuchs, Karlchen nach 7.2.3, erst bei Gleichstand die
    Augen; das Verhalten des Bots ist unverändert). Offen ist richtig, was die meisten Spielpunkte bringt; gefragt nur,
    wo eine Karte weniger bringt. Verdeckt: Mittel über 60 Verteilungen der unbekannten Karten (passend zu den
    Fehlfarben und den gezeigten Parteien), je exakt gelöst, auf allen Kernen; richtig alles bis 0,1 unter dem
    Besten, gefragt ab 0,4 Spielpunkten Vorsprung. Die Auflösung spielt die beste und die nächstbeste Karte
    bestmöglich zu Ende und nennt, worum es ging (Karlchen, Doppelkopf, Fuchs oder eine Grenze). Offen unter 0,01 s,
    verdeckt etwa 0,05 s je Aufgabe am PC.
  - **S3 „Solo oder nicht?“**: Blatt vor dem Spiel, der Spieler spielt auf (beim Lustsolo der linke Nachbar des
    Gebers, TSR 4.3.1; der Solist schreibt dreifach, 7.2.4). Antwort: kein Solo, Damen-, Buben-, Farbsolo (das beste
    der vier) oder Fleischloser (TSR 2.3.5 bis 2.3.7). Wahrheit wie `doko::bestSolo`: `doko::rollout` (Normalspiel)
    gegen `doko::rolloutSolo` je Art mit 120 Verteilungen (dieselben für alle Soli; Soli mit weniger als halb
    Trümpfen bzw. Assen und Zehnen werden wie dort nicht gespielt). Gefragt ab 1,0 (Stufen 1 und 2) bzw. 0,6
    Spielpunkten Vorsprung. Vorher wird gelost, ob „kein Solo“ (40 %) oder ein Solo richtig sein soll; Solo-Blätter
    werden gebaut (sieben bis neun Trümpfe einer Art bzw. vier bis sechs Asse, der Rest zufällig), weil zufällige
    Blätter fast nie eins sind. Etwa 0,05 s je Aufgabe am PC (die Arten parallel), selten bis 0,3 s.
  - Abweichungen: Die Solo-Antwort fasst die vier Farbsoli zusammen (die Auflösung nennt die Farbe). In S1 und S2
    sind Schweine ausgenommen, in S2 sind die Parteien immer gezeigt. Alle Schwellen sind Startwerte; auf dem Telefon
    nicht gemessen. Befunde aus den Probeläufen: In S1 ist „Fuchs nicht hergeben“ häufig; Stellungen, in denen der Bot
    den Fuchs freiwillig abgibt (weil er ohnehin verloren ist), werden nicht gefragt. In S3 sind Buben-, Damensolo und
    Fleischloser als Antwort selten (gegen die Bots bringt meist das Farbsolo mehr).
- **Version 1.3.0 – Spielführung S4 und S5, Abzeichen** (Renes Auftrag, 11.12.2026):
  - Gemeinsamer Ablauf für S1, S4, S5 (`findChoice` in `LessonsPlay.cpp`): Bot-Spiele, ein Moment je Spiel, Vorblick
    mit 40 Verteilungen, volle Zählung mit `doko::evaluateCards` (300 Verteilungen, letzte zwei Stiche exakt; mit
    mehr als fünf Karten zur Wahl weniger, mindestens 180, beim Vorblick 24 – der Vergleich ist gepaart). Gefragt nur,
    was ein Grundsatz erklärt, mit 10 Nutzenpunkten Vorsprung (S1 weiter 12/10); findet sich in 40 Spielen nichts
    so Klares, gilt die klarste erklärte Stellung mit mindestens 3 Punkten Vorsprung (Startwerte).
  - **S4 „Was spiele ich aus?“** (nach S1): Normalspiel, der Spieler kommt heraus (Stufen: Stich 2 bis 4, ab Stich 4,
    gemischt; mindestens drei verschiedene Karten, Parteien erkennbar, keine Schweine). Grundsätze: Fehl-Ass im
    ersten oder zweiten Lauf, nur wenn `doko::runChance` mindestens 50 % gibt (Zahl in der Auflösung); Trumpf statt
    Fehl; kleiner Trumpf statt hohem; Trumpf, aber nicht den Fuchs; kleine Karte in die Farbe, die der Partner nicht
    mehr hat (er sticht); keine Volle in eine Farbe, die ein Gegner nicht mehr hat (TSR 5.2.2, 5.2.3). „Trumpf statt
    Fehl“ nur jedes zweite Mal.
  - **S5 „Gegen das Solo“** (nach S3): Solo eines Bots (Kreuz-, Herz-, Karo-, Damen-, Bubensolo wie im Turnierabend),
    der Spieler gegen den Solisten. Stufen: zulegen, herauskommen, gemischt. Grundsätze: herauskommen mit Fehl statt
    Trumpf, Ass solange der Solist die Farbe hat, kleine Karte in eine Farbe, die er nicht mehr hat (er muss
    stechen); zulegen: schmieren, wenn ein Mitspieler vorn liegt und der Solist schon gelegt hat, keine Volle, wenn
    er noch kommt, Stich des Solisten übernehmen, sonst Lusche. „Ass“ nur jedes zweite Mal. Ein Solist mit beiden
    Kreuz-Damen wird von `replayPrefix` als Hochzeit nachgespielt; solche Spiele bleiben draußen. Der Platz des
    Solisten heißt in der Tischansicht „Solist“; der Stichvorrang richtet sich nach der Spielart.
  - Zeiten am PC je Aufgabe: S4 etwa 0,07 s (höchstens 0,25 s), S5 etwa 0,14 s (selten 0,5 bis 0,7 s).
  - Reiter heißt jetzt „Spiel“ (Lektionstitel unverändert); Kladde mit Zeile „Spiel“; Abzeichen „Spielführer“ für
    alle S-Lektionen (Emblem: ein Stich aus vier Karten).
  - Abweichung: Das Blatt im Schritt „Dein Blatt“ ist auch bei S5 nach dem Normalspiel sortiert (die Sortierung
    liegt in `Table.cpp`); die Karten zur Wahl sind nach der Spielart sortiert.
- **Version 1.3.0 – B9 „Ansagen im Spiel“ und S6 „Abwerfen“** (Renes Auftrag, 11.12.2026):
  - **B9** (Lehrgang Blatt, nach B8): Normalspiel aus einem Bot-Spiel nach einem Stich (Stufe 1), dann nach einem bis
    drei Stichen; die Stiche zum Durchtippen (Parteien nicht gezeigt, nur was die Stiche verraten), dann das eigene
    Blatt mit Augenstand und den bisherigen An- und Absagen. Antworten: nichts, Re/Kontra, keine 90, keine 60 – nur
    was nach TSR 6.2.2 (Re/Kontra mit mindestens 11 Karten, ohne Neunen 9), 6.3.2 (Absage nur nach eigener Ansage;
    eine Absage schließt sie nach 6.4.3 mit ein), 6.3.4 (keine 90 mit 10, keine 60 mit 9 Karten, ohne Neunen 8 und 7)
    und 6.4.4 (Erwiderung eine Karte später) noch erlaubt ist (`Game::mayCall`) und über dem liegt, was die eigene
    Partei schon gesagt hat. Gefragt wird zwischen zwei Stichen (6.4.1: An- und Absagen auch, wenn man nicht am Zug
    ist). Wahrheit: neu `doko::rolloutCalls` (wie `rollout`, aber für beliebige Stufen; die unbekannten Karten passend
    zu allem Bekannten verteilt, je Stufe dieselben Bot-Entscheidungen) mit 300 Verteilungen, Vorblick 80; gefragt ab
    0,6 (Stufen 1 und 2) bzw. 0,4 Spielpunkten Vorsprung, Antworten bis 0,1 unter der besten zählen mit. Die Hälfte der
    Aufgaben sucht eine Stellung, in der eine Ansage am besten ist. Etwa 0,14 s je Aufgabe am PC (höchstens 0,4 s).
    Befund: „keine 60“ ist fast nie richtig, „keine 90“ selten; meist geht es um nichts oder Re/Kontra.
  - **S6** (nach S4): Normalspiel, der Spieler kann die angespielte Farbe (oder Trumpf) nicht bedienen (TSR 5.2.3),
    hat drei bis sechs verschiedene Karten, davon mindestens zwei Fehlkarten. Stufen: zuletzt legen, es kommt noch
    jemand, gemischt. Grundsätze: schmieren (Partner vorn), früh schmieren, nicht stechen, wo der Stich dem Partner
    schon gehört (nur jedes zweite Mal, sonst zu häufig), nicht stechen gegen die Gegner, frei machen (letzte Karte
    einer Farbe, die höchstens einmal gelaufen ist), Ass behalten, Lusche statt Volle. Ist die beste Karte ein Trumpf,
    wird nicht gefragt (das ist S1). Wahrheit wie S1 (`findChoice`). Etwa 0,07 s je Aufgabe am PC (höchstens 0,2 s).
  - Gemeinsamer Ablauf: höchstens 60 Spiele für eine klare Stellung, dann höchstens 40 weitere für eine, die ein
    Grundsatz erklärt (Rechenzeit; vorher 80 und 160). In etwa einer von acht S6-Aufgaben bleibt es bei einer
    Stellung ohne Grundsatz („Am meisten bringt hier …“).
  - Tischansicht: lange Zeilen (Partei, Ansage, fehlende Farben) werden kleiner geschrieben statt überzulaufen.
- **Freies Spiel – Tisch und Ergebnis** (Renes Auftrag, 11.12.2026; nur fürs Auge, ohne Zeitdruck):
  - Geben: Rückseiten fliegen in zwölf Päckchen (drei Runden zu vier, ab dem linken Nachbarn des Gebers) vom Geber zu
    den Plätzen, dann fächert das eigene Blatt auf und dreht sich Karte für Karte um (zusammen etwa 1,6 s; ein Tippen
    beendet es; im Autoplay sofort, außer mit `--screen freedeal`, dem Bildschirm für Fotos von Geben, Vorbehalt und
    Ergebnis: dort wartet der Autoplay nach Geben und Ergebnis je 3 s).
  - Vorbehalt: oben die drei Gegner als Medaillons mit Spielweise, Geber, Listenstand und offenem Pflichtsolo, darunter
    das Blatt und die Zählfrage; unter der Teilung (y 700) die Tafel „Vorbehalt“ mit Gesund, Hochzeit und den Soli.
  - Ergebnis: Augenbalken Re gegen Kontra mit 120/121 und den Linien 90, 60, 30 je Seite (füllt sich in 0,8 s), die
    Stiche; die Wertung als Zeilen (gleiche Posten zusammengefasst, Partei als Marke, Spielwert, beim Solo der Hinweis
    „dreifach“); unter der Teilung die Spielpunkte je Spieler mit Medaillon, Partei und Listenstand (die Punkteliste,
    im Turnier mit (P)). Alle Schaltflächen wie vorher.
  - Sonderpunkte im Stich (TSR 7.2.3): Liegt der Stich ganz, erscheint „Doppelkopf!“ in der Tischmitte, „Fuchs!“ und
    „Karlchen!“ (letzter Stich) am unteren Rand der Karte. Ein gefangener Fuchs wird nur gezeigt, wenn der Spieler die
    Parteien beider Seiten schon kennt, damit das Zeichen nichts verrät. Gewinnt die eigene, als solche bekannte
    Partei einen davon, klingt ein leiser Dreiklang.
  - Töne (synthetisch, mit Lautstärke und `--mute`): Rascheln beim Geben im Takt der Päckchen, ein dunkles Wischen,
    wenn ein Stich zum Gewinner gleitet, der Dreiklang.
- **Tipp mit Begründung und Bilanz gegen die Figuren** (Renes Auftrag, 11.12.2026):
  - Die Grundsätze von S1, S4, S5 und S6 liegen jetzt in `trainer_core/Explain.cpp` (`smearPrinciple`,
    `leadPrinciple`, `discardPrinciple`, `soloPrinciple`, je mit den Parteien als Eingabe); die Lektionen geben die
    wahren Parteien und stellen dieselben Aufgaben wie vorher (`task_dump` für S1, S4, S5, S6 bis auf die Zeiten
    gleich). `trainer::explainChoice` erklärt mit ihnen den Tipp im freien Spiel, aus den 40 Verteilungen, die der Tipp
    schon rechnet, nur mit den Parteien, die der Spieler kennt (`PartyView`). Ein Grundsatz wird nur genannt, wenn die
    beste Karte mindestens 8 Nutzenpunkte vor der nächsten deutlich schlechteren liegt und alle gleich guten Karten
    denselben Grund haben; Sonderpunkte nur im Normalspiel. Sonst „Bringt hier im Schnitt am meisten.“, bei einer
    Karte „Die einzige Karte …“, bei lauter gleichen „Hier ist es fast gleich …“. Darunter der Vorsprung vor der
    zweitbesten Karte in Spielpunkten (ab 0,05). Das alte `tipFor` entfällt. Befund aus 210 Tipps im Autoplay (152 mit
    echter Wahl): etwa ein Viertel bekommt einen Grundsatz, am häufigsten „knapp übernehmen“; die übrigen meist, weil
    die Parteien noch offen sind oder die Karten nah beieinander liegen (Schwellen sind Startwerte).
  - `--screen freetip`: der Autoplay fragt bei jeder eigenen Karte nach dem Tipp, lässt ihn 1,5 s stehen und
    schreibt ihn mit Stich, Blatt, bekannten Parteien und Werten auf die Konsole.
  - Bilanz gegen die Figuren: `ProgressT::m_characters` (Schlüssel `characters` in der Fortschrittsdatei, alte Dateien
    laden ohne), gezählt in `countCharacters` zusammen mit `countGame` (nur gezählte freie Spiele, keine
    Übungsstellungen). Auf der Spielstatistik eine Tafel mit Medaillon, Spielen, zusammen gewonnen, gegen
    gewonnen : verloren und den eigenen Spielpunkten, so viele Zeilen wie Platz lassen.
  - Nebenbei: eine hochgestellte Karte im Blatt bleibt im geteilten Querformat unter der Teilung.
- **Freies Spiel – Sprechblasen, Spickzettel, Kartenrücken** (Renes Auftrag, 11.12.2026):
  - Sprechblasen: Sagt jemand Re, Kontra, keine 90/60/30 oder schwarz an (TSR 6), erscheint an seinem Medaillon (beim
    Spieler über „Du“) eine kleine Blase mit dem Wort, bleibt 1,6 s und verblasst. Ebenso zu Spielbeginn für ein Solo
    (die Art) und eine angesagte Hochzeit, und für Schweine: offen angesagt zu Beginn, verdeckt beim ersten gespielten
    Karo-Ass. Die stille Hochzeit sagt nichts. Ein fortgesetztes Spiel und eine Übungsstellung beginnen ohne Blase;
    nach „Zurücknehmen“ wird nichts wiederholt. Zwei Blasen am selben Platz kommen nacheinander. Dazu ein leiser
    Doppelton (A4, D5; synthetisch, mit Lautstärke und `--mute`). Die Blasen halten das Spiel nicht auf und liegen
    ganz über der Teilung (y 700). Die Zeile mit den Ansagen bleibt.
  - Spickzettel (Zählhilfe, aus als Vorgabe): Schalter in den Einstellungen („Ton und Anzeige“) und am Tisch rechts
    unter dem Blatt; Wahl `free.crib`. Ein Zettel unter den Schaltflächen (y 1172 bis 1274, im Querformat rechts) mit
    drei Zeilen: die hohen Trümpfe, die noch draußen sind (alles über den Buben einzeln, die Buben zusammen, darunter
    nur das Trumpf-Ass, im Normalspiel der Fuchs; im Bubensolo die Buben einzeln; Schweine vorn, sobald sie gelten –
    vorher nur für den, der sie selbst hält); Trümpfe draußen, gespielt, im eigenen Blatt und wer keinen mehr hat;
    je Fehlfarbe die Karten draußen und die Plätze, die nicht bedient haben (TSR 5.2.2, 5.2.3), als kleine
    Medaillons. Was nicht mehr draußen ist, ist blass. Gerechnet in `trainer::cribSheet` (`trainer_core/Crib`) nur aus
    den gespielten Karten und dem eigenen Blatt, mit `doko::trumpOrder`, `followGroup` und `groupSize` der Spielart
    (mit und ohne Neunen, alle Soli); Test gegen die verdeckten Blätter in `tests/test_crib.cpp`. Während der
    Zählfrage ist der Zettel verdeckt.
  - Ehrliche Statistik: Ein Spiel, in dem der Zettel offen war, zählt wie jedes andere, wird aber gezählt
    (`GameStatsT::m_crib`, dreizehnter Wert in `gameStats`; alte Dateien laden ohne) und steht in der Spielstatistik
    als „mit Spickzettel n“ neben Tipps und zurückgenommenen Karten. Die Marke liegt mit dem Startwert des Spiels in
    der Wahl `free.cribGame`, übersteht also einen Neustart. Übungsstellungen werden nicht markiert.
  - Kartenrücken: zwei eigene, beim Start im Code gezeichnete Rücken („Grün mit Rauten“, „Nachtblau mit Sternen“),
    ohne Freischaltung wählbar; `back.png` bleibt die Vorgabe, der rote Rücken bleibt an zehn Lektionen gebunden.
  - `--screen freeaids`: der Autoplay mit offenem Spickzettel; er wartet, solange eine Blase steht, sagt als Spieler
    bei seiner ersten Karte einmal an und schreibt jede Blase mit ihrer Zeit auf die Konsole (für Fotos).
  - Abweichungen: Die Marke fürs Spickzettel-Spiel liegt in den Wahlen des Fortschritts statt in `doko::Round`
    (doko_core blieb unverändert). Der Schalter am Tisch steht neben „Du bist dran“, nicht in der Kopfzeile. Mit einem
    Tipp und Schrift über 100 % kann die letzte Tippzeile den Zettel berühren (nicht geprüft).
- **Version 1.3.0 – S7 „Hochzeit“ und „Blatt eingeben“** (Renes Auftrag, 11.12.2026):
  - **S7** (Lehrgang Spiel, nach S4), vier Stufen, Prüfung auf der gemischten:
    (a) beide Kreuz-Damen (TSR 4.4.1): Hochzeit ansagen (4.4.2, 4.4.3), stille Hochzeit (4.4.5, gewertet wie ein Solo,
    7.2.4) oder ein Solo (Herauskommen wie beim Lustsolo nach 4.3.1: der linke Nachbar des Gebers, hier zufällig).
    Die App kann alle drei (`ContractE::WEDDING`, `SILENT_WEDDING`, Soli im freien Spiel). Wahrheit: neu
    `trainer::rolloutWedding` (die übrigen Karten zufällig, die Bots spielen) und `doko::rolloutSolo` für jedes Solo
    mit Chance (wie `bestSolo`), 160 Verteilungen je Möglichkeit, dieselben für alle, parallel; gefragt ab 1,0
    Spielpunkten Vorsprung, bis 0,2 dahinter zählt mit. Die Hälfte der Blätter mit mindestens sieben Trümpfen, sonst ist
    die Hochzeit fast immer richtig.
    (c) als Hochzeiter zum ersten Stich heraus: Fehl statt Trumpf, am besten ein Ass. (b) als möglicher Partner im
    Klärungsstich (Stiche 1 bis 3, solange die Hochzeit offen ist): übernehmen oder nicht. Wahrheit für (b) und (c):
    `doko::evaluateCards` über `findChoice` (Spiele mit Hochzeit, die Bots spielen bis zum Moment), Vorsprung 10
    Nutzenpunkte; weil hier ein ganzes Blatt beurteilt wird, nur 12 (statt 40) Spiele für eine klare Stellung. Die
    Tischansicht nennt den Hochzeiter, die anderen „offen“.
    Befunde: Gegen die Bots ist im Klärungsstich das Übernehmen fast immer richtig – in rund 40 Aufgaben kam „nicht
    übernehmen“ kein einziges Mal klar heraus; die Stufe übt damit vor allem, womit man übernimmt. Die stille Hochzeit
    war in den Probeläufen nie die beste Wahl (nur mit sehr starken Blättern nahe am Karo-Solo).
  - **Blatt eingeben** (`app/HandEntry.cpp`, erreichbar im Abendprotokoll): alle Karten des Decks in der Reihenfolge
    eines Blatts, je Tipp eine Karte mehr (bis zwei, der dritte Tipp nimmt sie heraus), wer herauskommt, „Auswerten“.
    Ergebnis aus neu `trainer::adviseHand` (`trainer_core/HandAdvice`): Trümpfe, hohe Trümpfe, Fehl-Asse, fehlende
    Farben; nichts / Re-Kontra / keine 90 aus `doko::rollout` (mit beiden Kreuz-Damen Hochzeit und stille Hochzeit);
    das beste Solo mit Chance aus `doko::rolloutSolo`; je 300 Verteilungen. Urteile: Ansage nur, wenn sie mehr als
    0,25 Spielpunkte bringt; Solo, wenn es mehr als 0,5 über dem Besten ohne Solo liegt (Startwerte). Gerechnet wird
    auf einem eigenen Faden (`std::async`), der Bildschirm bleibt bedienbar; geteilt bei y = 700 wie der Spieltisch.
  - `findChoice` nimmt jetzt eine Quelle für die Spiele (fertige Bot-Spiele oder ein frischer Spielbeginn) und eine
    Zahl der Spiele.
  - Zeiten: In dieser Sitzung lief der Rechner voll (andere Bauläufe), alle Messungen sind dadurch etwa drei- bis
    viermal zu hoch (S1 statt 0,04 s um 0,17 s). S7 (a) dann etwa 0,03 bis 0,7 s, (b) und (c) 0,1 bis 2 s je Aufgabe:
    (b) und (c) sind die teuersten Aufgaben des Lehrgangs; auf dem Telefon ansehen.
- **Auswertung mit Begründung und „Meine Fehler“** (Renes Auftrag, 11.12.2026):
  - Auswertung: `trainer::explainMistake` (Explain.cpp) erklärt die beste Karte gegen die gespielte, mit denselben
    Grundsätzen wie der Tipp (`principleFor`, gemeinsam mit `explainChoice`), aus den 300 Verteilungen der
    Nachprüfung und nur mit den Parteien, die der Spieler kannte. Anders als beim Tipp ist die Vergleichskarte die
    gespielte, und es gibt keine zweite Schwelle: Die Karte ist schon als teuer nachgeprüft. Ein Grundsatz wird nur
    genannt, wenn er die beiden Karten wirklich trennt (schmieren nur gegen eine Karte unter 10 Augen, sparen und
    Lusche nur gegen eine Volle, Karlchen nur gegen den Kreuz-Buben) und alle gleich guten Karten denselben Grund
    haben. `ReviewMoveT::m_why` trägt die Erklärung; Liste und Stelle zeigen die Zeile (Texte `tip.why.*`), sonst den
    alten Grund aus dem Stichverlauf.
  - Fehlerbild: `trainer::profileCategory` ordnet jeden Grundsatz einer Gruppe zu. Die alten Schlüssel bleiben
    (`review.fox`, `review.no_smear`, `review.gift`, `review.over_partner`, `review.void_lead`, `review.left_trick`,
    `other`), neu sind `review.high_trump`, `review.take`, `review.special`, `review.ace`, `review.lead`,
    `review.discard`, je mit Text und Rat. Gespeicherte Fehlerbilder laden unverändert. Ohne Grundsatz gilt wie
    bisher `reasonFor`.
  - „Meine Fehler“ (`trainer_core/Mistakes.h/.cpp`): `storeMistakes` legt aus der Auswertung eines gezählten freien
    Spiels die Karten ab 0,25 Spielpunkten Verlust ab (Startwert; höchstens 3 je Spiel, die teuersten; keine Stelle
    doppelt; die neuesten 30), als Rundentext (`doko::Round::save()`) mit Zugnummer, gespielter Karte, den guten
    Karten (beste und alle unter `SameValue` dahinter) und dem Grundsatz. `ProgressT::m_mistakes`, Schlüssel
    `mistakes` in der Fortschrittsdatei; alte Dateien laden ohne. Abgelegt wird dort, wo das Spiel ins Fehlerbild
    geht (Auswertung geöffnet oder Spielstatistik).
  - Aufgabe (`mistakeTask`): Aufgabentyp CARD_PLAY mit der Tischansicht der Spielführung, Lektion „mine“. Die
    Parteien nur, soweit `PartyView` sie kennt (`m_parties` −1: „noch offen“ in der Tischansicht). Bis zu vier
    Karten: die guten (höchstens drei), die damals gespielte, der Rest zufällig. Richtig: jede gute Karte. Die guten
    Karten kommen aus der Ablage, es wird nichts neu gerechnet.
  - Wiederkehr: nicht über `Course::review` (dessen Schlüssel erzeugen neue Aufgaben, die Stellen hier sind
    endlich), sondern einfach: fällig ist, was heute noch nicht richtig war; zuerst, was am längsten nicht gefragt
    wurde; höchstens 5 je Sitzung; zweimal an verschiedenen Tagen richtig, dann fällt die Stelle weg. Falsch ändert
    nichts. Kein Lehrgangsfortschritt, keine Fehlerzählung.
  - Startseite: die zweite Reihe hat jetzt drei Schaltflächen (Wiederholen, Training, Meine Fehler); lange
    Beschriftungen werden kleiner geschrieben, „Kein Fehlertraining fällig“ heißt „Kein Training fällig“.
    `--lesson mine` startet die Sitzung für Fotos.
  - Nebenbei: `tableView` und `sortForShow` aus `LessonsPlay.cpp` sind jetzt in `Generators.h` erklärt.
- **Gamepad-Steuerung für das Steam Deck** (Renes Auftrag, 11.12.2026):
  - Fokus: Jede Fläche, die `Ui::tapped()` (und damit `Ui::button()`) bekommt, ist ein Ziel des Pads. Die reine
    Logik liegt ohne raylib in `app/Focus.h/.cpp` (`nextFocus`, `nextCard`, `nearestFocus`) und ist in
    `tests/test_focus.cpp` getestet: Ziele in Fahrtrichtung, die mit dem Start in einer Linie liegen, kommen zuerst,
    dann das nächste; hoch und runter springen nicht weiter als 300 Einheiten zur Seite. In der geteilten Ansicht wird
    in der Lage gerechnet, die der Spieler sieht (der untere Teil rechts neben dem oberen).
  - Der Fokus merkt sich seinen Platz in der Liste der Ziele (eine gerollte Liste, wandernde Karten); ändert sich die
    Zahl der Ziele, sucht er das nächstgelegene. Zu Beginn: die erste spielbare Karte, sonst oben links.
  - Arten (`TargetE`): Knopf (goldener Ring, in der geteilten Ansicht auf seine Hälfte beschnitten), Karte der Hand
    (die Hand zeichnet den Cursor selbst: etwas angehoben, goldener Rand), verdeckt (eine aus der Liste gerollte
    Lektion: nur das Pad kommt hin, die Liste rollt sie dann ins Bild), keine (nicht spielbare Karten, nur Zeiger).
  - Hand (`drawHand`, neuer Parameter `pick`): Ziele sind die erlaubten Karten, im Merkmodus alle, in der
    Auswertung keine. Links und rechts bleiben in der Hand, hoch und runter verlassen sie; L1 und R1 gehen von
    überall in die Hand und an ihr entlang.
  - Tasten: Steuerkreuz und linker Stick (Wiederholung alle 0,22 s), A tippt, B zurück, Start zur Startseite. Der
    erste Druck zeigt den Fokus nur; Maus, Rad und Touch blenden ihn aus. Eine Einstellung dafür war nicht nötig.
  - Für Bilder: `--pad` mit Schritten (u, d, l, r, Schultertasten als < und >, a), die kurz vor dem letzten Bild
    enden; `--screen holdask`, `holdplay` und `holdhome` halten die Autoplay an einer Frage, an der eigenen Karte und
    auf der Startseite.
  - 1280 × 800 (Steam Deck): Startseite, Lektion mit Zahlenfeld, Lektion mit eigenem Spiel, freies Spiel mit
    Vorbehalt, Tisch und Tipp, Auswertung (Liste und Stelle), Kladde, Einstellungen und Blatt eingeben angesehen;
    nichts abgeschnitten oder überlappend. Die Hochformat-Seiten erscheinen dort verkleinert (Faktor 0,625), die
    Schrift ist klein, aber lesbar; auf dem Deck prüfen.
- **Version 1.3.0 – Spielstärke, gemessen in der Arena** (Renes Auftrag, 10./11.12.2026):
  - `tools/arena.cpp`: Duplikat-Spiel; A und B nacheinander auf demselben Platz derselben Verteilung, die übrigen
    Plätze mit einem festen Feld (hier Stufe 1). Ergebnis in Spielpunkten je Spiel mit 95-%-Spanne. Optionen des
    starken Bots hinter Schrägstrichen (Lesen, alte feste Regeln, exakte Stiche, Stichproben, Ansage-Verschiebung,
    Solo-Schwelle, Ansagen lesen). Läuft mit niedriger Priorität.
  - Ergebnisse (je 1000 Verteilungen, Feld Stufe 1):
    | Vergleich | Spielpunkte je Spiel | Folge |
    |---|---|---|
    | Spiel lesen (Faktor 0,5) gegen nicht lesen | +0,13 (±0,06) | an für die starken Stufen und den Tipp (`ReadMiss`) |
    | Lesen ohne die alten festen Regeln | +0,14 (±0,06) | alte Regeln bleiben (unter lauter starken Bots −0,16 ±0,09) |
    | neue Ass-Regel im Modell aus | −0,03 (±0,06) | bleibt an |
    | starke Ansagen gegen einfache | +0,16 (±0,04) | bleiben |
    | Ansageschwellen −0,15 / +0,15 / −0,30 gegen −0,15 | +0,03 / −0,02 / +0,01 (je ±0,02) | Schwellen um 0,15 gesenkt |
    | Solo-Schwelle 0,2 bzw. 0,8 gegen 0,5 | je −0,01 (±0,02) | bleibt 0,5 |
    | Ansagen der anderen lesen | +0,02 (±0,03) | aus (Option `m_callMiss`) |
    | 60 statt 30 Stichproben | +0,12 (±0,07) | Stufe 3: 60, Stufe 4: 150; das Zeitbudget des Geräts deckelt |
    | vier statt drei exakte Endstiche | abgebrochen | mehr als sechsmal so langsam; bleibt bei drei |
  - Mehrkern: die Welten in festen Paketen auf bis zu acht Fäden, je Welt ein eigener Startwert (gleiches Ergebnis
    unabhängig von der Zahl der Fäden). Auf dem Telefon nicht gemessen.
  - Gegner mit Charakter: acht erfundene Figuren (Greta, Anton, Ilse, Bruno, Frieda, Konrad, Wilma, Henning) mit
    Verschiebungen für Ansagen und Soli und Vorliebe fürs Trumpfziehen; die Stufe bestimmt die Stärke.
  - Anfängerstufe: statt einer Zufallskarte in einem von vier Fällen ein typischer Anfängerfehler (höchster Trumpf,
    wo ein kleiner reicht; Volle verschenkt; blanke Zehn ausgespielt); in der Arena −0,07 (±0,04) gegen vorher.
- **Version 1.3.0 – Musik und Stimmen einbinden** (Renes Auftrag, 11.12.2026; Dateien und Herkunft: `docs/AUDIO.md`):
  - `src/app/Audio.h/.cpp`: Musik als Streams (`LoadMusicStream`; ogg lädt raylib als Ganzes aus dem Speicher, daher
    geht es auch aus den APK-Assets, `tools/android_apk.py` packt `assets/` ganz). Stücke: Startseite, Kladde und alles
    andere → `menu`; Lektionen und Proben → `lesson`; freies Spiel → `table` und `table_2` im Wechsel je Spiel. Die
    Aufnahme `_t1`/`_t2` wird bei jedem Wechsel zufällig gewählt. Überblendung 1 s (höchstens zwei Ströme zugleich),
    Schleife. Win-Stinger beim Ergebnis eines gewonnenen freien Spiels, Turnier-Stinger statt dessen am Ende einer
    Turnierliste; die Schleife wird währenddessen auf 20 % gesenkt (Stimmen: 55 %).
  - Stimmen: je Figur und Zeile eine Datei, erst beim ersten Bedarf geladen und gehalten. Die Sprechblase eines Gegners
    spielt seine Zeile (Re, Kontra, keine 90/60/30, schwarz, Hochzeit, Solo, Schweine); die eigene Blase und
    ausgeschaltete Stimmen behalten den synthetischen Zweiklang. Nie zwei Stimmen zugleich: ist eine noch zu hören,
    entfällt die neue. Nach etwa jedem dritten freien Spiel sagt ein Gegner (nie derselbe Platz zweimal hintereinander)
    `cheer`, wenn seine Seite gewann, sonst `grumble`, nach dem Stinger.
  - Lautstärken: Klänge (`volume`, wie bisher), Musik (`music`, 0 bis 3, Vorgabe 1 = leise), Stimmen (`voices`, 0/1,
    Vorgabe 1). Die Klänge laufen jetzt über `SetSoundVolume` statt über die Hauptlautstärke. Verstärkung der Musik 0,18 /
    0,32 / 0,5, der Stimmen 0,5; die Musik bleibt damit unter den Klängen. Geht das Fenster in den Hintergrund (Android),
    wird die Musik angehalten. `--mute` öffnet kein Gerät; die Entscheidungen laufen trotzdem und stehen im
    Autoplay (`--autoplay`) als Zeilen `audio: ...` auf stderr.
  - Einstellungen: Zeilen Klänge, Musik, Stimmen; damit alles auf die Seite passt, sind die Zeilen dort 48 statt 56 hoch.
  - Offen: Pegelverhältnis von Musik, Klängen und Stimmen nach Gehör; nach einer Spielprobe anpassen.
  - Messlatte `tools/bot_bench` mit Stand 1.3.0 (25 je Art, dieselben Stellungen wie bei 1.2.0): Stufe 0 89 %,
    1 97 %, 2 96 %, 3 98 %, 4 99 % (1.2.0: 87, 95, 97, 99, 100). Eine Stellung je Art ist 4 Punkte; die starken
    Stufen weichen jetzt je einmal von der einfachen Regel ab, weil sie die Karten der anderen lesen – kein Rückgang,
    der auf einen Fehler deutet. Zeit je Karte am PC: Stufe 3 31 ms, Stufe 4 68 ms.
  - „Blatt eingeben“ rechnet auf einem losgelösten Faden (`std::packaged_task`): Umschalten der Neunen oder Beenden
    während der Rechnung hält den Bildschirm nicht mehr an.
- **Titelbild und Startbildschirm** (Renes Auftrag, 11.12.2026):
  - Bild lokal mit FLUX.2-dev gemalt (`tools/make_title.py`: Prompt, Seeds 1 bis 8 mit 1920 x 1088, gewählt Seed 7; Rohbild
    `tools/title/title_raw.jpg`). Daraus der Zusammenbau: Logo „DokoCount“ in Barlow (OFL), GitHub-Vorschau
    `art/github/social.png` (1280 x 640), itch-Titelbild `art/itch/cover.png` (630 x 500) und die Bilder der App in
    `assets/title/` (JPG 1080 x 1050 und Logo, zusammen 300 KB). Die Steam-Bilder (Kapsel, breit, Hero, Logo, Icon)
    kommen aus der gemeinsamen Pipeline `G:\Tools\Games\_SteamArt` (Eintrag `DokoCount`, Ausgabe dort in `DokoCount/`).
  - Neuer Bildschirm `ScreenE::TITLE` vor Startseite und Willkommen (`App::title`): das Bild oben (die linke Hälfte im
    geteilten Querformat), darunter Logo, „Doppelkopf zählen lernen“ und „Antippen zum Starten“. Tipp, Klick, Enter,
    Leertaste oder A geht weiter (neue Spieler dann zum Willkommen); keine Wartezeit, keine eigene Musik. Im Autoplay
    übersprungen; `--screen title` zeigt ihn. Abweichung vom Auftrag: ein Bild für beide Lagen statt zweier Zuschnitte,
    weil die Leinwand im Querformat nur beim Spielen geteilt ist und der Titel diese Teilung gleich nutzt.
  - Korrektur: das erste Bild zeigte englische Karten (J/Q). Neu gemalt ohne Karten (Seed 7, 1920 x 1088); der Kartenfächer
    (Bube, Ass, Herz-Zehn, Damen) und die Rücken sind die eigenen Karten aus `assets/cards`, in `tools/make_title.py`
    gedreht, beleuchtet und mit Schatten eingesetzt. Auf der Titelseite verläuft das Bild unten weich in den Filz.
- **Version 1.3.0 – Videos für YouTube** (Renes Auftrag, 11.12.2026; Trailer und Spielvideo, nichts hochgeladen):
  - Aufnahmemodus in der App (`src/app/Record.h/.cpp`, wenige Einhängezeilen in `main.cpp`, `App`, `Ui`, `Audio`):
    `--record <Ordner> --seconds N --fps 30 --size 1920x1080` (ohne `--size` 1920 × 1080) schaltet den Autoplay zur
    Kamera: verstecktes Fenster, stumm, die Uhr der App geht je Bild genau 1/fps weiter (nicht die Wanduhr), jedes Bild
    als `frame_000001.png` (mehrere Schreibfäden, das Lesen der Pixel bleibt im Zeichenfaden). `--until result:s` und
    `--until detail:s` beenden früher, `--from result|review|detail|ask|tip` lassen erst ab dort Bilder nehmen (die
    App spielt bis dahin im gleichen ruhigen Takt weiter, nur ohne Bilder). Der Autoplay läuft im Aufnahmemodus in
    Menschentempo (`App::fast()` und `App::pause( schnell, ruhig )` statt der alten Sofortschritte): Austeilen und Blick
    auf die Hand, Bots eine Karte je 1,3 s, eigene Karte nach 2,6 s, Zählfrage mit getippter Zahl, Ergebnis und
    Auswertung mit Lesezeit. Der Ton wird nicht gespielt: `events.log` im Ordner hält Musikwechsel, Stinger, Stimmen und
    die synthetischen Klänge mit ihrer Zeit (`Ui::setLogEffects`), dazu `record: start`, Marken für Ergebnis und
    Auswertung und die Bildzahl.
  - `tools/video/make_video.py` fährt die App je Clip, kodiert (x264, yuv420p) mit Bildunterschrift und Blenden, mischt
    den Ton offline (`mix_audio.py`: Musik aus `assets/music`, Stimmen aus `assets/voices`, die Klänge wie in `Ui.cpp`
    nachgerechnet, Musik unter Stimmen und Stinger abgesenkt wie in `Audio.cpp`, dann auf −16 LUFS), fügt alles mit
    ffmpeg (H.264, AAC) zusammen und schreibt Vorschaubilder (`art.py`) und `work/video/youtube.json`. Alles liegt unter
    `work/video` (nicht im Repo). Die Clips entstehen mit einer Kopie von `profile_base.json` (ein schneller Autoplay
    durch die ersten Lektionen), nie mit dem Fortschritt des Spielers.
  - Beim Aussehen gefunden und behoben: in der Lektion „Mein Stapel“ überschrieb „Stiche auf deinem Stapel: n“ den
    Hinweis „Stich antippen zum Umdrehen“; die Zahl steht jetzt unter dem Stapel.
  - Offen: Der Titelbildschirm (anderer Zweig) kommt als Clip `title` dazu, sobald `assets/title` da ist; ohne ihn
    beginnt der Trailer mit der Startseite. Die Hochformat-Seiten (Startseite, Kladde, Auswertungsliste) erscheinen im
    16:9-Bild als schmale Spalte mit Filz an den Seiten; dort steht die Bildunterschrift links daneben.
- **Querformat für alle Bildschirme** (Renes Auftrag nach der Probe am Steam Deck, 11.12.2026):
  - Vorher war nur das Spielen (Tisch, Lektion, Blatt eingeben, Titel, Stelle der Auswertung) im Querformat geteilt; Startseite,
    Kladde, Statistik, Einstellungen, Abendprotokoll, Einführung, Ergebnis und die Auswertungsliste standen als Hochformat-Spalte
    (Maßstab 0,62 bei 1280 × 800). Jetzt ist in jedem Fenster, das breiter als 1,1 : 1 ist, jeder Bildschirm geteilt (Maßstab
    0,89 bei 1280 × 800, 1,33 bei 1920 × 1080). Hochformat (720 × 1280) ist Pixel für Pixel wie vorher (alle Bilder
    verglichen).
  - Technik: `Ui::beginFrame( split, seam )` nimmt die Schnittstelle als Zahl (`Ui::seam()`, vorher die Konstante `SplitAt` =
    700, die der Tisch behält); `App::seamOf()` gibt je Bildschirm die Lücke an, in der geteilt wird. Maßstab aus der höheren
    Hälfte; die Griffelrichtungen (Focus), Zeiger, Hintergrund und Fokusring benutzen dieselbe Zahl.
  - Je Bildschirm (Schnitt, links | rechts): Startseite (640): Kopf, Reiter und Knöpfe | Lektionsliste (eigene Spalte, scrollt;
    ausgeblendete Zeilen liegen für den Fokus am Listenrand). Einstellungen (600): Regeln, Fortschritt | Ton und Anzeige, Zurück
    (Zeilen im Querformat 44 statt 48 hoch). Kladde (650): Trefferquote, Überblick | Schätzung, Spiel des Tages, Abzeichen, Knöpfe.
    Spielstatistik (668): Wertung, Zählkurve, Fehlerbild (so viele Einträge, wie über den Schnitt passen) | Bilanz, Spiele, Zurück.
    Abendprotokoll (547): Liste und Felder | Zahlenblock, Knöpfe. Ergebnis (780). Auswertungsliste (640): die Züge laufen rechts
    weiter, wo einer links nicht mehr passt. Einführung (700) unverändert im Aufbau.
  - Fenster: ohne `--size` öffnet sich der Computer im Querformat (80 % des Monitors in 16:9, in der Größe veränderbar); mit
    `SteamDeck=1` 1280 × 800. Automatische Läufe (`--autoplay`) und Aufnahmen behalten ihre Größe (Vorgabe 540 × 960).
    F11 und Alt+Enter schalten randloses Vollbild (`ToggleBorderlessWindowed`). Nichts Neues wird gespeichert.
  - Zum Prüfen neu: `--screen intro2`/`intro3` (Seiten der Einführung), `--screen freelist` (Auswertungsliste mit Zügen).
  - Offen: Linux-Bau nicht ausgeführt (`tools/build_linux.sh` baut in `~/build/dokocount`, das mit dem Hauptzweig geteilt
    wäre). Bei Ultrabreit-Fenstern (21 : 9) ist der Maßstab durch die Höhe der höheren Hälfte begrenzt.
- **Version 1.4 – Einstieg und Nachschlagen** (Renes Auftrag, 18.12.2026; `docs/PLAN_1.4.md` Abschnitt 7, I1 und I3;
  Einzelheiten in Abschnitt 10, „P8“):
  - **Lehrgang Einstieg** (Buchstabe E, „Doppelkopf von null“, erste Kachel; nichts setzt ihn voraus). Aufgabentyp
    `BASICS` (`trainer_core/LessonsBasics.cpp`), E5 als selbst gespieltes Spiel (`PLAY` mit `m_open`, `m_guided`). Jede
    Stufe beginnt mit ihrer Regel (`intro.E<n>.<Stufe>`), jede Antwort hat einen Satz mit TSR-Abschnitt
    (`trainer_core/Basics.h`: `trickWhy`, `followWhy`, `queensTell`).
    - **E1 Die Karten:** Karte finden, Trumpf oder Fehl, welche von zwei Karten höher ist (vier Stufen, Trumpfreihe als
      Hilfe auf den Stufen 2 und 3). Wahrheit `isTrump`, `beats`, `trumpOrder` (TSR 2.3.3, 2.3.4).
    - **E2 Bedienen:** was die ausgespielte Karte fordert, dann alle erlaubten Karten markieren (Moment aus einem
      Bot-Spiel, fünf Karten bzw. das ganze Blatt). Wahrheit `followGroup`, `legalCards` (TSR 5.2.2, 5.2.3).
    - **E3 Wer bekommt den Stich?:** gebaute Stiche (alle bedienen; gestochen, überstochen, abgeworfen; dieselbe Karte
      zweimal). Wahrheit `trickWinner` mit der Einstellung der zweiten Dulle (TSR 5.3.3; Hausregel: die zweite sticht).
    - **E4 Re und Kontra:** die eigene Partei aus dem Blatt, nach ein bis drei Stichen der sichere Partner nach den
      Kreuz-Damen oder „noch offen“. Wahrheit `Game::partyOf`, `queensTell` (TSR 2.4.4, 5.5.1).
    - **E5 Ein erstes Spiel:** offene Hände der Figuren (Tischansicht von PlayView), keine Ansagen, die Augen als Marke,
      erlaubte Karten genannt (Stufe 1) bzw. abgelehnt mit Grund (Stufe 2), ein Satz je Stich; Fragen: dreimal wer
      den Stich bekommt, am Ende wer gewonnen hat (TSR 7.1.1, 7.1.2), richtig mit 3 von 4. `LessonT::m_window` = 1:
      ein Spiel je Stufe.
    - Prüfungen 9 von 10 (E4 8 von 10; E5 ein Spiel), Startwerte. Aufgaben unter 3 ms am PC.
  - **Anfänger-Pfad:** „Ich kenne Doppelkopf noch nicht“ auf der dritten Seite der Einführung (Wahl `beginner`);
    `trainer::beginnerPath()`; „Weiter lernen“ führt Anfänger durch den Einstieg und danach ohne Einstufung zu A1,
    Erfahrenen empfiehlt es ihn nie. Die Einstufung beendet den Pfad.
  - **Begriffe und Regeln** (`trainer_core/Glossary`, `app/Glossary.cpp`): zwanzig Karten in fünf Gruppen mit
    TSR-Abschnitt und Stand der Hausregel; Seite unter „Mehr“, Karte als Glastafel über jedem Bildschirm (die Uhr
    steht). Erklärungen der Antworttafel und der Tipp im freien Spiel zeigen Marken „? Begriff“ für ihre Fachwörter
    (`findTerms`, ganze Wörter).
