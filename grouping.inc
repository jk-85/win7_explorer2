/* Grouping is a property of the current embedded view, not a navigation
   command. Keep it separate from the existing v1 view/sort registry records. */
#define GROUP_MENU_NONE 0x7300u
#define GROUP_MENU_ASC 0x7301u
#define GROUP_MENU_DESC 0x7302u
#define GROUP_MENU_FIRST 0x7310u
#define GROUP_MENU_LIMIT 1024u
#define GROUP_MENU_LAST (GROUP_MENU_FIRST+GROUP_MENU_LIMIT-1u)
static const WCHAR folder_group_registry[]=L"Software\\Explorer2\\FolderGroups";
static const PropertyKey no_group_key={0}; /* PKEY_Null, not a NULL pointer */
typedef struct {PropertyKey key;BOOL ascending;} GroupPreference;
_Static_assert(sizeof(GroupPreference)==24,"Group preference ABI");
static BOOL group_is_none(const GroupPreference *g){return type_key_equal(&g->key,&no_group_key);}
static BOOL group_preference_equal(const GroupPreference *a,const GroupPreference *b){
    return type_key_equal(&a->key,&b->key)&&(group_is_none(a)||!!a->ascending==!!b->ascending);
}
static BOOL get_group_preference(FolderView2 *f,GroupPreference *g){
    *g=(GroupPreference){.ascending=1};HRESULT hr=f->v->GetGroupBy(f,&g->key,&g->ascending);
    /* S_FALSE means ungrouped; the output key need not be initialized. */
    if(hr==1){*g=(GroupPreference){.ascending=1};return 1;}
    if(hr!=S_OK)return 0;g->ascending=!!g->ascending;return 1;
}
static BOOL load_group_preference(LPCWSTR key,GroupPreference *g){
    DWORD n=sizeof(*g);*g=(GroupPreference){0};
    return key&&*key&&RegGetValueW(FAVORITE_HKCU,folder_group_registry,key,8u,NULL,g,&n)==0&&n==sizeof(*g)&&(g->ascending==0||g->ascending==1);
}
static BOOL save_group_preference(LPCWSTR key,const GroupPreference *g){
    return key&&*key&&RegSetKeyValueW(FAVORITE_HKCU,folder_group_registry,key,3u,g,sizeof(*g))==0;
}
/* Never call IContextMenu::InvokeCommand for Group by. On some native
   namespace views (notably Computer) it can be dispatched via the host site
   instead of modifying the embedded view. Use its IFolderView2 directly. */
static HRESULT apply_group_preference(Browser *b,const GroupPreference *g,BOOL recover_empty,BOOL computer){
    FolderView2 *f=NULL;
    if(FAILED(b->v->GetCurrentView(b,&IID_IFolderView2,(void**)&f))||!f)return E_FAIL;
    GroupPreference old;BOOL known=get_group_preference(f,&old);
    int before=-1,after=-1;
    if(recover_empty&&group_is_none(g))f->v->base.ItemCount((FolderView*)f,SVGIO_ALLVIEW,&before);
    FolderState sort=read_folder_state(b);
    HRESULT hr=known&&group_preference_equal(&old,g)?S_OK:f->v->SetGroupBy(f,&g->key,!!g->ascending);
    if(!FAILED(hr)&&recover_empty&&group_is_none(g))f->v->base.ItemCount((FolderView*)f,SVGIO_ALLVIEW,&after);
    f->v->base.Release((FolderView*)f);
    /* Computer can retain stale group layout even when ItemCount reports
       drives. Refresh that SAME IShellView after explicitly choosing None,
       or if any populated view has lost its item list. This also repairs a
       previously blank Computer view. Never navigate or touch travel history. */
    if(!FAILED(hr)&&recover_empty&&group_is_none(g)&&(computer||(before>0&&after==0))){
        ShellView *v=NULL;
        if(!FAILED(b->v->GetCurrentView(b,&IID_IShellView,(void**)&v))&&v){v->v->Refresh(v);v->v->Release(v);}
    }
    if(!FAILED(hr)&&folder_sort_valid(&sort)){
        FolderState actual=read_folder_state(b);
        if(!folder_sort_valid(&actual)||!folder_sort_equal(&sort,&actual))apply_folder_sort(b,&sort);
    }
    return hr;
}
static void restore_folder_grouping(Pane *t){
    GroupPreference g;
    if(t->browser&&load_group_preference(t->view_state_key,&g)){
        apply_group_preference(t->browser,&g,0,0);
        /* Grouping can alter native sort/column defaults. The snapshot
           must represent the restored view, not treat it as a new edit. */
        sync_type_columns(t);t->view_snapshot=read_folder_state(t->browser);
    }
}
