# DokoCount – Handbuch

DokoCount bringt dir bei, beim Doppelkopf mitzuzählen: erst die Augen, dann die Karten, dann wer mit wem spielt
und was dein Blatt wert ist. Jede Stufe ist kurz, und es wird erst schwerer, wenn das Vorige sitzt. Es gibt keine
Uhr, keine Leben und keine Strafen.

„DokoCount“ ist ein Arbeitstitel.

## Starten

- **Linux und Steam Deck:** Das tar.gz entpacken und `DokoCount` starten (auf dem Deck als Nicht-Steam-Spiel
  eintragen). Es lässt sich ganz mit dem Pad bedienen (siehe „Steuerung mit Gamepad“).
- **Windows:** Das Zip entpacken und `DokoCount.exe` starten. Der Ordner `assets` muss neben der Datei liegen.
  Der Fortschritt liegt in `%APPDATA%\DokoCount\progress.json`.
- **Android:** `DokoCount-<Version>.apk` installieren (Installation aus unbekannten Quellen erlauben). Der
  Fortschritt liegt im privaten Speicher der App.

Bei jedem Start zeigt ein Titelbild den Namen; ein Tipp, Enter, Leertaste oder A geht weiter. Beim ersten Start erklären dann drei Seiten das Wichtigste. Danach wählst du die **Einstufung** (zwei Minuten; sie lässt
dich Stufen überspringen, die du schon kannst) oder beginnst mit den Kartenwerten.

## Steuerung mit Gamepad

Auf dem Steam Deck und mit jedem Gamepad unter Windows und Linux. Sobald du eine Taste des Pads drückst, zeigt ein
goldener Rahmen, wo du stehst; tippst du auf den Bildschirm oder bewegst die Maus, verschwindet er wieder. Der erste
Druck zeigt den Rahmen nur, er löst noch nichts aus.

| Taste | Wirkung |
|---|---|
| Steuerkreuz oder linker Stick | zum nächsten Knopf in dieser Richtung; lange Listen rollen mit |
| A | den Knopf mit dem Rahmen antippen |
| B | zurück (wie Escape) |
| Start | zur Startseite |
| L1 und R1 (Schultertasten) | durch die Karten der Hand, die du spielen darfst |

**Karten spielen:** In der Hand wandern links und rechts (oder L1 und R1) von Karte zu Karte; die gewählte Karte
steht etwas höher und hat einen goldenen Rand, A spielt sie. Hoch und runter verlassen die Hand zu den Knöpfen
(Ansagen, Tipp, Merkzeichen). Im Merkmodus wandert der Rahmen über alle Karten, A markiert sie.

**Zahlen:** Das Zahlenfeld ist ein Knopfraster: Ziffer wählen, A, zum Schluss OK.

## Antworten

- **Zahlen** tippst du auf dem Zahlenfeld ein (unter Windows auch mit der Tastatur und Enter).
- **Auswahl:** Knopf antippen, oder bei Karten die Karte selbst.
- **Raster** („Was haben die anderen noch?“): alle passenden Karten oder Spieler antippen, dann OK. Bei doppelten
  Karten ist egal, welche der beiden du markierst.
- **Stiche umdrehen:** Wo du mitzählst, tippst du den Stich an, um ihn umzudrehen. Das ist dein fester
  Zählmoment. Beim Zusehen ab der Stufe „Kiebitz“ laufen die Stiche später von selbst, in drei Tempostufen.
- **Selbst spielen:** Deine Hand liegt unten; erlaubte Karten sind hell, die anderen grau. Re oder Kontra sagst du
  mit dem Knopf, solange es die Regeln erlauben.

Nach einer falschen Antwort zeigt die App die richtige und, wo es geht, die vermutliche Ursache (Stich vergessen,
Stich der anderen Seite, Ass als Zehn gezählt, Zehnerübergang). Bei Summen über mehrere Stiche zeigt
**Nachzählen** die Stiche noch einmal mit ihrem Wert und der laufenden Summe.

## Wie es schwerer und leichter wird

Neun von zehn Aufgaben richtig machen eine Stufe schwerer; weniger als sieben von zehn oder zwei Fehler in Folge
machen sie leichter, und die zuletzt weggefallene Hilfe kommt zurück. An der Prüfstufe beginnt die Prüfung der
Lektion; bestanden, ist die Lektion geschafft und die nächste offen.

Jede Sitzung wird wie ein Spiel gewertet: bis zu 240 Augen, ab 121 gewonnen, ab 151 „keine 90“ und so weiter bis
„schwarz“. Die erfundenen Mitspieler deines Tisches kommentieren das Ergebnis.

## Die Lehrgänge

**Augen** (A0 bis A10): Einstufung, Kartenwerte, Stichbilder, eigener Stapel, „wir und die“, ein ganzes Spiel als
Kiebitz, Schwellen und Absagen, selbst am Tisch, verdeckte Parteien, beide Seiten mit Probe auf 240, und der
Turnierabend mit 24 Spielen am Stück (darunter Soli).

**Karten** (K1 bis K9): Trumpfreihenfolge und wer den Stich macht (Pflicht vor „Wir und die“), die großen Sechs,
Fehl je Farbe, wer frei ist, Füchse, Karlchen und Damen, Trumpfzahl, Stehkarten, und alles zusammen beim eigenen
Spiel.

**Läuft die Farbe?** (K9, nach den Stehkarten): Du siehst dein Blatt, was von einer Fehlfarbe schon gefallen ist und
wer schon gezeigt hat, dass ihm eine Farbe fehlt. Gefragt wird, wie wahrscheinlich dein Ass (oder die höchste Karte
der Farbe, die noch draußen ist) durchgeht, wenn du es jetzt ausspielst: unter 30 %, 30 bis 60 %, 60 bis 85 % oder
über 85 %. Die Stufen: erster Lauf mit der Frage, wie viele Karten der Farbe die anderen haben; erster Lauf allein;
später im Spiel, alle haben bisher bedient; mit gezeigten Fehlfarben. Die App verteilt die Karten, die du nicht
siehst, 4000-mal zufällig (passend zu allem Bekannten) und zählt. Vereinfacht gilt: Wer die Farbe nicht hat, sticht
(nach den Regeln dürfte er auch abwerfen), und wer eine höhere Karte hat, legt sie. Liegt die Zahl höchstens
3 Punkte neben einer Grenze, zählen beide Bereiche. Ein Anhalt ohne Neunen: Kreuz und Pik haben 6 Karten, Herz nur 4.
Mit einem Kreuz-Ass allein geht es im ersten Lauf in gut zwei von drei Fällen durch, mit Ass und einer weiteren
Kreuz-Karte in etwa der Hälfte, mit drei Kreuz-Karten (oder dem Herz-Ass allein) nur in einem von vier.

**Partner** (P1 bis P5): sichere Zeichen, wer wem schmiert, wer früh Trumpf spielt, Wetten nach jedem Stich
(quadratisch gewertet: ehrliche Unsicherheit lohnt sich), und der Partner am eigenen Tisch.

**Partner, Zeichen** (P6 bis P8): was ein Anspiel und eine Zugabe nach den im Turnierbetrieb üblichen
Konventionen zeigen (Damen und Dullen vorspielen, Schmier-Regeln). Die Bots spielen diese Konventionen.

**Blatt** (B1 bis B9): Blatt lesen, Stiche schätzen, Gewinnchance, Re oder Kontra sagen, „keine 90“, nach dem
ersten Stich neu einschätzen, ob sich ein Solo lohnt, und der Ansage-Trainer (B8, nach „Absagen“): vor der ersten
Karte „Nichts“, „Re“ (mit Kreuz-Dame, sonst „Kontra“) oder dazu „keine 90“. Gefragt werden nur Blätter, bei denen die
beste Antwort im Durchspielen (400 Verteilungen) deutlich vorn liegt: auf den ersten Stufen 0,6 Spielpunkte vor der
nächstbesten, auf der letzten 0,3. Die Auflösung nennt die drei Durchschnitte und das Muster des Blatts (Trümpfe,
Dullen, Kreuz-Damen, Fehl-Asse, ganz freie Fehlfarben); auf der ersten Stufe steht das Muster schon vorher da.
Soli und Hochzeiten kommen hier nicht vor. Die richtigen Antworten kommen aus dem Durchspielen gegen die Bots dieser App: Die
verdeckten Karten werden vielfach neu verteilt und zu Ende gespielt. **Am echten Tisch kann es anders laufen.**

**Ansagen im Spiel** (B9, nach B8): Nach dem ersten (später bis zum dritten) Stich tippst du die Stiche durch und
siehst dann dein Blatt, die Augen und was schon angesagt ist. Sagst du jetzt noch etwas an: nichts, Re oder Kontra,
„keine 90“ oder „keine 60“? Angeboten wird nur, was die Turnierregeln jetzt noch erlauben (ohne Neunen: Re oder
Kontra mit 9 Karten in der Hand, als Erwiderung auf die Gegenseite mit 8; „keine 90“ mit 8, „keine 60“ mit 7; eine
Absage enthält die Ansage). Die Auflösung nennt den Durchschnitt jeder Antwort aus 300 Verteilungen der Karten, die du
nicht kennst.

**Spielführung** (S1 bis S7, Reiter „Spiel“, nach den Stehkarten K7): Jede Lektion erklärt zu Beginn den
Grundsatz der Stufe, auf der du stehst.

- **Schmieren oder sparen** (S1): Ein Stich aus einem Spiel der Bots läuft, du bist dran. Oben stehen die anderen mit
  Partei, Ansage, fehlenden Farben und ihrer Karte im Stich (gold umrandet: die Karte, die vorn liegt); darunter die
  Karten, die du legen darfst (höchstens vier). Welche gibst du zu? Partner sicher vorn: eine Volle hinein. Gegner
  vorn: eine Lusche, oder knapp übernehmen. Den Fuchs bringst du heim, den Gegnern gibst du ihn nicht; einen hohen
  Trumpf behältst du lieber, und manchmal wird mit deiner Karte ein Doppelkopf. Erst legst du zuletzt (mit Hinweis,
  dann ohne), dann kommt nach dir noch jemand, dann gemischt. Richtig ist, was der starke Bot über 300 Verteilungen
  der verdeckten Karten als klar beste Karte findet (mindestens 10 bis 12 Augen, ein Viertel Spielpunkt, vor der
  nächsten); gefragt werden nur Stiche, die einer der Grundsätze erklärt.
- **Endspiel** (S2): die letzten zwei, dann drei Stiche mit offenen Karten, zuletzt verdeckt (du siehst nur, welche
  Karten noch draußen sind und wer welche Farbe nicht mehr hat, und kommst heraus). Welche Karte bringt deiner Partei
  am meisten Spielpunkte? Es geht um 121 (Kontra: 120), um 90, 60, 30 und um die Sonderpunkte: Doppelkopf, Fuchs
  gefangen, Karlchen. Die App rechnet die Stiche exakt durch (alle spielen bestmöglich); verdeckt über 60 passende
  Verteilungen. Die Parteien sind immer bekannt.
- **Solo oder nicht?** (S3): dein Blatt vor dem Spiel; du spielst zum ersten Stich auf. Kein Solo, Damensolo,
  Bubensolo, Farbsolo oder Fleischloser? Auf der ersten Stufe stehen die Trumpfzahlen je Spielart unter dem Blatt.
  Richtig ist, was im Durchspielen gegen die Bots im Schnitt am meisten bringt (der Solist schreibt dreifach), mit
  mindestens 1 bzw. 0,6 Spielpunkten Vorsprung.

- **Was spiele ich aus?** (S4, nach S1): Du kommst heraus, erst früh, dann später im Spiel. Ein Fehl-Ass, das gute
  Chancen hat durchzugehen (die Auflösung nennt sie), Trumpf, um die Trümpfe der anderen zu ziehen (lieber einen
  kleinen, und nicht den Fuchs), eine kleine Karte in die Farbe, die dein Partner nicht mehr hat, und keine Volle in
  eine Farbe, die ein Gegner nicht mehr hat.
- **Gegen das Solo** (S5, nach S3): Ein Bot spielt ein Solo, du mit den beiden anderen dagegen. Erst legst du zu
  (schmieren, wenn der Solist schon gelegt hat; keine Volle, wenn er noch kommt; seinen Stich übernehmen oder eine
  Lusche), dann kommst du heraus (Fehl statt Trumpf, ein Ass, solange er die Farbe noch hat, eine kleine Karte in
  seine fehlende Farbe), dann gemischt.
- **Abwerfen** (S6, nach S4): Du kannst nicht bedienen. Liegt dein Partner vorn, schmierst du und stichst nicht
  unnötig; geht der Stich an die Gegner, wirfst du eine Lusche ab, am liebsten die letzte Karte einer kurzen Farbe
  (dann bist du dort frei und kannst später stechen), und ein Ass, das noch laufen kann, behältst du.
- **Hochzeit** (S7, nach S4): Erst hast du beide Kreuz-Damen: Hochzeit ansagen, stille Hochzeit oder ein Solo?
  Dann hast du Hochzeit angesagt und kommst heraus (Fehl anspielen, am besten ein Ass: wer sticht, wird dein Partner).
  Dann hat ein anderer Hochzeit angesagt und du legst im Klärungsstich zu: übernehmen und Partner werden oder nicht.
  Zuletzt gemischt.

Die Prüfung läuft jeweils auf der letzten Stufe (8 von 10). Auch hier gilt: gegen die Bots dieser App gerechnet.
Wer alle sieben Lektionen geschafft hat, bekommt das Abzeichen „Spielführer“. Der Reiter heißt kurz „Spiel“.

**Techniken** (T1 bis T8): Zählwerk, Was fehlt mir, Umstecken, Waage, Porzellanladen, Nachlese, fester Auslöser,
Kassensturz. Jede Technik wird kurz erklärt; ihre Hilfe ist erst sichtbar und wird von Hand bedient, dann blass,
dann nur noch im Kopf.

## Neben den Lektionen

- **Freies Spiel:** ganze Partien nach vollen Regeln gegen drei Bots in fünf Stufen (Anfänger, Einfach, Mittel,
  Stark, Profi). Vor dem Spiel sagst du gesund, eine Hochzeit (angesagt oder still) oder ein Solo; ab „Mittel“ spielen
  die Bots selbst Soli, wenn es sich für sie rechnet. An- und Absagen gehen bis „schwarz“, die Punkteliste läuft über
  alle Spiele. Ein angefangenes Spiel wird nach jedem Zug gespeichert und geht beim nächsten Öffnen weiter.
  - **Gegner mit Charakter:** Am Tisch sitzen drei von acht erfundenen Figuren, jede mit eigener Art: Greta sagt
    gern an, Anton ist vorsichtig mit Ansagen, Ilse zieht gern Trumpf, Bruno spielt gern Solo, Frieda spielt nach
    Lehrbuch, Konrad ist vorsichtig und zieht Trumpf, Wilma wagt Ansagen und Soli, Henning spielt selten ein Solo.
    Wie gut sie spielen, bestimmt die Stufe; der Charakter bestimmt, wie. Mit jeder neuen Liste kommen andere an
    den Tisch; wer dasitzt, steht vor dem Spiel unter deinem Blatt.
  - **Turnier:** 24 Spiele mit einem Pflichtsolo für jeden nach den Turnierregeln: Beim Pflichtsolo spielt der
    Solist auf, danach gibt derselbe Geber noch einmal; ein Lustsolo gibt es erst nach dem eigenen Pflichtsolo; wer
    am Ende noch eins schuldet, wird vorgeführt. Platz und Punkte kommen in die Statistik.
  - **Tipp:** zeigt die Karte, die der starke Bot an deiner Stelle spielen würde, und sagt in einer Zeile, warum:
    mit den Grundsätzen der Lektionen S1, S4, S5 und S6 (schmieren, sparen, knapp übernehmen, Fuchs nicht hergeben,
    Fehl-Ass mit Laufchance, Trumpf ziehen, frei machen, Lusche …). Der Grund nutzt nur, was du wissen kannst: Kennst
    du die Parteien noch nicht, nennt er keinen, der davon abhängt. Passt keiner, steht dort „Bringt hier im Schnitt
    am meisten.“ Darunter, wie viele Spielpunkte die Karte im Schnitt mehr bringt als die zweitbeste.
  - **Zurücknehmen:** nimmt deine letzte Karte (und was danach kam) zurück.
  - **Zählfrage:** auf Wunsch fragt das Spiel ab und zu oder oft nach einem Stich, wie viele Augen deine Partei
    hat (wenn du deinen Partner kennst) oder du in deinen Stichen. Einstellbar unten auf der Seite vor dem Spiel.
  - **Sprechblasen:** Wer Re, Kontra oder eine Absage sagt, eine Hochzeit oder ein Solo ansagt oder Schweine zeigt,
    bekommt für einen Moment eine kleine Sprechblase an seinem Platz; die Gegner sagen es dazu mit ihrer eigenen
    Stimme (Stimmen in den Einstellungen), dein eigener Satz kommt mit einem leisen Ton. Das Spiel läuft dabei
    weiter; die Ansagen stehen wie bisher auch in der Zeile unter dem Stich.
  - **Spickzettel:** eine Zählhilfe zum Lernen, anfangs aus. Einschalten in den Einstellungen oder mit dem Schalter
    „Spickzettel“ rechts unter deinem Blatt. Der Zettel unter den Schaltflächen zeigt, was du selbst hättest
    mitzählen können, und sonst nichts: welche hohen Trümpfe noch draußen sind (Dullen, Damen, die Buben zusammen,
    Füchse; die Zahl im Kreis ist die Anzahl bei den anderen), wie viele Trümpfe draußen, gespielt und bei dir sind,
    und je Fehlfarbe, wie viele Karten die anderen noch halten. Ein kleines Medaillon hinter einer Farbe heißt:
    Diese Figur hat die Farbe nicht bedient und ist dort frei. Blass ist, was nicht mehr draußen ist. Der Zettel
    richtet sich nach dem Spiel (mit oder ohne Neunen, Solo, Schweine erst, wenn sie gelten). Spiele mit Spickzettel
    zählen ganz normal, die Spielstatistik nennt aber ihre Anzahl.
  - **Wertung:** eine Zahl, die mit jedem Spiel gegen die Stärke der Gegner mitwächst (Startwert 1000).
  - **Als Text:** legt das Spiel (Blätter, Ansagen, Stiche, Ergebnis) als Textdatei neben den Fortschritts-Export
    und kopiert es unter Windows zugleich in die Zwischenablage.
- **Spielstatistik:** Jedes freie Spiel wird gespeichert, getrennt nach der Regeleinstellung (Neunen, Dulle,
  Schweine, Sonderpunkte) und der Gegnerstufe: Spiele, gewonnen, Punkte und Augen je Spiel, Anteil Re, Soli,
  Ansagen, Zählfragen, Tipps, zurückgenommene Karten und Spiele mit Spickzettel. Dazu die Wertung, die Turniere und die **Zählkurve**: der
  Anteil richtig gezählter Augen je Woche, in den Lektionen und im freien Spiel. Zu finden in der Kladde und nach
  jedem freien Spiel.
- **Bilanz gegen die Figuren:** für jede Figur, mit der du gezählte freie Spiele gespielt hast: wie viele, wie viele
  davon ihr als Partner zusammen gewonnen habt, wie viele du gegen sie gewonnen und verloren hast, und deine
  Spielpunkte in diesen Spielen. Übungsstellungen zählen nicht mit.
- **Fehlerbild:** Jedes gezählte freie Spiel wird nachgerechnet wie in der Auswertung – sofort, wenn du die
  Auswertung öffnest, sonst beim nächsten Öffnen der Spielstatistik (dort steht dann kurz, wie viele Spiele noch
  nachgerechnet werden; höchstens die letzten zwölf warten). Die Statistik zeigt die drei teuersten Gründe: wie oft
  und wie viele Spielpunkte zusammen, mit einem Rat dazu. Die Gründe sind Gruppen der Grundsätze aus der Auswertung
  (nicht geschmiert, Volle den Gegnern gegeben, Fuchs, hohen Trumpf hergegeben, Stich nicht passend übernommen,
  Sonderpunkt, Fehl-Ass, ausgespielt, abgeworfen …). Teure Karten ohne einfachen Grund stehen gesammelt unter
  „Teure Karten ohne einfachen Grund“.
- **Auswertung:** Nach jedem freien Spiel und nach den Lektionen, in denen du selbst spielst, rechnet der starke Bot
  jede deiner Karten aus deiner damaligen Sicht nach und zeigt die teuren, mit ihrem ungefähren Preis und einer
  Zeile, warum die bessere Karte besser war. Die Zeile nennt denselben Grundsatz wie der Tipp und die Lektionen der
  Spielführung („Schmieren: Der Stich gehört euch.“, „Knapp übernehmen: …“, „Trumpf ziehen: …“), gemessen an der
  Karte, die du gelegt hast, und nur aus dem, was du in dem Moment wissen konntest (die Parteien, soweit sie gezeigt
  waren). Passt kein Grundsatz, steht dort der Grund aus dem Verlauf des Stichs (Fuchs verloren, Partner
  überstochen …) oder nichts.
  - **Stelle ansehen:** Tippe auf einen Zug der Liste. Du siehst den Tisch in diesem Moment: den Stich bis dahin, wer
    was gelegt hat, deine Hand von damals (die bessere Karte und die fast so guten angehoben, nicht erlaubte grau),
    den Preis und den Grund. Mit „Stich zurück“ und „Stich weiter“ blätterst du durch die Stiche davor.
  - **Von hier neu spielen** (nur bei Partien aus dem freien Spiel): dieselbe Verteilung, dieselben Züge bis zu
    dieser Entscheidung, dann spielst du weiter gegen Gegner derselben Stufe. Eine solche Übungsstellung zählt
    nicht: keine Punkteliste, keine Statistik, keine Wertung, kein Turnierspiel. Oben steht „Übungsstellung – zählt
    nicht“. Danach geht es zurück zur Auswertung oder mit einem neuen Spiel der alten Runde weiter; die laufende
    Runde wartet so lange beiseite, auch wenn du die App schließt.
- **Wiederholen:** Karten, Stichmuster und Lektionen, die laut Karteikasten heute fällig sind.
- **Fehlertraining** („Training: …“): Wenn eine Fehlerart sich häuft (etwa Asse als Zehn), bietet die Startseite
  eine Runde genau dagegen an.
- **Meine Fehler:** Stellen aus deinen eigenen gezählten freien Spielen, an denen die Auswertung eine deutlich teure
  Karte gefunden hat (ab etwa 0,25 Spielpunkten, mit 300 Verteilungen nachgeprüft; höchstens drei je Spiel, die
  neuesten 30 bleiben). Die Schaltfläche zeigt, wie viele heute dran sind. Du siehst dein Blatt von damals, dann den
  Tisch (den Stich bis dahin, die Parteien, soweit du sie kennen konntest, sonst „noch offen“) und bis zu vier
  Karten zur Wahl; darunter ist die Karte, die du im Spiel gelegt hast. Richtig ist die beste Karte oder eine, die
  fast so gut ist. Danach steht dort, was die beste Karte war, was deine damals gekostet hat und der Grundsatz
  dahinter. Eine Stelle, die du an zwei verschiedenen Tagen richtig gelöst hast, kommt nicht wieder; eine falsche
  Antwort kostet nichts, die Stelle kommt einfach noch einmal. Übungsstellungen und Spiele aus Lektionen kommen
  nicht hinein.
- **Spiel des Tages:** dasselbe Spiel für alle an einem Tag; beide Parteien zählen. Das Ergebnis lässt sich als
  Text kopieren (Windows).
- **Zählprobe:** drei Spiele zusehen, drei selbst spielen, jedes Mal die Augen der Gegenpartei. Sie misst, wo du
  stehst, und steht in der Kladde.
- **Abendprotokoll:** Nach Spielen am echten Tisch deine Zählung und das ausgezählte Ergebnis eintragen.
- **Blatt eingeben** (im Abendprotokoll): Tippe ein Blatt vom echten Tisch ein (jede Karte bis zu zweimal; ein
  dritter Tipp nimmt sie heraus), sag, wer herauskommt, und tippe „Auswerten“. Die App nennt Trümpfe, hohe Trümpfe,
  Fehl-Asse und fehlende Farben, die Spielpunkte im Schnitt für nichts, Re oder Kontra und „keine 90“ (mit beiden
  Kreuz-Damen: Hochzeit und stille Hochzeit) und das beste Solo, je mit einem kurzen Urteil. Gerechnet wird gegen die
  Bots dieser App (300 Verteilungen der übrigen Karten); das dauert ein paar Sekunden, der Bildschirm bleibt dabei
  bedienbar. Im Querformat stehen die Karten links, Auswertung rechts.
- **Kladde:** Trefferquote je Lektion, häufigste Fehlerart, Zählproben, Trefferquote am echten Tisch neben der in
  der App, die Einschätzung der Gewinnchance gegen das Ergebnis, die Abzeichen.
- **Serie:** zählt Übungstage; zwei freie Tage je Woche unterbrechen sie nicht, und wenn sie reißt, wird nichts
  weggenommen.

## Einstellungen

Vorgabe sind diese Hausregeln: ohne Neunen (40 Karten, 10 Stiche), die zweite Herz-Zehn sticht die erste, und
Schweine (beide Karo-Asse in einer Hand sind die höchsten Trümpfe), verdeckt ausspielbar: Sie gelten ab dem ersten
gespielten Karo-Ass. Jede Regel lässt sich umstellen: mit Neunen (48 Karten, 12 Stiche), erste Herz-Zehn gewinnt
(Turnierregel), Schweine vor dem ersten Stich ansagen oder ganz aus, Sonderpunkte an oder aus. Außerdem drei Lautstärken: Klänge (Karten, Richtig und Falsch; aus, leise, mittel, laut), Musik (aus, leise, mittel, laut; anfangs leise: Menü, Lektion und Tisch haben je ihre Musik, ein kurzes Stück nach gewonnenem Spiel und nach einer Turnierliste) und Stimmen (aus oder an: die Gegner sprechen ihre Ansagen und freuen oder ärgern sich ab und zu nach einem Spiel), Schriftgröße (100 bis 140 %), große Indizes, der Spickzettel im
freien Spiel, Tischdecke und Kartenrücken (das alte Blau, zwei eigene Muster – Grün mit Rauten, Nachtblau mit
Sternen –; weitere Tischdecken und der rote Rücken werden mit geschafften Lektionen frei). **Fortschritt exportieren/importieren** legt die Datei
`DokoCount-Fortschritt.json` in die Dokumente (Windows) bzw. in den App-Ordner auf dem Speicher
(`Android/data/app.dokocount.trainer/files`) und liest sie dort; so kommt der Stand vom Telefon auf den PC und zurück.

Im Querformat liegt beim Spielen der Tisch links und die Eingabe rechts. Dein Titel (vom Kiebitz zum Doko-Meister)
steht neben dem Ort deines Tisches auf der Startseite.

## Regeln

Die Regeln folgen den Turnier-Spielregeln des Deutschen Doppelkopf-Verbands (Stand 21.02.2026), mit den
Hausregeln oben als Vorgabe: ohne Neunen, zweite Dulle sticht die erste, Schweine verdeckt ausspielbar. Dabei verschieben sich die Zeitpunkte für An- und Absagen mit der
kleineren Hand (Re oder Kontra mit mindestens 9 von 10 Karten statt 11 von 12).

## Herkunft

Siehe `CREDITS.txt`.
