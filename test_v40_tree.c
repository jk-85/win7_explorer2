/* Exercise production 7z navigation-tree code against mocked Win32/7z APIs. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uint16_t WCHAR;typedef const WCHAR *LPCWSTR;typedef WCHAR *LPWSTR;
typedef int BOOL,HRESULT;typedef void *HANDLE,*PIDL;typedef unsigned UINT;typedef uintptr_t WPARAM;typedef intptr_t LPARAM;
#define S_OK 0
#define E_FAIL (-1)
#define FAILED(h) ((h)<0)
#define PATH_CAP 32768
#define NODE_ARCHIVE 4
#define NODE_ARCHIVE_FOLDER 5
#define TVGN_CHILD 1
#define TVGN_NEXT 2
#define TVM_SETITEMW 3
#define TVM_DELETEITEM 4
#define TVM_EXPAND 5
#define TVE_EXPAND 2
#define TVIF_CHILDREN 0x40
#define TVI_LAST ((HANDLE)-1)
#define INVALID_HANDLE_VALUE ((HANDLE)-1)
#define ASYNC_ARCHIVE 5
#define ARC_OP_OPEN 0
static int allocations,fail_alloc;
static void *CoTaskMemAlloc(size_t n){if(fail_alloc)return NULL;void *p=malloc(n);if(p)allocations++;return p;}
static void CoTaskMemFree(void *p){if(p){allocations--;free(p);}}
static int lstrlenW(LPCWSTR s){int n=0;while(s[n])n++;return n;}
static int lower(WCHAR c){return c>=L'A'&&c<=L'Z'?c+32:c;}
static int lstrcmpiW(LPCWSTR a,LPCWSTR b){while(*a&&lower(*a)==lower(*b))a++,b++;return lower(*a)-lower(*b);}
static LPWSTR arc_dup(LPCWSTR p){size_t bytes=(lstrlenW(p)+1)*sizeof(WCHAR);LPWSTR s=CoTaskMemAlloc(bytes);if(s)memcpy(s,p,bytes);return s;}
#include "archive_open_policy.h"
#include "archive_internal_policy.h"
#include "archive_entry.h"
static void arc_free_entries(ArcEntry *e){while(e){ArcEntry *n=e->next;CoTaskMemFree(e->path);CoTaskMemFree(e);e=n;}}
static ArcEntry *fixture(void){
    const LPCWSTR names[]={L"docs",L"docs\\a.txt",L"docs\\nested",L"docs\\nested\\more",L"docs\\nested\\more\\readme.txt",L"empty",L"root.txt"};
    ArcEntry *head=NULL,**tail=&head;
    for(int i=0;i<7;i++){ArcEntry *e=CoTaskMemAlloc(sizeof(*e));assert(e);*e=(ArcEntry){.path=arc_dup(names[i]),.directory=i==0||i==2||i==3||i==5};*tail=e;tail=&e->next;}return head;
}
typedef struct AsyncJob AsyncJob;
struct AsyncJob {void(*work)(AsyncJob*);void(*finish)(AsyncJob*);void(*dispose)(AsyncJob*);HRESULT result;int lane,cancelled;};
typedef struct NavNode NavNode;
struct NavNode {NavNode *parent,*child,*next;int kind;BOOL loaded,load_failed,expanded,indicator;LPWSTR archive_path;HANDLE archive_root;ArcEntry *archive_entries;AsyncJob *load_job;};
typedef struct {LPWSTR file,folder;PIDL file_pidl;ArcEntry *entries;} ArchiveView;
typedef struct {AsyncJob job;LPWSTR path,folder;} ArchiveRequest;
static struct {ArchiveView *archive;} tabs[2];
static int active,closing,navigation_depth,tree_syncing,write_pending,visible_slot=1,sync_requests,read_calls,engine_ok=1,stamp_ok=1,submit_count,nav_cancel,arc_cancel,nav_direct;
static NavNode root;static HANDLE desktop_root=&root,tree_host=(HANDLE)1;static AsyncJob *queued;
static ArchiveRequest *submitted;
static BOOL valid(int s){return s>=0&&s<2;}
static BOOL visible(int s){return valid(s)&&visible_slot;}
static BOOL archive_write_pending(int s){(void)s;return write_pending;}
static void cancel_archive(int s){(void)s;arc_cancel++;}
static void cancel_nav_request(int s){(void)s;nav_cancel++;}
static BOOL archive_set_folder(int s,LPCWSTR folder){(void)s;nav_direct++;assert(folder);return 1;}
static ArchiveRequest *archive_new_job(int s,int op,LPCWSTR file){assert(valid(s)&&op==ARC_OP_OPEN);ArchiveRequest *r=CoTaskMemAlloc(sizeof(*r));if(!r)return NULL;*r=(ArchiveRequest){.path=arc_dup(file)};if(!r->path){CoTaskMemFree(r);return NULL;}return r;}
static void archive_job_dispose(AsyncJob *j){ArchiveRequest *r=(ArchiveRequest*)j;CoTaskMemFree(r->path);CoTaskMemFree(r->folder);CoTaskMemFree(r);}
static void archive_submit(ArchiveRequest *r){assert(!submitted);submitted=r;submit_count++;}
static NavNode *tree_node(HANDLE h){return h;}
static HANDLE tree_next(HANDLE h,UINT d){NavNode *n=h;return d==TVGN_CHILD?n->child:n->next;}
static HANDLE insert_node(HANDLE h,HANDLE after,PIDL a,PIDL b,LPCWSTR label,int kind,BOOL expandable){assert(h&&after==TVI_LAST&&!a&&!b&&label&&kind==NODE_ARCHIVE_FOLDER);NavNode *n=CoTaskMemAlloc(sizeof(*n));if(!n)return NULL;*n=(NavNode){.kind=kind,.parent=h,.indicator=expandable};NavNode **tail=&n->parent->child;while(*tail)tail=&(*tail)->next;*tail=n;return n;}
static void delete_node(NavNode *n){while(n->child)delete_node(n->child);NavNode **p=&n->parent->child;while(*p!=n)p=&(*p)->next;*p=n->next;CoTaskMemFree(n->archive_path);arc_free_entries(n->archive_entries);CoTaskMemFree(n);}
typedef struct {HANDLE hItem;UINT mask;int cChildren;} FAV_TVITEMW;
static LPARAM SendMessageW(HANDLE h,UINT m,WPARAM w,LPARAM l){assert(h==tree_host);if(m==TVM_SETITEMW){FAV_TVITEMW *item=(void*)l;assert(item->mask==TVIF_CHILDREN);((NavNode*)item->hItem)->indicator=item->cChildren;}else if(m==TVM_DELETEITEM)delete_node((NavNode*)l);else if(m==TVM_EXPAND){assert(w==TVE_EXPAND);((NavNode*)l)->expanded=1;}else assert(0);return 1;}
static BOOL tree_expanded(HANDLE h){return ((NavNode*)h)->expanded;}
static HANDLE find_descendant(HANDLE parent,PIDL p,int depth){assert(parent==desktop_root&&!depth);return p==&root?&root:NULL;}
static void request_tree_sync(void){sync_requests++;}
static void set_status(int s,LPCWSTR text){assert(valid(s)&&text);}
static void async_submit(AsyncJob *j){assert(j->lane==ASYNC_ARCHIVE&&!queued);queued=j;}
static void async_cancel(AsyncJob *j){if(j)j->cancelled=1;}
typedef struct {int n;} ArcStamp;typedef struct {int n;} ArcTemp;
static HANDLE arc_open_original(LPCWSTR f,ArcStamp *s){assert(archive_absolute_path(f)&&archive_7z_name(f));s->n=1;return (HANDLE)1;}
static BOOL CloseHandle(HANDLE h){assert(h==(HANDLE)1);return 1;}
typedef struct {LPCWSTR path;} ArcEngine;
static BOOL arc_prepare_engine(ArcEngine *e){if(!engine_ok)return 0;e->path=L"C:\\temp\\7za.exe";return 1;}
static void arc_release_engine(ArcEngine *e){e->path=NULL;}
static ArcTemp *arc_new_temp(void){return CoTaskMemAlloc(sizeof(ArcTemp));}
static void arc_free_temp(ArcTemp *t){CoTaskMemFree(t);}
static BOOL arc_list(LPCWSTR exe,LPCWSTR file,ArcTemp *t,ArcEntry **e,BOOL *encrypted,BOOL *special){assert(exe&&file&&t);*encrypted=*special=0;*e=fixture();read_calls++;return 1;}
static BOOL arc_current_stamp(LPCWSTR file,const ArcStamp *s){assert(file&&s->n==1);return stamp_ok;}
static BOOL populate_archive_node(HANDLE,BOOL);
static BOOL populate_node(HANDLE h,BOOL expand){return populate_archive_node(h,expand);}
#include "archive_tree.inc"
static void complete(void){AsyncJob *j=queued;assert(j);queued=NULL;j->work(j);if(!j->cancelled)j->finish(j);j->dispose(j);}
static void init(void){assert(!allocations);root=(NavNode){.kind=NODE_ARCHIVE,.archive_path=arc_dup(L"C:\\folder.7z\\archive.7Z"),.archive_root=&root,.indicator=1};}
static void clean(void){archive_tree_remove_children(&root);CoTaskMemFree(root.archive_path);arc_free_entries(root.archive_entries);assert(!allocations&&!queued&&!submitted&&!navigation_depth&&!tree_syncing);}
int main(void){
    init();assert(!populate_archive_node(&root,1)&&root.load_job&&queued);assert(!populate_archive_node(&root,1)&&root.load_job==queued);complete();
    assert(root.loaded&&root.expanded&&read_calls==1&&root.child&&root.child->next&&!root.child->next->next);
    NavNode *docs=root.child,*empty=docs->next;assert(!lstrcmpiW(docs->archive_path,L"docs")&&!lstrcmpiW(empty->archive_path,L"empty")&&docs->indicator&&!empty->indicator);
    assert(populate_archive_node(docs,1)&&docs->child&&!docs->child->next);assert(!lstrcmpiW(docs->child->archive_path,L"docs\\nested"));
    assert(populate_archive_node(empty,1)&&empty->loaded&&!empty->indicator&&!empty->child);assert(read_calls==1);
    ArchiveView v={.file=root.archive_path,.folder=(LPWSTR)L"docs\\nested\\more",.file_pidl=&root,.entries=fixture()};tabs[0].archive=&v;
    NavNode *selected=archive_tree_selection(0);assert(selected&&!lstrcmpiW(selected->archive_path,v.folder));
    assert(archive_tree_navigate(0,v.file,L"docs")&&nav_direct==1&&!submitted);
    assert(archive_tree_navigate(0,L"D:\\another.7z",L"docs\\nested")&&submitted&&!lstrcmpiW(submitted->folder,L"docs\\nested"));archive_job_dispose(&submitted->job);submitted=NULL;
    assert(archive_tree_navigate(0,L"D:\\another.7z",L"")&&submitted&&!submitted->folder);archive_job_dispose(&submitted->job);submitted=NULL;
    assert(!archive_tree_navigate(0,L"D:\\fake.7z.exe",L"")&&!archive_tree_navigate(0,L"D:\\another.7z",L"..\\escape"));write_pending=1;assert(!archive_tree_navigate(0,v.file,L"docs"));write_pending=0;
    archive_tree_refresh(0);assert(root.loaded&&root.child&&root.expanded&&read_calls==1);assert(archive_tree_selection(0));
    tabs[0].archive=NULL;arc_free_entries(v.entries);clean();
    init();engine_ok=0;assert(!populate_archive_node(&root,1));complete();assert(root.load_failed&&!root.loaded&&!root.child);assert(!populate_archive_node(&root,0)&&!queued);
    engine_ok=1;stamp_ok=0;assert(!populate_archive_node(&root,1));complete();assert(root.load_failed&&!root.loaded&&!root.child);
    stamp_ok=1;assert(!populate_archive_node(&root,1));AsyncJob *old=queued;root.load_job=NULL;complete();(void)old;assert(!root.loaded&&!root.child);
    assert(!populate_archive_node(&root,1));complete();assert(root.loaded&&root.child);clean();
    init();v=(ArchiveView){.file=root.archive_path,.folder=(LPWSTR)L"docs",.file_pidl=&root,.entries=fixture()};tabs[0].archive=&v;
    int calls=read_calls;assert(populate_archive_node(&root,1)&&!queued&&read_calls==calls);tabs[0].archive=NULL;arc_free_entries(v.entries);clean();
    puts("v40 7z tree: lazy directory-only population, nested selection, empty folders, cached listing reuse, navigation, refresh, unsafe-path rejection, missing engine, changed/stale listing and cleanup passed.");return 0;
}
