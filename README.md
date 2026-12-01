# Explorer2 - Dual Pane Windows 7 Explorer

![Explorer2 – Hauptfenster](screenshot.jpg)

Dateimanager mit zwei nativen Windows-Explorer-Ansichten für Windows 7 SP1 und Windows 10 (x64)
* Mutli-Tab Unterstützung
* Mit editierbarer zip und 7z Dateiunterstützung
* Windows Favoriten

## Features

- Zwei unabhängige Dateiansichten mit bis zu 64 Doppel-Tabs und verschiebbaren Trennleisten.
- Gemeinsamer Navigationsbaum mit Favoriten, Laufwerken, Netzlaufwerken, tragbaren Geräten sowie aufklappbaren ZIP- und 7z-Archiven.
- Separate Adress- und Suchfelder mit gespeichertem Verlauf, Zurück-, Vorwärts- und Aufwärtsnavigation. Tab-Titel bleiben bei der Suche unverändert.
- Native Windows-Suche mit Platzhaltern, AQS-Datums- und Größenfiltern sowie integrierter Filterhilfe. In 7z-Archiven ist eine Dateinamensuche verfügbar.
- Acht native Ansichtsmodi, sortierbare Spalten, Gruppierung, Windows-Kontextmenüs und Drag-and-drop.
- Favoriten per Drag-and-drop hinzufügen, sortieren und entfernen; die Reihenfolge bleibt gespeichert.
- Integrierte 7z-Ansicht: Dateien öffnen, hinzufügen, extrahieren, umbenennen und löschen, Ordner erstellen, Eigenschaften anzeigen und SHA-256 berechnen. Änderungen werden an einer Arbeitskopie geprüft; verschlüsselte oder spezielle Archive sind nur eingeschränkt nutzbar.
- Ein- und ausblendbare Tab- und Statusleiste mit Elementzahlen, Dateigrößen und verfügbaren Medieninformationen.
- Portable native Win32-/COM-Anwendung ohne .NET- oder Visual-C++-Laufzeit.

## Kompilieren

1. Bash, Clang und `lld-link` installieren (z. B. unter Linux oder WSL).
2. Das ZIP entpacken und im Terminal in den Quellcodeordner wechseln.
3. Den Build ausführen:

   ```bash
   bash build.sh
   ```

Die fertige `Explorer2.exe` liegt im Quellcodeordner. Der Cross-Build erzeugt eine Windows-x64-EXE für Windows 7 SP1 und neuer; ein Windows SDK ist nicht erforderlich.

## Installieren

1. `Explorer2.exe` aus dem ZIP in einen beliebigen Ordner entpacken oder selbst kompilieren.
2. Für die integrierte 7z-Ansicht [7-Zip](https://www.7-zip.org/) mit `7z.exe` installieren.
3. `Explorer2.exe` starten. Ein Installer und Administratorrechte sind nicht erforderlich.

Die originale Windows-`explorer.exe` nicht ersetzen. Die EXE ist nicht digital signiert; die native Windows-Laufzeitprüfung steht noch aus.
