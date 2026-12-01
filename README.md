# Explorer2 – Version 40 – Windows 7 SP1 / Windows 10 x64

## Neu in Version 40

- Diese Dokumentation ist jetzt als `README.md` in Markdown formatiert; die bisherige Versionshistorie bleibt erhalten.
- Im Menü **?** wurde der alte Eintrag „Ist dies eine legale Windows-Kopie?“ entfernt. Hilfe, AQS-Suchfilter-Hilfe und Info bleiben verfügbar.
- Der Tab-Titel bleibt bei der Suche nach Dateien oder Ordnern der Name des tatsächlich geöffneten Suchbereichs. Bei zwei verschiedenen Bereichen wird weiterhin `Links | Rechts` angezeigt. Suchtext und AQS-Filter erscheinen nie als Tab-Titel. Wenn die native Shell einen früheren Suchordner ohne aktuellen Suchbereich erneut öffnet, wird der neutrale Titel „Suchergebnisse“ verwendet.
- Normale `.7z`- und `.7Z`-Dateien erscheinen jetzt wie ZIP-Archive im linken Navigationsbaum. Archive lassen sich aufklappen und die enthaltenen Ordner in der zuletzt aktiven Dateiansicht öffnen. Das Einlesen der Archivstruktur erfolgt bei Bedarf im Hintergrund und entpackt keine Dateien. Die Baumselektion folgt dem geöffneten Archivordner; F5 in der Archivansicht und Änderungen über die Archivansicht aktualisieren die Ordnerstruktur.
- Die bestehende native ZIP-Ansicht und echte Verzeichnisse mit der Endung `.7z` bleiben unverändert. Normale 7z-Archive verwenden weiterhin die interne Archivansicht und benötigen ein installiertes 7-Zip mit `7z.exe`. Der Navigationsbaum dient der Ordnernavigation; interne Archivänderungen und Drag-and-drop erfolgen weiterhin in der Dateiansicht. Reparse-Dateien werden nicht als interne 7z-Archivknoten angezeigt.

## Installation und Prüfung

`Explorer2.exe` aus dem ZIP entpacken und starten. Für 7z-Inhalte ist ein lokal installiertes [7-Zip](https://www.7-zip.org/) erforderlich.

Der Windows-x64-Crossbuild mit Ziel Windows 7 SP1 (`6.01`) und `-Wall -Wextra -Werror` war erfolgreich. Alle Host-Regressionssuiten einschließlich der neuen Baum- und Tab-Titel-Tests wurden erfolgreich ausgeführt (siehe `build-validation.txt`). Eine tatsächliche Windows-GUI-Prüfung und Ausführung von `7z.exe` unter Windows waren in der Buildumgebung nicht möglich.

### Manuelle Windows-Prüfung (v40)

1. Das Menü **?** öffnen: Der alte Windows-Echtheitsprüfungs-Eintrag fehlt, Hilfe, AQS-Hilfe und Info sind weiterhin vorhanden.
2. In einem Doppel-Tab zwei unterschiedliche Ordner öffnen. In beiden Dateiansichten unterschiedliche Suchbegriffe, Platzhalter und AQS-Filter eingeben, ändern und löschen. Tabwechsel, Esc, Zurück/Vorwärts und Suchfehler prüfen. Der Tab-Titel enthält weiterhin Ordnernamen bzw. den neutralen Titel, niemals die Suchabfrage.
3. Einen Ordner mit `.zip`, `.7z`, `.7Z`, einem echten Ordner namens `Test.7z` und einer gewöhnlichen Datei öffnen. Im linken Baum müssen die Archive und der echte Ordner angezeigt werden, nicht die gewöhnliche Datei. Auch einen Ordner prüfen, der ausschließlich 7z-Dateien enthält.
4. Ein 7z-Archiv mit verschachtelten und leeren Ordnern aufklappen. Ordner per Mausklick und Enter öffnen, zwischen den beiden Dateiansichten wechseln, die Baumselektion und die Tab-Titel prüfen. Auch ein Archiv aus der Dateiansicht oder über die Adresszeile öffnen.
5. Mit entbehrlichen Testarchiven F5, das Erstellen/Umbenennen/Löschen interner Ordner in der Archivansicht, fehlendes 7-Zip und beschädigte Archive prüfen. Ein ZIP-Archiv wie zuvor öffnen.

## Versionshistorie

## Explorer2 – Version 39 – Windows 7 SP1 / Windows 10 x64

## NEU IN VERSION 39

- Unter ? > AQS-Suchfilter – Hilfe... öffnet sich die integrierte deutsche
  Hilfe zu DateModified: und Size: mit kopierbaren Beispielen, Datums- und
  Größenbereichen, Vergleichsoperatoren und kombinierten Suchabfragen.
- Die vorhandene Windows-Hilfe und F1 bleiben unverändert. Die Hilfe ist
  ein lesbarer, scrollbarer Dialog; die Suche selbst wurde nicht verändert.

### MANUELLE WINDOWS-PRÜFUNG (v39)

- Menü ? öffnen, AQS-Suchfilter – Hilfe... auswählen. Prüfen, dass der
  Dialog die vollständige Hilfe zeigt, scrollt und Text per Strg+C kopiert.
- Mit Schließen, Esc und X beenden; Adress- und Suchfelder bleiben erhalten.
- Windows-Hilfe und F1 wie zuvor prüfen, auch bei geöffnetem 7z-Archiv.

## NEU IN VERSION 38

- Adress- und Suchfelder verwenden exakt denselben Win32-Combobox-Stil,
  dieselbe Schrift, dieselben Zeilen-/Editierfeldhöhen und denselben oberen
  Rand. Adressverlauf weiterhin mit Symbolen, Suchverlauf ohne Dateisymbole.
- Suchfilter werden als DateModified: und Size: eingefügt, ohne System.-Präfix.
  Mehrfaches Anwählen fügt denselben Filter nicht erneut ein. Bereits
  vorhandene Werte bleiben erhalten; alte direkt aufeinanderfolgende leere
  Filterduplikate derselben Art werden beim erneuten Anwählen bereinigt.
  Der Cursor steht nach Auswahl am Textende, ohne Markierung.
- Während einer Suchaktion bleibt der Adresstext unverändert (auch bei
  Suchergebnissen, Suchfehlern, Esc, Tabwechsel und 7z-Dateinamensuche).
  Erst eine tatsächliche Ordnernavigation bzw. explizite Adresseingabe darf
  das jeweilige Adressfeld wieder aktualisieren. Die Suche benutzt den
  zuletzt tatsächlich geöffneten Ordner als Suchbereich.
- Kurze Filternamen werden im Hintergrund in kanonische Windows-AQS-Namen
  umgesetzt. Für einfache, implizit mit UND verknüpfte Abfragen mit einem
  deutschen absoluten Änderungsdatum (TT.MM.JJJJ) werden native VT_FILETIME-
  Bedingungen aus lokalen Mitternachtsgrenzen erstellt. Für ein exaktes Datum
  zählt der gesamte Kalendertag, nicht nur eine Uhrzeit. Unvollständige und
  ungültige Datumsangaben werden nicht als Suchtext an Windows übergeben.
  Andere AQS-Syntax (z. B. relative Daten, OR/NOT, Klammerausdrücke) wird wie
  bisher an den Windows-Parser übergeben und hängt von dessen Gebietsschema ab.
  Die Windows-Suche muss verfügbar sein und den jeweiligen Bereich unterstützen.
  7z-Suche bleibt eine Dateinamensuche ohne AQS-Datums-/Größenfilter.

### BEISPIELE FÜR DAS SUCHFELD

```text
DateModified:20.05.2023               Ganzer 20. Mai 2023
DateModified:01.05.2023..31.05.2023   Mai 2023 einschließlich 31. Mai
DateModified:>=20.05.2023             Ab dem 20. Mai einschließlich
DateModified:<20.05.2023              Vor dem 20. Mai
*.pdf DateModified:20.05.2023         PDF-Suche mit Datumsfilter
Size:>100MB                          Größer als 100 MB (Windows-AQS)
Size:10KB..20KB                      Größenbereich (Windows-AQS)
```

Die Suche startet nach der Eingabepause oder mit Eingabe. Keine Leerzeichen
zwischen Filtername und Doppelpunkt. Ein Leerzeichen danach ist erlaubt.

### MANUELLE WINDOWS-7-/WINDOWS-10-PRÜFUNG (v38)

1. Beide Adress-/Suchpaare im normalen und maximierten Fenster, mit und ohne
   Tab-Leiste, bei verschiedenen DPI-Einstellungen und Splitterpositionen
   visuell vergleichen; Dropdowns und Verlaufssymbole prüfen.
2. Änderungsdatum oder Größe mehrfach anwählen: genau ein Filter pro Art,
   Cursor hinter letztem Zeichen. Auch vorhandene Filterwerte und Altverlauf
   mit System.-Präfix prüfen.
3. Testdateien mit Änderungsdatum 19., 20., 21.05.2023 anlegen. Mit
   DateModified:20.05.2023 suchen. Dateien vom gesamten 20.05. (inkl. spät am
   Abend) müssen gefunden werden, die beiden Nachbartage nicht. Tests auch mit
   Schaltjahren, Monatsgrenzen, Datumsbereich und kombiniertem Größenfilter.
4. Die Adressfelder vor und nach Filterauswahl, Eingabe, Suchergebnis, Fehler,
   Esc, Tabwechsel und 7z-Suche vergleichen: Text muss identisch bleiben.
   Anschließende echte Ordnernavigation muss den Adresstext aktualisieren.
5. Prüfen, dass Suchergebnisse weiterhin in der eigenen Explorer2-Ansicht
   erscheinen und kein externes Suchfenster geöffnet wird.
Die Hosttests und der Windows-x64-Crossbuild sind keine Windows-GUI-Prüfung.

### API-Referenzen (v38):

- <https://learn.microsoft.com/en-us/windows/win32/search/-search-3x-advancedquerysyntax>
- <https://learn.microsoft.com/en-us/windows/win32/api/structuredquery/nf-structuredquery-iconditionfactory-makeleaf>
- <https://learn.microsoft.com/en-us/windows/win32/api/structuredquery/nf-structuredquery-iconditionfactory2-createcompoundfromarray>

## HISTORISCH: NEU IN VERSION 36

- Beide Ordneransichten haben unmittelbar rechts neben der Adressleiste
  ein kleineres, eigenes Suchfeld. Die Suche startet nach 650 ms Pause
  oder mit Eingabe. Strg+F und F3 aktivieren das Suchfeld; Esc bzw. ein
  leeres Suchfeld kehren zum ursprünglichen Ordner zurück.
- Ordnersuchen nutzen die native Windows-Suche (search-ms/AQS) und deren
  Shell-Ansicht statt einer separaten Ergebnisliste. Dateinamen,
  Platzhalter und die von Windows unterstützten AQS-Filter können
  eingegeben werden; Ergebnisse erscheinen im selben Dateifenster.
  Die Suche ist auf den aktuellen Ordner mit Unterordnern beschränkt;
  Computer verwendet eine nicht ordnergebundene Windows-Suche.
- Der Suchfeldpfeil öffnet die zuletzt verwendeten Suchbegriffe und die
  Filter Änderungsdatum bzw. Größe. Die Filter fügen die kanonischen
  Eigenschaftsnamen System.DateModified: bzw. System.Size: zur manuellen
  Eingabe des Werts ein, z.B. System.Size:>100MB. Die Kalender-/Größen-
  Auswahlfenster des originalen Explorers werden nicht exakt nachgebildet.
- Die internen 7z-Ansichten durchsuchen rekursiv die bereits geladenen
  Dateinamen und zeigen die relativen Pfade der Treffer. Hier gelten nur
  Dateinamen, Teilstrings und * / ?; keine Inhaltssuche und keine AQS-
  Filter. Die Archivdateien werden für die Suche nicht entpackt.
- Die Pfeile an den beiden Adressfeldern öffnen jeweils die letzten 25
  erfolgreich geöffneten, unterschiedlichen Dateisystem-/Archivpfade,
  neueste zuerst. Ein Eintrag kann direkt gewählt werden. Adressen und
  Suchbegriffe haben getrennte Verläufe für links und rechts. Tabs teilen
  den Verlauf derselben Seite. Die Listen bleiben nach einem Neustart
  erhalten (HKCU\Software\Explorer2, AddressHistoryLeft/Right,
  SearchHistoryLeft/Right). Keine zusätzliche Prüfung von Netzpfaden beim
  Aufklappen. Die Adressfelder bleiben manuell editierbar.
- Für die zusätzliche Suchleiste beträgt die Mindestbreite jedes
  Dateifensters 260 Pixel. Bestehende Navigation, Tabs und 7z-Funktionen
  bleiben verfügbar. 7z-Unterordner können ausdrücklich über ihren
  gespeicherten Pfad geöffnet werden.
- Windows x64 Cross-Build mit Ziel Windows 7 SP1 erfolgreich. 40 Host-
  Regressionssuiten (29 C- und 11 Python-Tests) sowie ASan/UBSan für den
  neuen Such-/Verlaufstest erfolgreich. Kein zusätzliches DLL-Modul.
  Keine Windows-Laufzeit in der Buildumgebung: tatsächliche Suche,
  Dropdown-Verhalten und Windows-Shell-Integration müssen vor Ort
  getestet werden. Trefferumfang und Inhaltssuche hängen von Windows
  Search, Indexierung und installierten Filtern ab. Die native ZIP-
  Ansicht verwendet weiterhin die Windows-Shell; die Suche in ZIP-
  Einträgen ist nicht garantiert. Die neue Oberfläche ist funktional
  angelehnt, keine pixelgenaue Kopie des originalen Windows-7-Explorers.

### WINDOWS-TEST FÜR VERSION 36

- Links und rechts unterschiedliche Ordner mit Testdateien öffnen.
  Jeweils `*.txt` suchen; nur die betreffende Ansicht darf sich ändern.
  Treffer in Unterordnern, Größenfilter, Sonderzeichen und schnelle
  Änderungen des Suchtexts testen. Mit Esc zurück; Kontextmenüs und
  Dateiaktionen auf entbehrlichen Suchtreffern prüfen.
- Links mehr als 25 Ordner besuchen; den Adresspfeil öffnen, Reihenfolge
  und Grenze prüfen. Einen alten Eintrag erneut wählen; er muss nach
  oben wandern. Rechts muss ein unabhängiger Verlauf erhalten bleiben.
  Neustart, Tabwechsel und nicht erreichbare Netzwerkpfade prüfen.
- In einem Testarchiv nach einem verschachtelten Dateinamen suchen.
  Treffer öffnen, Eigenschaften aufrufen, einen Treffer herausziehen,
  Filter löschen und Unterordner über die Adresshistorie wieder öffnen.

## HISTORIE (Version 35 und älter)

## NEU IN VERSION 35

- Die Systemsteuerung wird nicht mehr als Element des linken
  Navigationsbaums unter Desktop angezeigt. Die Filterung erfolgt anhand
  der Shell-Identität (Known-Folder-PIDL und kanonische CLSIDs für die
  klassische und die Kategorieansicht), nicht anhand des Anzeigenamens.
- Echte Ordner mit dem Namen "Systemsteuerung", eigene Favoriten, die
  Dateifenster und der sonstige Zugriff auf die Windows-Systemsteuerung
  bleiben unverändert. Es werden keine Dateien oder Systemeinstellungen
  geändert. Der Filter gilt auch nach erneutem Einlesen des Desktop-Zweigs.
- Windows x64 Cross-Build mit Ziel Windows 7 SP1 erfolgreich. Alle 39
  Host-Regressionssuiten sowie der erweiterte Baumtest mit ASan/UBSan
  erfolgreich; kein zusätzliches DLL-Modul. Die tatsächliche Anzeige im
  Windows-Navigationsbaum bleibt vor Ort zu testen.

### WINDOWS-TEST FÜR VERSION 35

- Explorer2 öffnen, Desktop-Zweig aufklappen: kein Systemsteuerung-Eintrag.
  Nach F5 und Neustart kontrollieren; Computer, Netzwerk und Favoriten
  bleiben wie zuvor verfügbar. Bei Bedarf einen echten Desktop-Ordner
  namens Systemsteuerung anlegen und prüfen, dass er angezeigt wird.

## HISTORIE (Version 34 und älter)

## NEU IN VERSION 34

- Das Kontextmenü im internen 7z-Dateifenster enthält den Befehl
  "Nach oben" nicht mehr. Die Navigationsschaltfläche und Alt+Oben
  bleiben verfügbar.
- Am Ende des Kontextmenüs steht "Eigenschaften". Der Befehl öffnet
  ein modales Windows-Eigenschaftenblatt (PropertySheetW) mit der
  Registerkarte "Allgemein", entsprechend dem Stil der ZIP-Shellansicht.
  Auch Datei > Eigenschaften und Alt+Eingabe öffnen das Eigenschaftenblatt.
  Ohne Auswahl oder während eines laufenden Archivvorgangs ist der
  Befehl nicht verfügbar. Dateien, Ordner und Mehrfachauswahl werden
  unterstützt; bei Rechtsklick bleibt die bisherige Auswahlregel erhalten.
- Angezeigt werden Name, Dateityp und Symbol laut Windows-Zuordnung
  (bei einem einzelnen Eintrag), Archivpfad, unkomprimierte Größe in KB
  und exakt in Bytes, komprimierte Größe (wenn pro Datei eindeutig),
  Datei-/Ordneranzahl bei Ordnern und Mehrfachauswahl, die gespeicherten
  Zeitstempel (Geändert, Erstellt, Letzter Zugriff), Attribute sowie
  Verschlüsselungsstatus einer einzelnen Datei. Ordnergrößen und Zähler
  schließen Unterordner ein; Mehrfachauswahl summiert ohne Doppelzählung.
- Fehlende Metadaten werden als Strich angezeigt. Die gemeinsame gepackte
  Größe eines Solid-Blocks wird nicht fälschlich einer Datei zugeordnet;
  in diesem Fall steht "Nicht einzeln verfügbar". Komprimierte Größen
  für Ordner und Mehrfachauswahlen werden nicht angegeben. Die Eigenschaften
  beruhen auf dem zuletzt eingelesenen 7z-Verzeichnis; bei externen Änderungen
  vorher F5 drücken. Das Blatt ist schreibgeschützt (Umbenennen weiterhin
  über Kontextmenü/F2), es wird nichts entpackt oder am Archiv geändert.
- Cross-Build mit Ziel Windows 7 SP1 (Subsystem 6.01) erfolgreich; alle 39
  Host-Tests (28 C, 11 Python) erfolgreich. Kein zusätzliches DLL-Modul;
  die native PropertySheetW-Funktion stammt aus comctl32.dll. Dokumentation:
  https://learn.microsoft.com/en-us/windows/win32/controls/property-sheets
  Die tatsächliche Windows-GUI und 7-Zip-CLI konnten hier nicht ausgeführt
  werden. Die v33-Voraussetzungen (installiertes 7-Zip) bleiben bestehen.

### WINDOWS-TEST FÜR VERSION 34

- 7z-Archiv mit einer PDF-Datei, leerer Datei, leerem und verschachteltem
  Ordner öffnen. Rechtsklick > Eigenschaften: letzter Menüpunkt; kein
  Nach oben im Kontextmenü. Alt+Oben und Navigation weiter prüfen.
- Einzelfile, Ordner und mehrere Einträge (auch gemischt) auswählen und
  Eigenschaften mit Datei > Eigenschaften bzw. Alt+Eingabe vergleichen.
  Bei leerer Fläche darf keine alte Auswahl übernommen werden.
- Name, Typ/Symbol, Ort, Bytes, Zeitstempel und Attribute mit 7-Zip
  vergleichen; bei fehlenden Zeitstempeln Strich, keine erfundenen Daten.
  Die gepackte Größe bei nicht solider Kompression prüfen, bei Solid-Block
  muss der individuelle Wert als nicht verfügbar angezeigt werden.
- Lange Namen/Pfade (auch Umlaute) und Kopieren aus den schreibgeschützten
  Feldern prüfen. Dialog schließen, Auswahl und Archiv bleiben erhalten.
  Dateigröße und SHA256 des Archivs vor/nach Anzeigen müssen gleich sein.

## HISTORIE (Version 33 und älter)

## NEU IN VERSION 33

- Kontextmenü im internen 7z-Dateifenster: Löschen, Neuer Ordner,
  Umbennen (Beschriftung wie angefordert), SHA256 Summe in Zwischenablage
  kopieren. Rechtsklick markiert den angeklickten Eintrag vor Öffnen des
  Menüs; bei Rechtsklick auf eine bereits markierte Zeile bleibt die
  Mehrfachauswahl erhalten. Rechtsklick auf freien Platz hebt die Auswahl
  auf und ermöglicht das Anlegen eines Ordners im aktuellen Archivpfad.
- Löschen: Dateien und Ordner einschließlich Unterordnern, auch mehrere
  markierte Einträge, nach Sicherheitsabfrage. Entf löst denselben Befehl aus.
  Es wird ausschließlich im geöffneten Archiv gelöscht, nicht im Dateisystem.
  Änderungen im Archiv sind nicht über den Windows-Dateiverlauf umkehrbar.
- Neuer Ordner: Namensdialog, Ordner wird im aktuell angezeigten Archivordner
  angelegt. Umbennen: ein einzelner Datei- oder Ordnername kann geändert
  werden, inklusive Untereinträgen bei Ordnern; F2 öffnet denselben Dialog.
  Ungültige Namen und Kollisionen werden abgelehnt; nichts überschrieben.
  Nach erfolgreicher Anlage/Umbenennung wird der neue Eintrag markiert.
- Die drei schreibenden Befehle laufen wie Drag-and-drop im Hintergrund
  auf einer Kopie neben dem Original. Vor Ersetzung: 7z-Integritätstest,
  vollständiger Vergleich der erwarteten und tatsächlichen expliziten
  Einträge (Pfad, Typ, Größe), Identitätsprüfung des Originals. Bei Fehler
  bleibt das Original unverändert; die Arbeitskopie wird entfernt. Die
  Fortschrittsanzeige zeigt die aktuelle Phase. Schreibgeschützte Archive
  erlauben keine Bearbeitung. Verschlüsselte/spezielle Archive wie bisher
  nur ansehen. Für Schreiboperationen ist Platz für Arbeitskopien nötig.
- SHA256: für genau eine ausgewählte Datei, nicht für Ordner. Der Worker
  entpackt die unkomprimierten Dateiinhalte in eine private temporäre Datei,
  berechnet SHA-256 über die Windows CryptoAPI, entfernt die temporäre Datei
  und übergibt 64 kleingeschriebene Hex-Zeichen als Unicode-Text an die
  Zwischenablage. Das Archiv bleibt unverändert. Die Fortschrittsleiste
  zeigt Entpacken/Berechnen. Bei gesperrter Zwischenablage wird die Summe
  stattdessen in einer Meldung angezeigt, sofern die Ansicht sichtbar ist.
- Alle Archiveinträge zeigen Windows-Dateitypsymbole: echte kleine Symbole
  aus der Windows-Systembildliste, ermittelt über die Dateiendung, mit
  Standard-Dateisymbol für unbekannte Typen und Ordnersymbolen für Ordner.
  Symbole werden pro Dateiendung zwischengespeichert, ohne Dateien zu
  entpacken. Dateispezifische EXE-/ICO-Symbole, Vorschaubilder und Overlays
  werden nicht aus dem Archivinhalt ermittelt. Die Bildliste gehört Windows.
- Sortierbare Spalten, KB-Anzeige, Drag-and-drop, Fortschritt, Favoriten
  und die optionale Tab-Leiste aus den vorherigen Versionen bleiben erhalten.
- Cross-Build mit Ziel Windows 7 SP1 (Subsystem 6.01) erfolgreich; alle 37
  Host-Tests (27 C, 10 Python) erfolgreich. Kein zusätzliches DLL-Modul.
  Installation von 7-Zip (7z.exe) weiterhin erforderlich. Die Tests sind
  Policy-/Mock-/Quellcode-Tests; die Windows-GUI und tatsächliche 7-Zip-CLI
  konnten nicht ausgeführt werden. Download eines Linux-Testbinaries schlug
  fehl. Mit entbehrlichen Testarchiven vor produktivem Einsatz prüfen.

### WINDOWS-TEST FÜR VERSION 33

- Testarchiv mit mehreren Dateitypen (TXT, PDF, PNG, EXE, unbekannte Endung),
  leeren und verschachtelten Ordnern öffnen. Symbole mit Explorer vergleichen;
  Sortierung, erneutes Öffnen und F5 prüfen. Dateispezifische EXE-Symbole
  und Miniaturansichten sind nicht vorgesehen.
- Rechtsklick auf unterschiedliche Einträge und freie Fläche testen. Prüfen,
  ob die Auswahl vor dem Menü sichtbar ist. Löschen und Abbrechen mit einer
  Datei, mehreren Dateien, einem Ordner mit Unterordnern und dem letzten
  Eintrag im Archiv. Nach jeder Änderung Originalarchiv mit 7-Zip testen;
  nicht gewählte Dateien und Ordner müssen unverändert vorhanden sein.
- Neuen leeren Ordner im Archiv-Stamm und in einem Unterordner anlegen;
  vorhandene Namen und ungültige Zeichen ablehnen. Dateien/Ordner umbenennen,
  auch Leerzeichen, Umlaute, @ am Anfang und reine Groß-/Kleinschreibung.
  Testen, dass Ordnerinhalte folgen und Sortierung erhalten bleibt. Auch
  Archive mit impliziten Verzeichnissen prüfen; die Prüfung verhindert
  Ersetzung, falls 7-Zip die gewünschte Umbenennung nicht unterstützt.
- SHA256 für leere Datei und große Datei ausführen, Zwischenablage mit
  certutil -hashfile <entpackte Testdatei> SHA256 vergleichen. Hash-Menü
  bei Mehrfachauswahl und Ordnern deaktiviert. Geschützte Archive, geänderte
  Originale, fehlenden Speicherplatz, Abbruch des Namensdialogs und gesperrte
  Zwischenablage mit Testdaten prüfen. Fehler dürfen das Original nicht ändern.

## HISTORIE (Version 32 und älter)

## NEU IN VERSION 32

- Extras > Tab-Leiste anzeigen: neuer Menüpunkt mit Häkchen. Standardmäßig
  eingeschaltet. Die Einstellung wird als DWORD ShowTabBar unter
  HKEY_CURRENT_USER\Software\Explorer2 gespeichert. Ohne gültigen Wert
  bleibt die Leiste sichtbar. Beim Ausblenden werden Navigationsbaum,
  Adresszeilen, Trennleisten und Dateifenster nach oben erweitert; offene
  Tabs und ihre Inhalte bleiben erhalten. Strg+Tab / Strg+Umschalt+Tab,
  Strg+T und Strg+W bleiben auch ohne sichtbare Tab-Leiste verfügbar.
  Statusleiste und ihre Einstellung bleiben unabhängig.
- Bearbeiten > Rückgängig / Wiederholen sowie Strg+Z / Strg+Y außerhalb
  von Texteingaben verwenden nun bevorzugt die echte Windows-Desktop-
  Shellansicht (SHELLDLL_DefView). Explorer2 sucht sie beim Shellfenster
  bzw. in einem WorkerW desselben Prozesses. Die Befehle 28699 (Undo)
  und 28704 (Redo) werden per WM_COMMAND an diese Ansicht übergeben.
  Kein Fokuswechsel zum Desktop und keine simulierte Tastatureingabe.
  Das bisherige native Kontextmenü ist nur Rückfallweg, wenn kein
  Desktop-Befehl zugestellt werden kann. Nach erfolgreichem Einstellen
  in die Nachrichtenwarteschlange wird nicht zusätzlich ausgelöst.
  Ist die Desktop-Ansicht verfügbar, sind die Befehle im normalen
  Dateifenster anklickbar, auch wenn die Historie leer sein könnte.
  Explorer2 kann den Erfolg des Windows-Vorgangs nicht bestätigen.
  Es gilt weiterhin die Windows-Sitzungshistorie, keine eigene Historie;
  interne 7z-Änderungen werden dadurch nicht rückgängig gemacht.
- Diese Shell-Befehlsnummern sind nicht als öffentliche Undo/Redo-API
  dokumentiert. Ein entsprechender Windows-7-Erfahrungsbericht findet
  sich unter https://freecommander.eu/viewtopic.php?p=26127 .
  Windows selbst dokumentiert die sitzungsweite Undo-Historie seit Vista:
  https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-ifileoperation-setoperationflags
  Die tatsächliche Ausführung muss auf Windows 7 / 10 getestet werden.

### WINDOWS-TEST FÜR VERSION 32

- Bei Neuinstallation Extras öffnen: Tab-Leiste anzeigen ist angehakt.
  Abwählen; beide Dateifenster und Baum müssen den Platz nutzen. Mehrere
  Tabs mit Strg+T öffnen, per Strg+Tab wechseln, Strg+W prüfen, anschließend
  Leiste wieder einschalten. Inhalt und Reihenfolge dürfen sich nicht
  verändern. Einstellung abwählen, Anwendung schließen und neu starten;
  Leiste muss verborgen bleiben. Wieder anhaken und erneut starten.
- In einem entbehrlichen lokalen Testordner eine Datei umbenennen.
  Bearbeiten > Rückgängig wählen, tatsächlichen Dateinamen kontrollieren,
  anschließend Bearbeiten > Wiederholen wählen und wieder kontrollieren.
  Mit Strg+Z / Strg+Y wiederholen; zusätzlich eine Kopie/Verschiebung
  testen. Die Windows-Historie kann Vorgänge anderer Explorer-Fenster
  enthalten: für die Tests nur entbehrliche Dateien verwenden und keine
  anderen Dateioperationen zwischen Test und Undo/Redo durchführen.
- Cross-Build und 35 Host-Regressionstests erfolgreich; keine Windows-
  Laufzeitumgebung verfügbar. Zustellung der Befehle, Fensterlayout und
  Registry-Verhalten wurden mit Mock-APIs bzw. Host-Tests geprüft,
  die tatsächliche Dateivorgangsausführung ist nicht verifiziert.

## HISTORIE (Version 31 und älter; Undo/Redo-Implementierung überholt)

## NEU IN VERSION 31

- Bearbeiten > Rückgängig / Wiederholen nutzt die tatsächlich verfügbaren
  Windows-Shell-Befehle des aktiven normalen Dateifensters. Die Ermittlung
  berücksichtigt kanonische Verben (undo/redo) und lokalisierte Beschriftungen
  mit Vorgangsnamen (z. B. „Rückgängig: Verschieben“). Auch bei Fokus auf der
  Adresszeile ist der Menüpunkt ein Dateivorgang, kein Text-Rückgängig.
  Strg+Z / Strg+Y außerhalb von Texteingaben fragen das native Kontextmenü
  aktuell ab. Bei Texteingaben bleiben die normalen Tastaturfunktionen
  erhalten. Ohne verfügbaren nativen Vorgang bleibt der Menüpunkt deaktiviert.
  Explorer2 verwaltet keine eigene Windows-Dateivorgangshistorie; interne
  7z-Änderungen sind nicht Teil der Windows-Rückgängig-Historie.
- Beim Hinzufügen von Dateien/Ordnern in ein 7z-Archiv erscheint unten im
  jeweiligen Archivfenster eine Fortschrittsanzeige. Die Phasen Vorbereitung,
  Kopieren der Quelldateien, Kopieren des Archivs, Komprimieren, Prüfen,
  Übernehmen und Aufräumen sind getrennt beschriftet. Kopiervorgänge nutzen
  CopyFileExW-Bytes, Komprimieren und Prüfen die Prozent-Ausgabe von 7-Zip.
  Ohne Messwert läuft eine animierte Anzeige. Prozentwerte gelten für die
  jeweilige Phase bzw. beim Kopieren für die aktuelle Datei, nicht für den
  Gesamtvorgang. Die Arbeit bleibt im Hintergrund. Nach Erfolg oder Fehler
  verschwindet die Anzeige; die bisherige Kopie-Prüfung-Ersetzung bleibt.
- Im 7z-Fenster sind alle drei Spalten (Name, Typ, Größe) durch Klick auf
  den Spaltenkopf auf-/absteigend sortierbar. Ein Pfeil zeigt die Richtung.
  Die Sortierung bleibt bei F5, Ordnerwechseln im Archiv und nach dem
  Hinzufügen erhalten; Ordner bleiben vor Dateien. Sortieren verändert die
  Eintragsdaten nicht und behält die Auswahl. Typ zeigt die Dateiendung
  (z. B. TXT-Datei). Größe wird in KB (1024 Bytes, aufgerundet wie im
  Explorer) angezeigt; sortiert wird nach der exakten Bytezahl.
- Neue Win7-kompatible API-Importe: CopyFileExW, CreatePipe und
  SetHandleInformation. Kein zusätzliches DLL-Modul erforderlich.

### WINDOWS-TEST FÜR VERSION 31

- In einem entbehrlichen Testordner eine Datei umbenennen, kopieren,
  verschieben oder löschen. Bearbeiten > Rückgängig, dann Wiederholen
  wählen. Die Verfügbarkeit mit dem nativen Hintergrund-Kontextmenü
  vergleichen; Strg+Z und Strg+Y außerhalb eines Textfelds prüfen. Auch
  bei Fokus auf die Adresszeile müssen die Menübefehle Dateivorgänge sein.
- In einem Testarchiv Name, Typ und Größe je zweimal anklicken; Pfeil,
  Reihenfolge und Auswahl prüfen. Größen 0, 1, 1024, 1025 Bytes und >4 GB
  verwenden. F5 und Ordnerwechsel müssen die Sortierung erhalten.
- Eine große entbehrliche Datei in ein 7z-Testarchiv ziehen. Fortschritt
  und Responsivität beobachten; mit 7-Zip die hinzugefügten Daten prüfen.
  Doppelte Namen oder einen Schreibfehler testen: Original muss erhalten
  bleiben und die Anzeige muss nach Abschluss verschwinden.
- Tatsächliche Windows-GUI und 7-Zip-CLI-Laufzeittests sind in dieser
  Build-Umgebung nicht möglich. Host-Tests und Cross-Build siehe
  build-validation.txt. Vor produktivem Einsatz mit Testdaten prüfen.

## NEU IN VERSION 30

- Ein Rechtsklick auf einen Eintrag im Navigationsbaum (Favorit, Ordner,
  Laufwerk oder anderer Shell-Knoten mit Kontextmenü) markiert vor dem
  Öffnen des Kontextmenüs den angeklickten Eintrag sichtbar. Der Fokus
  liegt auf dem Baum; der aktive Ordner der Dateiansicht bleibt unverändert.
  Die Markierung bleibt auch beim Abbrechen und während der Löschbestätigung
  sichtbar. Das gilt ebenfalls für nicht erreichbare Netzwerkfavoriten.
  Die Baumposition bleibt erhalten. Erst eine tatsächliche Navigation,
  ein Wechsel der Dateiansicht oder F5 gibt die Baumsynchronisation frei.
- „Löschen“ entfernt bei Favoriten weiterhin nur die Verknüpfung, niemals
  den Zielordner. Bei normalen Ordnern bleiben die nativen Shell-Befehle
  unverändert. Wird ein angeklickter Eintrag vor dem Menüaufbau ersetzt
  oder entfernt, wird kein Kontextmenü für den veralteten Eintrag geöffnet.
- Windows-x64-Build und Host-Regressionstests: siehe build-validation.txt.
  Die tatsächliche Anzeige unter Windows ist noch zu prüfen.

### WINDOWS-TEST FÜR VERSION 30

- Einen anderen Ordner in der Dateiansicht öffnen, dann einen Favoriten,
  einen normalen Ordner und ein Laufwerk im Baum rechts anklicken. Vor
  Anzeige des Menüs muss genau der angeklickte Eintrag markiert sein;
  nach Esc bleibt er markiert, die Dateiansicht bleibt unverändert.
- Mit einem entbehrlichen Favoriten und Ordner „Löschen“ wählen, in der
  Bestätigung zunächst abbrechen. Die richtige Auswahl muss sichtbar
  bleiben. Danach nur den Testfavoriten entfernen; Zielordner und Inhalt
  müssen erhalten bleiben. Bei einem normalen Ordner gilt das native
  Windows-Löschverhalten. Auch einen Offline-Favoriten prüfen.
- Horizontale/vertikale Baumposition und ausstehende asynchrone Updates
  prüfen. Anschließend per Linksklick oder Enter navigieren und die
  gewohnte Synchronisierung der Baumselektion kontrollieren.

## NEU IN VERSION 29

- Das Kontextmenü eines Favoriten zeigt jetzt nur „Löschen“. Wie bisher
  wird ausschließlich die Favoriten-Verknüpfung entfernt.
- Der Favoriten-Stern ist ein direktes Drop-Ziel mit eigener Hervorhebung;
  Ordner aus der Dateiansicht oder dem Navigationsbaum werden dort am
  Anfang der Favoriten eingefügt. Einfügen zwischen Favoriten bleibt möglich.
- .7z-Dateien werden bei Doppelklick, Enter, Öffnen über das Hauptmenü
  oder Eingabe des vollständigen Archivpfades direkt im Explorer2-Bereich
  angezeigt. Die Windows-Dateizuordnung wird nicht verändert. Normale
  ZIP-Dateien und andere Formate behalten ihre bisherige Behandlung.
- Voraussetzung: installiertes 7-Zip mit 7z.exe (und zugehörigen DLLs),
  erhältlich unter https://www.7-zip.org/. Explorer2 sucht die Installation
  über Registry und Programme-Verzeichnisse. Es wird kein 7-Zip mitgeliefert.
- Archive besitzen eine eigene Dateiliste mit Ordnernavigation; Alt+Oben
  bzw. Zurück verlassen Unterordner bzw. das Archiv. F5 liest es neu ein.
- Dateien/Ordner von Explorer2 oder Windows Explorer in die Archivliste
  ziehen. Ablage auf einem Archivordner fügt in diesem Ordner hinzu.
  Gleichnamige vorhandene Einträge werden nicht überschrieben; die Quelle
  wird nicht gelöscht. Die Änderung erfolgt im Hintergrund an einer Kopie
  neben dem Original. Die Kopie wird mit 7-Zip getestet und neu eingelesen,
  bevor das Original ersetzt wird. Nicht gleichzeitig extern bearbeiten.
  Das Archivverzeichnis muss beschreibbar sein; ausreichend freier Platz
  wird sowohl dort als auch im temporären Verzeichnis benötigt.
- Dateien/Ordner aus dem Archiv ziehen: Beim ersten Ziehen Maustaste
  gedrückt halten, während die Auswahl entpackt wird; bei bereits
  losgelassener Taste dieselbe Auswahl erneut ziehen. Es werden Kopien
  abgelegt; das Archiv bleibt unverändert. Temporäre Kopien werden für
  die Dauer des Programms aufbewahrt. Öffnen einer einzelnen Datei
  verwendet eine temporäre Kopie; Änderungen werden nicht zurückgeschrieben.
- Verschlüsselte Archive und spezielle Einträge (z.B. symbolische Links)
  können nicht bearbeitet bzw. extrahiert werden. Nicht darstellbare oder
  unsichere Dateinamen werden abgelehnt. Temporäre Pfade unterliegen der
  klassischen Windows-Pfadlängenbegrenzung. Große Solid-Archive können
  beim Hinzufügen und Extrahieren längere Verarbeitungszeiten benötigen.
- Die Archivansicht verwendet keine nativen Ordner-Kontextmenüs; reguläre
  Windows-Ordner behalten ihre native Ansicht. Explizites „Öffnen mit“
  durch Windows oder externe Anwendungen wird nicht umkonfiguriert.

### VALIDIERUNG VERSION 29

- Windows x64 Cross-Build erfolgreich, Ziel Windows 7 SP1 (6.01).
- 31 Host-Regressionstests bestanden (siehe build-validation.txt).
- Kein Windows-Laufzeittest und kein tatsächlicher 7-Zip-CLI-Lauf in der
  Build-Umgebung verfügbar. Vor produktivem Einsatz mit Testarchiven
  prüfen, insbesondere Drag & Drop sowie Archivaktualisierung.

Die folgenden Abschnitte dokumentieren ältere Versionen. Aussagen zur
7z-Weitergabe an 7-Zip File Manager und zum längeren Löschen-Text sind
in Version 29 durch obige Änderungen ersetzt.

## NEU IN VERSION 28

- Ordner aus einer Dateiansicht oder einer kompatiblen OLE-Quelle können
  direkt an jeder Position unter Favoriten abgelegt werden. Die obere bzw.
  untere Hälfte eines Favoriten bestimmt die Einfügemarke davor bzw. danach.
  Auch die gesamte Zeile des Favoriten-Sterns ist ein Ablageziel (Einfügen
  am Anfang, wie bei der bisherigen manuellen Umsortierung). Mehrere Ordner
  werden in der Reihenfolge der Quelle eingefügt. Es werden nur neue
  .lnk-Dateien erstellt, keine Originalordner verschoben oder kopiert.
- Neue Favoriten werden unmittelbar in den vorhandenen Baum eingefügt.
  Auswahl, aufgeklappte Zweige, oberster sichtbarer Eintrag und horizontaler
  Bildlauf bleiben im nativen zulässigen Bereich erhalten. Automatische
  Synchronisation des Baums zum aktiven Dateifenster bleibt bis zur nächsten
  tatsächlichen Navigation, einem Fensterwechsel oder F5 gesperrt.
  Die exakte Reihenfolge wird sofort gespeichert (OrderV1).
- Beim Ziehen über Favoriten wird niemals der Zielordner über die Shell
  aufgelöst oder dessen nativer Drop-Handler aufgerufen. Die Verfügbarkeit
  wird unabhängig im Hintergrund geprüft. Ein defekter Netzwerkfavorit
  blockiert daher nicht die Einfügemarke oder das Vorbeiziehen. Ein
  Datei-Drop auf einen bereits geprüften Favoriten kann dessen Zielordner
  weiterhin verwenden; die native Aushandlung erfolgt erst beim Loslassen.
  Ordner-Drops innerhalb von Favoriten erstellen dagegen Verknüpfungen.
- Rechtsklick auf einen erreichbaren Favoriten verwendet das native
  Kontextmenü seines Zielordners. Der native Löschbefehl wird durch
  „Löschen (nur Favorit)“ ersetzt. Entf und Umschalt+Entf im Baum benutzen
  dieselbe sichere Entfernung. Unbekannte oder nicht eindeutig identifizierte
  Shell-Befehle sind aus Sicherheitsgründen deaktiviert. Bei noch nicht
  geprüften oder nicht erreichbaren Zielen bleibt „Entfernen“ verfügbar.
  Die Entfernung löscht ausschließlich die geprüfte .lnk-Datei oder blendet
  einen virtuellen Favoriten aus; niemals den Zielordner. Die übrigen
  Baumknoten bleiben erhalten.
- Kein neuer Windows-API-Import. Der x64-Build hat weiterhin das Ziel
  Windows 7 SP1 (Subsystem 6.01). Ein zuvor erreichbares Netzwerkziel kann
  nach der Hintergrundprüfung ausfallen; ein bewusstes Öffnen, Kontextmenü
  oder tatsächlicher Datei-Drop kann dann weiterhin von der Windows-Shell
  verzögert werden. Das reine Darüberziehen löst keine Zielabfrage aus.

### LAUFZEITPRÜFUNG VERSION 28 (unter Windows noch ausstehend)

1. Tiefen Ordner öffnen, den Baum vertikal und horizontal scrollen, und
   Ordner auf Stern, vor/zwischen/nach Favoriten ziehen. Einfügemarke,
   Auswahl, Bildlauf und aufgeklappte Zweige prüfen; neu starten.
2. Test mit mehreren Ordnern, kollabiertem Stern, gleichnamigen Ordnern
   und einem getrennten Netzlaufwerk bzw. nicht erreichbaren UNC-Link.
   Über den defekten Favoriten hinwegziehen, dort einfügen, abbrechen und
   weiterziehen. Die Oberfläche darf dabei nicht auf das Ziel warten.
3. Rechtsklick auf einen erreichbaren lokalen Favoriten, native Befehle
   prüfen, dann „Löschen (nur Favorit)“ zunächst abbrechen und bestätigen.
   Originalordner und Dateien müssen unverändert vorhanden sein. Dasselbe
   mit Entf/Umschalt+Entf und einem defekten Netzfavoriten durchführen.
4. F5, Neustart, vorhandene Favoriten umsortieren, gewöhnliche Datei-Drops
   auf echte Ordner und auf erreichbare Favoriten prüfen. Bei Verbindungs-
   änderungen kann eine neue Hintergrundprüfung/F5 erforderlich sein.

## NEU IN VERSION 27

- Beim Ablegen eines Ordners auf Favoriten werden neue Verknüpfungen in
  den bestehenden Navigationsbaum eingefügt, ohne den Baum neu aufzubauen.
  Die bisherige Auswahl, aufgeklappte Zweige und der sichtbare obere
  Eintrag bleiben erhalten. Die horizontale Bildlaufposition wird im
  verfügbaren Bereich wiederhergestellt. Es erfolgt keine automatische
  Navigation zum aktiven Dateifenster nach dem Hinzufügen.
- Manuell sortierte Favoriten bleiben in ihrer Reihenfolge; neue Einträge
  werden angehängt und die Reihenfolge wird gespeichert. Ohne eigene
  Sortierung gilt wie bisher die Standardsortierung.
- Normales Drag-and-drop, F5, Kamera-Erkennung, Dateiansichten und übrige
  Funktionen bleiben unverändert. Keine neuen Windows-API-Importe.

### LAUFZEITPRÜFUNG VERSION 27 (noch ausstehend)

1. Unter Windows 7 SP1 und Windows 10 einen tiefen Ordner in einer
   Dateiansicht öffnen, links zu Favoriten scrollen und einen Ordner auf
   Favoriten ziehen. Der Baum darf nicht zum geöffneten Ordner springen.
2. Mit mehreren Ordnern wiederholen. Auswahl, aufgeklappte Zweige und
   horizontale Bildlaufposition kontrollieren. Auch mit eingeklappten
   Favoriten und eigener Sortierung prüfen; danach neu starten.
3. Normale Datei-Drag-and-drop-Vorgänge, Abbruch, Entfernen von Favoriten
   und F5 weiterhin wie zuvor prüfen.

## NEU IN VERSION 26

- Die Reihenfolge der Favoriten im linken Navigationsbaum wird sofort nach
  erfolgreichem Verschieben dauerhaft pro Windows-Benutzer gespeichert.
  Registry: HKCU\Software\Explorer2\Favorites, OrderV1 (REG_MULTI_SZ).
  Die Identität basiert auf dem Dateinamen der Verknüpfung im Links-Ordner
  bzw. auf einem stabilen Schlüssel für Kürzlich und Desktop. Neue Favoriten
  werden angehängt; entfernte Favoriten werden nicht neu erzeugt. Die bereits
  in älteren Versionen verlorene Reihenfolge lässt sich nicht rekonstruieren:
  Favoriten einmal neu anordnen. Danach bleibt die Reihenfolge erhalten.
  Ältere Hinweise zur nur sitzungsbezogenen Speicherung sind überholt.
  Die Anordnung der Icons im nativen Favoriten-Dateifenster wird weiterhin
  von der Windows-Shell verwaltet (diese Änderung betrifft den linken Baum).
- Computer im Navigationsbaum wird anhand der Shell-Identität erkannt,
  unabhängig von der Sprache oder der Bezeichnung (z. B. Dieser PC).
  Der Baum verwendet dort und in den Zweigen virtueller tragbarer Geräte
  die Shell-Browse-Enumeration (Ordner und Nichtordner), statt nur der
  eingeschränkten Navigations-Enumeration. Navigierbare Kamera- und
  Speicherobjekte werden berücksichtigt, auch ohne Laufwerksbuchstaben
  oder SFGAO_HASSUBFOLDER; gewöhnliche Dateien werden nicht aufgenommen.
  Geräte werden anhand ihrer PIDLs mit dem nativen Dateifenster geöffnet.
- Solange Computer im linken Baum aufgeklappt ist, wird der Zweig etwa
  alle fünf Sekunden nach Abschluss der vorherigen Abfrage im Hintergrund
  aktualisiert. Beim erneuten Aufklappen wird ebenfalls geprüft. Bestehende
  Baumknoten bleiben erhalten, neu erkannte Geräte werden eingefügt und
  getrennte Geräte entfernt. Fehlerhafte/abgebrochene Abfragen ersetzen
  den bestehenden Zweig nicht. Die normale Ordner-Enumeration bleibt gleich.
- Keine neue DLL oder zusätzliche Windows-API erforderlich. Windows 7 SP1
  x64 bleibt Build-Ziel. Native Dateiansichten, Menüs, Layout und sämtliche
  sonstigen Funktionen aus v25 bleiben unverändert.

### LAUFZEITPRÜFUNG VERSION 26 (noch ausstehend)

1. Unter Windows 7 SP1 und Windows 10 im linken Baum mehrere Favoriten
   verschieben, Programm schließen und neu starten. Reihenfolge prüfen,
   F5 drücken, einen neuen Favoriten hinzufügen und einen Testfavoriten
   entfernen. Erneut starten. Auch Umlaute im Verknüpfungsnamen testen.
2. Canon PowerShot S5 IS und PowerShot A650 IS per USB anschließen und in
   Wiedergabe-/PC-Verbindungsmodus schalten, sofern das Gerät dies verlangt.
   Wenn die Kamera in der nativen Computer-Ansicht angezeigt wird, links
   Computer aufklappen. Kamera und verfügbare Speicherordner prüfen, dann
   auswählen und im nativen Dateifenster öffnen. Beide Geräte einzeln testen.
3. Computer aufgeklappt lassen und Kamera ab-/anstecken. Prüfen, ob der
   linke Baum nach erfolgreicher Hintergrundabfrage aktualisiert wird, ohne
   andere Einträge zu verschieben. Auch bei langsamen Netzlaufwerken testen.
   Die Darstellung hängt weiterhin von den Windows-Gerätetreibern und der
   Shell-Namespace-Erweiterung ab. Es werden keine Kameratreiber installiert.
4. F5 und gewöhnliche Laufwerke/Ordner, ZIP, 7z, Statuszeile, Adressfelder
   und die bisherigen Funktionen prüfen. Keine echten Dateien verändern.

Die Kompilierung und Host-Tests mit simulierten COM/Win32-Aufrufen sind
bestanden. Es steht keine Windows-Laufzeit und keine physische Kamera zur
Verfügung; eine vollständige Laufzeitkompatibilität kann hier nicht bestätigt
werden. Siehe build-validation.txt.

## NEU IN VERSION 25

- Dunkles Design vollständig aus dem Programm und aus Extras entfernt.
  Die ursprüngliche helle Darstellung aus v23 wird wieder verwendet.
  Ein eventuell gespeicherter Wert DarkDesign wird ignoriert.
- Extras: Fenster unter Cursor scrollen bleibt ein direkt anklickbarer
  Menüeintrag mit Häkchen (Standard: aktiviert). Die bisherige Einstellung
  bleibt beim Neustart erhalten.
- Beide Adressfelder: Erster Mausklick markiert den vollständigen Pfad.
  Bei fokussiertem Feld löscht ein Klick in den freien Bereich rechts neben
  dem sichtbaren Pfad die Markierung und setzt den Cursor ans Textende.
  Ein Doppelklick auf einen Pfadbestandteil markiert nur diesen Bestandteil.
  Backslashes sind nicht Teil der Markierung. Die tatsächliche Schriftbreite
  und horizontale Bildlaufposition des EDIT-Steuerelements werden berücksichtigt.
- 7z-Archive: Doppelklick oder Enter auf einem einzeln ausgewählten .7z-Archiv
  in einer der nativen Dateiansichten. Ein vollständiger .7z-Pfad kann auch
  in die Adresszeile eingegeben und ausdrücklich mit Enter geöffnet werden.
  Die automatische Pfadprüfung beim Tippen startet kein externes Programm.
  Wenn ein Windows-Shell-Anbieter .7z bereits als Ordner bereitstellt,
  bleibt die native Navigation erhalten. Andernfalls startet Explorer2 den
  installierten 7-Zip File Manager (7zFM.exe), sofern gefunden, auch ohne
  Dateizuordnung zu 7-Zip. Alternativ wird die vorhandene Dateizuordnung
  verwendet. 7-Zip ist nicht im ZIP enthalten. Installationspfade werden aus
  den 7-Zip-Registry-Einträgen und Program Files gelesen, nicht aus dem
  aktuellen Arbeitsverzeichnis. Netzwerk-/Dateiprüfung und Programmstart
  laufen im Hintergrund. Das Archiv wird nicht automatisch entpackt oder
  verändert; System-Dateizuordnungen und Registry-Einträge von 7-Zip werden
  nicht geändert.
- Wichtig: Windows 7/10 stellt selbst keine native 7z-Ordneransicht zur
  Verfügung. Ohne passenden Shell-Namespace-Anbieter ist die 7z-Unterstützung
  ein externer Öffnungsvorgang, KEIN integrierter Archivbrowser. ZIP bleibt
  wie bisher in der nativen Windows-Ordneransicht. Eine .7z-Shell-Erweiterung
  muss separat installiert werden, wenn Archive in den Dateifenstern wie
  ZIP-Ordner erscheinen sollen. Die Erweiterung selbst ist nicht Bestandteil
  des Builds und nicht getestet. 7-Zip: https://www.7-zip.org/
- Die sonstigen Funktionen aus v23 bleiben erhalten; insbesondere die native
  Ordneransicht, die einzeilige Statusleiste mit Metadaten, die Netzlaufwerk-
  Hintergrundprüfungen, die Desktop-/Downloads-Korrektur und die Trennleisten.

### LAUFZEITPRÜFUNG VERSION 25 (noch ausstehend)

1. Unter Windows 7 SP1 und Windows 10 das Programm starten. Extras prüfen:
   Scroll-Häkchen umschalten, schließen, neu starten. Kein Dunkles Design.
2. In beiden Pfadfeldern zuerst klicken, dann rechts neben den Text klicken.
   Doppelklick auf einzelne Namen, Leerzeichen, UNC-Pfade und lange horizontal
   gescrollte Pfade prüfen. Tastaturmarkierung, Strg+L und Einfügen prüfen.
3. ZIP-Archiv wie zuvor öffnen. Ein gewöhnliches .7z mit installiertem
   7-Zip und ohne .7z-Dateizuordnung doppelklicken; Enter und Adresszeile
   ebenfalls prüfen. Mit Leerzeichen/Unicode und beiden Dateifenstern testen.
   Ohne 7-Zip vorhandene Dateizuordnung oder fehlenden Handler prüfen.
   Falls ein 7z-Namespace-Anbieter installiert ist: native Ordnernavigation
   mit Vor/Zurück und Aufwärts prüfen. Ordner mit Namen Test.7z, Dateien mit
   anderen Endungen und Mehrfachauswahl dürfen nicht abgefangen werden.
4. Abbruch bzw. Schließen eines Tabs bei einer langsamen Netzwerkdatei prüfen.
   Der Prozess darf beim Schließen nicht auf einen Worker warten. Bereits
   gestartete externe Archivprogramme werden nicht beendet.
5. Kontextmenüs und Dateioperationen der nativen Ansichten erneut prüfen.
   Der Cross-Build und die gemockten Hosttests sind keine Windows-GUI-Tests.

## HISTORIE (Version 23 und älter; frühere Funktionen sind teilweise überholt)

## Explorer2 – Version 23 – Windows 7 SP1 / Windows 10 x64

## NEU IN VERSION 23

- Desktop und Downloads: Auflösung der registrierten Windows-Ordner (auch
  umgeleitete Ordner) über die seit Windows Vista vorhandenen Known-Folder-APIs.
  Nicht auflösbare bzw. nicht erreichbare Favoriten mit diesen Namen können
  auf den entsprechenden registrierten Benutzerordner zurückfallen. Für diese
  beiden Ziele werden die von Windows bereitgestellten PIDL-Varianten geprüft;
  andere Ordner behalten die bisherige Navigationsprüfung.
- Statusleiste: weiterhin eine Zeile (24 Pixel) mit getrennten Elementzahlen.
  Bei genau einem ausgewählten Element werden verfügbare Eigenschaften angezeigt:
  Bilder: Breite × Höhe in Pixeln; Audio: kbit/s und Länge; Videos: Auflösung,
  Bitrate und Länge; außerdem Dateigröße und Typ, soweit vorhanden. Die Abfrage
  erfolgt in zwei separaten Hintergrund-Worker-Slots. Bei einer Mehrfachauswahl
  bleibt die Auswahlzahl erhalten; veraltete Ergebnisse werden verworfen.
  Die Anzeige hängt von den installierten Windows-Eigenschaftshandlern ab und
  kann bei schmalen Dateifenstern gekürzt sein.
- Ein Klick in eine der beiden Adresszeilen markiert den vollständigen Inhalt.
  Tastatur- und Zwischenablagefunktionen bleiben unverändert.
- Keine weitere Änderung am Layout, an der nativen Windows-Ordneransicht oder
  an den Menüs. Windows-7-SP1-x64-Buildziel unverändert. Cross-Build und
  Host-Regressionstests bestanden; eine Laufzeitprüfung unter Windows 7 und 10
  ist noch erforderlich.

## NEU IN VERSION 22

- Die benutzerdefinierte Dateiansicht aus Version 21 wurde vollständig
  zurückgenommen. Beide Dateifenster verwenden ausschließlich den nativen
  Windows ExplorerBrowser, auch für normale Dateisystemordner.
- Der virtuelle Ordner „..“ wurde vollständig aus der Dateiansicht entfernt,
  einschließlich der früheren angehefteten Zeile. Die native Ansicht nutzt
  die gesamte verfügbare Fläche ohne Leerzeile. Die Aufwärts-Schaltfläche
  und Alt+Pfeil nach oben bleiben erhalten.
- Kein Umschalter für die benutzerdefinierte Dateiansicht mehr. Sortierung,
  Ansichten, Gruppierung, Kontextmenüs und Dateioperationen werden wieder
  durch die native Windows-Shell bereitgestellt.
- Die einzeilige Statusleiste aus Version 21 bleibt: 24 Pixel, getrennte
  Elementzahlen beider Dateifenster, Auswahlzahl bzw. Ordner/Statusmeldung.
- Hintergrundprüfungen für Netzlaufwerke und die übrigen Funktionen aus
  Version 20 bleiben erhalten. Native Shell-Aufrufe können weiterhin warten.
- Frühere Einstellungen bleiben erhalten; ein eventuell gespeicherter
  Schalter für die benutzerdefinierte Ansicht wird nicht mehr ausgewertet.

### INSTALLATION

Explorer2.exe aus dem ZIP entpacken und starten. Keine Installation oder
Administratorrechte erforderlich. Die originale explorer.exe nicht ersetzen.

### WINDOWS-7-LAUFZEITPRÜFUNG (noch ausstehend)

Normale und virtuelle Ordner öffnen, alle Ansichten wechseln, Spalten,
Gruppierung, Shell-Kontextmenüs und Dateivorgänge mit Testdateien prüfen.
Kein „..“-Eintrag und kein Leerraum oberhalb der Shell-Ansicht. Aufwärts,
TAB/F6, Tabwechsel, Trennleisten, Statusleiste (auch schmale Fenster) und
Mausradsteuerung prüfen. Nicht erreichbare Netzlaufwerke testen. Der x64-
Crossbuild und Hosttests ersetzen keinen Windows-7-Laufzeittest.

## HISTORIE (Version 20 und älter; frühere Funktionen und Maße sind teilweise überholt)

## Explorer2 – Version 20 – Windows 7 SP1 x64

## NEU IN VERSION 20

Netzwerkzugriffe: Die Pfadauflösung, Erreichbarkeitsprüfung vor der
Ordnernavigation, Auflösung von Favoritenverknüpfungen, Enumeration des
Navigationsbaums und Abruf der Baumsymbole werden in Hintergrundthreads
vorbereitet. Während der Prüfung bleibt die bisherige Ansicht sichtbar.
Veraltete Anforderungen werden verworfen. Bei nicht erreichbaren Zielen
erscheint ein Hinweis im Statusbereich. Die Anwendung wartet beim Schließen
nicht auf diese Hintergrundthreads. Navigation, Baumerweiterung und
Symbolabfragen haben voneinander unabhängige, begrenzte Worker-Kontingente.
Bei dauerhaft blockierten Workern kann sich die Ausführung weiterer Aufträge
in derselben Kategorie verzögern.

Die nativen ExplorerBrowser-Steuerelemente bleiben auf dem UI-Thread.
Daher ist die vollständige Freiheit von Blockierungen nicht garantiert:
insbesondere das erstmalige Öffnen von Computer, die native Shell-Navigation
nach erfolgreicher Prüfung, Shell-Erweiterungen, Kontextmenüs,
Aktualisierungen und Dateioperationen können weiterhin synchron warten.
Native Dateisystem-Autovervollständigung im Adressfeld ist deaktiviert;
die verzögerte Navigation bei der Eingabe eines gültigen Pfads bleibt.
Bei neuen Tabs wird Computer zuerst geöffnet, danach der Zielordner
geprüft; Computer kann daher zusätzlich im Verlauf stehen. Die Baumzuordnung
benutzt zwischengespeicherte PIDLs statt synchroner kanonischer Vergleiche;
bei manchen virtuellen Ordnern kann die automatische Markierung abweichen.

Der Statusbereich ist jetzt ein durchgehender, 48 Pixel hoher Detailbereich
mit hellblauem Farbverlauf, Ordnersymbolen und separaten Elementzahlen für
beide Dateifenster. Er zeigt auch die Anzahl ausgewählter Elemente bzw.
Statusmeldungen. Der Stil ist an Windows 7 angelehnt, nicht pixelidentisch.
Es werden keine zusätzlichen Netzwerkzugriffe für Miniaturansichten oder
Dateieigenschaften aus dem Zeichenhandler ausgelöst.

„..“ befindet sich im gemeinsamen rahmenlosen Dateifenster-Host, ohne
zusätzlichen Trennstrich. Darstellung und Symbolgröße folgen nach Möglichkeit
der aktuellen Ansicht. Technische Einschränkung: „..“ bleibt ein eigenes
angeheftetes Ein-Element-Listensteuerelement und kein echtes Element der
nativen Shell-Liste. Es gehört daher nicht zum selben Scroll- oder Symbolraster.
Die öffentliche ExplorerBrowser-Schnittstelle bietet keine sichere Möglichkeit,
ein künstliches Element in eine gewöhnliche Shell-Ordneransicht einzufügen.
Eine vollständige Umsetzung als normaler Eintrag würde eine eigene
Ordneransicht bzw. einen Namespace-Provider erfordern. „..“ bleibt von
Dateioperationen und Elementzählung ausgeschlossen.

Die Validierung erfolgt durch den x64-Crossbuild und Host-Tests mit
simulierten Win32-/COM-Funktionen. Ein Laufzeittest unter Windows 7 mit
langsamen bzw. nicht erreichbaren Netzlaufwerken ist noch erforderlich.

## HISTORIE / INSTALLATION (Version 19 und älter)

## Explorer2 – Version 19 – Windows 7 SP1 x64

### INSTALLATION

Explorer2.exe in einen beliebigen Ordner entpacken und starten.
Keine Installation, keine Administratorrechte, keine .NET-Laufzeit
und keine Visual-C++-Redistributable erforderlich. Die originale
C:\Windows\explorer.exe bleibt unverändert. Nicht damit ersetzen!
Zunächst in einer Windows-7-Test-VM mit Testdateien ausprobieren.

## NEU IN VERSION 19

In beiden Dateifenstern erscheint oberhalb der nativen Shell-Ansicht eine
kleine virtuelle Ordnerzeile „..“ mit einem Ordnersymbol, sofern Windows
für den aktuellen Ordner eine übergeordnete Ebene meldet. Doppelklick oder
Eingabetaste öffnet diese Ebene im jeweiligen Dateifenster. Die Zeile ist
kein echtes Dateisystemobjekt, wird nicht als Element mitgezählt und lässt
sich weder kopieren noch löschen oder umbenennen. Bei Tab / Umschalt+Tab
wird sie berücksichtigt; F6 wechselt weiterhin nur die beiden eigentlichen
Dateifenster. „..“ kann auch in die Adresszeile eingegeben und ausdrücklich
mit Eingabe bestätigt werden. Die Zeile bleibt oberhalb der Shell-Ansicht
angeheftet; sie ist kein sortierbares Symbol innerhalb der Shell-Ansicht.

Extras > Fenster unter Cursor scrollen > Ja / Nein
Standard bei erster Ausführung: Ja. Bei Ja werden vertikale und horizontale
Mausradnachrichten innerhalb des eigenen Hauptfensters an das unter dem
Mauszeiger liegende Steuerelement weitergeleitet, ohne den Fokus ausdrücklich
zu setzen. Die Navigationsleiste und beide Dateifenster werden unterstützt.
Bei Nein werden die Nachrichten unverändert an Windows weitergegeben.
Menüs, Dialoge, laufende Drag-Operationen und andere Programme werden nicht
umgeleitet. Die Einstellung wird sofort unter
HKEY_CURRENT_USER\Software\Explorer2 gespeichert (DWORD ScrollWindowUnderCursor,
0 = Nein, 1 = Ja), und beim nächsten Start geladen. Bei einem Schreibfehler
wird ein Hinweis angezeigt; die Auswahl gilt dann nur für diese Sitzung.
Die systemweite Windows-Mausradeinstellung wird nicht geändert.

Datei > Öffnen heißt jetzt „Mit explorer.exe öffnen“. Die bestehende
Shell-Open-Funktion für die aktuelle Auswahl bleibt unverändert. Die
Originalmenü-Ressource bleibt erhalten; die beiden Änderungen am Menü werden
bei der Installation des Anwendungsmenüs zur Laufzeit vorgenommen.

## NEU IN VERSION 18

Rechtsklick auf einen Eintrag unter Favoriten im Navigationsbaum öffnet
nun das Menü „Entfernen“. Der Eintrag wird erst nach Bestätigung entfernt.
Bei einer normalen .lnk-Verknüpfung im persönlichen Links-Ordner wird nur
diese Verknüpfungsdatei dauerhaft gelöscht (nicht in den Papierkorb
verschoben). Der verknüpfte Zielordner und dessen Dateien bleiben unverändert.
Die Löschung verwendet den ursprünglich ermittelten Dateinamen und prüft
vor und nach dem Bestätigungsdialog, dass die Datei tatsächlich eine
gewöhnliche Verknüpfung ist. Verzeichnisse und Reparse Points werden niemals
mit diesem Befehl gelöscht; solche Einträge werden nur im Explorer2-Baum
ausgeblendet. „Kürzlich“ und „Desktop“ als virtuelle Ersatz-Einträge lassen
sich ebenfalls entfernen. Deren Ausblendung bleibt bei F5 und Neustart erhalten.
Die Einstellungen zum Ausblenden werden ausschließlich unter
HKEY_CURRENT_USER\Software\Explorer2\Favorites gespeichert. Die Einstellungen
von Windows Explorer werden nicht verändert. Neue echte Verknüpfungen werden
auch dann angezeigt, wenn der virtuelle Standard-Eintrag ausgeblendet ist.
Ein geöffneter Favoriten-Dateibereich wird nach dem Entfernen aktualisiert.
Normale Ordner im Navigationsbaum behalten ihre nativen Kontextmenüs.

### WINDOWS-7-PRÜFUNGEN FÜR VERSION 18

- Entbehrlichen Testordner zu Favoriten hinzufügen. Rechtsklick auf den
  Favoriten, „Entfernen“, zunächst Nein, dann Ja. Den Links-Ordner und den
  ursprünglichen Zielordner kontrollieren. Nur die .lnk-Datei darf fehlen.
- Kürzlich bzw. Desktop entfernen, mit F5 aktualisieren und neu starten.
  Die virtuellen Ersatz-Einträge dürfen nicht wieder erscheinen. Andere
  Einträge und der Desktop-Hauptzweig müssen unverändert bleiben.
- Bei nicht löschbaren Verknüpfungen muss eine Fehlermeldung erscheinen.
  Bei tatsächlichen Ordnern in Links darf nur der Baumeintrag verschwinden.
- Die beiden horizontalen Bildlaufleisten, freie Favoriten-Reihenfolge und
  getrennten Elementzahlen aus Version 17 ebenfalls in der Windows-7-VM testen.

## NEU IN VERSION 17

Im linken Navigationsbereich gibt es zusätzlich oben eine native horizontale
Bildlaufleiste. Die bisherige untere horizontale Bildlaufleiste bleibt
unverändert erhalten. Beide verwenden den tatsächlichen Bereich und die
Position des Navigationsbaums. Der obere Regler wird bei Änderungen der
Baumbreite, beim Öffnen/Schließen von Zweigen und beim Scrollen nachgeführt.
Wenn kein horizontales Scrollen nötig ist, ist der obere Regler deaktiviert.

Unter Favoriten werden Verknüpfungen mit dem unveränderten Basissymbol aus
der Systembildliste ohne Verknüpfungspfeil dargestellt. Die tatsächliche
Verknüpfung und das Ziel bleiben unverändert. Favoriten (auch Kürzlich und
Desktop innerhalb von Favoriten) lassen sich mit der linken Maustaste vor
oder hinter einen anderen Favoriten ziehen. Eine Einfügemarkierung zeigt
an, wo der Eintrag eingefügt wird. Esc oder Loslassen außerhalb der Liste
bricht den Vorgang ab. Der Desktop-Hauptzweig und die Favoriten-Überschrift
werden nicht verschoben. Die Reihenfolge bleibt bei F5 und beim Hinzufügen
neuer Favoriten während der laufenden Programmsitzung erhalten. Beim nächsten
Programmstart gilt wieder die Standardreihenfolge (keine Speicherung der
Benutzerreihenfolge auf der Festplatte oder in der Registry).

Beim Öffnen des Favoriten-Ordners in einer Dateiansicht werden zusätzlich
IFolderViewOptions (FVO_CUSTOMPOSITION, FVO_CUSTOMORDERING) angefordert.
In Symbolansichten werden die automatischen Anordnungs-/Rasterflags der
Shell, soweit unterstützt, deaktiviert. Die Shell kann diese Optionen
ablehnen. Die Entfernung des Verknüpfungspfeils betrifft den selbst
verwalteten Navigationsbaum, nicht die von Windows gezeichneten Symbole
in einer nativen Datei-/Ordneransicht. Die Ansichtseinstellungen anderer
Ordner und die Windows-Explorer-Registry werden nicht geändert.

Die Statusleiste ist nun in drei Bereiche aufgeteilt: links die bisherige
Statusmeldung, unter jedem Datei-/Ordnerfenster dessen eigene Elementanzahl
(z. B. „300 Elemente“, „1 Element“, „0 Elemente“). Die Zählung erfolgt über
IFolderView::ItemCount(SVGIO_ALLVIEW), also über die dargestellten Elemente,
nicht über eine zusätzliche Dateisystem-Enumeration. Die sichtbaren Bereiche
werden im 250-ms-Intervall abgefragt. Bei einem Ordnerwechsel erscheint bis
zum Ergebnis „… Elemente“, bei nicht unterstützter Abfrage „– Elemente“.
Die beiden Zähler folgen den Trennleisten, auch beim Verschieben. F6 wechselt
weiterhin nur zwischen den zwei Datei-/Ordnerfenstern. TAB erreicht auch den
oberen Regler, sofern dieser aktiv ist.

Alle vorherigen Funktionen und 1-Pixel-Trennleisten mit 11-Pixel-
Greifbereichen bleiben erhalten. Die Tests laufen auf dem Build-Host mit
Win32-/COM-Mocks. Das Verhalten der echten Windows-7-GUI, insbesondere die
native Scrollbar- und Shell-Drag-Interaktion und die Unterstützung der freien
Symbolanordnung durch die Shell, ist noch nicht praktisch geprüft.

## NEU IN VERSION 16

Die drei Navigationsschaltflächen jedes Ordnerbereichs sind runde,
blau glänzende Windows-7-Explorer-Pfeile. Die Grafik für Zurück und
für Vorwärts (deaktiviert) stammt aus navigation-reference.png. Vorwärts
wird aus Zurück gespiegelt, Nach oben wird um 90 Grad gedreht. Die
Randtransparenz, fehlenden Zustände und Maus-/Druckzustände wurden aus der
Vorlage abgeleitet. Es handelt sich um native, selbst gezeichnete Buttons
(25 × 25 Pixel Symbol bei 96 DPI), nicht um rechteckige Standardbuttons.
Nicht verfügbare Richtungen werden grau dargestellt und bei TAB übersprungen.
Der Zustand des Verlaufs wird pro Bereich aus erfolgreichen Shell-
Navigationen nachgeführt. Die eigentliche Rück-/Vorwärts-Navigation nutzt
weiterhin die originalen IExplorerBrowser/SBSP-Befehle. Die Verfügbarkeit
von Nach oben wird anhand von IShellItem::GetParent ermittelt.

Virtuelle Shell-Ordner zeigen im Adressfeld einen verständlichen Namen
statt einer Zeichenfolge wie ::{22877A6D-37A1-461A-91B0-DBDA5AAEBC99}.
Dieser Ordner (Recent Places) heißt nun ausdrücklich „Kürzlich“, auch im
Tab-Titel. Computer und Favoriten behalten ihre Namen. Bei anderen
GUID-/shell:-Adressen wird der von Windows gelieferte Anzeigename verwendet;
fehlt er, erscheint „Ordner“. Normale Dateisystem- und UNC-Pfade bleiben
unverändert, mit der Ausnahme des bekannten Recent-Fallbackordners.
„Kürzlich“, „Computer“ und „Favoriten“ können direkt eingegeben werden.
Die internen kanonischen Shell-Pfade bleiben für Navigation und Operationen
unverändert. Neue Tabs übernehmen weiterhin das eigentliche Ordnerziel.
Während der Eingabe wird eine neuere, unvollständige Adresse nicht durch
einen älteren Navigationsabschluss überschrieben.

Der Quellcode, die Originalvorlagen, die Generierungsskripte und die
Build-Tests sind enthalten. Die 1-Pixel-Trennleisten und 11-Pixel-
Greifbereiche sowie alle übrigen Funktionen bleiben erhalten. Die
Navigationssymbole und die Shell-Ereignisse wurden statisch bzw. mit
Host-Tests geprüft; die reale Windows-7-GUI wurde nicht ausgeführt.

## NEU IN VERSION 15

Beide senkrechten Trennleisten bleiben optisch exakt 1 Pixel breit.
Der unsichtbare Mausbereich wurde um je 5 Pixel links und rechts erweitert
(insgesamt 11 Pixel). Der Größenänderungszeiger erscheint im ganzen Bereich.
Beim Ziehen bleibt der ursprüngliche Greifversatz erhalten; die Leiste springt
nicht zur Mausposition. Doppelklick zum Zurücksetzen funktioniert auch im
erweiterten Bereich. Aktive Mausoperationen anderer Steuerelemente werden
nicht übernommen. Die zusätzlichen 5 Pixel über den angrenzenden Steuerelementen
sind für das Ziehen der Trennleiste reserviert.

## NEU IN VERSION 14

Der Navigationsbaum hat keine Überschrift und keinen reservierten Platz für
„Navigation – links/rechts“ mehr. Er beginnt auf der Höhe der Adresszeilen.
Beide senkrechten Trennleisten sind exakt 1 Pixel breit. Die dicken
Client-Edge-Rahmen wurden entfernt; die Adressfelder haben einen einfachen
1-Pixel-Rahmen. Die linke Trennleiste verschiebt die Breite des Baums.
Doppelklick links stellt 220 Pixel, in der Mitte 50/50 wieder her.
Mindestbreite des Baums: 80 Pixel; Mindestbreite je Ordnerbereich: 180 Pixel.
Die gewählte Aufteilung bleibt während der Programmsitzung erhalten.

Die Aktion „Neu...“ (ehemals „+“) bleibt am rechten Ende der Tab-Leiste.
Vorhandene Tabs lassen sich bei gedrückter linker Maustaste nach links oder
rechts verschieben; beide Ordneransichten und deren Verlauf bleiben bestehen.
Bei Überlauf versucht die Tab-Leiste während des Ziehens am Rand automatisch
zu scrollen. Tab/Umschalt+Tab durchlaufen die sichtbaren Bedienelemente
(inklusive Navigationsbaum und beide Ordneransichten). F6 bzw. Umschalt+F6
wechseln ausschließlich zwischen den zwei Datei-/Ordneransichten des
aktuellen Tabs, nicht in den Navigationsbaum. Strg+Tab wechselt weiterhin Tabs.

Ansicht: Symbolleisten und Explorer-Leiste wurden entfernt. Nicht verfügbare
alte Ansichtsoptionen und Anordnen nach werden nur dann gezeigt, wenn die
Shell sie unterstützt. Leere Trennlinien werden bereinigt. Details auswählen...
und Ordner anpassen... bleiben immer als Einträge erhalten, mit dem nativen
Verfügbarkeitsverhalten für den jeweiligen Ordner.
  Details auswählen...: zuerst den vorhandenen Shell-Befehl verwenden
    (Details auswählen bzw. Sortieren nach > Mehr). Andernfalls IColumnManager
    des aktiven Shell-Views abfragen und echte Spaltennamen/-breiten anzeigen.
    Falls kompatibel, wird die originale Shell32-Dialogvorlage 1096 verwendet;
    sonst ein mit nativen Win32-Steuerelementen nachgebauter Dialog mit
    Checkboxliste, Nach oben/unten, Anzeigen/Ausblenden, Breite, OK/Abbrechen.
    Änderungen werden erst mit OK übernommen; die Spaltenreihenfolge und
    Breiten werden über IColumnManager gesetzt. Bei Fehlern wird versucht,
    die ursprünglichen Einstellungen wiederherzustellen. Die bisherige
    EBO_NOPERSISTVIEWSTATE-Einstellung bleibt unverändert.
  Ordner anpassen...: den originalen Shell-Kontextmenübefehl verwenden;
    ersatzweise SHObjectProperties mit der Seite Anpassen/Customize. Windows
    stellt selbst Ordneroptimierung, Unterordner, Ordnerbilder, Symbole,
    Anwenden und Abbrechen bereit, soweit diese Eigenschaften unterstützt
    werden. Bei geschützten oder virtuellen Ordnern kann die Seite fehlen.
    Es werden keine eigenen Desktop.ini-Dateien oder Registry-Einstellungen
    für die Ordneranpassung geschrieben.

Der folgende Versionsverlauf ist historisch; die oben genannten Änderungen
haben Vorrang. Die Windows-7-GUI konnte hier nicht ausgeführt werden.
Insbesondere die originale Dialogvorlage, die Shell-Befehle, Tab-Drag mit
Überlauf und Fokusübergänge müssen in Windows getestet werden. Die lokale
Ersatzdialogvorlage ist nicht pixelgenau verifiziert.

## ÄNDERUNGEN IN VERSION 13

Die aufklappbare Ansichtsauswahl orientiert sich an der gelieferten
Windows-7-Explorer-Vorlage view-reference.png: 182 × 261 Pixel Innenfläche
bei 96 DPI, hellgrauer Hintergrund, vertikaler Regler ohne Skalenstriche,
unterschiedliche Abstände der acht Ansichtsmodi und vier Trennlinien.
Die acht Symbole und der Reglergriff wurden direkt aus der Vorlage
übernommen; die Texte werden mit Segoe UI gezeichnet. Der Pfeil der
Ansichtsschaltfläche öffnet dieses interaktive Menü. Keine Optionskreise.
Ein Klick auf eine Zeile wählt die Ansicht und schließt das Menü.
Der Regler wirkt während des Ziehens auf die jeweils zugehörige Ansicht;
bei Symbolgrößen sind Zwischenwerte möglich. Die Pfeiltasten nach oben
und unten markieren die Menüeinträge, Enter wählt, Esc schließt, links
und rechts verstellen den Regler. Auch das Mausrad verstellt den Regler.
Die bisherige Funktion des Hauptteils der Ansichtsschaltfläche sowie
alle übrigen Funktionen und Innenabstände bleiben unverändert.
Die Symbol- und Griffpixel wurden gegen die Vorlage geprüft. Das Menü
ist individuell gezeichnet; die tatsächliche Windows-7-Darstellung,
Schriftglättung, Fokus- und Mausbedienung sind noch nicht in einer
Windows-Laufzeitumgebung überprüft worden.

## ÄNDERUNGEN IN VERSION 12

Beim Start und beim erneuten Öffnen des virtuellen Ordners Computer wird
in beiden Bereichen Ansicht → Kacheln eingestellt. Andere Ordner werden
nicht automatisch auf Kacheln umgestellt. Beim Verlassen von Computer
wird die zuvor für normale Ordner verwendete Ansicht wiederhergestellt
(anfangs Details). Eine manuelle Ansichtsänderung in Computer ist möglich.

Rechts neben jedem Adressfeld befinden sich jetzt zwei Schaltflächen:
  Neuer Ordner: natives Ordnersymbol, QuickInfo „Neuer Ordner“. Erstellt
    einen Ordner im aktuell geöffneten Dateisystemordner dieses Bereichs.
    Bei Namenskollisionen werden nummerierte Namen verwendet. Die Shell
    versucht, direkt die Umbenennung zu starten. Virtuelle Ordner wie
    Computer sind kein gültiges Dateisystemziel. Bei einem noch nicht
    geöffneten eingegebenen Pfad wird keine Ordnererstellung ausgeführt.
  Ansicht ändern: native Windows-7-Split-Schaltfläche mit einem dem
    aktuellen Modus entsprechenden Explorer-Symbol.
    Ein Klick auf das Symbol wechselt zwischen Liste, Details, Kacheln,
    Inhalt und großen Symbolen. Der Pfeil öffnet die Auswahl aller acht
    Ansichten sowie einen vertikalen Regler für feinere Symbolgrößen.
    Nur der Bereich neben der betätigten Schaltfläche wird verändert.
    Seit Version 13 stammen die Bildmotive aus der gelieferten Vorlage.
    F5 aktualisiert weiterhin die Ansicht.

Die Innenabstände betragen im Layout einen Pixel; die Adressleisten und
Navigationszeile sind ausgerichtet. Die vier Pixel breite, verschiebbare
Trennleiste und die nativen Kontrollrahmen bleiben erhalten. Die Mindest-
Breite der beiden Ordnerbereiche beträgt weiterhin jeweils 180 Pixel.

Die EXE ist für Windows 7 SP1 x64 kompiliert. Rechentests für Layout,
Ansichtsauswahl, Slider und die Computer-Regel sowie die bisherigen
Favoriten-/Ablagetests waren erfolgreich. Die konkrete Darstellung und
Bedienung der nativen Windows-Steuerelemente konnte mangels Windows-
Testumgebung nicht ausgeführt werden. Siehe build-validation.txt.

## ÄNDERUNGEN IN VERSION 11

Dateien und Ordner aus beiden Ordneransichten (oder kompatiblen externen
OLE-Drag-and-drop-Quellen) können auf Ordnerknoten im linken Navigationsbaum
gezogen werden. Explorer2 leitet diese Vorgänge über IDropTarget an die
native Windows Shell weiter. Die üblichen Regeln für Kopieren (Strg),
Verschieben (Umschalt) und das Ziehen mit der rechten Maustaste gelten,
sofern der Zielordner die Operation unterstützt. Ziele werden beim Ziehen
hervorgehoben; bei längerem Verweilen können Unterzweige aufklappen und
am oberen/unteren Rand kann der Baum scrollen.

Ordner auf den Eintrag Favoriten (orangefarbener Stern) ziehen, um neue
Verknüpfungen im Windows-Links-Ordner des aktuellen Benutzers zu speichern.
Auch mehrere Ordner gleichzeitig sind möglich. Die Originalordner werden
weder verschoben noch kopiert. Favoriten melden niemals DROPEFFECT_MOVE.
Dateien und gemischte Auswahlen aus Dateien und Ordnern werden am Stern
abgelehnt. Ein gleichnamiger Link wird nicht überschrieben; bei Bedarf
wird ein nummerierter Dateiname verwendet. Auf einen bereits vorhandenen
Favoriten direkt zu ziehen bedeutet dagegen, in dessen Zielordner abzulegen
(sofern von der Shell unterstützt), nicht einen neuen Favoriten anzulegen.
Die Verknüpfungen bleiben nach einem Neustart erhalten. Der Baum wird nach
erfolgreichem Ablegen neu eingelesen; bei asynchronen Shell-Dateioperationen
kann F5 erforderlich sein. Die Priorität Kürzlich, Desktop, übrige Favoriten
und der Filter für desktop.ini bleiben erhalten.

Der Baum ist jetzt ein OLE-Ablageziel, aber weiterhin keine eigene Quelle
für Drag-and-drop. Das Programm läuft weiterhin ohne zusätzliche DLLs.
Die COM-Aufrufe und Dateivorgänge sind nicht unter Windows 7 laufzeitgeprüft.

## ÄNDERUNGEN IN VERSION 10

Favoriten und der virtuelle Desktop liegen in EINEM Explorer-gestalteten
Win32-TreeView. Beide teilen sich dieselbe Bildlaufleiste; es gibt keine
separate Favoriten-Liste, keinen eigenen Rahmen und keine zweite Baumansicht.
Favoriten wird zuerst eingefügt, darunter Kürzlich, Desktop und die übrigen
Favoriten alphabetisch. desktop.ini bleibt ausgeblendet. Vorhandene Links
werden nur gelesen; weder Dateien noch die Registry werden verändert.
Das originale orangefarbene Sternsymbol wird über ExtractIconExW aus
%SystemRoot%\System32\imageres.dll (Ressourcen-ID 1024) geladen.
Falls die Ressource nicht verfügbar ist, wird das native Shell-Symbol des
Favoritenordners verwendet. Keine zusätzliche DLL muss kopiert werden.
Die übrigen Knoten werden bei Bedarf über IShellFolder / IEnumIDList geladen,
mit den nativen Shell-Symbolen dargestellt und via CompareIDs sortiert.
F5 liest den gemeinsamen Baum neu ein und stellt die aktuelle Auswahl
soweit möglich wieder her. Sonstige ausgeklappte Unterzweige können dabei
zurückgesetzt werden; eine automatische Änderungsüberwachung des Baumes
ist nicht implementiert. Kontextmenüs für reguläre Shell-Knoten werden über
IContextMenu bereitgestellt; nicht sämtliche Funktionen des originalen
NamespaceTreeControl sind nachgebildet. Der Baum unterstützte in Version 10 keine eigenen
Drag-and-drop-Ziele oder Drag-and-drop-Quellen (Ablageziele ab Version 11). Die beiden IExplorerBrowser-
Ordneransichten behalten ihre nativen Kontextmenüs und Drag-and-drop.
Favoriten können wie bisher im Links-Ordner verwaltet werden.

## ÄNDERUNGEN IN VERSION 8

Favoriten steht als erster, beim Start aufgeklappter Eintrag im gemeinsamen
Navigationsbaum. Explorer2 verwendet den nativen Windows-7-Ordner für
Explorer-Favoriten (Common Places), nicht die Internet-Favoriten. Bestehende
Benutzerverknüpfungen werden automatisch angezeigt. Ordnerverknüpfungen
werden zur Navigation in der jeweils aktiven Ansicht aufgelöst. Falls die
Shell den Favoritenordner nicht bereitstellt, bleibt der Desktop-Baum nutzbar.
Die Trennleiste ist von 8 auf 4 Pixel verschmälert und verwendet die
Windows-Systemfarbe COLOR_3DFACE (wie der Fensterhintergrund). Ziehen und
Doppelklick zum Zurücksetzen funktionieren weiterhin wie in Version 7.

## ÄNDERUNGEN IN VERSION 7

Die senkrechte Trennleiste zwischen den beiden Ordneransichten lässt
sich mit gedrückter linker Maustaste nach links oder rechts ziehen.
Der Mauszeiger zeigt einen horizontalen Größenänderungspfeil. Beide
Adressfelder und Ordneransichten werden während des Ziehens angepasst.
Doppelklick auf die Trennleiste stellt eine 50/50-Aufteilung wieder her.
Die Breitenaufteilung gilt für alle Tabs und bleibt bei Größenänderungen
des Fensters proportional erhalten, soweit die Mindestbreite von 180
Pixeln pro Ansicht es zulässt. Die Einstellung wird nicht gespeichert;
beim nächsten Start beginnt Explorer2 wieder mit gleich breiten Ansichten.
Der gemeinsame Navigationsbaum behält seine bisherige Breitenlogik.

## ÄNDERUNGEN IN VERSION 6

Das erste Symbol der bereitgestellten explorer.exe (Ressourcengruppe
ICO_MYCOMPUTER) ist als Programmsymbol eingebettet. Alle 19 Originalbilder
bleiben unverändert; die Gruppe erhält in Explorer2 die ID 1.
Extras > Internetoptionen wurde entfernt. Sonstige Menüstruktur unverändert.
Computer erscheint in beiden Adressfeldern als Computer, nicht als GUID.
Computer kann auch direkt eingegeben werden, um diesen Ordner aufzurufen.
Intern bleibt der kanonische Shell-Pfad für die Navigation erhalten.

### TABS UND DOPPELFENSTER

Beim Start wird ein Doppel-Tab Computer geöffnet. Beide Ordneransichten
zeigen zunächst Computer; die linke Ansicht ist aktiv. Nur die Aktion Neu...
steht unmittelbar nach dem letzten geöffneten Tab. Neu... erstellt immer
einen Doppel-Tab; Einzel-Tabs sind entfallen. Neue Doppel-Tabs beginnen
in beiden Ansichten im Ordner der zuletzt aktiven Ansicht (Computer,
falls kein Tab geöffnet ist). Ist der Pfad beider Ansichten gleich,
zeigt der Tab nur einen Ordnernamen; sonst Links | Rechts.
Jede Ansicht besitzt ein eigenes Adressfeld, drei Pfeiltasten und einen
unabhängigen Navigationsverlauf. Dateioperationen und Drag-and-drop
laufen weiterhin über die beiden nativen IExplorerBrowser-Ansichten.
Strg beim Ziehen erzwingt Kopieren, Umschalt Verschieben, soweit Quelle
und Ziel dies zulassen. Rechtsklick auf Tab: Schließen. Der letzte Tab
kann geschlossen werden; danach bleibt nur Neu... und keine Ordneransicht.
Beim nächsten Programmstart wird wieder Computer geöffnet.
Maximal 64 Doppel-Tabs bzw. 128 Ordneransichten.

### GEMEINSAMER NAVIGATIONSBAUM

Ein gemeinsames TreeView-Steuerelement links ersetzt beide eingebetteten
Explorer-Navigationsrahmen und die separate Favoritenansicht aus Version 9.
Der Baum bleibt beim Wechsel von Tabs bestehen. Klick in eine Ordneransicht,
deren Adressfeld oder Pfeiltasten aktiviert diesen Bereich; auch Fokuswechsel
per Tastatur werden berücksichtigt. Die Überschrift ist seit v14 entfernt.
Klick auf einen Ordner im Baum
navigiert nur in die zuletzt aktive Ansicht. Die Baumselektion folgt Ordner-
und Bereichswechseln, soweit der Shell-Namespace das Element darstellen kann.
Falls ein virtueller Ordner nicht im Baum verfügbar ist, wird die bisherige
Markierung entfernt. Programmgesteuerte Auswahl löst keine neue Navigation aus.
Die genaue Anordnung der Desktop-Knoten kann von Windows Explorer abweichen.
Die internen Ansichten verwenden EBO_NOPERSISTVIEWSTATE ohne EBO_SHOWFRAMES.

### BEDIENUNG

Pfeiltasten: ← Zurück, → Vorwärts, ↑ Übergeordneter Ordner.
Deutsche Tooltips erläutern die drei Schaltflächen.
Rücktaste / Alt+Links: zurück im Verlauf des aktiven Bereichs.
Alt+Rechts: vorwärts; Alt+Oben: übergeordneter Ordner.
Strg+T oder Strg+Umschalt+T: neuer Doppel-Tab.
Strg+W: aktuellen Tab schließen.
Strg+Tab / Strg+Umschalt+Tab: nächsten / vorherigen Tab auswählen.
Tab / Umschalt+Tab: sichtbare Bedienelemente vorwärts / rückwärts.
F6 / Umschalt+F6: ausschließlich die beiden Ordneransichten wechseln.
Strg+L: Adressfeld des zuletzt aktiven Bereichs markieren.
F5: aktualisieren; F1: Hilfe.
Pfad in ein Adressfeld tippen: Nach ca. 450 ms Eingabepause wird ein
gültiger Ordner automatisch geöffnet. Unvollständige Pfade führen nicht
zu einem modalen Fehlerdialog. Die native Autovervollständigung bietet
Ordnerpfade an. Escape stellt den aktuellen Ordnerpfad wieder her.
In Eingabe- und Umbenennungsfeldern löscht die Rücktaste weiterhin Zeichen.
Menübefehle beziehen sich auf den zuletzt aktiven Bereich.

### ORIGINALMENÜS UND GRENZEN

Die deutschen MUI-Dateien wurden als PE-Ressourcendateien gelesen, nicht
als DLLs geladen oder ausgeführt. Verwendet werden die Originaltexte,
Tastenkürzel, Menü-IDs und Trennzeichen aus ExplorerFrame (Menü 266,
Symbolleistenmenü 264) und Shell32 (Menü 216, Zeichenketten 8496,
30315 und 30317). Die beiden Menüfragmente sind zusammengeführt; das
resultierende MENUEX-Template wird mit LoadMenuIndirectW geladen.
Datei, Bearbeiten, Ansicht, Extras und ? entsprechen den Originaltiteln.
Die Menüeinträge beziehen sich auf den zuletzt aktiven Ordnerbereich.
Bei jedem Öffnen werden Auswahl, Ansichtsmodus und verfügbare native
Shell-Kontextmenübefehle geprüft. Neu, Anordnen nach, Sortieren nach und
Gruppieren nach übernehmen die nativen Untermenüs, sofern die aktive
Ordneransicht diese bereitstellt. Neu > Ordner besitzt einen einfachen
Dateisystem-Fallback. Acht Ansichtsmodi sind über IFolderView2 erreichbar.
Die Statusleiste ist ein- und ausblendbar. Die Originaltexte werden
nicht übersetzt oder durch neue Bezeichnungen ersetzt.

Keine 1:1-Garantie für dynamisch vom Original-Explorer erzeugte Menüs:
Explorer2 ist ein IExplorerBrowser-Host, kein vollständiger ExplorerFrame.
Die statischen Fragmente wurden in einer plausiblen Reihenfolge
zusammengeführt; das Original kann je nach Ordner, Auswahl, Systemstand
und Shell-Erweiterungen weitere Einträge und andere Reihenfolgen erzeugen.
Symbolleisten und Explorer-Leiste wurden in v14 entfernt; die alte
Windows-Echtheitsprüfung war bis v39 deaktiviert und ist seit v40 aus dem Menü entfernt. Weitere kontextabhängige Befehle
(z. B. In Ordner kopieren/verschieben, Rückgängig) werden
aktiviert, wenn das native Shell-Menü den entsprechenden Befehl liefert.
Andernfalls bleiben sie ausgegraut. F1 zeigt weiterhin die Bedienhilfe
von Explorer2; ? > Hilfe anzeigen versucht die Windows-Hilfe zu öffnen.
Info öffnet den nativen ShellAbout-Dialog mit Explorer2-Bezeichnung.

### Ressourcenstand der gelieferten Dateien (de-DE, LANGID 1031):

```text
explorer.exe.mui       6.1.7600.16385 (6 Menüressourcen)
explorerframe.dll.mui  6.1.7600.16385 (13 Menüressourcen)
shell32.dll.mui        6.1.7601.17514 (64 Menüressourcen)
explorer.exe           6.1.7601.17514 (keine Menüressourcen)
```

Die MUI-Dateien selbst werden nicht mitgeliefert und sind zum Starten
von Explorer2 nicht erforderlich. original_menu.h enthält das bereits
erzeugte Menütemplate. Die eigenen Texte sind deutsch; native Ansichten
und Systemdialoge folgen der installierten Systemsprache. Der Abgleich
von Kontextmenü-Beschriftungen ist für ein deutsches System ausgelegt.
Langsame oder nicht erreichbare Netzpfade können die UI blockieren.

### BUILD UND PRÜFSTATUS

Quellcode: explorer2.c, splitter_layout.h, shared_tree.inc,
ordered_favorites.inc, favorites_order.h, tree_context.inc, menu_impl.inc, original_menu.h.
Rechentest: test_splitter.c; Sortier- und Filtertest: test_favorites.c.
Ablageziel: tree_drop.inc, tree_drop_policy.h; Richtlinientest: test_tree_drop.c.
Ansicht und Adressleiste: computer_view_policy.h, view_policy.h,
address_layout.h, address_icons.inc, address_icon_pixels.h, view_popup.inc,
view_popup_geometry.h. Die Referenzsymbole können optional mit Python 3
und Pillow mittels extract_view_glyphs.py aus view-reference.png
regeneriert werden; zum Kompilieren ist Pillow nicht erforderlich.
Rechentest: test_address_view.c. Für die bestehenden UTF-16-Hosttests
auf Linux Clang mit -fshort-wchar verwenden (test_tree_drop.c,
test_favorites.c).
Build: build.sh (Bash, Clang, lld-link).
Das Menütemplate kann optional aus den beiden eigenen MUI-Dateien mit
Python 3 regeneriert werden:

```bash
python3 generate_menu.py explorerframe.dll.mui shell32.dll.mui
```

Das Programmsymbol kann optional aus der eigenen explorer.exe regeneriert werden:

```bash
python3 extract_icon.py /pfad/zur/explorer.exe
```

program_icon.res enthält die eingebetteten Symbole; program_icon.ico enthält
dieselben Originalbilder als ICO-Datei. Beide werden mitgeliefert.
Siehe merged_menu.txt, original_menu_resources.txt, build-validation.txt.
Native Win32/COM-Anwendung, IExplorerBrowser und IShellFolder/TreeView,
ohne CRT-Importe.
Kompilierung: erfolgreich, -Wall -Wextra -Werror.
Statische Prüfung: PE32+, x64, GUI, OS und Subsystem 6.1,
Common-Controls-v6-Manifest, ausschließlich Windows-System-DLLs.
Die EXE ist nicht digital signiert. Eine Laufzeitprüfung auf Windows 7
war in der Build-Umgebung nicht möglich. Insbesondere Drag-and-drop,
Kontextmenüs, Shell-Navigation und die gemeinsame Baumsynchronisation
müssen dort noch geprüft werden. Die Mausbedienung der neuen Trennleiste
ist ebenfalls noch nicht unter Windows getestet.
Auch die Anzeige der Favoriten und die Auflösung ihrer Verknüpfungen
müssen auf Windows 7 noch geprüft werden. Der unabhängige
Layout-Rechentest für Fensterbreiten 700–7680 Pixel war erfolgreich.

### TESTEMPFEHLUNGEN

0. Version 13: Ansichtsauswahl mit view-reference.png vergleichen (96 DPI).
   Alle acht Zeilen anklicken, Regler durchgehend ziehen, diskrete Modi
   einrasten lassen. Tastatur, Mausrad, Klick außerhalb, Esc, Bildschirmrand
   und beide Bereiche prüfen. Bei höherer DPI Darstellung kontrollieren.
   Beide Computer-Ansichten müssen in Kacheln starten.
   Ansichtstaste links/rechts getrennt testen (Symbol, Pfeil, Slider,
   alle acht Ansichten). Andere Ordner öffnen; Computer erneut aufrufen;
   nur Computer muss in Kacheln zurückkehren. In zwei Testverzeichnissen
   je einen neuen Ordner erstellen, Namen prüfen und umbenennen. Bei
   vorhandenen Namen keine Überschreibung. Abstände und Schaltflächen
   bei minimaler Fenstergröße, Trennleisten-Endlagen und maximiert prüfen.
1. Start: genau ein Tab Computer und Neu...; zwei Computer-Ansichten und ein Baum.
   Beide Adressfelder zeigen Computer. Programmsymbol prüfen.
   Extras enthält keine Internetoptionen. Nach einem Ordnerwechsel Computer
   eintippen: die Ansicht soll zum virtuellen Computer-Ordner zurückkehren.
2. C:\Windows im linken Adressfeld, D:\ im rechten Adressfeld (oder zwei
   andere vorhandene Ordner) öffnen. Beide Ansichten bleiben sichtbar.
3. Linke Ansicht anklicken; im Baum einen Ordner wählen: nur links ändert sich.
   Rechte Ansicht anklicken; im Baum einen Ordner wählen: nur rechts ändert sich.
4. Zwischen beiden Bereichen wechseln; Baumselektion und Navigationsanzeige
   kontrollieren. Rücktaste und Pfeiltasten auf beiden Seiten testen.
5. Auch verschachtelte Ordner, Netzpfade und virtuelle Ordner prüfen.
6. Trennleiste mit gedrückter linker Maustaste in beide Richtungen ziehen;
   beide Adressfelder und Ansichten müssen folgen. Über die Grenzen hinaus
   ziehen, außerhalb der Leiste loslassen und Doppelklick zum Zurücksetzen
   prüfen. Fenstergröße ändern, Statusleiste ein-/ausblenden, mehrere Tabs
   öffnen und wechseln. Neu... erzeugt ausschließlich Doppel-Tabs; die gewählte
   Aufteilung bleibt über Tabwechsel erhalten.
7. Mit entbehrlichen Testdateien: Strg+Ziehen (Kopieren) und Umschalt+Ziehen
   (Verschieben) zwischen Ansichten prüfen. Quelle und Ziel kontrollieren.
8. Rechtsklick auf inaktiven und aktiven Tab: Schließen. Letzten Tab schließen,
   Neu... anklicken. Programm neu starten: wieder Computer als Doppel-Tab.
9. Alle deutschen Menüs und Tooltips, die Ansichtsmodi, Sortierung/Gruppierung,
   Neu-Untermenü und Kopieren/Einfügen in jeweils aktiver Ansicht testen.

10. Favoriten muss an erster Stelle stehen. Einen vorhandenen Favoriten
    in jeder der beiden aktiven Ansichten öffnen; Zielpfad und Baum prüfen.
    Die schmale Trennleiste mit dem Mauszeiger treffen, ziehen und die
    Systemfarbe bei einem Wechsel des Windows-Designs prüfen.

11. Unter Favoriten müssen Kürzlich und Desktop zuerst erscheinen, auch wenn
    andere Favoriten alphabetisch davor liegen. desktop.ini darf dort nicht
    sichtbar sein. Favoriten mit F5 aktualisieren. Die Favoriten ein- und
    ausklappen, beide Ordnerbereiche aktivieren und auf Kürzlich, Desktop
    sowie andere Favoriten klicken. Keine Dateien im Links-Ordner löschen.

12. Prüfen, dass Favoriten und Desktop in einem einzigen durchgängigen Baum
    mit einer gemeinsamen Bildlaufleiste erscheinen. Das originale orangefarbene
    Sternsymbol prüfen; Favoriten einklappen und in tiefe Ordnerzweige scrollen.
    Rechtsklick auf normale Ordnerknoten und F5 testen.

13. Mit entbehrlichen Testdateien aus jeder Ansicht auf einen normalen
    Ordnerknoten im Baum ziehen, mit Strg kopieren und mit Umschalt verschieben.
    Beide Dateisystemordner kontrollieren. Abbruch mit Esc und ungültige Ziele
    ausprobieren. Eine vorhandene Favoritenverknüpfung als Ordnerziel prüfen.
14. Einen Testordner auf den Stern Favoriten ziehen: der Originalordner muss
    erhalten bleiben; der neue Favorit muss sofort erscheinen und nach einem
    Neustart vorhanden sein. Mit mehreren Ordnern, gleichnamigen Ordnern,
    Sonderzeichen und Ordnern aus anderen Laufwerken testen. Dateien oder
    eine gemischte Auswahl am Stern ablegen: diese müssen abgelehnt werden.
    Die beiden Testverknüpfungen anschließend im Links-Ordner entfernen.

### ZUSÄTZLICHE WINDOWS-7-PRÜFUNGEN FÜR VERSION 14

- Navigationsbaum ohne Überschrift, 1-Pixel-Trennleisten, beide Grenzlagen
  und Doppelklick auf beide Trennleisten kontrollieren.
- Drei oder mehr Tabs anlegen, erste/letzte/innere Positionen verschieben;
  Ordner und Verlauf in jedem Tab müssen erhalten bleiben. Überlauf testen.
- Tab und Umschalt+Tab: alle sichtbaren Bedienelemente prüfen. F6 wiederholt
  betätigen; der Fokus darf nie zum Navigationsbaum wechseln.
- Ansicht in Computer und in einem normalen Ordner öffnen. Die beiden
  gewünschten Einträge bleiben stehen; alte deaktivierte Optionen fehlen.
- Details auswählen: Spalten ein/ausblenden, verschieben, Breite ändern,
  OK und Abbrechen prüfen; Veränderungen nur im aktiven Bereich.
- Ordner anpassen mit einem entbehrlichen Testordner: die echte Seite
  Anpassen inklusive Ordnertyp, Unterordner, Ordnerbild und Symbol prüfen.

### ZUSÄTZLICHE WINDOWS-7-PRÜFUNGEN FÜR VERSION 15

- Beide Trennleisten jeweils 5 Pixel links und rechts der sichtbaren Linie
  greifen. Größenänderungszeiger, Ziehen ohne Sprung, Endlagen und Loslassen
  außerhalb prüfen. Doppelklick im erweiterten Bereich testen.
- Klicks und Scrollleisten außerhalb der 11-Pixel-Zone wie bisher testen.
  Vorhandene Datei-Drag-and-drop-Vorgänge sowie Ansichtsauswahl prüfen.

## Explorer2 v37 – Adressverlauf mit Symbolen und integrierte Suche

- Beide Adressverläufe (je 25 Einträge) zeigen Windows-Symbole für Ordner,
  Laufwerke, Netzlaufwerke, Server, Freigaben und Archive. Die Symbole werden
  aus dem lokalen Windows-Shell-Symbolbestand geladen, nicht über die alten
  Pfade. Persistente Laufwerkszuordnungen werden anhand der lokalen Registry
  erkannt. Keine Erreichbarkeitsprüfung beim Öffnen oder Zeichnen der Liste.
- Die Windows-Suche wird über IQueryParserManager/IQueryParser und
  ISearchFolderItemFactory aufgebaut. Ein absolutes PIDL wird in der vorhandenen
  IExplorerBrowser-Ansicht des jeweiligen Dateifensters geöffnet. Der v36-
  search-ms:-Protokollpfad wurde entfernt. Es gibt keinen externen Suchdialog-
  oder Explorer-Fallback. Abfragefehler werden in der Statuszeile gemeldet.
- 7z-Dateinamensuche und bestehender Adressverlauf bleiben erhalten.
- Bekannte Grenzen: Stock-Symbole nach Pfadtyp/Dateierweiterung; keine Live-
  Erreichbarkeits-Overlays, benutzerdefinierten Ordnersymbole oder Medienabfrage.
  Windows-Suche hängt von Dienst, Index, Dateifiltern und unterstütztem
  Suchbereich ab. Keine vollständige native Windows-Laufzeitprüfung verfügbar.

### Windows-Prüfung (manuell):

1. Auf beiden Seiten mehrere Ordner, Laufwerkswurzeln und Netzwerkpfade öffnen.
   Dropdowns öffnen; Symbol, Reihenfolge, Auswahl und Neustart prüfen.
2. Einen früheren Netzwerkpfad trennen; Dropdown öffnen und scrollen, ohne
   Netzwerkzugriff oder Wartezeit zu verursachen.
3. In einem lokalen Ordner mit Testdateien `*.txt` langsam eingeben; Ergebnisse
   müssen im aktuellen Dateifenster erscheinen. Kein zusätzliches Explorerfenster.
4. Andere Seite unabhängig durchsuchen, Suchwort ändern, Esc drücken;
   ursprünglichen Ordner prüfen. Wiederholen mit System.Size:>1MB.
5. Suche im Windows-7-/Windows-10-Setup bei nicht verfügbarem Suchdienst prüfen:
   Fehlermeldung im Statusbereich, kein externes Suchfenster.
6. 7z-Dateinamensuche und vorherige Funktionen erneut prüfen.

### API-Referenzen:

- <https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nn-shobjidl_core-isearchfolderitemfactory>
- <https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-iexplorerbrowser-browsetoidlist>
- <https://learn.microsoft.com/en-us/windows/win32/api/structuredquery/nn-structuredquery-iqueryparsermanager>
- <https://github.com/microsoft/Windows-classic-samples/tree/main/Samples/Win7Samples/winui/shell/appplatform/ExplorerBrowserSearch>
