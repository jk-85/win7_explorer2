/* Exercise the exact production status-count routines with mocked COM/Win32. */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
typedef unsigned short WCHAR;
typedef const WCHAR *LPCWSTR;
typedef void *HWND;
typedef uint32_t UINT;
typedef uintptr_t WPARAM;
typedef intptr_t LPARAM,LRESULT;
typedef int HRESULT;
#define FAILED(hr) ((hr)<0)
#define SVGIO_ALLVIEW 2u
#include "splitter_layout.h"
typedef struct FolderView FolderView;
typedef struct Browser Browser;
typedef struct {HRESULT (*ItemCount)(FolderView*,UINT,int*);int (*Release)(FolderView*);} FolderViewVtbl;
struct FolderView {const FolderViewVtbl *v;int count,error,queries,releases;};
typedef struct {HRESULT (*GetCurrentView)(Browser*,const void*,void**);} BrowserVtbl;
struct Browser {const BrowserVtbl *v;FolderView *folder;int error,queries;};
typedef struct {int busy,used;Browser *browser;} Pane;
static Pane tabs[6];
static int active=-1,closing,mutating,navigation_depth,menu_loop,menu_preparing,menu_command_running,status_visible=1;
static HWND statusbar=(HWND)1;
static const int IID_IFolderView=1;
static int valid(int slot){return slot>=0&&slot<6&&tabs[slot].used;}
static int root_of(int slot){return slot<0?-1:slot&~1;}
static LRESULT SendMessageW(HWND,UINT,WPARAM,LPARAM);
static int archive_is_active(int slot){(void)slot;return 0;}
static int archive_count(int slot){(void)slot;return 0;}
typedef int BOOL;
static int lstrcmpW(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b)a++,b++;return *a-*b;}
#include "localization.h"
#include "status_counts.inc"
static WCHAR texts[3][64],tips[3][64];static int edges[3],parts,sets[3];
static void copy(WCHAR *dest,const WCHAR *src){int n=0;while(src[n]){assert(n<63);dest[n]=src[n];n++;}dest[n]=0;}
static int eq(const WCHAR *x,const WCHAR *y){while(*x&&*x==*y){x++;y++;}return *x==*y;}
static LRESULT SendMessageW(HWND h,UINT m,WPARAM w,LPARAM l){
    assert(h==statusbar);
    if(m==SB_SETPARTS){parts=(int)w;for(int i=0;i<parts;i++)edges[i]=((int*)l)[i];}
    else if(m==SB_SETTEXTW){int i=(int)w&255;assert(i<parts);copy(texts[i],(const WCHAR*)l);sets[i]++;}
    else if(m==SB_SETTIPTEXTW){assert(w<(unsigned)parts);copy(tips[w],(const WCHAR*)l);}
    else assert(0);
    return 1;
}
static HRESULT item_count(FolderView *f,UINT flags,int *n){assert(flags==SVGIO_ALLVIEW);f->queries++;*n=f->count;return f->error;}
static int release(FolderView *f){f->releases++;return 1;}
static HRESULT get_view(Browser *b,const void *iid,void **out){assert(iid==&IID_IFolderView);b->queries++;*out=b->error?NULL:b->folder;return b->error;}
static const FolderViewVtbl fv={item_count,release};static const BrowserVtbl bv={get_view};
int main(void){
    WCHAR out[32];format_item_count(0,out);assert(eq(out,L"0 Elemente"));format_item_count(1,out);assert(eq(out,L"1 Element"));
    format_item_count(300,out);assert(eq(out,L"300 Elemente"));format_item_count(2147483647,out);assert(eq(out,L"2147483647 Elemente"));
    format_item_count(COUNT_LOADING,out);assert(eq(out,L"\u2026 Elemente"));format_item_count(COUNT_UNKNOWN,out);assert(eq(out,L"\u2013 Elemente"));format_item_count(COUNT_EMPTY_PART,out);assert(!out[0]);
    FolderView folders[6];Browser browsers[6];
    for(int i=0;i<6;i++){folders[i]=(FolderView){&fv,300+i,0,0,0};browsers[i]=(Browser){&bv,&folders[i],0,0};tabs[i]=(Pane){0,1,&browsers[i]};}
    SplitGeometry g=split_geometry(1000,SPLITTER_CENTER,220);layout_status_parts(g);assert(parts==1);status_message(L"Bereit");assert(eq(texts[0],L"Bereit"));
    active=0;layout_status_parts(g);assert(parts==3&&edges[0]==g.pane_x-INNER_MARGIN&&edges[1]==g.right_x-INNER_MARGIN&&edges[2]==-1);
    invalidate_item_counts();assert(eq(texts[1],L"\u2026 Elemente")&&eq(texts[2],L"\u2026 Elemente"));
    update_item_counts();assert(eq(texts[1],L"300 Elemente")&&eq(texts[2],L"301 Elemente"));assert(eq(tips[1],texts[1])&&eq(tips[2],texts[2]));
    assert(folders[0].queries==1&&folders[1].queries==1&&folders[2].queries==0&&folders[0].releases==1&&folders[1].releases==1);
    int left=sets[1],right=sets[2];update_item_counts();assert(sets[1]==left&&sets[2]==right);
    folders[1].count=1;update_item_counts();assert(sets[1]==left&&sets[2]==right+1&&eq(texts[2],L"1 Element"));
    active=1;folders[0].count=0;update_item_counts();assert(eq(texts[1],L"0 Elemente")&&eq(texts[2],L"1 Element"));
    tabs[0].busy=1;update_item_counts();assert(eq(texts[1],L"\u2026 Elemente"));tabs[0].busy=0;
    folders[0].error=-1;update_item_counts();assert(eq(texts[1],L"\u2013 Elemente"));folders[0].error=0;
    browsers[1].error=-1;update_item_counts();assert(eq(texts[2],L"\u2013 Elemente"));browsers[1].error=0;
    active=3;invalidate_item_counts();update_item_counts();assert(eq(texts[1],L"302 Elemente")&&eq(texts[2],L"303 Elemente"));
    assert(folders[2].queries==1&&folders[3].queries==1&&folders[4].queries==0&&folders[5].queries==0);
    status_visible=0;update_item_counts();assert(folders[2].queries==1);status_visible=1;
    navigation_depth=1;update_item_counts();assert(folders[2].queries==1);navigation_depth=0;
    menu_loop=1;update_item_counts();assert(folders[2].queries==1);menu_loop=0;
    g=split_geometry(1000,7000,310);layout_status_parts(g);assert(edges[0]==g.pane_x-INNER_MARGIN&&edges[1]==g.right_x-INNER_MARGIN);
    active=-1;layout_status_parts(g);assert(parts==1);
    active=4;layout_status_parts(g);invalidate_item_counts();update_item_counts();assert(eq(texts[1],L"304 Elemente")&&eq(texts[2],L"305 Elemente"));
    for(int i=0;i<6;i++)assert(folders[i].queries==folders[i].releases);
    ui_english=1;format_item_count_lang(1,out,ui_english);assert(eq(out,L"1 item"));format_item_count_lang(300,out,ui_english);assert(eq(out,L"300 items"));status_message(L"Bereit");assert(eq(texts[0],L"Ready"));ui_english=0;
    /* Exercise the shared layout calculations as well. */
    assert(split_ratio_from_x(g,g.split_x)>=0);
    puts("Status tests: exact German counts, singular/zero/loading/errors, visible pair only, independent updates, tab switches, no redundant repaints, COM releases, splitter alignment passed.");
    return 0;
}
