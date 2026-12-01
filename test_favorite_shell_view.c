/* Mock the native view option interfaces: never enable placement elsewhere. */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
typedef int HRESULT,BOOL;
typedef unsigned UINT,DWORD,ULONG;
typedef void *PIDL;
typedef struct {DWORD Data1;unsigned short Data2,Data3;unsigned char Data4[8];} GUID;
#define WINAPI
#define FAILED(hr) ((hr)<0)
typedef struct ShellView ShellView;
typedef struct FolderView FolderView;
typedef struct FolderView2 FolderView2;
typedef struct Browser Browser;
typedef struct {HRESULT (*QueryInterface)(ShellView*,const GUID*,void**);ULONG (*Release)(ShellView*);} ShellViewVtbl;
struct ShellView {const ShellViewVtbl *v;};
typedef struct {HRESULT (*GetCurrentViewMode)(FolderView*,UINT*);ULONG (*Release)(FolderView*);} FolderViewVtbl;
struct FolderView {const FolderViewVtbl *v;};
typedef struct {FolderViewVtbl base;HRESULT (*SetCurrentFolderFlags)(FolderView2*,DWORD,DWORD);HRESULT (*GetCurrentFolderFlags)(FolderView2*,DWORD*);} FolderView2Vtbl;
struct FolderView2 {const FolderView2Vtbl *v;};
typedef struct {HRESULT (*GetCurrentView)(Browser*,const GUID*,void**);} BrowserVtbl;
struct Browser {const BrowserVtbl *v;};
static const GUID IID_IShellView={1,0,0,{0}},IID_IFolderView2={2,0,0,{0}};
static PIDL favorites_namespace_pidl=(PIDL)10,links_folder_pidl=(PIDL)11;
static BOOL ILIsEqual(PIDL a,PIDL b){return a==b;}
typedef struct {BOOL favorite_view,busy,applying_favorite_options;Browser *browser;} Pane;
static Pane tabs[2];static int closing,navigation_depth;
static BOOL valid(int slot){return slot>=0&&slot<2;}
#include "favorite_shell_view.inc"
static DWORD option_flags,folder_flags;static UINT mode=1;
static int supports_options=1,supports_fv2=1,get_view_calls,option_writes,folder_writes,releases,option_error;
static HRESULT query_options(FolderOptions *f,const GUID *id,void **out){(void)f;(void)id;(void)out;return -1;}
static ULONG addref_options(FolderOptions *f){(void)f;return 1;}
static ULONG release_options(FolderOptions *f){(void)f;releases++;return 1;}
static HRESULT set_options(FolderOptions *f,DWORD mask,DWORD flags){(void)f;assert(mask==6&&flags==6);option_writes++;if(option_error)return -1;option_flags=(option_flags&~mask)|flags;return 0;}
static HRESULT get_options(FolderOptions *f,DWORD *flags){(void)f;*flags=option_flags;return 0;}
static const FolderOptionsVtbl options_vtable={query_options,addref_options,release_options,set_options,get_options};
static FolderOptions options={&options_vtable};
static HRESULT get_mode(FolderView *f,UINT *m){(void)f;*m=mode;return 0;}
static ULONG release_folder(FolderView *f){(void)f;releases++;return 1;}
static HRESULT set_flags(FolderView2 *f,DWORD mask,DWORD flags){(void)f;assert(mask==5&&flags==0);folder_flags=(folder_flags&~mask)|flags;folder_writes++;return 0;}
static HRESULT get_flags(FolderView2 *f,DWORD *flags){(void)f;*flags=folder_flags;return 0;}
static const FolderView2Vtbl folder_vtable={{get_mode,release_folder},set_flags,get_flags};
static FolderView2 folder={&folder_vtable};
static HRESULT query_shell(ShellView *v,const GUID *iid,void **out){(void)v;*out=NULL;if(iid==&IID_IFolderViewOptions&&supports_options){*out=&options;return 0;}if(iid==&IID_IFolderView2&&supports_fv2){*out=&folder;return 0;}return -1;}
static ULONG release_shell(ShellView *v){(void)v;releases++;return 1;}
static const ShellViewVtbl shell_vtable={query_shell,release_shell};static ShellView shell={&shell_vtable};
static HRESULT get_view(Browser *b,const GUID *iid,void **out){(void)b;assert(iid==&IID_IShellView);get_view_calls++;*out=&shell;return 0;}
static const BrowserVtbl browser_vtable={get_view};static Browser browser={&browser_vtable};
int main(void){
    assert(is_favorite_pidl((PIDL)10)&&is_favorite_pidl((PIDL)11)&&!is_favorite_pidl((PIDL)12)&&!is_favorite_pidl(NULL));
    tabs[0]=(Pane){1,0,0,&browser};tabs[1]=(Pane){0,0,0,&browser};
    apply_favorite_positioning(1);assert(!get_view_calls);
    option_flags=0x20;folder_flags=0x105;apply_favorite_positioning(0);
    assert(option_flags==0x26&&folder_flags==0x100&&option_writes==1&&folder_writes==1&&releases==3);
    assert(!navigation_depth&&!tabs[0].applying_favorite_options);
    apply_favorite_positioning(0);assert(option_writes==1&&folder_writes==1);
    mode=4;folder_flags=5;apply_favorite_positioning(0);assert(folder_flags==5&&folder_writes==1);
    mode=1;supports_options=0;apply_favorite_positioning(0);assert(folder_flags==5&&folder_writes==1);
    supports_options=1;option_flags=0;option_error=1;apply_favorite_positioning(0);assert(folder_flags==5&&folder_writes==1);
    option_error=0;supports_fv2=0;apply_favorite_positioning(0);assert(folder_writes==1);
    int calls=get_view_calls;tabs[0].busy=1;apply_favorite_positioning(0);assert(calls==get_view_calls);
    puts("Favorites native options: folder-scoped placement/order flags, icon-mode auto-arrange clearing, unsupported interfaces and no ordinary-folder changes passed (mock COM).");
    return 0;
}
