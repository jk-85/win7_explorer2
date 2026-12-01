/* Exercise the exact archive handler against mock Windows/COM providers. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define DLL
#define WINAPI
#define S_OK 0
#define E_FAIL (-1)
#define E_POINTER ((HRESULT)0x80004003u)
#define E_NOINTERFACE ((HRESULT)0x80004002u)
#define FAILED(h) ((HRESULT)(h)<0)
#define SVGIO_SELECTION 1
#define SFGAO_FOLDER 0x20000000u
#define SFGAO_LINK 0x00010000u
#define SIGDN_FILESYSPATH_NAV 0x80058000u
#define SW_SHOW 5
#define ASYNC_NAV 0
#define FAVORITE_HKCU ((HANDLE)(uintptr_t)(int64_t)(int32_t)0x80000001u)
typedef uint16_t WCHAR;
typedef const WCHAR *LPCWSTR;typedef WCHAR *LPWSTR;
typedef int32_t BOOL,LONG,HRESULT;typedef uint32_t DWORD,ULONG,UINT;
typedef uintptr_t UINT_PTR;typedef void *HANDLE,*HWND,*PIDL;
typedef struct {DWORD a;uint16_t b,c;uint8_t d[8];} GUID;
static const GUID IID_IUnknown={0,0,0,{0xc0,0,0,0,0,0,0,0x46}},IID_IFolderView={2,0,0,{0}},IID_DropItemArray={3,0,0,{0}};
static BOOL guid_equal(const GUID *a,const GUID *b){return a&&b&&memcmp(a,b,sizeof(*a))==0;}
static int lstrlenW(LPCWSTR p){int n=0;while(*p++)n++;return n;}
static LPWSTR lstrcpynW(LPWSTR d,LPCWSTR s,int cap){int i=0;while(i<cap-1&&s[i]){d[i]=s[i];i++;}d[i]=0;return d;}
static BOOL eq(LPCWSTR a,LPCWSTR b){if(!a||!b)return a==b;while(*a&&*a==*b)a++,b++;return *a==*b;}
static int allocations;
static void *CoTaskMemAlloc(UINT_PTR n){void *p=calloc(1,n);assert(p);allocations++;return p;}
static void CoTaskMemFree(void *p){if(p){free(p);allocations--;}}
static LPWSTR dupw(LPCWSTR p){int n=lstrlenW(p)+1;return lstrcpynW(CoTaskMemAlloc(n*sizeof(WCHAR)),p,n);}
typedef struct ArchiveSite ArchiveSite;typedef struct ArchiveRequest ArchiveRequest;
typedef struct AsyncJob AsyncJob;
struct AsyncJob {void(*work)(AsyncJob*);void(*finish)(AsyncJob*);void(*dispose)(AsyncJob*);HRESULT result;unsigned lane;BOOL cancelled;};
static int submissions,cancellations;
static void async_submit(AsyncJob *j){assert(j->lane==ASYNC_NAV);submissions++;j->result=E_FAIL;}
static void async_cancel(AsyncJob *j){assert(!j->cancelled);j->cancelled=1;cancellations++;}
typedef struct Browser Browser;typedef struct FolderView FolderView;typedef struct DropItemArray DropItemArray;typedef struct ShellView ShellView;typedef struct ShellItem ShellItem;
typedef struct {HRESULT(*QueryInterface)(Browser*,const GUID*,void**);} BrowserVtbl;
struct Browser{const BrowserVtbl *v;};
typedef struct {HRESULT(*QueryInterface)(ShellView*,const GUID*,void**);} ShellViewVtbl;
struct ShellView{const ShellViewVtbl *v;};
typedef struct {HRESULT(*Items)(FolderView*,UINT,const GUID*,void**);ULONG(*Release)(FolderView*);} FolderViewVtbl;
struct FolderView{const FolderViewVtbl *v;};
typedef struct {HRESULT(*GetCount)(DropItemArray*,DWORD*);HRESULT(*GetItemAt)(DropItemArray*,DWORD,ShellItem**);ULONG(*Release)(DropItemArray*);} DropItemArrayVtbl;
struct DropItemArray{const DropItemArrayVtbl *v;};
typedef struct {HRESULT(*GetDisplayName)(ShellItem*,UINT,LPWSTR*);HRESULT(*GetAttributes)(ShellItem*,DWORD,DWORD*);ULONG(*Release)(ShellItem*);} ShellItemVtbl;
struct ShellItem{const ShellItemVtbl *v;};
typedef struct {BOOL used,busy;Browser *browser;ArchiveSite *archive_site;ArchiveRequest *pending_archive;} Pane;
static Pane tabs[2];static BOOL closing;
static BOOL valid(int s){return s>=0&&s<2&&tabs[s].used;}
static BOOL visible(int s){return valid(s);}
static LPCWSTR last_status[2];static int status_updates;
static void set_status(int s,LPCWSTR p){assert(valid(s));last_status[s]=p;status_updates++;}
static LPCWSTR name=L"archive.7z",path=L"C:\\Data with spaces\\archive.7z";
struct ArchiveRequest{AsyncJob job;int slot,outcome;LPWSTR path;};
#define ARCHIVE_OPENED 1
static void cancel_archive(int slot){if(tabs[slot].pending_archive){async_cancel(&tabs[slot].pending_archive->job);tabs[slot].pending_archive=NULL;}}
static BOOL queue_archive(int slot,LPWSTR p){cancel_archive(slot);ArchiveRequest *r=CoTaskMemAlloc(sizeof(*r));r->slot=slot;r->path=p;r->job.lane=ASYNC_NAV;tabs[slot].pending_archive=r;async_submit(&r->job);return 1;}
static void archive_finish(AsyncJob *j){ArchiveRequest *r=(ArchiveRequest*)j;if(tabs[r->slot].pending_archive==r){tabs[r->slot].pending_archive=NULL;set_status(r->slot,L"Archive opened");}}
static void archive_dispose(AsyncJob *j){ArchiveRequest *r=(ArchiveRequest*)j;CoTaskMemFree(r->path);CoTaskMemFree(r);}
static int native_navs,link,pidl_fail,nav_fail,resolve_links;
static HRESULT SHGetIDListFromObject(ShellItem *item,PIDL *p){assert(item);*p=pidl_fail?NULL:CoTaskMemAlloc(2);return pidl_fail?E_FAIL:S_OK;}
static BOOL queue_nav(int slot,LPCWSTR path,PIDL p,BOOL resolve,BOOL address,HANDLE favorite,UINT flags,BOOL initial){assert(valid(slot)&&!path&&p&&!address&&!favorite&&!flags&&!initial);native_navs++;resolve_links+=resolve;return !nav_fail;}
#include "archive_open.inc"
static int selected=1,folder,selection_fail,attribute_fail,display_fail,fs_fail,view_refs,array_refs,item_refs;
static HRESULT item_name(ShellItem *p,UINT id,LPWSTR *o){assert(p);*o=NULL;if(id==0x80018001u){if(display_fail)return E_FAIL;*o=dupw(name);}else{assert(id==SIGDN_FILESYSPATH_NAV);if(fs_fail)return E_FAIL;*o=dupw(path);}return S_OK;}
static HRESULT item_attrs(ShellItem *p,DWORD mask,DWORD *attrs){assert(p&&mask==(SFGAO_FOLDER|SFGAO_LINK));if(attribute_fail)return E_FAIL;*attrs=(folder?SFGAO_FOLDER:0)|(link?SFGAO_LINK:0);return S_OK;}
static ULONG release_item(ShellItem *p){assert(p&&item_refs>0);return --item_refs;}
static const ShellItemVtbl item_vtbl={item_name,item_attrs,release_item};static ShellItem item={&item_vtbl};
static HRESULT get_count(DropItemArray *a,DWORD *n){assert(a);*n=selected;return S_OK;}
static HRESULT get_item(DropItemArray *a,DWORD n,ShellItem **out){assert(a&&!n);*out=&item;item_refs++;return S_OK;}
static ULONG release_array(DropItemArray *p){assert(p&&array_refs>0);return --array_refs;}
static const DropItemArrayVtbl array_vtbl={get_count,get_item,release_array};static DropItemArray array={&array_vtbl};
static HRESULT get_items(FolderView *v,UINT scope,const GUID *iid,void **out){assert(v&&scope==SVGIO_SELECTION&&guid_equal(iid,&IID_DropItemArray));*out=NULL;if(selection_fail)return E_FAIL;*out=&array;array_refs++;return S_OK;}
static ULONG release_view(FolderView *v){assert(v&&view_refs>0);return --view_refs;}
static const FolderViewVtbl folder_vtbl={get_items,release_view};static FolderView folder_view={&folder_vtbl};
static HRESULT get_view(ShellView *v,const GUID *iid,void **out){assert(v&&guid_equal(iid,&IID_IFolderView));*out=&folder_view;view_refs++;return S_OK;}
static const ShellViewVtbl view_vtbl={get_view};static ShellView view={&view_vtbl};
static ArchiveProvider *installed[2];static int set_site_fail,objects;
typedef struct {ArchiveObjectWithSite object;int slot;} MockObject;
static HRESULT object_query(ArchiveObjectWithSite *o,const GUID *i,void **v){(void)o;(void)i;*v=NULL;return E_NOINTERFACE;}
static ULONG object_addref(ArchiveObjectWithSite *o){assert(o);return ++objects;}
static ULONG object_release(ArchiveObjectWithSite *o){assert(o&&objects>0);return --objects;}
static HRESULT object_set_site(ArchiveObjectWithSite *o,void *site){int slot=((MockObject*)o)->slot;if(set_site_fail&&site)return E_FAIL;if(installed[slot])installed[slot]->v->Release(installed[slot]);installed[slot]=site;if(site)installed[slot]->v->AddRef(installed[slot]);return S_OK;}
static HRESULT object_get_site(ArchiveObjectWithSite *o,const GUID *i,void **v){(void)o;(void)i;*v=NULL;return ARCHIVE_E_NOTIMPL;}
static const ArchiveObjectWithSiteVtbl object_vtbl={object_query,object_addref,object_release,object_set_site,object_get_site};
static MockObject mock_obj[]={{ {&object_vtbl},0},{{&object_vtbl},1}};
static Browser browsers[2];
static HRESULT browser_query(Browser *b,const GUID *i,void **out){assert(guid_equal(i,&IID_ArchiveObjectWithSite));int slot=b==&browsers[0]?0:1;*out=&mock_obj[slot].object;object_addref(*out);return S_OK;}
static const BrowserVtbl browser_vtbl={browser_query};
static void reset_selection(void){selected=1;link=pidl_fail=nav_fail=0;folder=selection_fail=attribute_fail=display_fail=fs_fail=0;name=L"archive.7z";path=L"C:\\Data with spaces\\archive.7z";}
static void test_launch(void){
    assert(archive_7z_name(L"x.7z")&&archive_7z_name(L"x.7Z")&&!archive_7z_name(L"x.zip")&&!archive_7z_name(L"x.7z.exe")&&!archive_7z_name(L"x.7z\\"));
    LPCWSTR valid_paths[]={L"C:\\a.7z",L"d:\\Ordner mit Leerzeichen\\ÄÖ.7Z",L"\\\\Server\\Share\\archive.7z",L"\\\\?\\UNC\\Server\\Share\\archive.7z",L"C:\\- switches & stuff.7z"};
    LPCWSTR invalid_paths[]={L"relative.7z",L"-flag.7z",L"C:relative.7z",L"C:\\x\".7z",L"C:\\x\n.7z",L"\\\\.\\Device\\x.7z",L"C:\\x.zip",L"C:\\x.7z.exe"};
    WCHAR args[256];for(unsigned i=0;i<sizeof(valid_paths)/sizeof(*valid_paths);i++){LPCWSTR p=valid_paths[i];assert(archive_quote_path(args,256,p));int n=lstrlenW(p);assert(args[0]==L'"'&&args[n+1]==L'"'&&!args[n+2]&&!memcmp(args+1,p,n*2));assert(!archive_quote_path(args,n+2,p));}
    for(unsigned i=0;i<sizeof(invalid_paths)/sizeof(*invalid_paths);i++)assert(!archive_quote_path(args,256,invalid_paths[i]));
    puts("7z path and quoting policy passed.");
}
static void test_site(void){
    for(int i=0;i<2;i++){browsers[i].v=&browser_vtbl;tabs[i].browser=&browsers[i];tabs[i].used=1;install_archive_site(i);assert(tabs[i].archive_site&&installed[i]&&tabs[i].archive_site->refs==2);}
    assert(!objects);ArchiveDialog *d[2]={NULL,NULL};
    for(int i=0;i<2;i++){
        void *out=NULL;assert(installed[i]->v->QueryService(installed[i],&IID_ArchiveCommDlgBrowser,&IID_ArchiveCommDlgBrowser2,&out)==S_OK);d[i]=out;
        assert(d[i]&&tabs[i].archive_site->refs==3);
        DWORD flags=0;assert(d[i]->v->GetViewFlags(d[i],&flags)==S_OK&&flags==0x10u);
        assert(d[i]->v->QueryInterface(d[i],&IID_IUnknown,&out)==S_OK&&out==installed[i]);installed[i]->v->Release(out);
        assert(installed[i]->v->QueryService(installed[i],&IID_DropItemArray,&IID_ArchiveCommDlgBrowser,&out)==E_NOINTERFACE&&!out);
    }
    unsigned cases=0;
    for(int slot=0;slot<2;slot++)for(int n=0;n<3;n++)for(int f=0;f<2;f++)for(int k=0;k<4;k++)for(int failure=0;failure<5;failure++){
        reset_selection();selected=n;folder=f;name=k==0?L"archive.7z":k==1?L"archive.7Z":k==2?L"archive.zip":L"archive.7z.exe";selection_fail=failure==1;attribute_fail=failure==2;display_fail=failure==3;fs_fail=failure==4;
        BOOL expected=n==1&&k<2&&!failure;BOOL inside=n==1&&f&&failure!=1&&failure!=2&&!expected;int before=submissions,nav_before=native_navs;
        HRESULT hr=d[slot]->v->OnDefaultCommand(d[slot],&view);assert((hr==S_OK)==(expected||inside)&&submissions-before==expected&&native_navs-nav_before==inside);assert(!view_refs&&!array_refs&&!item_refs);
        if(expected){ArchiveRequest *r=tabs[slot].pending_archive;assert(r&&r->slot==slot&&eq(r->path,path));r->outcome=ARCHIVE_OPENED;archive_finish(&r->job);assert(!tabs[slot].pending_archive);archive_dispose(&r->job);}
        else assert(!tabs[slot].pending_archive);cases++;
    }
    reset_selection();folder=1;name=L"folder";link=1;int nb=native_navs,rb=resolve_links;
    assert(archive_default_command_impl(d[0],&view,0)==ARCHIVE_S_FALSE&&native_navs==nb);
    assert(d[0]->v->OnDefaultCommand(d[0],&view)==S_OK&&native_navs==nb+1&&resolve_links==rb+1);
    pidl_fail=1;int sb=status_updates;assert(d[0]->v->OnDefaultCommand(d[0],&view)==S_OK&&status_updates==sb+1&&native_navs==nb+1);
    pidl_fail=0;nav_fail=1;sb=status_updates;assert(d[0]->v->OnDefaultCommand(d[0],&view)==S_OK&&status_updates==sb+1);
    reset_selection();assert(d[0]->v->OnDefaultCommand(d[0],&view)==S_OK);ArchiveRequest *old=tabs[0].pending_archive;
    assert(d[1]->v->OnDefaultCommand(d[1],&view)==S_OK);ArchiveRequest *right=tabs[1].pending_archive;
    assert(d[0]->v->OnDefaultCommand(d[0],&view)==S_OK);ArchiveRequest *fresh=tabs[0].pending_archive;assert(old->job.cancelled&&right!=fresh&&cancellations==1);
    int before=status_updates;archive_finish(&old->job);assert(status_updates==before&&tabs[0].pending_archive==fresh);archive_dispose(&old->job);
    cancel_archive(0);assert(fresh->job.cancelled);archive_dispose(&fresh->job);cancel_archive(1);archive_dispose(&right->job);
    for(int i=0;i<2;i++){remove_archive_site(&tabs[i]);assert(!installed[i]&&!tabs[i].archive_site);assert(d[i]->v->OnDefaultCommand(d[i],&view)==ARCHIVE_S_FALSE);d[i]->v->Release(d[i]);}
    set_site_fail=1;install_archive_site(0);assert(!tabs[0].archive_site&&!installed[0]);assert(!objects&&!allocations);
    printf("7z Shell service: %u default-command cases; same-pane folder navigation, explicit external opening, file/multiselect passthrough, independent sites, cancellation, stale results and COM lifetime passed.\n",cases);
}
int main(void){test_launch();test_site();return 0;}
