/* Exercise production worker enumeration and UI reconciliation with mocked
   Shell providers. No actual camera or Windows runtime is required. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uint16_t WCHAR;typedef const WCHAR *LPCWSTR;typedef WCHAR *LPWSTR;typedef int BOOL,HRESULT;typedef uint32_t DWORD,ULONG,UINT;typedef uintptr_t WPARAM;typedef intptr_t LPARAM,LRESULT;typedef void *HANDLE,*HWND,*PIDL,*HICON;
#define WINAPI
#define S_OK 0
#define S_FALSE 1
#define E_FAIL (-1)
#define FAILED(h) ((h)<0)
#define NODE_SHELL 3
#define NODE_ARCHIVE 4
#define NODE_ARCHIVE_FOLDER 5
#define SIGDN_FILESYSPATH 0x80058000u
#define TVGN_CHILD 4
#define TVGN_NEXT 1
#define TVI_LAST ((HANDLE)-1)
#define TVM_DELETEITEM 1
#define TVM_SETITEMW 2
#define TVM_EXPAND 3
#define TVM_SORTCHILDRENCB 4
#define TVIF_CHILDREN 0x40
#define TVIF_TEXT 1
#define TVE_EXPAND 2
#define SFGAO_HASSUBFOLDER 0x80000000u
#define SFGAO_FOLDER 0x20000000u
#define SIGDN_NORMALDISPLAY 0
#define SIGDN_DESKTOPABSOLUTEPARSING 0x80028000u
#define ASYNC_TREE 1
#define ASYNC_ICON 2
#define SHGFI_PIDL 8
#define SHGFI_ICON 0x100
#define SHGFI_SMALLICON 1
#define SHGFI_SYSICONINDEX 0x4000
static int lstrlenW(LPCWSTR s){int i=0;while(s[i])i++;return i;}
static WCHAR fold(WCHAR c){return c>=L'A'&&c<=L'Z'?c+32:c;}
static int lstrcmpW(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b){a++;b++;}return (int)*a-(int)*b;}
static int lstrcmpiW(LPCWSTR a,LPCWSTR b){while(*a&&fold(*a)==fold(*b)){a++;b++;}return (int)fold(*a)-(int)fold(*b);}
#include "archive_open_policy.h"
static LPWSTR lstrcpynW(LPWSTR d,LPCWSTR s,int n){int i=0;while(i<n-1&&s[i]){d[i]=s[i];i++;}d[i]=0;return d;}
static void *CoTaskMemAlloc(size_t n){return malloc(n);}
static void CoTaskMemFree(void *p){free(p);}
static PIDL pidl(int n){int *p=malloc(sizeof(int));*p=n;return p;}
static int id(PIDL p){return p?*(int*)p:-1;}
static PIDL ILClone(PIDL p){return pidl(id(p));}
static PIDL ILCombine(PIDL parent,PIDL rel){assert(parent&&rel);return ILClone(rel);}
static BOOL ILIsEqual(PIDL a,PIDL b){return id(a)==id(b);}
static int FOLDERID_Computer,FOLDERID_ControlPanelFolder,IID_NavFolder,control_lookup_fails;
static HRESULT SHGetKnownFolderIDList(const void *g,DWORD flags,void *token,PIDL *p){assert(!flags&&!token);if(g==&FOLDERID_Computer){*p=pidl(100);return S_OK;}assert(g==&FOLDERID_ControlPanelFolder);*p=control_lookup_fails?NULL:pidl(120);return control_lookup_fails?E_FAIL:S_OK;}
#include "friendly_address.h"
static BOOL is_computer_path(LPCWSTR p){return !lstrcmpiW(p,L"ComputerCanonical");}
typedef struct AsyncJob AsyncJob;
struct AsyncJob {void (*work)(AsyncJob*);void (*finish)(AsyncJob*);void (*dispose)(AsyncJob*);HRESULT result;int lane;};
static int submitted;
static void async_submit(AsyncJob *j){assert(j->lane==ASYNC_TREE||j->lane==ASYNC_ICON);submitted++;}
typedef struct NavFolder NavFolder;typedef struct NavEnum NavEnum;
typedef struct {HRESULT (*Next)(NavEnum*,ULONG,PIDL*,ULONG*);ULONG (*Release)(NavEnum*);} EnumV;
struct NavEnum {EnumV *v;int i;};
typedef struct {HRESULT (*EnumObjects)(NavFolder*,HWND,DWORD,NavEnum**);HRESULT (*GetAttributesOf)(NavFolder*,UINT,PIDL*,DWORD*);HRESULT (*BindToObject)(NavFolder*,PIDL,void*,const void*,void**);HRESULT (*CompareIDs)(NavFolder*,LPARAM,PIDL,PIDL);ULONG (*Release)(NavFolder*);} FolderV;
struct NavFolder {FolderV *v;};
typedef struct {int id;DWORD attrs;int attr_fail,bindable;LPCWSTR name;} Item;
static Item entries[16];static int entry_count,enum_fails,fail_after,bind_count,enum_calls;static DWORD flags_seen;
static Item *entry(int i){for(int j=0;j<entry_count;j++)if(entries[j].id==i)return entries+j;return NULL;}
static HRESULT next(NavEnum *e,ULONG count,PIDL *p,ULONG *got){assert(count==1);*p=NULL;*got=0;if(fail_after>=0&&e->i>=fail_after)return E_FAIL;while(e->i<entry_count){Item *it=entries+e->i++;if(flags_seen==0x1020u&&!(it->attrs&SFGAO_FOLDER))continue;*p=pidl(it->id);*got=1;return S_OK;}return S_FALSE;}
static ULONG enum_release(NavEnum *e){free(e);return 0;}
static EnumV ev={next,enum_release};
static HRESULT enumerate(NavFolder *f,HWND h,DWORD flags,NavEnum **out){(void)f;assert(!h);flags_seen=flags;enum_calls++;if(enum_fails)return E_FAIL;*out=malloc(sizeof(NavEnum));**out=(NavEnum){&ev,0};return S_OK;}
static HRESULT attrs(NavFolder *f,UINT count,PIDL *p,DWORD *mask){(void)f;assert(count==1);Item *i=entry(id(*p));assert(i);if(i->attr_fail)return E_FAIL;*mask&=i->attrs;return S_OK;}
static NavFolder folder;
static HRESULT bind(NavFolder *f,PIDL p,void *b,const void *iid,void **out){(void)f;assert(!b&&iid==&IID_NavFolder);Item *i=entry(id(p));assert(i);bind_count++;*out=i->bindable?&folder:NULL;return i->bindable?S_OK:E_FAIL;}
static HRESULT compare(NavFolder *f,LPARAM flags,PIDL a,PIDL b){(void)f;assert(!flags);return id(a)<id(b)?0xffff:id(a)>id(b)?1:0;}
static ULONG release(NavFolder *f){assert(f==&folder);return 0;}
static FolderV fv={enumerate,attrs,bind,compare,release};static NavFolder folder={&fv};
static HRESULT bind_folder(PIDL p,NavFolder **out){assert(p);*out=&folder;return S_OK;}
static LPCWSTR filesystem_path(int i){
    switch(i){case 180:return L"C:\\";case 330:return L"C:\\Alpha.7z";case 331:return L"C:\\Upper.7Z";case 332:return L"C:\\folder.7z";case 333:return L"C:\\fake.7z.exe";case 334:return L"C:\\link.7z";case 335:return L"C:\\file.zip";case 336:return L"C:\\native.7z";case 337:return L"C:\\onlyArchives";case 338:return L"C:\\missing.7z";default:return NULL;}
}
static DWORD GetFileAttributesW(LPCWSTR path){
    if(!lstrcmpiW(path,L"C:\\")||!lstrcmpiW(path,L"C:\\folder.7z")||!lstrcmpiW(path,L"C:\\onlyArchives"))return 0x10;
    if(!lstrcmpiW(path,L"C:\\link.7z"))return 0x400;
    if(!lstrcmpiW(path,L"C:\\missing.7z"))return 0xffffffffu;
    return 0x80;
}
static HRESULT SHGetNameFromIDList(PIDL p,DWORD flags,LPWSTR *out){
    if(flags==SIGDN_FILESYSPATH){LPCWSTR name=filesystem_path(id(p));*out=NULL;if(!name)return E_FAIL;int n=lstrlenW(name)+1;*out=malloc(n*sizeof(WCHAR));lstrcpynW(*out,name,n);return S_OK;}
    Item *i=entry(id(p));assert(i);LPCWSTR name=flags==SIGDN_DESKTOPABSOLUTEPARSING?(id(p)==100?L"ComputerCanonical":id(p)==120?(control_lookup_fails?L"::{21EC2020-3AEA-1069-A2DD-08002B30309D}":L"unknown canonical identity"):id(p)==121?L"shell:::{26ee0668-a00a-44d7-9371-beb064c98683}":id(p)==122?L"::{21EC2020-3AEA-1069-A2DD-08002B30309D}":L"other"):i->name;*out=NULL;if(!name)return E_FAIL;int n=lstrlenW(name)+1;*out=malloc(n*sizeof(WCHAR));lstrcpynW(*out,name,n);return S_OK;}
typedef struct NavNode {PIDL pidl,relative;int kind;BOOL loaded,load_failed,computer_root,portable_branch;DWORD shell_actions;AsyncJob *load_job,*icon_job;int favorite_rank;WCHAR label[260];LPWSTR archive_path;HANDLE archive_root;} NavNode;
typedef struct {HANDLE hItem;UINT mask;int cChildren;LPWSTR pszText;int iImage,iSelectedImage;} FAV_TVITEMW;
typedef struct {HANDLE parent;int (*compare)(LPARAM,LPARAM,LPARAM);LPARAM param;} NAV_SORT;
static NavNode parent,desktop,favorite;
static HANDLE desktop_root=&desktop,favorites_root=&favorite,computer_node;
static HWND tree_host=(HWND)3;
static HANDLE children[32];static int children_count,insertions,deletions,sorts,expands,sync_requests,child_indicator;
static int tree_syncing,navigation_depth;
static DWORD computer_poll_tick;
static DWORD GetTickCount(void){return 1234;}
static NavNode *tree_node(HANDLE h){return h;}
static HANDLE tree_next(HANDLE h,UINT dir){if(dir==TVGN_CHILD)return children_count?children[0]:NULL;assert(dir==TVGN_NEXT);for(int i=0;i<children_count;i++)if(children[i]==h)return i+1<children_count?children[i+1]:NULL;return NULL;}
static BOOL populate_archive_node(HANDLE h,BOOL expand){(void)h;(void)expand;return 0;}
static HANDLE insert_node(HANDLE p,HANDLE after,PIDL full,PIDL relative,LPCWSTR label,int kind,BOOL expandable){assert(p&&after==TVI_LAST&&(kind==NODE_SHELL||kind==NODE_ARCHIVE)&&full&&relative);NavNode *n=calloc(1,sizeof(*n));n->kind=kind;n->pidl=full;n->relative=relative;lstrcpynW(n->label,label,260);if((((NavNode*)p)->computer_root||((NavNode*)p)->portable_branch)&&id(full)>=200&&id(full)<300)assert(expandable);children[children_count++]=n;insertions++;return n;}
static void delete_at(int i){NavNode *n=children[i];free(n->pidl);free(n->relative);free(n->archive_path);free(n);for(int j=i;j<children_count-1;j++)children[j]=children[j+1];children_count--;}
static LRESULT SendMessageW(HWND h,UINT msg,WPARAM w,LPARAM l){assert(h==tree_host);if(msg==TVM_DELETEITEM){for(int i=0;i<children_count;i++)if(children[i]==(HANDLE)l){delete_at(i);deletions++;return 1;}assert(0);}if(msg==TVM_SETITEMW){FAV_TVITEMW *item=(void*)l;assert(item->hItem);if(item->mask==TVIF_CHILDREN)child_indicator=item->cChildren;else assert(item->mask==TVIF_TEXT);return 1;}if(msg==TVM_EXPAND){assert(w==TVE_EXPAND&&l);expands++;return 1;}if(msg==TVM_SORTCHILDRENCB){NAV_SORT *s=(void*)l;sorts++;for(int i=1;i<children_count;i++){HANDLE value=children[i];int j=i;while(j&&s->compare((LPARAM)children[j-1],(LPARAM)value,s->param)>0){children[j]=children[j-1];j--;}children[j]=value;}return 1;}assert(0);return 0;}
static void request_tree_sync(void){sync_requests++;}
/* Unused icon-related API mocks, included to compile exact source. */
typedef struct {HICON hIcon;int iIcon;} FAV_FILEINFO;
#define TVIF_IMAGE 2
#define TVIF_SELECTEDIMAGE 0x20
static HANDLE tree_icons;
static uintptr_t SHGetFileInfoW(LPCWSTR a,DWORD b,FAV_FILEINFO*c,UINT d,UINT e){(void)a;(void)b;(void)c;(void)d;(void)e;return 0;}
static HICON ImageList_GetIcon(HANDLE h,int i,UINT f){(void)h;(void)i;(void)f;return NULL;}
static int ImageList_ReplaceIcon(HANDLE h,int i,HICON icon){(void)h;(void)i;(void)icon;return -1;}
static BOOL DestroyIcon(HICON h){(void)h;return 1;}
static HRESULT resolve_tree_link(PIDL *p){(void)p;return E_FAIL;}
static BOOL win10_compat;
#define KNOWN_DESKTOP 1
static HRESULT win10_known_folder_target(int kind,PIDL *p){(void)kind;*p=NULL;return E_FAIL;}
static int deleted_id;
static void follow_tree_delete(PIDL gone,PIDL folder_id){assert(id(folder_id)==181);deleted_id=id(gone);}
#include "async_tree.inc"
static void set_items(const Item *items,int n){memcpy(entries,items,n*sizeof(Item));entry_count=n;fail_after=-1;enum_fails=0;}
static void run(HANDLE h,BOOL refresh){NavNode *n=h;assert(queue_tree_request(h,!refresh,refresh));AsyncJob *j=n->load_job;j->work(j);j->finish(j);j->dispose(j);assert(!n->load_job&&!tree_syncing&&!navigation_depth);}
static NavNode *child(int i){assert(i<children_count);return children[i];}
int main(void){
    assert(tree_enum_flags(0,0)==0x1020&&tree_enum_flags(1,0)==0x60&&tree_enum_flags(0,1)==0x60);
    /* Desktop identifies the Computer root by PIDL, not localized label. */
    desktop.kind=NODE_SHELL;desktop.pidl=pidl(0);Item desk[]={{100,SFGAO_FOLDER|SFGAO_HASPROPSHEET,0,1,L"Dieser PC"},{110,SFGAO_FOLDER|SFGAO_HASSUBFOLDER|ITEM_ACTIONS,0,1,L"Ordner"}};set_items(desk,2);run(desktop_root,0);assert(flags_seen==0x60&&children_count==2&&computer_node==children[0]&&child(0)->computer_root&&!child(1)->computer_root);
    assert(child(0)->shell_actions==SFGAO_HASPROPSHEET&&child(1)->shell_actions==ITEM_ACTIONS);
    /* The navigation-only filter accepts known PIDL and both canonical CLSIDs,
       regardless of display language. Real folders with identical names stay. */
    while(children_count)delete_at(0);
    Item panels[]={{100,SFGAO_FOLDER,0,1,L"Computer"},{110,SFGAO_FOLDER,0,1,L"Systemsteuerung"},{120,SFGAO_FOLDER,0,1,L"Panneau de configuration"},{121,SFGAO_FOLDER,0,1,L"Control Panel"},{122,SFGAO_FOLDER,0,1,L"Systemsteuerung"},{130,SFGAO_FOLDER,0,1,L"Papierkorb"}};
    set_items(panels,6);run(desktop_root,0);assert(children_count==3&&id(child(0)->pidl)==100&&id(child(1)->pidl)==110&&id(child(2)->pidl)==130);
    /* If the known-folder lookup fails, canonical namespace names still work. */
    control_lookup_fails=1;run(desktop_root,1);assert(children_count==3&&id(child(1)->pidl)==110);control_lookup_fails=0;
    assert(!tree_is_control_panel_path(L"C:\\Systemsteuerung")&&!tree_is_control_panel_path(L"Control Panel")&&!tree_is_control_panel_path(L"::{21EC2020-3AEA-1069-A2DD-08002B30309D}suffix"));
    /* A drive, two different camera provider representations, and a normal
       file. Cameras have no SFGAO_HASSUBFOLDER and no filesystem path. */
    parent.kind=NODE_SHELL;parent.computer_root=1;parent.pidl=pidl(100);while(children_count)delete_at(0);computer_node=&parent;
    Item devices[]={{250,0,0,1,L"Canon PowerShot A650"},{180,SFGAO_FOLDER|PORTABLE_FILESYSTEM|SFGAO_HASSUBFOLDER,0,1,L"C:"},{240,PORTABLE_BROWSABLE,0,1,L"Canon PowerShot S5 IS"},{300,PORTABLE_FILESYSTEM|PORTABLE_STREAM,0,0,L"file.jpg"}};
    set_items(devices,4);run(&parent,0);assert(flags_seen==0x60&&children_count==3&&id(child(0)->pidl)==180&&id(child(1)->pidl)==240&&id(child(2)->pidl)==250&&!child(0)->portable_branch&&child(1)->portable_branch&&child(2)->portable_branch&&bind_count==1);
    NavNode *drive=child(0),*camera=child(1);camera->loaded=1;int old_insert=insertions,old_sync=sync_requests;
    run(&parent,1);assert(children_count==3&&child(0)==drive&&child(1)==camera&&camera->loaded&&insertions==old_insert&&sync_requests==old_sync);
    /* Disconnect one camera, attach another, preserve surviving nodes. */
    Item changed[]={{240,PORTABLE_BROWSABLE,0,1,L"Canon PowerShot S5 IS"},{220,SFGAO_FOLDER,0,1,L"USB Kamera"},{180,SFGAO_FOLDER|PORTABLE_FILESYSTEM|SFGAO_HASSUBFOLDER,0,1,L"C:"}};set_items(changed,3);run(&parent,1);assert(children_count==3&&child(0)==drive&&id(child(1)->pidl)==220&&child(2)==camera&&camera->loaded&&deletions==1&&sorts==1&&insertions==old_insert+1);
    entries[0].name=NULL;run(&parent,1);assert(parent.load_failed&&children_count==3&&deletions==1);entries[0].name=L"Canon PowerShot S5 IS";
    fail_after=1;run(&parent,1);assert(parent.load_failed&&children_count==3&&child(2)==camera&&deletions==1);fail_after=-1;enum_fails=1;run(&parent,1);assert(parent.load_failed&&children_count==3);enum_fails=0;
    /* No overlapping refresh of the same branch; stale result cannot apply. */
    assert(queue_tree_request(&parent,0,1));AsyncJob *old=parent.load_job;assert(!queue_tree_request(&parent,0,1));parent.load_job=NULL;old->work(old);old->finish(old);old->dispose(old);assert(children_count==3);
    while(children_count)delete_at(0);
    NavNode portable={0};portable.kind=NODE_SHELL;portable.portable_branch=1;portable.pidl=pidl(240);
    Item storage[]={{210,SFGAO_FOLDER,0,1,L"DCIM"},{310,PORTABLE_STREAM,0,0,L"IMG.JPG"},{320,0,1,0,L"bad.jpg"},{230,0,1,1,L"Storage"}};set_items(storage,4);run(&portable,0);assert(flags_seen==0x60&&children_count==2&&id(child(0)->pidl)==210&&id(child(1)->pidl)==230);
    while(children_count)delete_at(0);
    NavNode ordinary={0};ordinary.kind=NODE_SHELL;ordinary.pidl=pidl(181);set_items(storage,4);run(&ordinary,0);assert(flags_seen==0x1020&&children_count==1&&id(child(0)->pidl)==210&&!child(0)->portable_branch);
    /* Shell Delete can also return success on cancellation. Follow only a missing row. */
    for(int gone=0;gone<=1;gone++){
        if(gone)entry_count=0;
        assert(queue_tree_request(&ordinary,0,1));AsyncJob *job=ordinary.load_job;
        ((TreeRequest*)job)->deleted_item=child(0);job->work(job);job->finish(job);job->dispose(job);
        assert(deleted_id==(gone?210:0)&&children_count==1-gone);
    }
    while(children_count)delete_at(0);
    /* Real filesystem enumeration shows only normal archives and Shell containers.
       Display labels intentionally omit extensions on ordinary .7z files. */
    NavNode disk={.kind=NODE_SHELL,.pidl=pidl(180)};
    Item files[]={
      {330,PORTABLE_FILESYSTEM|PORTABLE_STREAM,0,0,L"Alpha"},
      {331,PORTABLE_FILESYSTEM|PORTABLE_STREAM,0,0,L"Upper"},
      {332,PORTABLE_FILESYSTEM|SFGAO_FOLDER,0,1,L"folder.7z"},
      {333,PORTABLE_FILESYSTEM|PORTABLE_STREAM,0,0,L"fake.7z.exe"},
      {334,PORTABLE_FILESYSTEM|PORTABLE_STREAM,0,0,L"link.7z"},
      {335,PORTABLE_FILESYSTEM|SFGAO_FOLDER|PORTABLE_STREAM,0,1,L"file.zip"},
      {336,PORTABLE_FILESYSTEM|SFGAO_FOLDER|PORTABLE_STREAM,0,1,L"native.7z"},
      {337,PORTABLE_FILESYSTEM|SFGAO_FOLDER,0,1,L"onlyArchives"},
      {338,PORTABLE_FILESYSTEM|PORTABLE_STREAM,0,0,L"missing.7z"},
      {339,PORTABLE_STREAM,0,0,L"virtual.7z"}};
    set_items(files,10);run(&disk,0);assert(flags_seen==0x60&&children_count==6);
    assert(child(0)->kind==NODE_ARCHIVE&&child(0)->archive_root==child(0)&&!lstrcmpW(child(0)->archive_path,L"C:\\Alpha.7z"));
    assert(child(1)->kind==NODE_ARCHIVE&&!lstrcmpW(child(1)->archive_path,L"C:\\Upper.7Z"));
    assert(id(child(2)->pidl)==332&&child(2)->kind==NODE_SHELL);
    assert(id(child(3)->pidl)==335&&child(3)->kind==NODE_SHELL);
    assert(id(child(4)->pidl)==336&&child(4)->kind==NODE_SHELL);
    assert(id(child(5)->pidl)==337&&child(5)->kind==NODE_SHELL);
    NavNode *arch=child(0);run(&disk,1);assert(child(0)==arch&&children_count==6);
    while(children_count)delete_at(0);free(disk.pidl);free(ordinary.pidl);free(portable.pidl);free(parent.pidl);free(desktop.pidl);
    printf("Portable tree: %d mocked enumerations; localized Computer identification, Control Panel namespace filtering, PTP/bindable cameras, non-folder filtering, USB arrival/removal, stable handles, failed/late results normal-folder isolation, 7z file discovery, native ZIP/7z provider preservation and fake/reparse/virtual archive filtering passed.\n",enum_calls);return 0;
}
