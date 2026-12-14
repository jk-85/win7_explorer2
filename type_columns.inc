/* The visible column collection, not CM_STATE_VISIBLE alone, controls the
   native Details header. Store opt-ins separately from v1 view/sort records
   so upgrades keep existing view modes, icon sizes and sorting intact. */
static const WCHAR type_column_registry[]=L"Software\\Explorer2\\FolderTypeColumns";
static const PropertyKey type_keys[]={
    {{0xb725f130,0x47ef,0x101a,{0xa5,0xf1,0x02,0x60,0x8c,0x9e,0xeb,0xac}},4}, /* System.ItemTypeText */
    {{0x28636aa6,0x953d,0x11d2,{0xb5,0xd6,0x00,0xc0,0x4f,0xd9,0x18,0xd0}},11} /* System.ItemType */
};
#define TYPE_COLUMN_MASK 3u
#define TYPE_COLUMN_LIMIT 8192u
static BOOL type_key_equal(const PropertyKey *a,const PropertyKey *b){
    const unsigned char *x=(const unsigned char*)a,*y=(const unsigned char*)b;
    for(unsigned i=0;i<sizeof(*a);i++)if(x[i]!=y[i])return 0;
    return 1;
}
static DWORD type_key_bit(const PropertyKey *key){
    for(unsigned i=0;i<2;i++)if(type_key_equal(key,&type_keys[i]))return 1u<<i;
    return 0;
}
static DWORD load_type_columns(LPCWSTR key){
    DWORD mask=0,bytes=sizeof(mask);
    if(!key||!*key||RegGetValueW(FAVORITE_HKCU,type_column_registry,key,16u,NULL,&mask,&bytes)!=0||bytes!=sizeof(mask)||(mask&~TYPE_COLUMN_MASK))return 0;
    return mask;
}
static BOOL save_type_columns(LPCWSTR key,DWORD mask){
    return key&&*key&&RegSetKeyValueW(FAVORITE_HKCU,type_column_registry,key,4u,&mask,sizeof(mask))==0;
}
static ColumnManager *pane_column_manager(Browser *browser){
    ColumnManager *cm=NULL;ShellView *v=NULL;
    if(!FAILED(browser->v->GetCurrentView(browser,&IID_IShellView,(void**)&v))&&v){
        v->v->QueryInterface(v,&IID_IColumnManager,(void**)&cm);v->v->Release(v);
    }
    return cm;
}
static PropertyKey *column_keys(ColumnManager *cm,UINT flags,UINT *n){
    *n=0;UINT count=0;if(FAILED(cm->v->GetColumnCount(cm,flags,&count))||count>TYPE_COLUMN_LIMIT)return NULL;
    /* Reserve two extra slots for explicit Type opt-ins. */
    PropertyKey *keys=CoTaskMemAlloc((UINT_PTR)(count+2)*sizeof(*keys));if(!keys)return NULL;
    if(count&&FAILED(cm->v->GetColumns(cm,flags,keys,count))){CoTaskMemFree(keys);return NULL;}
    *n=count;return keys;
}
static DWORD type_mask(const PropertyKey *keys,UINT n){
    DWORD mask=0;for(UINT i=0;i<n;i++)mask|=type_key_bit(&keys[i]);return mask;
}
static BOOL read_type_columns(Browser *b,DWORD *mask){
    ColumnManager *cm=pane_column_manager(b);if(!cm)return 0;
    UINT n=0;PropertyKey *keys=column_keys(cm,2u,&n);BOOL ok=keys!=NULL;
    if(keys){*mask=type_mask(keys,n);CoTaskMemFree(keys);}cm->v->Release(cm);return ok;
}
/* Apply only when the actual visible collection differs. Keep the order,
   widths, and non-visibility state of unrelated columns. An unavailable or
   mandatory Shell column is left alone. No localized caption comparisons. */
static BOOL apply_type_columns(Browser *b,DWORD desired){
    ColumnManager *cm=pane_column_manager(b);if(!cm)return 0;
    UINT count=0,all_count=0;PropertyKey *old=column_keys(cm,2u,&count),*all=NULL,*next=NULL;
    ColumnInfo *info=NULL;BOOL ok=0;
    if(!old)goto done;
    DWORD visible_mask=type_mask(old,count),missing=desired&~visible_mask;
    if(missing){all=column_keys(cm,1u,&all_count);if(!all)goto done;missing&=type_mask(all,all_count);}
    if(!(visible_mask&~desired)&&!missing){ok=1;goto done;}
    next=CoTaskMemAlloc((UINT_PTR)(count+2)*sizeof(*next));info=CoTaskMemAlloc((UINT_PTR)(count+2)*sizeof(*info));
    if(!next||!info)goto done;
    UINT n=0;BOOL changed=0;
    for(UINT i=0;i<count;i++){
        info[i]=(ColumnInfo){.cbSize=sizeof(ColumnInfo),.dwMask=17u};
        if(FAILED(cm->v->GetColumnInfo(cm,&old[i],&info[i])))info[i].dwMask=0;
        DWORD bit=type_key_bit(&old[i]);
        if(bit&&!(desired&bit)&&!(info[i].dwState&8u)){changed=1;continue;}
        next[n++]=old[i];
    }
    UINT total=count;
    for(unsigned i=0;i<2;i++)if(missing&(1u<<i)){
        old[total]=type_keys[i];info[total]=(ColumnInfo){.cbSize=sizeof(ColumnInfo),.dwMask=17u};
        if(FAILED(cm->v->GetColumnInfo(cm,&old[total],&info[total])))info[total].dwMask=0;
        next[n++]=old[total++];changed=1;
    }
    if(!changed){ok=1;goto done;}
    if(!n)goto done; /* Never request an empty Details view. */
    if(FAILED(cm->v->SetColumns(cm,next,n)))goto done;
    /* SetColumns resets column state. Restore known widths/flags, but do
       not let a stale visible flag add Type back into the new collection. */
    for(UINT i=0;i<total;i++)if(info[i].dwMask){
        BOOL shown=0;for(UINT j=0;j<n;j++)if(type_key_equal(&old[i],&next[j])){shown=1;break;}
        info[i].dwState=(info[i].dwState&~1u)|(shown?1u:0u);
        info[i].dwMask=16u;
        if(shown&&info[i].uWidth&&!(info[i].dwState&2u))info[i].dwMask|=1u;
        cm->v->SetColumnInfo(cm,&old[i],&info[i]);
    }
    ok=1;
 done:if(info)CoTaskMemFree(info);if(next)CoTaskMemFree(next);if(all)CoTaskMemFree(all);if(old)CoTaskMemFree(old);cm->v->Release(cm);return ok;
}
static unsigned type_edit_depth;
static void sync_type_columns(Pane *t){
    if(type_edit_depth||!t->browser||!t->used||t->archive)return;
    if(t->type_dirty){if(save_type_columns(t->view_state_key,t->type_columns))t->type_dirty=0;}
    else t->type_columns=load_type_columns(t->view_state_key);
    DWORD mask=0;if(!read_type_columns(t->browser,&mask)||mask==t->type_columns)return;
    /* A visibility change can reset sorting. Preserve the active sort state. */
    FolderState before=read_folder_state(t->browser);
    if(apply_type_columns(t->browser,t->type_columns)){
        FolderState after=read_folder_state(t->browser);
        if(folder_sort_valid(&before)&&!folder_sort_equal(&before,&after))apply_folder_sort(t->browser,&before);
    }
}
/* Only explicit UI operations can change the stored preference. A late
   Shell template reset or refresh is corrected, never recorded as opt-in. */
typedef struct {Pane *pane;DWORD epoch,before;UINT mode;BOOL valid;} TypeEdit;
static TypeEdit begin_type_edit(Pane *t){
    TypeEdit edit={0};
    if(!t||!t->used||!t->browser||t->archive||t->busy||!t->view_state_key[0]||type_edit_depth)return edit;
    sync_type_columns(t);DWORD mask=0;
    if(!read_type_columns(t->browser,&mask))return edit;
    edit=(TypeEdit){.pane=t,.epoch=t->type_epoch,.before=mask,.mode=read_folder_state(t->browser).mode,.valid=1};
    type_edit_depth++;return edit;
}
/* Return once the change is recorded or this edit no longer owns the view. */
static BOOL capture_type_edit(TypeEdit edit){
    Pane *t=edit.pane;
    if(!t->used||t->busy||t->archive||!t->browser||t->type_epoch!=edit.epoch||read_folder_state(t->browser).mode!=edit.mode)return 1;
    DWORD after=0;if(!read_type_columns(t->browser,&after))return 0;
    DWORD changed=(edit.before^after)&TYPE_COLUMN_MASK;if(!changed)return 0;
    DWORD pref=t->type_dirty?t->type_columns:load_type_columns(t->view_state_key);
    t->type_columns=(pref&~changed)|(after&changed);
    t->type_dirty=!save_type_columns(t->view_state_key,t->type_columns);
    return 1;
}
/* The native column menu can post work after its input handler returns.
   Keep the original pane and column mask until the UI queue has drained. */
static TypeEdit pending_type_edit;
static void end_type_edit(TypeEdit edit,BOOL accepted){
    if(!edit.valid)return;
    if(accepted&&!capture_type_edit(edit)){pending_type_edit=edit;return;}
    type_edit_depth--;
}
static void finish_pending_type_edit(void){
    TypeEdit edit=pending_type_edit;
    pending_type_edit=(TypeEdit){0};
    capture_type_edit(edit);
    type_edit_depth--;
}
