/* Explorer2-owned folder state. Left and right have independent persistent
   records. Shell parsing names are language-independent and can include UNC
   and virtual folders. The SHA-256 digest keeps registry value names short,
   including paths beyond MAX_PATH. Search results use their scope, not the
   query text, so editing filters does not create new view preferences. */
DLL UINT WINAPI ILGetSize(PIDL);
DLL HRESULT WINAPI PSGetPropertyKeyFromName(LPCWSTR,PropertyKey*);
static const WCHAR folder_state_registry[]=L"Software\\Explorer2\\FolderViews";
static BOOL folder_state_key(WCHAR key[68],int slot,WCHAR kind,LPCWSTR path,LPCWSTR sub,PIDL fallback){
    UINT_PTR provider=0,hash=0;unsigned char bytes[32];DWORD n=sizeof(bytes);BOOL ok=0;
    key[0]=0;
    if((!path||!*path)&&!fallback)return 0;
    if(!CryptAcquireContextW(&provider,NULL,NULL,24u,0xf0000000u)||!CryptCreateHash(provider,0x800cu,0,0,&hash))goto done;
    /* Include a discriminator and terminators to avoid path concatenation
       ambiguities. Keep exact case for case-sensitive Windows directories. */
    unsigned char marker=path&&*path?1:2;
    if(!CryptHashData(hash,&marker,1,0))goto done;
    if(marker==1){if(!CryptHashData(hash,(const unsigned char*)path,(DWORD)(lstrlenW(path)+1)*sizeof(WCHAR),0))goto done;}
    else {UINT size=ILGetSize(fallback);if(size<2||!CryptHashData(hash,fallback,size,0))goto done;}
    if(sub&&!CryptHashData(hash,(const unsigned char*)sub,(DWORD)(lstrlenW(sub)+1)*sizeof(WCHAR),0))goto done;
    if(!CryptGetHashParam(hash,2u,bytes,&n,0)||n!=32)goto done;
    key[0]=(slot&1)?L'R':L'L';key[1]=kind;key[2]=L'-';arc_sha_hex(bytes,key+3);ok=1;
 done:if(hash)CryptDestroyHash(hash);if(provider)CryptReleaseContext(provider,0);return ok;
}
static BOOL folder_state_load(LPCWSTR key,FolderState *state){
    DWORD bytes=sizeof(*state);*state=(FolderState){0};
    return key&&*key&&RegGetValueW(FAVORITE_HKCU,folder_state_registry,key,8u,NULL,state,&bytes)==0&&bytes==sizeof(*state)&&folder_state_valid(state);
}
static BOOL folder_state_save(LPCWSTR key,const FolderState *state){
    return key&&*key&&folder_state_valid(state)&&RegSetKeyValueW(FAVORITE_HKCU,folder_state_registry,key,3u,state,sizeof(*state))==0;
}
static FolderState default_folder_state(void){
    FolderState state={.version=FOLDER_STATE_VERSION,.mode=FVM_DETAILS,.size=-1};
    if(!FAILED(PSGetPropertyKeyFromName(L"System.ItemNameDisplay",&state.sort[0].key))){state.sort_count=1;state.sort[0].direction=1;}
    return state;
}
static FolderState read_folder_state(Browser *b){
    FolderState state={.version=FOLDER_STATE_VERSION,.size=-1};FolderView2 *f=NULL;
    if(!FAILED(b->v->GetCurrentView(b,&IID_IFolderView2,(void**)&f))&&f){
        if(FAILED(f->v->GetViewModeAndIconSize(f,&state.mode,&state.size))||!folder_mode_valid(state.mode,state.size)){
            state.mode=0;state.size=-1;f->v->base.GetCurrentViewMode((FolderView*)f,&state.mode);
        }
        int count=0;
        if(!FAILED(f->v->GetSortColumnCount(f,&count))&&count>0&&count<=FOLDER_SORT_LIMIT&&!FAILED(f->v->GetSortColumns(f,state.sort,count))){
            state.sort_count=count;if(!folder_sort_valid(&state))state.sort_count=0;
        }
        f->v->base.Release((FolderView*)f);
    }else{
        FolderView *base=NULL;if(!FAILED(b->v->GetCurrentView(b,&IID_IFolderView,(void**)&base))&&base){base->v->GetCurrentViewMode(base,&state.mode);base->v->Release(base);}
    }
    if(!folder_mode_valid(state.mode,state.size)){state.mode=0;state.size=-1;}
    return state;
}
static void apply_folder_mode(Browser *b,const FolderState *state){
    FolderView2 *f=NULL;HRESULT hr=E_FAIL;
    if(!FAILED(b->v->GetCurrentView(b,&IID_IFolderView2,(void**)&f))&&f){
        hr=state->size>=0?f->v->SetViewModeAndIconSize(f,state->mode,state->size):f->v->base.SetCurrentViewMode((FolderView*)f,state->mode);
        f->v->base.Release((FolderView*)f);
    }
    if(FAILED(hr)){
        FolderView *base=NULL;if(!FAILED(b->v->GetCurrentView(b,&IID_IFolderView,(void**)&base))&&base){base->v->SetCurrentViewMode(base,state->mode);base->v->Release(base);}
    }
}
static void apply_folder_sort(Browser *b,const FolderState *state){
    FolderView2 *f=NULL;if(folder_sort_valid(state)&&!FAILED(b->v->GetCurrentView(b,&IID_IFolderView2,(void**)&f))&&f){f->v->SetSortColumns(f,state->sort,state->sort_count);f->v->base.Release((FolderView*)f);}
}
#include "type_columns.inc"
static void apply_navigation_view(Pane *t){
    if(!t->browser)return;
    int slot=(int)(t-tabs);LPCWSTR path=t->search_result?t->search_scope_path:t->path;
    folder_state_key(t->view_state_key,slot,t->search_result?L'S':L'F',path,NULL,t->search_result?t->search_scope:t->location);
    FolderState state;if(!folder_state_load(t->view_state_key,&state))state=default_folder_state();
    t->type_epoch++;t->type_dirty=0;t->type_columns=load_type_columns(t->view_state_key);
    apply_folder_mode(t->browser,&state);apply_type_columns(t->browser,t->type_columns);
    apply_folder_sort(t->browser,&state);sync_type_columns(t);
    /* Baseline = actual supported state, not the requested state. Do not
       replace a saved preference merely because this view rejects it. */
    t->view_snapshot=read_folder_state(t->browser);
}
static void remember_ordinary_view(Pane *t){
    if(!t->browser||!t->used||t->busy||t->archive||!t->view_state_key[0])return;
    if(t->type_dirty&&save_type_columns(t->view_state_key,t->type_columns))t->type_dirty=0;
    FolderState now=read_folder_state(t->browser),baseline=t->view_snapshot;
    /* Avoid registry access on every timer tick when nothing changed. */
    BOOL changed=(folder_mode_valid(now.mode,now.size)&&folder_mode_valid(baseline.mode,baseline.size)&&(now.mode!=baseline.mode||now.size!=baseline.size))||
        (folder_sort_valid(&now)&&folder_sort_valid(&baseline)&&!folder_sort_equal(&now,&baseline));
    FolderState stored={0};
    if(changed){
        if(!folder_state_load(t->view_state_key,&stored)){
            stored=default_folder_state();if(folder_mode_valid(baseline.mode,baseline.size)){stored.mode=baseline.mode;stored.size=baseline.size;}
            if(folder_sort_valid(&baseline))folder_copy_sort(&stored,&baseline);
        }
    }
    if(folder_state_merge(&stored,&baseline,&now)&&!folder_state_save(t->view_state_key,&stored))return; /* retry later */
    t->view_snapshot=baseline;
}
static void poll_folder_views(void){
    static DWORD last;
    if(closing||mutating||navigation_depth||menu_loop||menu_preparing||menu_command_running||!valid(active))return;
    DWORD now=GetTickCount();if((DWORD)(now-last)<500u)return;last=now;
    int root=root_of(active);navigation_depth++;
    for(int slot=root;slot<=root+1;slot++)if(valid(slot)){
        Pane *t=&tabs[slot];if(t->browser&&!t->busy&&!t->archive){remember_ordinary_view(t);sync_type_columns(t);}
    }
    navigation_depth--;
}
