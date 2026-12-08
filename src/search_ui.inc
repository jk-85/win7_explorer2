/* Native editable drop-downs: Windows supplies the list, arrow, scrolling,
   focus and keyboard handling. The edit HWND remains the address editor. */
typedef struct {DWORD size;RECT item,button;DWORD state;HWND combo,edit,list;} ComboInfo;
_Static_assert(sizeof(ComboInfo)==64,"COMBOBOXINFO Win64 ABI");
DLL BOOL WINAPI GetComboBoxInfo(HWND,ComboInfo*);
DLL unsigned short WINAPI GetUserDefaultUILanguage(void);
static HWND combo_edit(HWND combo,int limit){
    if(!combo)return NULL;ComboInfo info={0};info.size=sizeof(info);if(!GetComboBoxInfo(combo,&info)||!info.edit)return NULL;
    SendMessageW(info.edit,WM_SETFONT,(WPARAM)GetStockObject(17),1);
    SendMessageW(combo,CB_LIMITTEXT,limit,0);SendMessageW(combo,CB_SETITEMHEIGHT,0,HIST_ROW_HEIGHT);SendMessageW(combo,CB_SETITEMHEIGHT,(WPARAM)-1,HIST_ROW_HEIGHT);SendMessageW(combo,CB_SETDROPPEDWIDTH,320,0);return info.edit;
}
static void search_cancel_timer(int slot){if(valid(slot)&&tabs[slot].search_timer){KillTimer(mainwin,TIMER_SEARCH+slot);tabs[slot].search_timer=0;}}
static void search_schedule(int slot){search_cancel_timer(slot);if(visible(slot))tabs[slot].search_timer=SetTimer(mainwin,TIMER_SEARCH+slot,SEARCH_DELAY,NULL)!=0;}
static void search_lock_address(int slot){Pane *t=&tabs[slot];t->search_address_locked=1;cancel_timer(slot);cancel_address_request(slot);t->editing=0;}
static void search_set_text(Pane *t,LPCWSTR s){if(t->search){t->search_updating=1;SetWindowTextW(t->search,s);t->search_updating=0;}}
static void search_reset(int slot){
    Pane *t=&tabs[slot];search_cancel_timer(slot);if(t->search_scope)CoTaskMemFree(t->search_scope);if(t->search_scope_path)CoTaskMemFree(t->search_scope_path);
    t->search_scope=NULL;t->search_scope_path=NULL;t->search_scope_label[0]=0;t->search_scope_generated=0;t->search_result=0;t->search_reopen=0;t->search_query[0]=0;t->search_shown[0]=0;t->search_filter_pending=0;search_set_text(t,L"");
}
static void search_nav_complete(int slot,BOOL same,int kind){
    Pane *t=&tabs[slot];if(kind==1){t->search_result=1;t->search_reopen=0;lstrcpynW(t->search_shown,t->search_query,SEARCH_CAP);recent_record_query(slot,t->search_query);if(t->search_scope)t->can_up=1;if(t->new_folder_button)EnableWindow(t->new_folder_button,0);return;}
    if(kind==3){
        /* An edited query must leave the previous native search view first.
           Keep the original scope and edit text, even for an async browse.
           Do not record this intermediate folder as a submitted query. */
        t->search_result=0;t->search_shown[0]=0;t->search_reopen=1;
        if(t->new_folder_button)EnableWindow(t->new_folder_button,1);
        if(visible(slot)&&!t->search_timer){
            if(!PostMessageW(mainwin,WM_APP_SEARCH,slot,(LPARAM)t->search_box))search_schedule(slot);
        }
        return;
    }
    if(!same||kind==2||t->search_reopen)search_reset(slot);if(!t->search_result){if(t->new_folder_button)EnableWindow(t->new_folder_button,1);recent_record_address(slot,t->path);}
}
static void search_nav_failed(int slot){Pane *t=&tabs[slot];t->search_reopen=0;if(!t->search_result){if(t->search_scope){CoTaskMemFree(t->search_scope);t->search_scope=NULL;}if(t->search_scope_path){CoTaskMemFree(t->search_scope_path);t->search_scope_path=NULL;}}lstrcpynW(t->search_query,t->search_shown,SEARCH_CAP);}
static BOOL search_begin_scope(int slot){
    Pane *t=&tabs[slot];if(t->search_scope)return 1;if(!t->location||!t->path[0])return 0;
    /* The computer root represents an unscoped Windows Search query.
       Other locations retain their precise Shell parsing scope. */
    if(!search_path(t->path)&&!namespace_address(t->path))return 0;
    PIDL p=ILClone(t->location);LPWSTR s=recent_dup(t->path);
    if(!p||!s){if(p)CoTaskMemFree(p);if(s)CoTaskMemFree(s);return 0;}
    t->search_scope=p;t->search_scope_path=s;lstrcpynW(t->search_scope_label,t->label,128);t->search_scope_generated=t->label_generated;return 1;
}
static void search_cancel_job(int slot){Pane *t=&tabs[slot];if(t->pending_nav&&t->pending_nav->search_kind){if(t->pending_nav->search_kind==3)t->search_reopen=0;cancel_nav_request(slot);nav_history_failed(&t->history);t->travel_flags=0;lstrcpynW(t->search_query,t->search_shown,SEARCH_CAP);}}
static BOOL search_leave(int slot){
    if(!valid(slot))return 0;Pane *t=&tabs[slot];search_lock_address(slot);search_cancel_timer(slot);t->search_filter_pending=0;search_set_text(t,L"");
    if(t->busy||(archive_is_active(slot)&&tabs[slot].pending_archive)){search_schedule(slot);return 1;}
    search_cancel_job(slot);
    if(archive_is_active(slot)){BOOL had=*t->search_query!=0;t->search_query[0]=0;t->search_shown[0]=0;if(had)archive_render(slot);set_status(slot,ready);return 1;}
    if(t->search_result&&t->search_scope){
        if(queue_search_nav(slot,NULL,t->search_scope,2))return 1;
        set_status(slot,L"Suchordner konnte nicht verlassen werden.");return 1;
    }
    search_reset(slot);set_status(slot,ready);return 1;
}
static void search_changed(int slot){
    Pane *t=&tabs[slot];if(t->search_updating||t->search_filter_pending||closing||mutating||!visible(slot))return;
    search_lock_address(slot);search_cancel_job(slot);search_schedule(slot);
}
static void search_apply_filter(int slot){
    Pane *t=&tabs[slot];int filter=t->search_filter_pending;t->search_filter_pending=0;if(!filter)return;
    LPWSTR q=CoTaskMemAlloc(SEARCH_CAP*sizeof(WCHAR));if(!q){search_set_text(t,t->search_dropdown_text);return;}
    BOOL ok=sf_insert(t->search_dropdown_text,q,SEARCH_CAP,filter);
    search_set_text(t,ok?q:t->search_dropdown_text);CoTaskMemFree(q);
    SetFocus(t->search);int end=GetWindowTextW(t->search,t->search_dropdown_text,SEARCH_CAP);SendMessageW(t->search,EM_SETSEL,end,end);SendMessageW(t->search,0x00b7u,0,0); /* EM_SCROLLCARET */
    set_status(slot,!ok?L"Suchtext zu lang.":filter==1?L"Änderungsdatum: TT.MM.JJJJ eingeben, z. B. 20.05.2023":L"Größe: z. B. >100MB oder 10KB..20KB eingeben.");
    /* Incomplete placeholders are ignored by search_execute; completed
       queries are resubmitted if filter selection cancelled an earlier job. */
    search_schedule(slot);
}
static void search_execute(int slot){
    if(!visible(slot)||closing||mutating)return;Pane *t=&tabs[slot];search_cancel_timer(slot);if(!t->search_address_locked)return;search_lock_address(slot);
    if(SendMessageW(t->search_box,CB_GETDROPPEDSTATE,0,0)){search_schedule(slot);return;}
    /* Filter insertion is UI-only; do not wait for an earlier search job. */
    if(t->search_filter_pending){search_apply_filter(slot);return;}
    if(menu_loop||menu_command_running||menu_preparing||navigation_depth||t->busy||tabs[slot].pending_archive){search_schedule(slot);return;}
    WCHAR q[SEARCH_CAP]={0};GetWindowTextW(t->search,q,SEARCH_CAP);sf_normalize(q,q,SEARCH_CAP,0);int n=lstrlenW(q);while(n&&q[n-1]==L' ')q[--n]=0;
    LPCWSTR start=q;while(*start==L' ')start++;
    if(!*start){search_leave(slot);return;}
    if(n&&q[n-1]==L':'&&!archive_is_active(slot))return;
    if((t->search_result||archive_is_active(slot))&&!lstrcmpW(start,t->search_shown))return;
    if(t->pending_nav){
        /* A user-requested folder change takes precedence over a posted reload. */
        if(!t->pending_nav->search_kind)return;
        if((t->pending_nav->search_kind==1||t->pending_nav->search_kind==3)&&!lstrcmpW(start,t->search_query))return;
    }
    if(archive_is_active(slot)){
        /* Match cached metadata only; no extraction and no Windows index. */
        if(sf_has_filter(start,1)||sf_has_filter(start,2)){set_status(slot,L"7z: Suche nach Dateinamen oder Platzhaltern.");return;}
        lstrcpynW(t->search_query,start,SEARCH_CAP);lstrcpynW(t->search_shown,start,SEARCH_CAP);recent_record_query(slot,start);archive_render(slot);set_status(slot,L"7z-Suchergebnisse – Dateinamen");return;
    }
    /* Avoid submitting incomplete German dates during the typing debounce. */
    LPWSTR rest=CoTaskMemAlloc(SEARCH_CAP*sizeof(WCHAR));if(!rest){set_status(slot,L"Nicht genügend Speicher.");return;}
    SearchDateBounds bounds;int date_result=sf_date_plan(start,rest,SEARCH_CAP,&bounds);CoTaskMemFree(rest);
    if(date_result<0){set_status(slot,date_result==-1?L"Änderungsdatum: TT.MM.JJJJ vollständig eingeben.":L"Ungültiges Änderungsdatum. Bitte TT.MM.JJJJ prüfen.");return;}
    if(!search_begin_scope(slot)){set_status(slot,L"In diesem Ordner ist die Windows-Suche nicht verfügbar.");return;}
    /* The worker creates a scoped search folder directly. Never parse a
       search-ms protocol URL or hand it to the Windows Explorer association. */
    search_cancel_job(slot);nav_history_failed(&t->history);t->travel_flags=0;
    /* A search-to-search BrowseToIDList may reuse the old filter/view even
       with ALWAYSNAVIGATE. Reproduce the reliable clear-and-reenter sequence
       internally, without clearing the edit. Start the new query only after
       the real scope's OnNavigationComplete. The continuation reads the
       current edit again, so typing during the reset cannot replay old text. */
    int kind=t->search_result?3:1;
    if(queue_search_nav(slot,kind==3?NULL:start,t->search_scope,kind)){
        t->search_reopen=kind==3;lstrcpynW(t->search_query,start,SEARCH_CAP);set_status(slot,L"Windows-Suche wird gestartet ...");
    }else set_status(slot,L"Suchabfrage konnte nicht gestartet werden.");
}
static void combo_populate(int slot,BOOL search){
    Pane *t=&tabs[slot];HWND combo=search?t->search_box:t->address_box,edit=search?t->search:t->address;
    RecentStrings *r=search?&search_recent[slot&1]:&address_recent[slot&1];
    int cap=search?SEARCH_CAP:PATH_CAP;LPWSTR text=CoTaskMemAlloc((UINT_PTR)cap*sizeof(WCHAR));if(!text)return;
    text[0]=0;GetWindowTextW(edit,text,cap);
    if(search){if(t->search_filter_pending){if(!sf_insert(t->search_dropdown_text,text,cap,t->search_filter_pending))lstrcpynW(text,t->search_dropdown_text,cap);t->search_filter_pending=0;}else sf_normalize(text,text,cap,0);}
    DWORD a=0,b=0;SendMessageW(edit,EM_GETSEL,(WPARAM)&a,(LPARAM)&b);
    t->updating=1;t->search_updating=1;SendMessageW(combo,CB_RESETCONTENT,0,0);
    int added=0;for(int i=0;i<r->count;i++){LPCWSTR item=r->item[i];WCHAR short_query[SEARCH_CAP];if(search&&sf_normalize(item,short_query,SEARCH_CAP,0))item=short_query;LRESULT row=SendMessageW(combo,CB_ADDSTRING,0,(LPARAM)item);if(row>=0){added++;if(!search)SendMessageW(combo,CB_SETITEMDATA,(WPARAM)row,history_path_kind(r->item[i]));}}
    if(search){t->search_history_count=added;lstrcpynW(t->search_dropdown_text,text,SEARCH_CAP);
        if(!archive_is_active(slot)){if(SendMessageW(combo,CB_ADDSTRING,0,(LPARAM)ui_text(L"Suchfilter: Änderungsdatum:"))>=0)SendMessageW(combo,CB_ADDSTRING,0,(LPARAM)ui_text(L"Suchfilter: Größe:"));}}
    SetWindowTextW(edit,text);SendMessageW(edit,EM_SETSEL,a,b);t->updating=0;t->search_updating=0;CoTaskMemFree(text);
}
static void combo_command(int slot,BOOL search,UINT code){
    Pane *t=&tabs[slot];HWND combo=search?t->search_box:t->address_box;
    if(code==CBN_SETFOCUS){if(search&&!t->search_updating)search_lock_address(slot);activate_pane(slot);return;}
    if(code==CBN_DROPDOWN){if(search)search_lock_address(slot);activate_pane(slot);combo_populate(slot,search);return;}
    if(code==CBN_CLOSEUP&&search&&t->search_filter_pending){PostMessageW(mainwin,WM_APP_SEARCH,slot,(LPARAM)combo);return;}
    if(code==CBN_KILLFOCUS){if(!search&&!t->in_address_browse)t->editing=0;return;}
    if(code==CBN_EDITCHANGE){if(search)search_changed(slot);else if(!t->updating){t->search_address_locked=0;t->search_filter_pending=0;search_cancel_timer(slot);cancel_pending_for_edit(slot);t->editing=1;schedule_address(slot);}return;}
    if(code!=CBN_SELENDOK||t->updating||t->search_updating)return;
    int pos=(int)SendMessageW(combo,CB_GETCURSEL,0,0);if(pos<0)return;
    if(search){search_lock_address(slot);search_cancel_timer(slot);search_cancel_job(slot);if(!archive_is_active(slot)&&pos>=t->search_history_count&&pos<t->search_history_count+2){t->search_filter_pending=pos-t->search_history_count+1;search_schedule(slot);if(!SendMessageW(combo,CB_GETDROPPEDSTATE,0,0))PostMessageW(mainwin,WM_APP_SEARCH,slot,(LPARAM)combo);}else PostMessageW(mainwin,WM_APP_SEARCH,slot,(LPARAM)combo);}
    else{t->search_address_locked=0;t->search_filter_pending=0;search_cancel_timer(slot);cancel_timer(slot);cancel_pending_for_edit(slot);t->editing=1;PostMessageW(mainwin,WM_APP_ADDRESS_HISTORY,slot,(LPARAM)combo);}
}
