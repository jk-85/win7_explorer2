"""Exercise the production query-edit and navigation paths with a Shell mock
that deliberately reuses the old search view even with EBO_ALWAYSNAVIGATE.
The mock reproduces the reported cut-and-reenter workaround: the search
conditions change only after leaving the old native search folder.
"""
from pathlib import Path
import subprocess, tempfile
p=Path(__file__).resolve().parent.parent
nav=(p/'src/async_navigation.inc').read_text(); ui=(p/'src/search_ui.inc').read_text()
main=(p/'src/explorer2.c').read_text()
def extract(s,a,b): return s[s.index(a):s.index(b,s.index(a))]
assert '#define EBO_ALWAYSNAVIGATE 0x04' in main
assert 'clear_nav_approval(t);\n    search_nav_complete' in main
assert 'clear_nav_approval(t);t->travel_flags=0;\n    t->busy=0;' in main
assert 'if(code==CBN_EDITCHANGE){if(search)search_changed(slot)' in ui
assert 'if(!t->search_reopen)search_set_text(t,t->search_query)' in main
assert 'if(show&&t->search_reopen&&t->search_address_locked&&!t->busy&&!t->pending_nav)search_schedule(slot)' in main
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uint16_t WCHAR;typedef const WCHAR *LPCWSTR;typedef WCHAR *LPWSTR;
typedef int BOOL,HRESULT,HWND;typedef unsigned DWORD,UINT;typedef uintptr_t WPARAM,UINT_PTR;typedef intptr_t LPARAM;typedef void *HANDLE;
#define SEARCH_CAP 1024
#define PATH_CAP 32768
#define KNOWN_ALTERNATES 3
#define EBO_ALWAYSNAVIGATE 4u
#define S_OK 0
#define E_FAIL (-1)
#define FAILED(h) ((h)<0)
#define TIMER_SEARCH 2000
#define WM_APP_SEARCH 0x8051
#define SEARCH_DELAY 650
#define CB_GETDROPPEDSTATE 0x157
#define EM_GETSEL 0xb0u
#define EM_SETSEL 0xb1u
#define COUNT_LOADING -1
#define NODE_FAVORITE_LINK 1
static int lstrlenW(LPCWSTR s){int n=0;while(s[n])n++;return n;}
static int lstrcmpW(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b)a++,b++;return *a-*b;}
#define lstrcmpiW lstrcmpW
static void lstrcpynW(LPWSTR d,LPCWSTR s,int cap){int i=0;while(i+1<cap&&s[i])d[i]=s[i],i++;d[i]=0;}
#include "search_filters.h"
#include "search_policy.h"
#include "navigation_history.h"
typedef struct {int kind;WCHAR query[SEARCH_CAP];} Item,*PIDL;
static int allocations,clone_fail;
static void *CoTaskMemAlloc(size_t n){void *p=malloc(n);if(p)allocations++;return p;}
static void CoTaskMemFree(void *p){if(p){free(p);allocations--;}}
static PIDL make_pidl(int kind,LPCWSTR query){PIDL p=CoTaskMemAlloc(sizeof(*p));assert(p);p->kind=kind;lstrcpynW(p->query,query,SEARCH_CAP);return p;}
static PIDL ILClone(PIDL p){if(clone_fail)return NULL;return make_pidl(p->kind,p->query);}
/* Model the Shell considering different filtered views the same folder. */
static BOOL ILIsEqual(PIDL a,PIDL b){return a&&b&&a->kind==b->kind;}
typedef struct {HRESULT result;BOOL cancelled;} AsyncJob;
typedef struct {AsyncJob job;int slot,search_kind;UINT flags;BOOL from_address,open_archive,open_archive_folder,resolve_link,can_up;HANDLE favorite;PIDL input,target,parent,alternates[KNOWN_ALTERNATES];LPWSTR parsing,label;WCHAR path[SEARCH_CAP],original[SEARCH_CAP];} NavRequest;
typedef struct Browser Browser;
typedef struct {HRESULT (*GetOptions)(Browser*,DWORD*);HRESULT (*SetOptions)(Browser*,DWORD);HRESULT (*BrowseToIDList)(Browser*,PIDL,UINT);} BrowserVtbl;
struct Browser {const BrowserVtbl *v;DWORD options;int slot;};
typedef struct {Browser *browser;PIDL location,search_scope,approved_pidl,approved_parent,approved_alternates[KNOWN_ALTERNATES];LPWSTR search_scope_path,approved_label,approved_path;BOOL approved_accepted,approved_can_up;int approved_search;BOOL search_result,search_timer,search_updating,search_address_locked,search_scope_generated,search_forced_options,search_reopen;DWORD search_saved_options;BOOL editing,updating,busy,label_generated,in_address_browse;int search_filter_pending;WCHAR search_scope_label[128],label[128],search_dropdown_text[SEARCH_CAP],search_query[SEARCH_CAP],search_shown[SEARCH_CAP],path[PATH_CAP];HWND search,search_box,address,new_folder_button;NavRequest *pending_nav;void *pending_archive;NavigationHistory history;UINT travel_flags;BOOL can_up;} Pane;
static Pane tabs[2];static Browser browsers[2];static WCHAR fields[2][SEARCH_CAP],shown[2][SEARCH_CAP],recorded[2][SEARCH_CAP],inputpath[PATH_CAP];
static int closing,mutating,menu_loop,menu_preparing,menu_command_running,navigation_depth,mainwin=9,focus=1,delayed,browse_fail,get_fail,set_fail,browses[2],history_records[2],status_errors,posted[2],resets[2],text_sets[2],hidden[2],post_fail,stale_reuses;
static NavRequest jobs[160];static int job_count;
static PIDL delayed_target;
static const LPCWSTR ready=L"Bereit";
static BOOL valid(int s){return s>=0&&s<2;}
static BOOL visible(int s){return valid(s)&&!hidden[s];}
static BOOL namespace_address(LPCWSTR p){(void)p;return 0;}
static BOOL archive_is_active(int s){(void)s;return 0;}
static BOOL archive_write_pending(int s){(void)s;return 0;}
static void archive_render(int s){(void)s;assert(0);}
static void cancel_archive(int s){(void)s;}
static void archive_destroy_view(int s){(void)s;}
static BOOL queue_archive(int s,LPWSTR p){(void)s;(void)p;assert(0);return 0;}
static BOOL queue_archive_location(int s,LPCWSTR p){(void)s;(void)p;assert(0);return 0;}
static BOOL archive_absolute_path(LPCWSTR p){return search_path(p);}
static BOOL archive_7z_name(LPCWSTR p){(void)p;return 0;}
static void update_label(int s){(void)s;}
static void refresh_address(int s,BOOL force){(void)s;(void)force;}
static void request_tree_sync(void){}
static void remember_ordinary_view(Pane *t){(void)t;}
static void set_count_part(int s,int n){(void)s;(void)n;}
static void set_status(int s,LPCWSTR p){assert(valid(s)&&p);if(!lstrcmpW(p,L"Windows-Suche konnte nicht geöffnet werden."))status_errors++;}
static void cancel_timer(int s){(void)s;}
static void cancel_address_request(int s){(void)s;}
static BOOL KillTimer(HWND h,UINT_PTR timer){assert(h==mainwin&&valid(timer-TIMER_SEARCH));return 1;}
static UINT_PTR SetTimer(HWND h,UINT_PTR timer,UINT delay,void *cb){assert(h==mainwin&&valid(timer-TIMER_SEARCH)&&delay==SEARCH_DELAY&&!cb);return timer;}
static HWND GetFocus(void){return focus;}
static HWND SetFocus(HWND h){return focus=h;}
static BOOL IsWindow(HWND h){return h!=0;}
static void SetWindowTextW(HWND h,LPCWSTR p){assert(h==1||h==2);text_sets[h-1]++;lstrcpynW(fields[h-1],p,SEARCH_CAP);}
static int GetWindowTextW(HWND h,LPWSTR p,int cap){assert(h==1||h==2);lstrcpynW(p,fields[h-1],cap);return lstrlenW(p);}
static intptr_t SendMessageW(HWND h,UINT m,WPARAM w,LPARAM l){(void)h;if(m==EM_GETSEL){*(DWORD*)w=1;*(DWORD*)l=2;}else assert(m==EM_SETSEL||m==CB_GETDROPPEDSTATE||m==0xb7u);return 0;}
static BOOL PostMessageW(HWND h,UINT m,WPARAM w,LPARAM l){assert(h==mainwin&&m==WM_APP_SEARCH&&valid(w)&&l==tabs[w].search_box);if(post_fail)return 0;posted[w]++;return 1;}
static void EnableWindow(HWND h,BOOL e){(void)h;(void)e;}
static LPWSTR recent_dup(LPCWSTR p){LPWSTR d=CoTaskMemAlloc((lstrlenW(p)+1)*sizeof(WCHAR));if(d)lstrcpynW(d,p,lstrlenW(p)+1);return d;}
static void recent_record_address(int s,LPCWSTR p){(void)s;(void)p;}
static void recent_record_query(int s,LPCWSTR p){history_records[s]++;lstrcpynW(recorded[s],p,SEARCH_CAP);}
static void async_cancel(AsyncJob *j){j->cancelled=1;}
static void cancel_nav_request(int s){if(tabs[s].pending_nav){async_cancel(&tabs[s].pending_nav->job);tabs[s].pending_nav=NULL;}}
typedef struct {PIDL pidl;} NavNode;
static NavNode *tree_node(HANDLE h){(void)h;return NULL;}
static HANDLE favorite_selected_node;static PIDL favorite_selected_target;
static void forget_favorite_selection(void){}
static void search_nav_failed(int);
static void search_reset(int);
static void search_nav_complete(int,BOOL,int);
static BOOL queue_search_nav(int s,LPCWSTR q,PIDL scope,int kind){assert(scope&&scope->kind==1&&job_count<160);cancel_nav_request(s);NavRequest *r=&jobs[job_count++];r->slot=s;r->search_kind=kind;r->job.result=S_OK;r->target=kind==1?make_pidl(2,q):ILClone(scope);if(q)lstrcpynW(r->path,q,SEARCH_CAP);tabs[s].pending_nav=r;return 1;}
'''
functions=extract(nav,'static HRESULT force_search_navigation(', 'static void cancel_nav_request(')+extract(nav,'static void nav_finish(', 'static BOOL queue_nav_kind(')+extract(ui,'static void search_cancel_timer(', 'static void combo_populate(')
checks=r'''
static HRESULT options_get(Browser *b,DWORD *o){if(get_fail)return E_FAIL;*o=b->options;return S_OK;}
static HRESULT options_set(Browser *b,DWORD o){if(set_fail)return E_FAIL;b->options=o;return S_OK;}
static void complete(Browser *b,PIDL p){Pane *t=&tabs[b->slot];int kind=t->approved_search;BOOL same=ILIsEqual(t->location,p);PIDL copy=ILClone(p);lstrcpynW(shown[b->slot],p->query,SEARCH_CAP);CoTaskMemFree(t->location);t->location=copy;if(kind==3)resets[b->slot]++;clear_nav_approval(t);search_nav_complete(b->slot,same,kind);t->busy=0;}
static HRESULT browse(Browser *b,PIDL p,UINT flags){assert(!flags&&p);browses[b->slot]++;if(browse_fail)return E_FAIL;
    /* The Shell reports a completed navigation but retains the old filter
       even when ALWAYSNAVIGATE was requested. Merely forcing navigation
       therefore cannot satisfy the result-content assertion below. */
    if(p->kind==2&&tabs[b->slot].location->kind==2){stale_reuses++;complete(b,tabs[b->slot].location);return S_OK;}
    if(ILIsEqual(tabs[b->slot].location,p)&&!(b->options&EBO_ALWAYSNAVIGATE))return S_OK;
    if(delayed){delayed_target=ILClone(p);return S_OK;}complete(b,p);return S_OK;}
static const BrowserVtbl vt={options_get,options_set,browse};
static void edit(int s,LPCWSTR q){SetWindowTextW(tabs[s].search,q);search_changed(s);assert(tabs[s].search_timer);}
static void finish_one(int s){NavRequest *r=tabs[s].pending_nav;assert(r);nav_finish(&r->job);assert(!tabs[s].pending_nav);}
static void dispatch(int s){if(posted[s]){posted[s]--;if(visible(s))search_execute(s);}}
static void finish(int s){for(int i=0;i<5;i++){if(tabs[s].pending_nav)finish_one(s);if(posted[s])dispatch(s);if(!tabs[s].pending_nav&&!posted[s])return;}assert(0);}
static void finish_delayed(int s){assert(delayed_target);complete(&browsers[s],delayed_target);CoTaskMemFree(delayed_target);delayed_target=NULL;}
static void eq(LPCWSTR a,LPCWSTR b){assert(!lstrcmpW(a,b));}
static void applied(int s,LPCWSTR q){eq(shown[s],q);eq(tabs[s].search_shown,q);eq(recorded[s],q);assert(tabs[s].search_result&&!tabs[s].busy&&browsers[s].options==0x80&&!tabs[s].search_forced_options&&!tabs[s].search_reopen);}
int main(void){
    for(int s=0;s<2;s++){
        Pane *t=&tabs[s];browsers[s]=(Browser){&vt,0x80,s};t->browser=&browsers[s];t->search=s+1;t->search_box=s+3;t->location=make_pidl(1,L"");lstrcpynW(t->path,L"C:\\Source",PATH_CAP);focus=t->search;
        edit(s,L"DateModified:10.10.2013");search_execute(s);finish(s);applied(s,L"DateModified:10.10.2013");PIDL scope=t->search_scope;
        int before=resets[s],record_before=history_records[s];
        edit(s,L"DateModified:10.10.2014");int sets=text_sets[s];search_execute(s);assert(t->pending_nav->search_kind==3);finish_one(s);
        assert(!t->search_result&&t->search_reopen&&t->search_scope==scope&&posted[s]&&history_records[s]==record_before);
        eq(fields[s],L"DateModified:10.10.2014");dispatch(s);assert(t->pending_nav->search_kind==1);finish(s);applied(s,L"DateModified:10.10.2014");assert(text_sets[s]==sets&&resets[s]==before+1);
        edit(s,L"DateModified:10.10.2014 Size:>5KB");sets=text_sets[s];search_execute(s);finish(s);applied(s,L"DateModified:10.10.2014 Size:>5KB");assert(text_sets[s]==sets);
        edit(s,L"DateModified:10.10.2013 Size:>5KB");search_execute(s);finish(s);applied(s,L"DateModified:10.10.2013 Size:>5KB");
        edit(s,L"DateModified:10.10.2013");search_execute(s);finish(s);applied(s,L"DateModified:10.10.2013");
        edit(s,L"*.pdf Size:>20MB");search_execute(s);NavRequest *stale=t->pending_nav;
        edit(s,L"*.pdf Size:>5GB");assert(stale->job.cancelled);search_execute(s);nav_finish(&stale->job);finish(s);applied(s,L"*.pdf Size:>5GB");assert(t->search_scope==scope);
        before=browses[s];search_execute(s);assert(!t->pending_nav&&browses[s]==before);
        edit(s,L"*.pdf Size:>5GB DateModified:");search_execute(s);assert(!t->pending_nav&&browses[s]==before);
        edit(s,L"DateModified:10.10.201");search_execute(s);assert(!t->pending_nav&&browses[s]==before);
        /* An edit during the asynchronous return to scope supersedes the
           originally requested query without clearing or rewriting text. */
        edit(s,L"*.pdf Size:>5GB DateModified:22.05.2023");search_execute(s);delayed=1;finish_one(s);assert(t->busy&&browsers[s].options==0x84&&t->search_forced_options);delayed=0;
        edit(s,L"*.pdf Size:>6GB");search_execute(s);assert(!t->pending_nav&&t->search_timer);finish_delayed(s);
        eq(fields[s],L"*.pdf Size:>6GB");assert(!posted[s]&&t->search_timer&&t->search_reopen);search_execute(s);finish(s);applied(s,L"*.pdf Size:>6GB");
        for(int error=0;error<4;error++){
            edit(s,L"*.pdf Size:>7GB");search_execute(s);get_fail=error==0;set_fail=error==1;browse_fail=error==2;clone_fail=error==3;finish(s);get_fail=set_fail=browse_fail=clone_fail=0;
            assert(!t->busy&&browsers[s].options==0x80&&!t->search_forced_options&&!t->search_reopen);eq(t->search_shown,L"*.pdf Size:>6GB");eq(t->search_query,L"*.pdf Size:>6GB");eq(fields[s],L"*.pdf Size:>7GB");
        }
        search_execute(s);finish(s);applied(s,L"*.pdf Size:>7GB");assert(t->search_scope==scope);
        /* If the view update itself is asynchronous, later edits must still
           be applied after its completion. */
        edit(s,L"DateModified:10.10.2014");search_execute(s);finish_one(s);dispatch(s);delayed=1;finish_one(s);delayed=0;
        edit(s,L"DateModified:10.10.2014 Size:>5KB");search_execute(s);assert(t->search_timer);finish_delayed(s);search_execute(s);finish(s);applied(s,L"DateModified:10.10.2014 Size:>5KB");
        /* Missing posted message falls back to the timer. */
        edit(s,L"DateModified:10.10.2013");search_execute(s);post_fail=1;finish_one(s);post_fail=0;assert(t->search_timer&&!posted[s]);search_execute(s);finish(s);applied(s,L"DateModified:10.10.2013");
        /* A hidden pane can resume its intermediate state on return. */
        edit(s,L"DateModified:10.10.2014");search_execute(s);hidden[s]=1;finish_one(s);assert(t->search_reopen&&!posted[s]&&!t->search_result);eq(fields[s],L"DateModified:10.10.2014");hidden[s]=0;search_schedule(s);search_execute(s);finish(s);applied(s,L"DateModified:10.10.2014");
        /* If the new search fails after the scope reset, the input stays
           intact and the next Enter retries against the actual scope. */
        edit(s,L"DateModified:10.10.2013 Size:>5KB");search_execute(s);finish_one(s);dispatch(s);browse_fail=1;finish_one(s);browse_fail=0;assert(!t->search_result&&!t->search_reopen&&!t->busy);eq(fields[s],L"DateModified:10.10.2013 Size:>5KB");search_execute(s);finish(s);applied(s,L"DateModified:10.10.2013 Size:>5KB");
        /* Clearing during the scope transition must not reopen an old query. */
        edit(s,L"DateModified:10.10.2014");search_execute(s);delayed=1;finish_one(s);delayed=0;edit(s,L"");search_execute(s);finish_delayed(s);search_execute(s);assert(!t->search_result&&!t->search_scope&&!t->search_reopen&&!t->pending_nav);
        edit(s,L"DateModified:10.10.2014 Size:>5KB");search_execute(s);finish(s);applied(s,L"DateModified:10.10.2014 Size:>5KB");
        edit(s,L"");search_execute(s);finish(s);assert(!t->search_result&&!t->search_scope&&browsers[s].options==0x80);
        /* Same ordinary folder must still use the original no-op fast path. */
        edit(s,L"");search_execute(s);finish(s);assert(!t->search_result&&!t->search_scope&&browsers[s].options==0x80);
        NavRequest *r=&jobs[job_count++];r->slot=s;r->job.result=S_OK;r->target=ILClone(t->location);t->pending_nav=r;before=browses[s];finish(s);assert(before==browses[s]);
        search_reset(s);CoTaskMemFree(t->location);t->location=NULL;
    }
    for(int i=0;i<job_count;i++)CoTaskMemFree(jobs[i].target);
    assert(!allocations&&status_errors==4&&!stale_reuses);puts("Search edits: exact reported date and size edits, both panes, forced-navigation-resistant Shell reuse, scope reset, latest-text continuation, incomplete filter guard, hidden pane resumption, no text rewrite, failure recovery, cancellation and normal folder no-op passed (mock Win32).");
    return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    c=Path(d)/'edit.c'; exe=Path(d)/'edit'; c.write_text(mock+functions+checks)
    subprocess.run(['clang','-std=c11','-O1','-fshort-wchar','-fsanitize=address,undefined','-I',str(p/'include'),'-I',str(p/'src'),str(c),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
