#ifndef EXPLORER2_ARCHIVE_EDIT_POLICY_H
#define EXPLORER2_ARCHIVE_EDIT_POLICY_H
/* Worker-only manifest planning. Compare every explicit record before commit,
   including unaffected records. Synthetic parents are derived by the parser. */
#define ARC_OP_ADD 1
#define ARC_OP_DELETE 5
#define ARC_OP_MKDIR 6
#define ARC_OP_RENAME 7
#define ARC_OP_SHA256 8
static BOOL arc_edit_operation(int op){return op==ARC_OP_DELETE||op==ARC_OP_MKDIR||op==ARC_OP_RENAME;}
static BOOL arc_write_operation(int op){return op==ARC_OP_ADD||arc_edit_operation(op);}
static BOOL arc_selected_path(const ArcInput *inputs,LPCWSTR path){
    for(;inputs;inputs=inputs->next)if(!lstrcmpW(path,inputs->path)||(inputs->directory&&arc_descendant(path,inputs->path)))return 1;
    return 0;
}
static BOOL arc_expected_edit(int op,ArcEntry *before,const ArcInput *inputs,LPCWSTR target,ArcEntry **out){
    *out=NULL;ArcEntry *expected=NULL;
    if(!arc_edit_operation(op))return 0;
    if(op==ARC_OP_DELETE&&!inputs)return 0;
    if(op==ARC_OP_RENAME&&(!inputs||inputs->next))return 0;
    if(op!=ARC_OP_DELETE){
        if(!arc_relative_valid(target))return 0;
        ArcEntry *same=arc_find_entry(before,target);
        if(same&&(op!=ARC_OP_RENAME||lstrcmpW(same->path,inputs->path)))return 0;
    }
    for(const ArcInput *i=inputs;i;i=i->next){ArcEntry *e=arc_find_entry(before,i->path);if(!e||lstrcmpW(e->path,i->path)||e->directory!=i->directory||e->size!=i->size)return 0;}
    for(ArcEntry *e=before;e;e=e->next){
        if(e->synthetic)continue;
        BOOL selected=arc_selected_path(inputs,e->path);
        if(op==ARC_OP_DELETE&&selected)continue;
        LPWSTR renamed=NULL;LPCWSTR name=e->path;
        if(op==ARC_OP_RENAME&&selected){LPCWSTR suffix=e->path+lstrlenW(inputs->path);if(*suffix==L'\\')suffix++;renamed=arc_join(target,suffix);if(!renamed)goto fail;name=renamed;}
        BOOL ok=arc_relative_valid(name)&&arc_add_entry(&expected,name,e->size,e->directory,0,0,0);
        if(renamed)CoTaskMemFree(renamed);if(!ok)goto fail;
    }
    if(op==ARC_OP_MKDIR&&!arc_add_entry(&expected,target,0,1,0,0,0))goto fail;
    expected=arc_sort_entries(expected);
    for(ArcEntry *e=expected;e&&e->next;e=e->next)if(!lstrcmpiW(e->path,e->next->path))goto fail;
    *out=expected;return 1;
 fail:arc_free_entries(expected);return 0;
}
static BOOL arc_manifest_matches(ArcEntry *expected,ArcEntry *actual){
    while(actual||expected){
        if(actual&&actual->synthetic){actual=actual->next;continue;}
        if(!actual||!expected||lstrcmpW(actual->path,expected->path)||actual->directory!=expected->directory||actual->size!=expected->size)return 0;
        actual=actual->next;expected=expected->next;
    }return 1;
}
static void arc_sha_hex(const unsigned char digest[32],WCHAR out[65]){
    static const WCHAR hex[]=L"0123456789abcdef";for(int i=0;i<32;i++){out[i*2]=hex[digest[i]>>4];out[i*2+1]=hex[digest[i]&15];}out[64]=0;
}
#endif
