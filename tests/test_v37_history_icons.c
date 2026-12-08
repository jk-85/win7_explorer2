/* Exercise the exact owner-draw history row renderer with mock Windows APIs. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define DLL
#define WINAPI
#define FAILED(h) ((HRESULT)(h)<0)
#define SHGFI_ICON 0x100u
#define SHGFI_SMALLICON 1u
#define FAVORITE_HKCU ((HANDLE)1)
#define PATH_CAP 32768
#define ID_PANE_BASE 1000
#define ID_PANE_STRIDE 7
#define MAX_PANES 128
#define CB_GETLBTEXTLEN 0x149
#define CB_GETLBTEXT 0x148
#define GetStockObject(n) ((HANDLE)(uintptr_t)(n))
typedef uint16_t WCHAR;typedef const WCHAR *LPCWSTR;typedef WCHAR *LPWSTR;
typedef uint32_t DWORD,UINT;typedef int32_t BOOL,HRESULT,LONG;typedef int64_t LPARAM,LRESULT;typedef uintptr_t UINT_PTR,WPARAM;
typedef void *HANDLE,*HWND,*HICON,*HBRUSH;
typedef struct {LONG left,top,right,bottom;} RECT;
typedef struct {HICON hIcon;int iIcon;DWORD attrs;WCHAR name[260],type[80];} FAV_FILEINFO;
static int lstrlenW(LPCWSTR s){int n=0;while(s[n])n++;return n;}
static int fold(WCHAR c){return c>='a'&&c<='z'?c-32:c;}
static int lstrcmpiW(LPCWSTR a,LPCWSTR b){while(*a&&fold(*a)==fold(*b))a++,b++;return fold(*a)-fold(*b);}
static int lstrcmpW(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b)a++,b++;return *a-*b;}
static int allocs,alloc_fail,icons_live,fill_calls,draw_calls,text_calls,focus_calls,reg_calls,selected,draw_kind,search_row;
static LPCWSTR shown_text;
static HANDLE selected_font;
static void *CoTaskMemAlloc(UINT_PTR n){if(alloc_fail)return NULL;void *p=malloc(n);assert(p);allocs++;return p;}
static void CoTaskMemFree(void *p){if(p){free(p);allocs--;}}
static BOOL DestroyIcon(HICON p){assert(p);icons_live--;free(p);return 1;}
static UINT_PTR SHGetFileInfoW(LPCWSTR p,DWORD attr,FAV_FILEINFO *s,UINT size,UINT flags){assert(size==sizeof(*s)&&attr==0x80u&&flags==(0x100u|1u|0x10u));assert(!lstrcmpW(p,L"Explorer2.zip")||!lstrcmpW(p,L"Explorer2.7z"));s->hIcon=malloc(1);icons_live++;return 1;}
static LONG RegGetValueW(HANDLE h,LPCWSTR key,LPCWSTR val,DWORD type,void *t,void *p,DWORD *bytes){assert(h==FAVORITE_HKCU&&type==2&&!t&&!p&&bytes&&!lstrcmpW(val,L"RemotePath"));reg_calls++;if(!lstrcmpW(key,L"Network\\Z")){*bytes=30;return 0;}return 2;}
static LRESULT SendMessageW(HWND h,UINT m,WPARAM w,LPARAM l){assert((h==(HWND)3||h==(HWND)4||h==(HWND)6||h==(HWND)7)&&w==0);if(m==CB_GETLBTEXTLEN)return lstrlenW(shown_text);assert(m==CB_GETLBTEXT&&l);memcpy((void*)l,shown_text,(lstrlenW(shown_text)+1)*sizeof(WCHAR));return lstrlenW(shown_text);}
static struct {HWND address_box,search_box;} tabs[2]={{(HWND)3,(HWND)6},{(HWND)4,(HWND)7}};
static BOOL valid(int slot){return slot>=0&&slot<2;}
#include "history_icons.inc"
HRESULT SHGetStockIconInfo(int id,UINT flags,HistoryStockIcon *s){assert(id==3||id==8||id==9||id==15||id==94);assert(flags==(0x100u|1u)&&s->cbSize==sizeof(*s));s->hIcon=malloc(1);icons_live++;return 0;}
DWORD GetSysColor(int i){assert(i==(selected?14:8));return i;}
HBRUSH GetSysColorBrush(int i){assert(i==(selected?13:5));return (HBRUSH)(uintptr_t)i;}
BOOL DrawFocusRect(HANDLE dc,const RECT *r){assert(dc==(HANDLE)5&&r->right==320);focus_calls++;return 1;}
int FillRect(HANDLE dc,const RECT *r,HBRUSH b){assert(dc==(HANDLE)5&&r->left==0&&r->right==320&&b==(HBRUSH)(uintptr_t)(selected?13:5));fill_calls++;return 1;}
BOOL DrawIconEx(HANDLE dc,int x,int y,HICON h,int w,int hgt,UINT seq,HBRUSH b,UINT flags){assert(dc==(HANDLE)5&&x==2&&y==2&&w==16&&hgt==16&&seq==0&&!b&&flags==3);assert(h==history_icons[draw_kind]);draw_calls++;return 1;}
HANDLE SelectObject(HANDLE dc,HANDLE o){assert(dc==(HANDLE)5);HANDLE prev=selected_font;selected_font=o;return prev;}
int SetBkMode(HANDLE dc,int mode){assert(dc==(HANDLE)5&&mode==1);return 1;}
DWORD SetTextColor(HANDLE dc,DWORD color){assert(dc==(HANDLE)5&&color==(DWORD)(selected?14:8));return 0;}
int DrawTextW(HANDLE dc,LPCWSTR text,int n,RECT *r,UINT flags){assert(dc==(HANDLE)5&&n==-1&&!lstrcmpW(text,shown_text)&&r->left==(search_row?3:22)&&r->right==318&&flags==(0x20|4|0x800|0x8000));text_calls++;return 1;}
int main(void){
    history_icons_load();assert(icons_live==HIST_ICON_COUNT);
    assert(history_path_kind(L"Z:\\")==HIST_MAPPED_DRIVE);assert(history_path_kind(L"C:\\")==HIST_DRIVE);assert(history_path_kind(L"\\\\Server\\Share")==HIST_SHARE);assert(reg_calls==2);
    for(int slot=0;slot<2;slot++){
        UINT id=ID_PANE_BASE+slot*ID_PANE_STRIDE+3;
        HistoryMeasureItem m={.CtlType=HIST_ODT_COMBOBOX,.CtlID=id};assert(history_measure((LPARAM)&m)&&m.itemHeight==HIST_ROW_HEIGHT);
        m.CtlID=id+3;assert(history_measure((LPARAM)&m)&&m.itemHeight==HIST_ROW_HEIGHT);m.CtlID=id+1;assert(!history_measure((LPARAM)&m));
        HistoryDrawItem d={.CtlType=HIST_ODT_COMBOBOX,.CtlID=id,.itemID=0,.hwndItem=tabs[slot].address_box,.hDC=(HANDLE)5,.rcItem={0,0,320,20}};
        shown_text=L"\\\\Unreachable\\Share\\Path";
        for(int kind=0;kind<HIST_ICON_COUNT;kind++)for(selected=0;selected<=1;selected++){
            d.itemData=draw_kind=kind;d.itemState=(selected?HIST_ODS_SELECTED:0)|HIST_ODS_FOCUS;
            selected_font=(HANDLE)8;int prev=draw_calls,prev_focus=focus_calls;assert(history_draw((LPARAM)&d));assert(draw_calls==prev+1&&text_calls==draw_calls&&focus_calls==prev_focus+1&&!allocs&&reg_calls==2&&selected_font==(HANDLE)8);
        }
        selected=0;d.itemState=HIST_ODS_COMBOBOXEDIT;int prev=draw_calls;assert(history_draw((LPARAM)&d)&&draw_calls==prev);
        d.itemState=0;d.itemID=(UINT)-1;assert(history_draw((LPARAM)&d)&&draw_calls==prev);
        d.itemID=0;alloc_fail=1;assert(history_draw((LPARAM)&d)&&draw_calls==prev&&!allocs);alloc_fail=0;
        d.hwndItem=(HWND)9;assert(!history_draw((LPARAM)&d));
    }
    search_row=1;for(int slot=0;slot<2;slot++){HistoryDrawItem d={.CtlType=HIST_ODT_COMBOBOX,.CtlID=ID_PANE_BASE+slot*ID_PANE_STRIDE+6,.itemID=0,.hwndItem=tabs[slot].search_box,.hDC=(HANDLE)5,.rcItem={0,0,320,20}};shown_text=L"Suchfilter: Größe:";int prior=draw_calls,prior_text=text_calls;assert(history_draw((LPARAM)&d)&&draw_calls==prior&&text_calls==prior_text+1&&!allocs);}
    history_icons_release();assert(!icons_live&&!allocs);printf("v37 history rows: %d rendered icon/text rows, correct selection/focus colors, both panes, offline paths without registry or Shell calls during painting, icon and allocation cleanup passed.\n",draw_calls);return 0;
}
