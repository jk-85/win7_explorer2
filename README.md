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
- Native Windows-Suche mit Platzhaltern, AQS-Datums- und Größenfiltern sowie integrierter Filterhilfe. Änderungen an einer bestehenden Suchanfrage werden nach 650 ms oder mit Enter ausgeführt. Bei bereits geöffneten Suchergebnissen wird zuerst der ursprüngliche Suchbereich intern geöffnet; nach Abschluss dieser Navigation wird der aktuelle Suchtext erneut ausgewertet. Das Suchfeld wird dabei nicht geleert oder neu gesetzt. Die Zwischenansicht kann kurz sichtbar sein und im nativen Navigationsverlauf erscheinen. Je Fensterseite werden die letzten 10 unterschiedlichen Suchanfragen gespeichert; der Adressverlauf bleibt bei 25. In 7z-Archiven ist eine Dateinamensuche verfügbar.
- Acht native Ansichtsmodi, sortierbare Spalten, Gruppierung, Windows-Kontextmenüs und Drag-and-drop. Details ist die Standardansicht; die Spalte Typ ist in jedem Ordner standardmäßig ausgeblendet und kann je Fensterseite über „Details auswählen“ oder das Spalten-Kontextmenü aktiviert werden.
- Ordner werden standardmäßig im jeweiligen Explorer2-Fensterbereich geöffnet, unabhängig von der Windows-Explorer-Option „Jeden Ordner in einem eigenen Fenster öffnen“. Explizite externe Öffnungsbefehle bleiben verfügbar.
- Ansichtsmodus, Symbolgröße und Sortierspalten/-richtungen werden je Ordner und Fensterseite unabhängig gespeichert. Suchergebnisse verwenden separate Einstellungen je Suchbereich. Die interne 7z-Ansicht bleibt eine Detailliste mit separat gespeicherter Sortierung.
- Favoriten per Drag-and-drop hinzufügen, sortieren und entfernen; die Reihenfolge bleibt gespeichert.
- Integrierte 7z-Ansicht: Dateien öffnen, hinzufügen, extrahieren, umbenennen und löschen, Ordner erstellen, Eigenschaften anzeigen und SHA-256 berechnen. Änderungen werden an einer Arbeitskopie geprüft; verschlüsselte oder spezielle Archive sind nur eingeschränkt nutzbar.
- Ein- und ausblendbare Tab- und Statusleiste mit Elementzahlen, Dateigrößen und verfügbaren Medieninformationen.
- Portable native Win32-/COM-Anwendung ohne .NET- oder Visual-C++-Laufzeit.

## Sprache / Language

- **Extras → Sprache → Deutsch / Englisch:** Ohne gespeicherte Auswahl wird die Windows-Anzeigesprache verwendet (Deutsch für deutsche Windows-Anzeigesprachen, sonst Englisch). Die manuelle Auswahl wird sofort übernommen und pro Windows-Benutzer in `HKCU\Software\Explorer2` gespeichert. Kein Neustart erforderlich.
- **Tools → Language → German / English:** By default, Explorer2 follows the Windows display language (German on German Windows, English otherwise). A manual choice takes effect immediately and is remembered across application restarts.
- Die Explorer2-eigenen Menüs, Dialoge, Beschriftungen, Hilfetexte und Statusmeldungen sind zweisprachig. Native Windows-Explorer-Ansichten, Shell-Kontextmenüs, Dateieigenschaften und Windows-Systemdialoge behalten die Windows-Anzeigesprache. Dateinamen und Suchsyntax werden nicht übersetzt.
- Explorer2-owned menus, dialogs, labels, help and status messages are bilingual. Native Windows views, Shell context menus, system dialogs, and file names retain their original language. AQS syntax is unchanged (date examples use `DD.MM.YYYY`).
- Der Menüpunkt „Hilfe anzeigen“ wurde entfernt. Die integrierte AQS-Hilfe und F1 bleiben verfügbar. / The obsolete Windows Help menu item has been removed. Integrated AQS help and F1 remain available.
- Die Windows-10-Korrekturen für Desktop, Downloads und `Size:` bleiben erhalten. / The Windows 10 Desktop, Downloads and `Size:` fixes are retained.

## Ansichts- und Sortiereinstellungen / View and sort preferences

- Strg+Mausrad / Ctrl+mouse wheel switches between the eight native presets from the toolbar view selector. Wheel up moves toward larger icons, wheel down toward Content; the ends do not wrap. Each full wheel notch selects exactly the adjacent preset, with the same setter as the toolbar and View menu. Pending transitions are confirmed before further notches are applied; a delayed or rejected transition is retried once with an alternate Shell API without jumping over the requested mode. Small icons support both native representations. The scroll-under-cursor preference determines the target pane. Changes use the existing per-folder, per-pane persistence. Normal scrolling and the Details-only internal 7z view are unchanged. `test_view_wheel.c` exercises delayed native transitions in both directions and both panes; `test_view_native.c` checks the real preset-setting logic against mocked COM interfaces. Native Windows GUI testing remains outstanding.

- New folders default to Details, sorted by Name ascending where the native Shell supports it. The Type column is hidden by default in every folder. Enable or disable it using View → Choose Details or the column-header context menu. Explicit choices are stored independently per folder and pane in `HKCU\Software\Explorer2\FolderTypeColumns`; the default is hidden even for folders with existing view/sort preferences. Normal folder opening stays within the current pane, regardless of Windows Explorer’s separate-window preference. Explicit external-opening commands remain available.
- Each folder has independent left- and right-pane settings for view mode, icon size and sort columns/directions. These are stored per Windows user under `HKCU\Software\Explorer2\FolderViews`, independently of Windows Explorer’s own settings. Search results have separate preferences per search scope. Internal 7z listings remain Details-only, with their own saved sorting and optional Type column per archive folder and pane.
- Native Shell namespaces may not support all view modes or sort columns, and mandatory columns cannot be hidden. Settings are restored through supported Shell interfaces. The current build passed all 56 automated host test suites, including mocked Shell/registry persistence tests; interactive testing on Windows 7/10 is still required.

## AQS-Suchaktualisierung / AQS search reload

- Changes such as `DateModified:10.10.2013` → `DateModified:10.10.2014` → `DateModified:10.10.2014 Size:>5KB` now trigger a two-stage navigation if a native search is already displayed: leave the old search view for the original scope, then create a fresh search folder from the latest edit text after navigation completes. No cut/paste or clearing the search field is required. The intermediate normal folder can briefly appear and can add an entry to the native Back/Forward history; the search-query MRU remains capped at 10 per pane side.
- `test_search_edit.py` models a Shell that retains stale results on direct search-to-search navigation even with `EBO_ALWAYSNAVIGATE`. It tests the exact reported sequence, cancellation, delayed completions, retry, clearing, and scope preservation. `test_win10_size.c` checks the resulting date/size conditions for both Windows compatibility paths. All 56 host test suites passed; actual Windows 7/10 GUI and indexing behavior has not been verified here.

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

### Group by / Gruppieren nach correction

- The frame's View > Group by menu now uses `IFolderView2::SetGroupBy` on the selected embedded view rather than invoking numeric native context-menu offsets. `Keine` / `None` passes the all-zero `PKEY_Null` property key; Computer / This PC is refreshed in place to recover the drive display. Other populated views are refreshed if ungrouping leaves an empty item list. Neither action navigates to another folder or adds a travel-history entry.
- The submenu displays the current grouping property and the view's available grouping columns, with additional properties under More. Grouping by Type does not enable its Details column. Group direction is separate from file sorting; the existing sort preference is preserved when the Shell changes it as a side effect. Explicit grouping choices are saved per folder and pane in `HKCU\Software\Explorer2\FolderGroups`, without changing existing view/sort or Type visibility records.
- `test_grouping.c` exercises actual grouping/menu code with mocked Windows APIs, including the blank Computer view, property selection, direction, per-pane persistence, stale menu commands and rejected requests. All 56 automated host suites pass; x64 PE build targets Windows 7 SP1 and later. Native Windows 7/10 GUI behavior is not verified in the Linux build environment. The internal 7z view and Windows-owned right-click menus are unchanged.
