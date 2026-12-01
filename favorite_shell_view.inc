/* Optional native Favorites folder-view positioning, scoped to that view.
   IFolderViewOptions is documented on Win7; never change Explorer's registry
   or alter the default view options for other folders. */
#define FVO_CUSTOMPOSITION 0x2u
#define FVO_CUSTOMORDERING 0x4u
#define FWF_AUTOARRANGE 0x1u
#define FWF_SNAPTOGRID 0x4u
typedef struct FolderOptions FolderOptions;
typedef struct {
    HRESULT (WINAPI *QueryInterface)(FolderOptions*,const GUID*,void**);
    ULONG (WINAPI *AddRef)(FolderOptions*);
    ULONG (WINAPI *Release)(FolderOptions*);
    HRESULT (WINAPI *SetFolderViewOptions)(FolderOptions*,DWORD,DWORD);
    HRESULT (WINAPI *GetFolderViewOptions)(FolderOptions*,DWORD*);
} FolderOptionsVtbl;
struct FolderOptions {const FolderOptionsVtbl *v;};
static const GUID IID_IFolderViewOptions={0x3cc974d2,0xb302,0x4d36,{0xad,0x3e,0x06,0xd9,0x3f,0x69,0x5d,0x3f}};
static BOOL is_favorite_pidl(PIDL p){
    return p&&((favorites_namespace_pidl&&ILIsEqual(p,favorites_namespace_pidl))||
        (links_folder_pidl&&ILIsEqual(p,links_folder_pidl)));
}
static BOOL enable_favorite_positioning(ShellView *v){
    FolderOptions *options=NULL;
    if(FAILED(v->v->QueryInterface(v,&IID_IFolderViewOptions,(void**)&options))||!options)return 0;
    DWORD flags=0,mask=FVO_CUSTOMPOSITION|FVO_CUSTOMORDERING;
    HRESULT hr=options->v->GetFolderViewOptions(options,&flags);
    if(FAILED(hr)||(flags&mask)!=mask)hr=options->v->SetFolderViewOptions(options,mask,mask);
    options->v->Release(options);return !FAILED(hr);
}
static void apply_favorite_positioning(int slot){
    if(closing||!valid(slot))return;
    Pane *t=&tabs[slot];
    if(!t->favorite_view||!t->browser||t->busy||t->applying_favorite_options)return;
    t->applying_favorite_options=1;navigation_depth++;
    ShellView *v=NULL;
    if(!FAILED(t->browser->v->GetCurrentView(t->browser,&IID_IShellView,(void**)&v))&&v){
        if(enable_favorite_positioning(v)){
            FolderView2 *f=NULL;
            if(!FAILED(v->v->QueryInterface(v,&IID_IFolderView2,(void**)&f))&&f){
                UINT mode=0;DWORD flags=0;FolderView *base=(FolderView*)f;
                if(!FAILED(f->v->base.GetCurrentViewMode(base,&mode))&&(mode==1||mode==2||mode==5)){
                    DWORD mask=FWF_AUTOARRANGE|FWF_SNAPTOGRID;
                    if(FAILED(f->v->GetCurrentFolderFlags(f,&flags))||(flags&mask))
                        f->v->SetCurrentFolderFlags(f,mask,0);
                }
                f->v->base.Release(base);
            }
        }
        v->v->Release(v);
    }
    navigation_depth--;t->applying_favorite_options=0;
}
