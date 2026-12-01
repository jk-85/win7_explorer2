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
    L"Größen mit KB, MB oder GB angeben. Die Größenabfrage wird von der Windows-Suche ausgewertet.\r\n"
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

/* Standard Win32 dialog with a read-only, selectable, word-wrapped text
   area. Reuse the existing aligned dialog-template writer. */
#define AQS_HELP_TEXT_ID 101
static LPARAM WINAPI search_help_proc(HWND h,UINT m,WPARAM w,LPARAM l){
    (void)l;
    if(m==0x110u){ /* WM_INITDIALOG */
        HWND edit=GetDlgItem(h,AQS_HELP_TEXT_ID),close=GetDlgItem(h,1);
        if(!edit||!close||!SetWindowTextW(edit,search_help_text)){EndDialog(h,-1);return 1;}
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
    arc_dlg_word(0);arc_dlg_word(0);arc_dlg_string(L"Explorer2 – Hilfe zu AQS-Suchfiltern");arc_dlg_word(9);arc_dlg_string(L"Segoe UI");
    /* WS_VSCROLL, ES_MULTILINE, ES_AUTOVSCROLL, ES_READONLY. No horizontal scroll. */
    arc_dlg_item(WS_BORDER|WS_TABSTOP|0x00200000u|0x0004u|0x0040u|0x0800u,7,7,326,210,AQS_HELP_TEXT_ID,L"Edit",L"");
    arc_dlg_item(WS_TABSTOP|1u,273,225,60,14,1,L"Button",L"Schließen");
    LPARAM result=DialogBoxIndirectParamW(instance,arc_dialog_template,mainwin,search_help_proc,0);
    if(result==-1)MessageBoxW(mainwin,search_help_text,L"Explorer2 – Hilfe zu AQS-Suchfiltern",0x40);
    menu_command_running=saved;
}
