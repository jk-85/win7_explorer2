"""Exercise production dual-pane tab headings without invoking Windows Search."""
from pathlib import Path
import subprocess, tempfile
p=Path(__file__).resolve().parent.parent
main=(p/'src/explorer2.c').read_text(); arc=(p/'src/archive_pane.inc').read_text(); nav=(p/'src/async_navigation.inc').read_text(); factory=(p/'src/search_folder.inc').read_text()
assert 'SetDisplayName(factory,english?L"Search results":L"Suchergebnisse")' in factory and 'SetDisplayName(factory,query)' not in factory
assert 'lstrcpynW(t->label,*t->search_scope_label?t->search_scope_label:L"Suchergebnisse",128)' in main
assert 'else if(search_parsing_name(t->path)){t->label_generated=1;lstrcpynW(t->label,L"Suchergebnisse",128);}' in main
assert 'lstrcpynW(r->label,r->path,n)' not in nav
label=arc[arc.index('static LPCWSTR archive_tab_label('):arc.index('static LPCWSTR archive_address(')]
update=main[main.index('static void update_label('):main.index('static void request_tree_sync(void);')]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint16_t WCHAR;typedef const WCHAR *LPCWSTR;typedef WCHAR *LPWSTR;typedef int BOOL;typedef unsigned UINT;typedef uintptr_t WPARAM;typedef intptr_t LPARAM;
static int lstrlenW(LPCWSTR s){int n=0;while(s[n])n++;return n;}
static int lstrcmpW(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b)a++,b++;return *a-*b;}
static int lstrcmpiW(LPCWSTR a,LPCWSTR b){return lstrcmpW(a,b);}
static LPWSTR lstrcpynW(LPWSTR d,LPCWSTR s,int cap){int i=0;while(i+1<cap&&s[i])d[i]=s[i],i++;d[i]=0;return d;}
#include "localization.h"
#include "search_policy.h"
static LPCWSTR arc_basename(LPCWSTR p){LPCWSTR last=p;for(;*p;p++)if(*p==L'\\')last=p+1;return last;}
typedef struct {LPCWSTR address;} ArchiveView;
typedef struct {ArchiveView *archive;BOOL search_result,label_generated,search_scope_generated;WCHAR label[128],search_scope_label[128],search_query[1024];LPCWSTR address;} Pane;
static Pane tabs[2];static int closing,statusbar,tabbar=1;
static int valid(int s){return s>=0&&s<2;}
static int visible(int s){return valid(s);}
static int root_of(int s){return s&~1;}
static int position(int s){return valid(s)?0:-1;}
static BOOL archive_is_active(int s){return tabs[s].archive!=NULL;}
static LPCWSTR display_address(Pane *t){return t->archive?t->archive->address:t->address;}
#define TCIF_TEXT 1
#define TCM_SETITEMW 0x133d
typedef struct {unsigned mask;LPWSTR pszText;} TCITEMW;
static WCHAR heading[96];
static void SendMessageW(int win,unsigned msg,WPARAM pos,LPARAM data){assert(win==tabbar&&msg==TCM_SETITEMW&&!pos);TCITEMW *item=(void*)data;assert(item->mask==TCIF_TEXT);lstrcpynW(heading,item->pszText,96);}
static void InvalidateRect(int win,void *r,int b){(void)win;(void)r;(void)b;}
'''
test=r'''
int main(void){
    tabs[0].address=L"C:\\Documents";tabs[1].address=L"D:\\Pictures";
    lstrcpynW(tabs[0].label,L"Documents",128);lstrcpynW(tabs[1].label,L"Pictures",128);
    update_label(0);assert(!lstrcmpW(heading,L"Documents | Pictures"));
    const LPCWSTR queries[]={L"*.pdf",L"Size:>100MB",L"DateModified:20.05.2023",L"folder name"};
    for(int q=0;q<4;q++)for(int mask=0;mask<4;mask++){
        for(int i=0;i<2;i++){tabs[i].search_result=(mask>>i)&1;lstrcpynW(tabs[i].search_scope_label,i?L"Pictures":L"Documents",128);lstrcpynW(tabs[i].search_query,queries[q],1024);lstrcpynW(tabs[i].label,tabs[i].search_result?queries[q]:tabs[i].search_scope_label,128);}
        update_label(0);assert(!lstrcmpW(heading,L"Documents | Pictures"));
        update_label(1);assert(!lstrcmpW(heading,L"Documents | Pictures"));
    }
    tabs[1].address=tabs[0].address;lstrcpynW(tabs[1].search_scope_label,L"Documents",128);update_label(1);assert(!lstrcmpW(heading,L"Documents"));
    ArchiveView v={L"D:\\files.7z\\nested"};tabs[1].archive=&v;update_label(1);assert(!lstrcmpW(heading,L"Documents | nested"));
    tabs[0].search_scope_label[0]=0;assert(!lstrcmpW(archive_tab_label(0),L"Suchergebnisse"));
    ui_english=1;assert(!lstrcmpW(archive_tab_label(0),L"Search results"));lstrcpynW(tabs[0].search_scope_label,L"Favoriten",128);tabs[0].search_scope_generated=0;assert(!lstrcmpW(archive_tab_label(0),L"Favoriten"));tabs[0].search_scope_generated=1;assert(!lstrcmpW(archive_tab_label(0),L"Favorites"));
    assert(search_parsing_name(L"search-ms:query=secret")&&search_parsing_name(L"SEARCH-MS:displayname=secret")&&!search_parsing_name(L"C:\\search-ms:test")&&!search_parsing_name(L"search"));
    puts("v40 tab headings: 32 dual-pane search combinations, same-scope tabs, archive subfolders, search fallback and native URI guard passed.");return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    c=Path(d)/'label.c'; exe=Path(d)/'label'; c.write_text(mock+label+update+test)
    subprocess.run(['clang','-std=c11','-O1','-fshort-wchar','-fsanitize=address,undefined','-I',str(p/'include'),'-I',str(p/'src'),str(c),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
