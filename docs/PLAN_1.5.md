# DokoCount 1.5: näher am echten Tisch

Stand 23.12.2026. Renes Auftrag: alle Vorschläge vom 23.12. umsetzen („Bitte setze alles um“). Es gelten
`CLAUDE.md`, `docs/PLAN.md` und für Aussehen und Bedienung `docs/PLAN_1.4.md`. Zahlen sind Startwerte. Direkt
umgesetzt, ohne Subagenten.

| Phase | Inhalt | Fertig, wenn |
|---|---|---|
| T | **Technik:** schneller Testlauf für den Alltag, der volle vor Veröffentlichungen; automatische Prüfung auf GitHub (Windows, Linux, Android); Symbol der Steam-Verknüpfung | Alltagstest unter 40 s; GitHub zeigt grün |
| A1 | **Am lauten Tisch** (Lektion im Lehrgang Augen): Mitzählen, während die Figuren dazwischenreden | Lektion mit Stufen und Prüfung, Autoplay besteht sie |
| A2 | **Rätsel des Tages:** gebautes Endspiel, offene Karten, genau eine beste Karte (exakter Löser), Ergebnis als Text teilbar | jeden Tag dasselbe Rätsel für alle; Lösung eindeutig geprüft |
| A3 | **Warum hat … das gespielt?** Fremde Karten in der Auswertung antippen, Begründung aus den Grundsätzen | für jede Karte der Figuren ein ehrlicher Satz |
| A4 | **Rückblick:** vor vier Wochen / heute, Zählquote und Wertung | auf der Statistikseite |
| B1 | **Partie teilen:** Code mit Blatt, Figuren und Regeln; wer ihn eingibt, spielt dasselbe Blatt und vergleicht | Code eines Spiels ergibt auf jedem Gerät dasselbe Spiel |
| B2 | **Vier-Farben-Blatt** (Karo orange, Kreuz grün) als Einstellung | alle Karten in beiden Fassungen lesbar |
| B3 | **Mehrere Profile** auf einem Gerät | anlegen, wechseln, umbenennen, löschen mit Nachfrage |
| C | **Mehr Hausregeln**, einzeln, Vorgabe aus: Karlchen fangen, Hyperschweine, Pflichtsolo in der freien Runde, Armut | Bots spielen sie regelgerecht; Tests je Regel |
| D | **Signale und Konventionen** (Lehrgang Spiel), wählbar | Lektion nur, wenn die Konvention eingeschaltet ist |
| E | Version 1.5.0: Handbuch, Versionshinweise, Pakete, Deck | wie P7 in 1.4 |

## Festlegungen, die Rene prüfen soll

Diese Regeln stehen nicht in den Turnierspielregeln (TSR); jede Runde hält sie anders. Gewählt ist jeweils eine
verbreitete Fassung, ausgeschaltet als Vorgabe:

- **Karlchen fangen:** Verliert eine Partei ihren Kreuz-Buben im letzten Stich an die andere, bekommt diese einen
  Sonderpunkt.
- **Hyperschweine:** Beide Karo-Könige in einer Hand stechen über die Schweine, sobald diese im Spiel sind.
- **Pflichtsolo in der freien Runde:** wie im Turnier, jeder einmal in 24 Spielen.
- **Armut:** Wer höchstens drei Trümpfe hat (Karo-Asse zählen mit), darf sie abgeben. Wer sie nimmt, gibt ebenso
  viele Karten zurück und sagt, wie viele davon Trumpf sind; beide spielen zusammen gegen die anderen. Nimmt sie
  niemand, wird neu gegeben.
- **Konventionen:** nur, was der DDV als übliche Spielweise beschreibt; das Nachspiel in Kreuz und Pik in einer eigenen
  Lektion; beides einschaltbar.

## Stand der Umsetzung

- **T (23.12.):** Tests in elf parallelen Teilen, gut 30 s statt 80 s, keiner ausgelassen; GitHub prüft Windows, Linux
  und die Android-Bibliothek. Das Symbol der Steam-Verknüpfung wartet darauf, dass Steam auf dem Deck beendet ist.
- **A1 (23.12.):** Lektion A11 mit fünf Stufen: harmlose Sätze, Sätze mit Zahlen, Fragen am Tisch. Beim Durchblättern
  hält eine offene Frage den nächsten Stich an. Die 64 Sätze sind lokal gesprochen und eingebaut.
- **A2 (23.12.):** Rätsel des Tages unter „Lernen“ (kleine Kachel, sobald eine Lektion aus Einstieg oder Augen
  gemeistert ist) und „Spielen“. Montag bis Mittwoch die letzten drei Stiche, sonst vier; am Wochenende drei
  Entscheidungen statt zwei. Genau eine erste Karte gewinnt das Spiel, alle anderen verlieren es. Danach wird
  ausgespielt, die anderen antworten perfekt. Ein Fehlversuch kostet nichts, er wird nur gezählt. Gerechnet wird immer
  mit den voreingestellten Regeln, damit alle dasselbe Rätsel haben.
- **Fehler aus 1.4 behoben:** Bei Fragen mit mehreren richtigen Karten nannte „Deine Antwort“ eine falsche Karte.
- **A3 (23.12.):** In der Auswertung sind die Karten der anderen antippbar: „Warum diese Karte?“ sagt, ob sie musste,
  ob es die beste war, gleich gut oder teurer, und nennt den Grundsatz. Die ganze Partie lässt sich Stich für Stich
  durchblättern, auch nach einem fehlerfreien Spiel („Stiche ansehen“).
- **A4 (23.12.):** „Rückblick“ auf der Statistikseite: die letzten zwei Wochen gegen die zwei Wochen vor vier Wochen.
- **B1 (23.12.):** Zwanzig Zeichen (Blatt, Figuren, Stufe, Regeln, eigenes Ergebnis, Prüfzeichen gegen Tippfehler).
  Eine geteilte Partie wird beiseite gespielt und zählt nicht zur Liste. Nicht teilbar ist ein Pflichtsolo. Unter
  Android öffnet „Teilen“ das übliche Menü (übersetzt, auf dem Telefon noch nicht geprüft), sonst die Zwischenablage.
- **B2 (23.12.):** „Vier Farben“ unter „Anzeige“: Kreuz grün, Karo orange, auch auf dem Spickzettel.
- **B3 (23.12.):** „Profile“ unter „Mehr“, bis zu acht. Jedes hat eigene Dateien; das gemessene Tempo des Geräts gilt
  für alle. Ein neues Profil beginnt mit Einführung und Einstufung.
- **C (23.12.):** Vier Schalter unter „Weitere Hausregeln“, alle aus. Sie gelten nur im freien Spiel (auch geteilt,
  außer dem Pflichtsolo), nicht in Lektionen, Übungen und Rätseln. Hyperschweine brauchen Schweine; ein Karo-König,
  der vor den Schweinen fällt, ist gewöhnlich. Armut: Ein Solo geht vor, eine Hochzeit nicht; gefragt wird reihum ab
  dem linken Nachbarn der Armut; die beiden sind Re, die Sonderpunkte zählen; danach gibt derselbe Geber noch einmal,
  wenn niemand sie nimmt. Ein Bot nimmt sie, wenn sie ihm in 120 ausgespielten Verteilungen im Schnitt mindestens 0,3
  Punkte bringt. In 260 Probespielen kam sie 34-mal vor, 30-mal nahm sie jemand, im Schnitt mit 3,4 Punkten Gewinn
  (gegen die einfachen Bots; ob das am echten Tisch so günstig ist, ist offen).
- **Fehler aus 1.4 behoben:** Ein Solo mit beiden Kreuz-Damen auf der Hand setzte die Auswertung als Hochzeit neu auf.
- **D (23.12.):** Unter „Mehr“ der Kasten „Konventionen“. „Zeichen der Figuren“ (keine, nach Stufe, alle): bei „nach
  Stufe“ alles wie bisher, die einfachen Figuren geben Zeichen, die starken spielen, was ihre Rechnung sagt.
  „Nachspiel“ (Vorgabe aus) lässt die Figuren Kreuz oder Pik ein zweites Mal ausspielen, wenn der erste Lauf dafür
  spricht, und zeigt die neue Lektion P9 „Noch einmal Kreuz oder Pik“ mit zwei Stufen und Prüfung.
  **Abweichungen vom Plan:** Die Lektion steht im Lehrgang „Partner“ hinter P6 bis P8, nicht unter „Spiel“, und P6 bis
  P8 bleiben immer sichtbar, weil sie schon veröffentlicht sind. Quelle ist das Skript des DDV (V. 10/09/17), Abschnitt
  11; der Originaltext des Essener Systems lag nicht vor, darum trägt die Lektion seinen Namen nicht.
  Die Grenzen des Skripts (bis 19 Augen Kontra, ab 29 Re) gelten für 48 Karten. Ohne Neunen zählt die App die
  gefallenen Zehnen. Gemessen in 60000 Spielen der einfachen Bots, frei in der Farbe nach dem ersten Lauf: mit Neunen
  bis 19 Augen Kontra 44 %, Re 30 %, ab 29 Augen Kontra 24 %, Re 54 %; ohne Neunen bei keiner Zehn (mit zweitem Ass)
  Kontra 85 %, Re 53 %, bei beiden Zehnen Kontra 48 %, Re 69 %; bei einer Zehn kein klarer Unterschied. Das Nachspiel
  kommt in 16 % der Spiele mit Neunen vor, in 5 % ohne, und kostet nichts Messbares; Zeichen kosten eine einfache
  Figur 0,03 Punkte je Spiel, eine mittlere 0,07 (±0,10).
- **E (23.12.):** Version 1.5.0: Handbuch (39 Seiten, neun neue Bilder, alle Bilder neu aufgenommen), Versionshinweise,
  README, Kurzübersicht, Bilder für itch.io (dazu das Rätsel). Berichtigt im Handbuch: Am Touchscreen hebt der erste
  Tipp eine Karte an, der zweite spielt sie. Beim Durchsehen geändert: Kurze Hinweise am Tisch verdecken im Querformat
  nicht mehr die Hand, die zweite Reihe der Marken berührt den goldenen Knopf nicht mehr. Drei neue Ausrufe („Armut!“,
  „Ich nehme mit.“, „Hyperschweine!“) sind mit den Stimmen für A11 entstanden; die Spracherkennung hat alle 264
  Aufnahmen verstanden. Veröffentlichung auf GitHub und itch.io, sobald die Pakete mit Stimmen stehen (Rene, 23.12.).
