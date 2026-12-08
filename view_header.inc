/* Documented FOLDERFLAGS, available on Windows Vista and later. The Shell
   handles every view mode itself, including native mode changes. Do not hide
   a header HWND directly: that would leave the native layout inconsistent. */
#define FWF_NOCOLUMNHEADER 0x00800000u
#define FWF_NOHEADERINALLVIEWS 0x01000000u
#define FWF_HEADER_MASK (FWF_NOCOLUMNHEADER|FWF_NOHEADERINALLVIEWS)
static void enforce_header_policy(FolderView2 *f){
    DWORD flags=0;
    if(FAILED(f->v->GetCurrentFolderFlags(f,&flags))||
       (flags&FWF_HEADER_MASK)!=FWF_NOHEADERINALLVIEWS)
        f->v->SetCurrentFolderFlags(f,FWF_HEADER_MASK,FWF_NOHEADERINALLVIEWS);
}
static void apply_shell_header_policy(ShellView *v){
    FolderView2 *f=NULL;
    if(!FAILED(v->v->QueryInterface(v,&IID_IFolderView2,(void**)&f))&&f){
        enforce_header_policy(f);f->v->base.Release((FolderView*)f);
    }
}
static void apply_browser_header_policy(Browser *b){
    FolderView2 *f=NULL;
    if(!FAILED(b->v->GetCurrentView(b,&IID_IFolderView2,(void**)&f))&&f){
        enforce_header_policy(f);f->v->base.Release((FolderView*)f);
    }
}
