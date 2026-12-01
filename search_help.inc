/* Explorer2 application help. Keep examples consistent with search_filters.h
   and the native Windows AQS query parser. No query or address is changed. */
static const WCHAR search_help_text[]=
    L"AQS-SUCHFILTER (Advanced Query Syntax)\r\n"
    L"\r\n"
    L"Mit AQS lässt sich die Suche auf bestimmte Dateieigenschaften eingrenzen, z. B. Änderungsdatum oder Dateigröße.\r\n"
    L"\r\n"
    L"SO VERWENDEN SIE DIE SUCHFILTER\r\n"
    L"1. Öffnen Sie den gewünschten Ordner im linken oder rechten Dateifenster.\r\n"
    L"2. Geben Sie die Suchabfrage in das Suchfeld rechts neben dem Adressfeld ein. Strg+F oder F3 wechselt zum Suchfeld.\r\n"
    L"3. Wählen Sie bei Bedarf DateModified: oder Size: aus der Auswahlliste und ergänzen Sie den Filterwert am Textende. Die Filter können auch direkt eingegeben werden.\r\n"
    L"4. Die Suche startet nach einer kurzen Eingabepause (650 ms) oder mit der Eingabetaste. Mit Esc im Suchfeld oder durch Löschen des Suchtextes kehren Sie zum ursprünglichen Ordner zurück.\r\n"
    L"\r\n"
    L"ÄNDERUNGSDATUM – DateModified:\r\n"
    L"Das Datum im Format TT.MM.JJJJ eingeben. Ein einzelnes Datum umfasst den gesamten lokalen Kalendertag (00:00 Uhr bis vor 00:00 Uhr des Folgetags).\r\n"
    L"\r\n"
    L"DateModified:20.05.2023\r\n"
    L"   Am 20. Mai 2023 geändert.\r\n"
    L"\r\n"
    L"DateModified:01.05.2023..31.05.2023\r\n"
    L"   Im Mai 2023 geändert, einschließlich 31. Mai.\r\n"
    L"\r\n"
    L"DateModified:>=20.05.2023\r\n"
    L"   Am 20. Mai 2023 oder später geändert.\r\n"
    L"\r\n"
    L"DateModified:<20.05.2023\r\n"
    L"   Vor dem 20. Mai 2023 geändert.\r\n"
    L"\r\n"
    L"DateModified:>20.05.2023\r\n"
    L"   Nach dem 20. Mai 2023 geändert (ab 21. Mai).\r\n"
    L"\r\n"
    L"DateModified:<=20.05.2023\r\n"
    L"   Bis einschließlich 20. Mai 2023 geändert.\r\n"
    L"\r\n"
    L"DATEIGRÖSSE – Size:\r\n"
    L"Größen mit KB, MB oder GB angeben. Einfache Größenfilter unter Windows 10 verwenden direkte Byte-Vergleiche; andere Ausdrücke wertet die Windows-Suche aus.\r\n"
    L"\r\n"
    L"Size:>100MB\r\n"
    L"   Dateien größer als 100 MB.\r\n"
    L"\r\n"
    L"Size:<1MB\r\n"
    L"   Dateien kleiner als 1 MB.\r\n"
    L"\r\n"
    L"Size:10KB..20KB\r\n"
    L"   Dateien im Größenbereich von 10 bis 20 KB.\r\n"
    L"\r\n"
    L"Size:>=5GB\r\n"
    L"   Dateien mit einer Größe von mindestens 5 GB.\r\n"
    L"\r\n"
    L"SUCHBEGRIFFE UND FILTER KOMBINIEREN\r\n"
    L"*.pdf DateModified:20.05.2023\r\n"
    L"   PDF-Dateien, die am 20. Mai 2023 geändert wurden.\r\n"
    L"\r\n"
    L"*.mp4 Size:>100MB\r\n"
    L"   MP4-Dateien größer als 100 MB.\r\n"
    L"\r\n"
    L"*.pdf DateModified:01.05.2023..31.05.2023 Size:>1MB\r\n"
    L"   PDF-Dateien aus dem Änderungszeitraum Mai 2023, größer als 1 MB.\r\n"
    L"\r\n"
    L"SCHREIBWEISE UND TIPPS\r\n"
    L"• DateModified: und Size: ohne System.-Präfix verwenden.\r\n"
    L"• Kein Leerzeichen zwischen Filternamen und Doppelpunkt. Nach dem Doppelpunkt ist ein Leerzeichen erlaubt.\r\n"
    L"• Vergleichsoperatoren: > größer/später, < kleiner/früher, >= mindestens/ab, <= höchstens/bis einschließlich. Zwei Punkte (..) geben einen Bereich an.\r\n"
    L"• Mehrere einfache Suchbedingungen durch Leerzeichen trennen; sie müssen gemeinsam zutreffen (UND-Verknüpfung).\r\n"
    L"• * steht für beliebig viele Zeichen, z. B. *.pdf. Beispiele können markiert und mit Strg+C kopiert werden.\r\n"
    L"• Bei einer unvollständigen oder ungültigen Datumsangabe das Datum vervollständigen bzw. korrigieren.\r\n"
    L"\r\n"
    L"HINWEISE\r\n"
    L"Die normale Ordnersuche verwendet Windows Search und durchsucht auch Unterordner. Die Ergebnisse hängen vom Suchbereich, von der Verfügbarkeit der Windows-Suche und von deren Indizierung ab. Erweiterte AQS-Ausdrücke (z. B. OR/NOT oder relative Datumsangaben) werden vom Windows-Parser verarbeitet und sind von dessen Gebietsschema abhängig.\r\n"
    L"\r\n"
    L"Innerhalb eines 7z-Archivs ist nur die Suche nach Dateinamen und Platzhaltern möglich; die Datums- und Größenfilter stehen dort nicht zur Verfügung.\r\n";

static const WCHAR search_help_text_en[]=
    L"AQS SEARCH FILTERS (Advanced Query Syntax)\r\n"
    L"\r\n"
    L"AQS narrows a search to particular file properties such as the date modified or file size.\r\n"
    L"\r\n"
    L"HOW TO USE SEARCH FILTERS\r\n"
    L"1. Open the desired folder in the left or right file pane.\r\n"
    L"2. Enter the query in the search field to the right of the address field. Press Ctrl+F or F3 to focus the search field.\r\n"
    L"3. Choose DateModified: or Size: from the drop-down list if needed, then enter the filter value at the end of the text. You can also type filters directly.\r\n"
    L"4. Searching starts after a short typing pause (650 ms) or when you press Enter. Press Esc in the search field or clear the search text to return to the original folder.\r\n"
    L"\r\n"
    L"DATE MODIFIED – DateModified:\r\n"
    L"Enter the date in DD.MM.YYYY format. A single date covers the entire local calendar day (midnight until just before midnight of the following day).\r\n"
    L"\r\n"
    L"DateModified:20.05.2023\r\n"
    L"   Modified on 20 May 2023.\r\n"
    L"\r\n"
    L"DateModified:01.05.2023..31.05.2023\r\n"
    L"   Modified during May 2023, including 31 May.\r\n"
    L"\r\n"
    L"DateModified:>=20.05.2023\r\n"
    L"   Modified on or after 20 May 2023.\r\n"
    L"\r\n"
    L"DateModified:<20.05.2023\r\n"
    L"   Modified before 20 May 2023.\r\n"
    L"\r\n"
    L"DateModified:>20.05.2023\r\n"
    L"   Modified after 20 May 2023 (from 21 May).\r\n"
    L"\r\n"
    L"DateModified:<=20.05.2023\r\n"
    L"   Modified on or before 20 May 2023.\r\n"
    L"\r\n"
    L"FILE SIZE – Size:\r\n"
    L"Enter sizes with KB, MB or GB. Simple size filters on Windows 10 use explicit byte comparisons; other expressions use Windows Search.\r\n"
    L"\r\n"
    L"Size:>100MB\r\n"
    L"   Files larger than 100 MB.\r\n"
    L"\r\n"
    L"Size:<1MB\r\n"
    L"   Files smaller than 1 MB.\r\n"
    L"\r\n"
    L"Size:10KB..20KB\r\n"
    L"   Files from 10 to 20 KB in size.\r\n"
    L"\r\n"
    L"Size:>=5GB\r\n"
    L"   Files at least 5 GB in size.\r\n"
    L"\r\n"
    L"COMBINE SEARCH TERMS AND FILTERS\r\n"
    L"*.pdf DateModified:20.05.2023\r\n"
    L"   PDF files modified on 20 May 2023.\r\n"
    L"\r\n"
    L"*.mp4 Size:>100MB\r\n"
    L"   MP4 files larger than 100 MB.\r\n"
    L"\r\n"
    L"*.pdf DateModified:01.05.2023..31.05.2023 Size:>1MB\r\n"
    L"   PDF files modified in May 2023 and larger than 1 MB.\r\n"
    L"\r\n"
    L"SYNTAX AND TIPS\r\n"
    L"• Use DateModified: and Size: without the System. prefix.\r\n"
    L"• Do not put a space between the filter name and colon. A space after the colon is allowed.\r\n"
    L"• Comparison operators: > greater/later, < smaller/earlier, >= at least/on or after, <= at most/on or before. Two dots (..) specify a range.\r\n"
    L"• Separate simple search conditions with spaces; all conditions must match (AND).\r\n"
    L"• * matches any number of characters, e.g. *.pdf. Select and copy the examples using Ctrl+C.\r\n"
    L"• Complete or correct incomplete or invalid dates.\r\n"
    L"\r\n"
    L"NOTES\r\n"
    L"Ordinary folder searches use Windows Search and include subfolders. Results depend on the search scope, Windows Search availability and indexing. Advanced AQS expressions (e.g. OR/NOT or relative dates) use the Windows parser and depend on the Windows locale. The application language does not change AQS syntax.\r\n"
    L"\r\n"
    L"Inside a 7z archive, only file name and wildcard searches are available; date and size filters are not supported.\r\n"
;

/* Standard Win32 dialog with a read-only, selectable, word-wrapped text
   area. Reuse the existing aligned dialog-template writer. */
#define AQS_HELP_TEXT_ID 101
static LPARAM WINAPI search_help_proc(HWND h,UINT m,WPARAM w,LPARAM l){
    (void)l;
    if(m==0x110u){ /* WM_INITDIALOG */
        HWND edit=GetDlgItem(h,AQS_HELP_TEXT_ID),close=GetDlgItem(h,1);
        if(!edit||!close||!SetWindowTextW(edit,UI(search_help_text,search_help_text_en))){EndDialog(h,-1);return 1;}
        SendMessageW(edit,EM_SETSEL,0,0);
        SetFocus(close);return 0;
    }
    if(m==WM_CLOSE||(m==WM_COMMAND&&((UINT)w&0xffffu)==1)||(m==WM_COMMAND&&((UINT)w&0xffffu)==2)){
        EndDialog(h,1);return 1;
    }
    return 0;
}
static void show_search_help(void){
    BOOL saved=menu_command_running;menu_command_running=1;
    arc_dialog_words=0;
    arc_dlg_dword(0x80c800c0u|0x0800u);arc_dlg_dword(0);arc_dlg_word(2);
    arc_dlg_word(0);arc_dlg_word(0);arc_dlg_word(340);arc_dlg_word(246);
    arc_dlg_word(0);arc_dlg_word(0);arc_dlg_string(ui_text(L"Explorer2 – Hilfe zu AQS-Suchfiltern"));arc_dlg_word(9);arc_dlg_string(L"Segoe UI");
    /* WS_VSCROLL, ES_MULTILINE, ES_AUTOVSCROLL, ES_READONLY. No horizontal scroll. */
    arc_dlg_item(WS_BORDER|WS_TABSTOP|0x00200000u|0x0004u|0x0040u|0x0800u,7,7,326,210,AQS_HELP_TEXT_ID,L"Edit",L"");
    arc_dlg_item(WS_TABSTOP|1u,273,225,60,14,1,L"Button",ui_text(L"Schließen"));
    LPARAM result=DialogBoxIndirectParamW(instance,arc_dialog_template,mainwin,search_help_proc,0);
    if(result==-1)MessageBoxW(mainwin,UI(search_help_text,search_help_text_en),ui_text(L"Explorer2 – Hilfe zu AQS-Suchfiltern"),0x40);
    menu_command_running=saved;
}
