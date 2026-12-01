/* Background preparation for address, tree and native folder navigation.
   No Shell interface or HWND is passed to the worker. */
#define SIGDN_FILESYSPATH_NAV 0x80058000u
#define INVALID_FILE_ATTRIBUTES_NAV 0xffffffffu
DLL BOOL WINAPI GetVolumeInformationW(LPCWSTR,LPWSTR,DWORD,DWORD*,DWORD*,DWORD*,LPWSTR,DWORD);
struct NavRequest {
    AsyncJob job;
    int slot;
    UINT flags;int search_kind;BOOL english;
    BOOL resolve_link,from_address,initial,open_archive,open_archive_folder;
    PIDL input,target,parent;
    PIDL alternates[KNOWN_ALTERNATES];
    int known_hint;BOOL known_link;
    LPWSTR parsing,label;BOOL can_up;
    HANDLE favorite;
    WCHAR path[PATH_CAP];
    WCHAR original[PATH_CAP];
};
static void nav_dispose(AsyncJob *base){
    NavRequest *r=(NavRequest*)base;
    if(r->input)CoTaskMemFree(r->input);if(r->target)CoTaskMemFree(r->target);if(r->parent)CoTaskMemFree(r->parent);
    for(int i=0;i<KNOWN_ALTERNATES;i++)if(r->alternates[i])CoTaskMemFree(r->alternates[i]);
    if(r->parsing)CoTaskMemFree(r->parsing);if(r->label)CoTaskMemFree(r->label);CoTaskMemFree(r);
}
/* A UNC share itself may not support GetFileAttributes; volume probing with
   a trailing backslash is the documented alternative for a share root. */
static BOOL unc_share_root(LPCWSTR p){
    if(p[0]!=L'\\'||p[1]!=L'\\'||!p[2])return 0;
    int i=2;if(p[i]==L'?'||p[i]==L'.')return 0;
    while(p[i]&&p[i]!=L'\\')i++;if(!p[i]||!p[i+1])return 0;
    i++;while(p[i]&&p[i]!=L'\\')i++;return !p[i]||!p[i+1];
}
static HRESULT check_folder_readiness(PIDL p){
    if(win10_compat&&!*(const unsigned short*)p)return S_OK; /* virtual Desktop */
    LPWSTR path=NULL;HRESULT hr=SHGetNameFromIDList(p,SIGDN_FILESYSPATH_NAV,&path);
    if(FAILED(hr)||!path){if(path)CoTaskMemFree(path);return S_OK;} /* namespace, not filesystem */
    DWORD attributes=GetFileAttributesW(path);
    if(attributes==INVALID_FILE_ATTRIBUTES_NAV&&unc_share_root(path)){
        int n=lstrlenW(path);WCHAR *root=CoTaskMemAlloc((UINT_PTR)(n+2)*sizeof(WCHAR));
        if(root){lstrcpynW(root,path,n+2);if(n&&root[n-1]!=L'\\'){root[n++]=L'\\';root[n]=0;}
            if(GetVolumeInformationW(root,NULL,0,NULL,NULL,NULL,NULL,0))attributes=0x10u;
            else {
                /* A read-only share may deny volume metadata. A directory
                   enumeration still establishes reachability, including empty shares. */
                WCHAR *pattern=CoTaskMemAlloc((UINT_PTR)(n+2)*sizeof(WCHAR));
                if(pattern){lstrcpynW(pattern,root,n+2);pattern[n]=L'*';pattern[n+1]=0;
                    FAV_FIND_DATA data={0};HANDLE find=FindFirstFileW(pattern,&data);
                    if(find!=INVALID_HANDLE_VALUE){FindClose(find);attributes=0x10u;}
                    else if(GetLastError()==2)attributes=0x10u;
                    CoTaskMemFree(pattern);}
            }
            CoTaskMemFree(root);}
    }
    CoTaskMemFree(path);
    /* Some browsable Shell folders are backed by files, e.g. ZIP archives. */
    return attributes!=INVALID_FILE_ATTRIBUTES_NAV?S_OK:E_FAIL;
}
#include "known_folder_navigation.inc"
#include "search_folder.inc"
static void nav_work(AsyncJob *base){
    NavRequest *r=(NavRequest*)base;HRESULT hr;
    if(r->search_kind==1)hr=make_search_folder(r->path,r->input,&r->target,win10_compat,r->english);
    else if(r->input){
        r->target=ILClone(r->input);hr=r->target?S_OK:E_FAIL;
        /* The two Win10 This PC namespace entries can be activated from the
           native pane as well as the sidebar. Resolve exact aliases only;
           retain the native travel-log destination for Back/Forward. */
        if(win10_compat&&!r->flags&&!r->search_kind&&!FAILED(hr)&&*(const unsigned short*)r->target){
            LPWSTR name=NULL;SHGetNameFromIDList(r->target,SIGDN_DESKTOPABSOLUTEPARSING,&name);
            int kind=known_folder_name(name);if(!kind)kind=win10_known_folder_alias(name);
            if(name)CoTaskMemFree(name);
            if(kind){PIDL folder=NULL;r->known_hint=kind;
                if(!FAILED(win10_known_folder_target(kind,&folder))&&folder){CoTaskMemFree(r->target);r->target=folder;folder=NULL;}
                if(folder)CoTaskMemFree(folder);
            }
        }
        /* The desktop namespace has a valid empty PIDL; it is not a .lnk. */
        if(!FAILED(hr)&&r->resolve_link&&*(const unsigned short*)r->target)hr=resolve_tree_link(&r->target);
        /* A legacy .lnk may report SFGAO_FOLDER even after target binding
           failed. Do not feed the unresolved shortcut back to the browser. */
        if(!FAILED(hr)&&r->known_link&&r->target&&ILIsEqual(r->input,r->target))hr=E_FAIL;
    }else hr=parse_folder_path(r->path,&r->target);
    if(!FAILED(hr)&&r->target&&r->search_kind!=1)hr=check_folder_readiness(r->target);
    /* Old Desktop/Downloads shortcuts can be unresolved on Windows 10.
       Fallback only for these two named destinations, not other Favorites. */
    if((FAILED(hr)||!r->target)&&r->known_hint){
        PIDL known=NULL;HRESULT k=win10_compat?win10_known_folder_target(r->known_hint,&known):known_folder_target(r->known_hint,&known);
        if(!FAILED(k)&&known&&!FAILED(check_folder_readiness(known))){
            if(r->target)CoTaskMemFree(r->target);r->target=known;known=NULL;hr=S_OK;
        }
        if(known)CoTaskMemFree(known);
    }
    if(!FAILED(hr)&&r->target&&r->search_kind!=1)prepare_known_alternates(r,win10_compat);
    if(!FAILED(hr)&&r->target&&r->search_kind==1){
        /* The query belongs only to the search edit; keep the scope's label. */
        r->can_up=1;
    }else if(!FAILED(hr)&&r->target){
        SHGetNameFromIDList(r->target,SIGDN_DESKTOPABSOLUTEPARSING,&r->parsing);
        SHGetNameFromIDList(r->target,SIGDN_NORMALDISPLAY,&r->label);
        ShellItem *item=NULL,*parent=NULL;
        if(!FAILED(SHCreateItemFromIDList(r->target,&IID_IShellItem,(void**)&item))&&item){
            if(!FAILED(item->v->GetParent(item,&parent))&&parent){r->can_up=1;SHGetIDListFromObject(parent,&r->parent);}
            if(parent)parent->v->Release(parent);item->v->Release(item);
        }
        if(!r->parent&&r->can_up){r->parent=ILClone(r->target);if(r->parent&&!ILRemoveLastID(r->parent)){CoTaskMemFree(r->parent);r->parent=NULL;}}
    }
    base->result=hr;
}
/* Search PIDLs can compare equal despite different conditions. Always ask
   ExplorerBrowser to create the requested view, then restore its normal
   options on completion, failure or cancellation. Supported since Vista. */
static HRESULT force_search_navigation(Pane *t){
    DWORD options=0;HRESULT hr=t->browser->v->GetOptions(t->browser,&options);
    if(FAILED(hr)||(options&EBO_ALWAYSNAVIGATE))return hr;
    hr=t->browser->v->SetOptions(t->browser,options|EBO_ALWAYSNAVIGATE);
    if(!FAILED(hr)){t->search_saved_options=options;t->search_forced_options=1;}
    return hr;
}
static void clear_nav_approval(Pane *t){
    if(t->search_forced_options){t->search_forced_options=0;if(t->browser)t->browser->v->SetOptions(t->browser,t->search_saved_options);}
    if(t->approved_pidl)CoTaskMemFree(t->approved_pidl);t->approved_pidl=NULL;
    for(int i=0;i<KNOWN_ALTERNATES;i++){if(t->approved_alternates[i])CoTaskMemFree(t->approved_alternates[i]);t->approved_alternates[i]=NULL;}
    if(t->approved_parent)CoTaskMemFree(t->approved_parent);t->approved_parent=NULL;
    if(t->approved_path)CoTaskMemFree(t->approved_path);t->approved_path=NULL;
    if(t->approved_label)CoTaskMemFree(t->approved_label);t->approved_label=NULL;
    t->approved_accepted=t->approved_can_up=0;t->approved_search=0;
}
static void cancel_nav_request(int slot){
    if(!valid(slot))return;Pane *t=&tabs[slot];
    if(t->pending_nav){async_cancel(&t->pending_nav->job);t->pending_nav=NULL;}
}
static void cancel_address_request(int slot){
    if(valid(slot)&&tabs[slot].pending_nav&&tabs[slot].pending_nav->from_address){
        cancel_nav_request(slot);nav_history_failed(&tabs[slot].history);set_status(slot,ready);
    }
}
static void cancel_pending_for_edit(int slot){
    if(valid(slot)&&!archive_write_pending(slot))cancel_archive(slot);
    if(valid(slot)&&tabs[slot].pending_nav){
        cancel_nav_request(slot);tabs[slot].travel_flags=0;nav_history_failed(&tabs[slot].history);set_status(slot,ready);
    }
}
static void nav_finish(AsyncJob *base){
    NavRequest *r=(NavRequest*)base;int slot=r->slot;
    if(!valid(slot)||closing||tabs[slot].pending_nav!=r)return;
    Pane *t=&tabs[slot];t->pending_nav=NULL;
    if(r->from_address){
        /* User edits supersede pending work, including a newer partial path. */
        if(!GetWindowTextW(t->address,inputpath,PATH_CAP)||lstrcmpW(inputpath,r->original)){nav_history_failed(&t->history);set_status(slot,ready);return;}
    }
    if(FAILED(base->result)||!r->target){
        nav_history_failed(&t->history);t->travel_flags=0;
        if(r->search_kind){search_nav_failed(slot);set_status(slot,L"Windows-Suche konnte nicht geöffnet werden.");return;}
        /* Only explicit Enter can start an external handler. If a namespace
           provider recognized this archive as a folder, the normal success
           path below wins. Debounced typing never launches an executable. */
        if(r->open_archive&&visible(slot)&&archive_absolute_path(r->path)&&archive_7z_name(r->path)){
            int n=lstrlenW(r->path)+1;LPWSTR path=CoTaskMemAlloc((UINT_PTR)n*sizeof(WCHAR));
            if(path){lstrcpynW(path,r->path,n);if(queue_archive(slot,path))return;CoTaskMemFree(path);}
        }
        if(r->open_archive_folder&&visible(slot)&&queue_archive_location(slot,r->path))return;
        set_status(slot,r->from_address?L"Ordner nicht erreichbar – Pfad weiter eingeben.":L"Ordner oder Laufwerk nicht erreichbar.");
        if(!r->from_address)refresh_address(slot,0);return;
    }
    if(t->busy){
        /* A native navigation already owns this pane. Its completion wins;
           no stale queued destination may replace it. */
        nav_history_failed(&t->history);return;
    }
    if(r->resolve_link&&r->favorite&&tree_node(r->favorite)){
        NavNode *n=tree_node(r->favorite);
        if(n&&n->pidl&&r->input&&ILIsEqual(n->pidl,r->input)){
            forget_favorite_selection();favorite_selected_node=r->favorite;favorite_selected_target=ILClone(r->target);
        }
    }else if(r->resolve_link)forget_favorite_selection();
    if(!r->search_kind&&t->location&&ILIsEqual(t->location,r->target)&&!r->flags){
        if(t->search_reopen){search_reset(slot);t->search_address_locked=0;}
        if(archive_is_active(slot)){if(archive_write_pending(slot)){nav_history_failed(&t->history);return;}cancel_archive(slot);archive_destroy_view(slot);t->search_address_locked=0;update_label(slot);}
        nav_history_failed(&t->history);set_status(slot,ready);refresh_address(slot,0);request_tree_sync();return;
    }
    clear_nav_approval(t);t->approved_pidl=ILClone(r->target);
    if(!t->approved_pidl){if(r->search_kind)search_nav_failed(slot);set_status(slot,L"Nicht genügend Speicher.");nav_history_failed(&t->history);return;}
    for(int i=0;i<KNOWN_ALTERNATES;i++){t->approved_alternates[i]=r->alternates[i];r->alternates[i]=NULL;}
    t->approved_parent=r->parent;r->parent=NULL;t->approved_path=r->parsing;r->parsing=NULL;
    t->approved_label=r->label;r->label=NULL;t->approved_can_up=r->can_up;t->approved_search=r->search_kind;
    t->travel_flags=r->flags;
    if(r->search_kind&&FAILED(force_search_navigation(t))){
        clear_nav_approval(t);search_nav_failed(slot);nav_history_failed(&t->history);t->travel_flags=0;
        set_status(slot,L"Windows-Suche konnte nicht geöffnet werden.");return;
    }
    remember_ordinary_view(t);t->busy=1;
    if(visible(slot))set_count_part(slot&1,COUNT_LOADING);set_status(slot,L"Ordner wird geöffnet ...");
    HWND focus=GetFocus();BOOL keep=(r->from_address&&focus==t->address)||(r->search_kind&&focus==t->search);DWORD start=0,end=0;
    if(keep)SendMessageW(focus,EM_GETSEL,(WPARAM)&start,(LPARAM)&end);
    t->in_address_browse=r->from_address;navigation_depth++;
    HRESULT hr=t->browser->v->BrowseToIDList(t->browser,r->flags?NULL:r->target,r->flags);
    navigation_depth--;t->in_address_browse=0;
    if(keep&&visible(slot)&&IsWindow(focus)&&GetFocus()!=focus){SetFocus(focus);SendMessageW(focus,EM_SETSEL,start,end);}
    if(FAILED(hr)){if(r->search_kind)search_nav_failed(slot);clear_nav_approval(t);t->busy=0;nav_history_failed(&t->history);t->travel_flags=0;set_status(slot,L"Ordner konnte nicht geöffnet werden.");refresh_address(slot,0);}
}
static BOOL queue_nav_kind(int slot,LPCWSTR path,PIDL pidl,BOOL resolve_link,BOOL from_address,HANDLE favorite,UINT flags,BOOL initial,int search_kind){
    if(!valid(slot)||archive_write_pending(slot)||closing||!tabs[slot].browser||(!pidl&&(!path||!*path)))return 0;
    NavRequest *r=CoTaskMemAlloc(sizeof(*r));if(!r)return 0;
    /* Don't zero the two large strings on the stack. */
    r->job=(AsyncJob){0};r->job.lane=ASYNC_NAV;r->job.work=nav_work;r->job.finish=nav_finish;r->job.dispose=nav_dispose;
    r->slot=slot;r->flags=flags;r->search_kind=search_kind;r->english=ui_english;r->resolve_link=resolve_link;r->from_address=from_address;r->initial=initial;r->open_archive=0;r->open_archive_folder=0;r->favorite=favorite;r->input=NULL;r->target=NULL;r->parent=NULL;r->parsing=r->label=NULL;r->can_up=0;r->path[0]=0;r->original[0]=0;
    for(int i=0;i<KNOWN_ALTERNATES;i++)r->alternates[i]=NULL;
    if(pidl){r->input=ILClone(pidl);if(!r->input){nav_dispose(&r->job);return 0;}}
    r->known_hint=path&&!search_kind?known_folder_name(path):0;r->known_link=0;
    if(favorite){NavNode *n=tree_node(favorite);if(n&&n->kind==NODE_FAVORITE_LINK){r->known_hint=known_folder_name(n->label);r->known_link=r->known_hint&&favorite_is_shortcut_name(n->source.filename);}}
    if(path)lstrcpynW(r->path,path,PATH_CAP);
    if(from_address)GetWindowTextW(tabs[slot].address,r->original,PATH_CAP);
    cancel_nav_request(slot);tabs[slot].pending_nav=r;async_submit(&r->job);
    set_status(slot,L"Ordner wird geprüft ...");return 1;
}

static BOOL queue_nav(int slot,LPCWSTR path,PIDL pidl,BOOL resolve_link,BOOL from_address,HANDLE favorite,UINT flags,BOOL initial){
    return queue_nav_kind(slot,path,pidl,resolve_link,from_address,favorite,flags,initial,0);
}
static BOOL queue_search_nav(int slot,LPCWSTR query,PIDL scope,int kind){
    return queue_nav_kind(slot,query,scope,0,0,NULL,0,0,kind);
}

static BOOL queue_address_nav(int slot,LPCWSTR path,BOOL explicit_request){
    if(!queue_nav(slot,path,NULL,0,1,NULL,0,0))return 0;
    tabs[slot].pending_nav->open_archive=explicit_request&&archive_7z_name(path)&&archive_absolute_path(path);
    tabs[slot].pending_nav->open_archive_folder=explicit_request&&archive_path_split(path)!=0;
    return 1;
}
