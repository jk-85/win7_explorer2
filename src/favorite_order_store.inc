/* Private, versioned REG_MULTI_SZ: logical defaults and Links filenames, not
   transient PIDLs or resolved paths. Save immediately on a successful move. */
#define FAVORITE_ORDER_MAX_BYTES (1024u*1024u)
static const WCHAR favorite_order_value[]=L"OrderV1";
static BOOL favorite_order_unsaved;
static LPCWSTR favorite_order_identity(const FavoriteSource *source){
    if(source->priority>=0&&source->priority<=1)return L":Recent";
    if(source->priority==2)return L":Desktop";
    return source->filename[0]?source->filename:NULL;
}
static void save_favorite_order(void){
    UINT_PTR chars=1; /* terminal empty string */
    for(HANDLE h=tree_next(favorites_root,TVGN_CHILD);h;h=tree_next(h,TVGN_NEXT)){
        NavNode *n=tree_node(h);LPCWSTR key=n?favorite_order_identity(&n->source):NULL;
        if(key)chars+=(UINT_PTR)lstrlenW(key)+1;
    }
    if(chars==1)chars=2;
    WCHAR *data=chars<=FAVORITE_ORDER_MAX_BYTES/sizeof(WCHAR)?CoTaskMemAlloc(chars*sizeof(WCHAR)):NULL;
    favorite_order_unsaved=1;
    if(data){
        UINT_PTR at=0;
        for(HANDLE h=tree_next(favorites_root,TVGN_CHILD);h;h=tree_next(h,TVGN_NEXT)){
            NavNode *n=tree_node(h);LPCWSTR key=n?favorite_order_identity(&n->source):NULL;
            if(key){int len=lstrlenW(key)+1;lstrcpynW(data+at,key,len);at+=(UINT_PTR)len;}
        }
        while(at<chars)data[at++]=0;
        favorite_order_unsaved=RegSetKeyValueW(FAVORITE_HKCU,favorite_settings_key,favorite_order_value,7u,data,(DWORD)(chars*sizeof(WCHAR)))!=0;
        CoTaskMemFree(data);
    }
    if(favorite_order_unsaved)set_status(active,L"Favoritenreihenfolge konnte nicht gespeichert werden.");
}
/* Untrusted registry contents: validate the entire list before reordering.
   Unknown or duplicate names are harmless; new entries append in default order. */
static BOOL apply_saved_favorite_order(const WCHAR *data,UINT_PTR chars){
    if(chars<2||data[chars-1]||data[chars-2])return 0;
    UINT_PTR pos=0;
    while(pos<chars&&data[pos]){
        UINT_PTR end=pos;while(end<chars&&data[end])end++;
        if(end>=chars-1||end-pos>=260)return 0;
        pos=end+1;
    }
    for(UINT_PTR i=pos;i<chars;i++)if(data[i])return 0;
    FavoriteEntry *ordered=NULL,**tail=&ordered;
    for(pos=0;pos<chars&&data[pos];pos+=(UINT_PTR)lstrlenW(data+pos)+1){
        FavoriteEntry **match=&favorite_entries;
        while(*match){LPCWSTR key=favorite_order_identity(&(*match)->source);if(key&&!lstrcmpiW(key,data+pos))break;match=&(*match)->next;}
        if(*match){FavoriteEntry *e=*match;*match=e->next;e->next=NULL;*tail=e;tail=&e->next;}
    }
    *tail=favorite_entries;favorite_entries=ordered;return 1;
}
static BOOL restore_saved_favorite_order(void){
    if(favorite_order_unsaved)return 0;
    DWORD bytes=0;
    if(RegGetValueW(FAVORITE_HKCU,favorite_settings_key,favorite_order_value,0x20u,NULL,NULL,&bytes)!=0||bytes<2*sizeof(WCHAR)||bytes>FAVORITE_ORDER_MAX_BYTES||bytes%sizeof(WCHAR))return 0;
    DWORD capacity=bytes;WCHAR *data=CoTaskMemAlloc(capacity);if(!data)return 0;
    BOOL ok=RegGetValueW(FAVORITE_HKCU,favorite_settings_key,favorite_order_value,0x20u,NULL,data,&bytes)==0&&bytes<=capacity&&!(bytes%sizeof(WCHAR))&&apply_saved_favorite_order(data,bytes/sizeof(WCHAR));
    CoTaskMemFree(data);return ok;
}
