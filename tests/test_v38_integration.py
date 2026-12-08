"""Exercise the actual filter/caret and address-refresh functions with Win32 mocks."""
from pathlib import Path
import subprocess, tempfile
p=Path(__file__).resolve().parent.parent
ui=(p/'src/search_ui.inc').read_text(); main=(p/'src/explorer2.c').read_text(); archive=(p/'src/archive_pane.inc').read_text()
def extract(text,start,end):
    a=text.index(start);return text[a:text.index(end,a)]
# Wire both controls to the same style, item heights and placement.
a=next(line for line in main.splitlines() if 't->address_box=ctrl(' in line)
s=next(line for line in main.splitlines() if 't->search_box=ctrl(' in line)
assert a.split('L"",')[1].split(',id+')[0]==s.split('L"",')[1].split(',id+')[0]
assert 'ag.edit_width,320,1' in main and 'ag.search_width,320,1' in main
assert 'if(search_kind)t->search_address_locked=1;else if(!same)t->search_address_locked=0;' in main
assert 'refresh_address(' not in extract(ui,'static void search_execute(', 'static void combo_populate(')
assert 'search_lock_address(slot);search_cancel_timer(slot);t->search_filter_pending=0;search_set_text(t,L"");' in ui
assert 'if(v->address&&lstrcmpiW(v->address,s))p->search_address_locked=0' in archive
assert 'return localized_friendly_address(t->search_scope_path,t->search_scope_generated?ui_text(t->search_scope_label):t->search_scope_label);' in main
assert 'if(!t->search_address_locked)return;' in ui
functions=extract(ui,'static void search_lock_address(', 'static void search_reset(')+extract(ui,'static void search_apply_filter(', 'static void search_execute(')+extract(main,'static void refresh_address(', 'static void set_status(')
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uint16_t WCHAR;typedef const WCHAR *LPCWSTR;typedef WCHAR *LPWSTR;typedef int BOOL,HWND;typedef unsigned long long WPARAM;typedef long long LPARAM;
#define SEARCH_CAP 1024
#define PATH_CAP 32768
#define EM_SETSEL 0xb1u
static int lstrlenW(LPCWSTR s){int n=0;while(s[n])n++;return n;}
static int lstrcmpiW(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b)a++,b++;return *a-*b;}
#define lstrcmpW lstrcmpiW
#include "search_filters.h"
static void eq(LPCWSTR a,LPCWSTR b){assert(!lstrcmpW(a,b));}
static void copy(LPWSTR a,LPCWSTR b,int cap){int i=0;while(i+1<cap&&b[i]){a[i]=b[i];i++;}a[i]=0;}
typedef struct {HWND address,search;BOOL search_address_locked,search_updating,editing,updating;int search_filter_pending;WCHAR search_dropdown_text[SEARCH_CAP],path[PATH_CAP],last_attempt[PATH_CAP];LPCWSTR status;} Pane;
static Pane tabs[2];static WCHAR fields[4][PATH_CAP],address_display_check[PATH_CAP];static int closing,active,focused,sets[4],sel_start,sel_end,scrolls,cancelled[2],nav_cancelled[2],alloc_fail,nav_updates,view_updates;
static const LPCWSTR ready=L"Bereit";
static BOOL valid(int slot){return slot>=0&&slot<2;}
static void cancel_timer(int slot){cancelled[slot]++;}
static void search_schedule(int slot){assert(valid(slot));}
static void cancel_address_request(int slot){nav_cancelled[slot]++;}
static void *CoTaskMemAlloc(size_t n){return alloc_fail?NULL:malloc(n);}
static void CoTaskMemFree(void *p){free(p);}
static void SetWindowTextW(HWND h,LPCWSTR text){assert(h>=1&&h<=4);copy(fields[h-1],text,PATH_CAP);sets[h-1]++;}
static int GetWindowTextW(HWND h,LPWSTR s,int cap){assert(h>=1&&h<=4);copy(s,fields[h-1],cap);return lstrlenW(s);}
static void SetFocus(HWND h){focused=h;}
static void SendMessageW(HWND h,unsigned msg,WPARAM w,LPARAM l){assert(h==tabs[0].search||h==tabs[1].search);if(msg==EM_SETSEL){sel_start=(int)w;sel_end=(int)l;}else{assert(msg==0xb7u&&!w&&!l);scrolls++;}}
static void set_status(int slot,LPCWSTR status){tabs[slot].status=status;}
static LPCWSTR display_address(const Pane *t){return t->path;}
static BOOL address_is_current_parsing_name(const Pane *t,LPCWSTR s){return !lstrcmpiW(t->path,s);}
static void update_navigation_buttons(Pane *t){assert(t==tabs||t==tabs+1);nav_updates++;}
static void update_view_button(int slot){assert(valid(slot));view_updates++;}
static void status_message(LPCWSTR s){assert(s);}
'''
run=r'''
int main(void){
    unsigned cases=0;
    for(int slot=0;slot<2;slot++){
        Pane *t=&tabs[slot];t->address=2*slot+1;t->search=2*slot+2;
        copy(t->path,L"C:\\Source",PATH_CAP);copy(fields[t->address-1],L"User-typed path",PATH_CAP);
        copy(t->search_dropdown_text,L"*.pdf",SEARCH_CAP);t->editing=1;search_lock_address(slot);assert(!t->editing&&t->search_address_locked&&cancelled[slot]==1&&nav_cancelled[slot]==1);
        for(int filter=1;filter<=2;filter++)for(int i=0;i<50;i++){
            t->search_filter_pending=filter;search_apply_filter(slot);
            eq(fields[t->search-1],filter==1?L"*.pdf DateModified:":L"*.pdf DateModified: Size:");
            assert(focused==t->search&&sel_start==sel_end&&sel_end==lstrlenW(fields[t->search-1])&&!t->search_filter_pending&&!t->search_updating);
            for(int force=0;force<2;force++)for(int editing=0;editing<2;editing++){
                t->editing=editing;refresh_address(slot,force);eq(fields[t->address-1],L"User-typed path");assert(!sets[t->address-1]);cases++;
            }
        }
        t->search_address_locked=0;t->editing=0;refresh_address(slot,1);eq(fields[t->address-1],L"C:\\Source");assert(sets[t->address-1]==1);
    }
    assert(scrolls==200&&nav_updates==view_updates&&nav_updates==cases+2);printf("v38 UI: 200 repeated filter selections with exact end caret and %u locked address refreshes, both panes and normal-navigation unlock passed.\\n",cases);return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    c=Path(d)/'ui.c';exe=Path(d)/'ui';c.write_text(mock+functions+run)
    subprocess.run(['clang','-std=c11','-O2','-fshort-wchar','-fsanitize=address,undefined','-I',str(p/'include'),'-I',str(p/'src'),str(c),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
