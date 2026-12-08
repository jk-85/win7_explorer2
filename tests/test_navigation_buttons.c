/* Exercise the exact owner-draw button implementation with mock Win32 APIs. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t UINT,DWORD;
typedef uint64_t UINT_PTR,WPARAM;
typedef int64_t LPARAM,LRESULT;
typedef int BOOL;
typedef void *HWND,*HICON,*HBRUSH,*VIEW_HDC;
typedef unsigned short WCHAR;
typedef const WCHAR *LPCWSTR;
typedef struct {int32_t left,top,right,bottom;} RECT;
#define DLL
#define WINAPI
#define WM_MOUSEMOVE 0x0200u
#define WM_NCDESTROY 0x0082u
#define ID_PANE_BASE 1000u
#define ID_PANE_STRIDE 7u
#define MAX_PANES 4u
#define NAV_ICON_SIZE 25
#define WM_DRAWITEM 0x2b
#define H(n) ((void*)(uintptr_t)(n))
typedef struct {HWND back,forward,up;BOOL used;} Pane;
static Pane tabs[MAX_PANES];
static HICON navigation_icons[3][4];
static HWND invalidated,tracked;
static HICON painted;
static int focus_drawn,background_filled,text_drawn,removed;
static BOOL enabled=1;
static int valid(int slot){return slot>=0&&(unsigned)slot<MAX_PANES&&tabs[slot].used;}
static BOOL IsWindowEnabled(HWND h){return h&&enabled;}
static BOOL IsWindow(HWND h){return h!=NULL;}
static BOOL InvalidateRect(HWND h,const RECT *r,BOOL erase){(void)r;(void)erase;invalidated=h;return 1;}
static BOOL RemoveWindowSubclass(HWND h,LRESULT(*p)(HWND,UINT,WPARAM,LPARAM,UINT_PTR,UINT_PTR),UINT_PTR id){(void)h;(void)p;(void)id;removed++;return 1;}
static LRESULT DefSubclassProc(HWND h,UINT m,WPARAM w,LPARAM l){(void)h;(void)m;(void)w;(void)l;return 123;}
static int FillRect(VIEW_HDC d,const RECT *r,HBRUSH b){assert(d&&r&&b);background_filled++;return 1;}
static BOOL DrawIconEx(VIEW_HDC d,int x,int y,HICON h,int w,int ht,UINT step,HBRUSH b,UINT flags){assert(d&&x==0&&y==0&&w==25&&ht==25&&!step&&!b&&flags==3);painted=h;return 1;}
static int SetBkMode(VIEW_HDC d,int mode){assert(d&&mode==1);return 1;}
static DWORD SetTextColor(VIEW_HDC d,DWORD color){assert(d);return color;}
static int DrawTextW(VIEW_HDC d,LPCWSTR t,int len,RECT *r,UINT flags){assert(d&&t&&len==1&&r&&flags==0x25);text_drawn++;return 1;}
#include "navigation_buttons.inc"
HBRUSH GetSysColorBrush(int n){assert(n==15);return H(100);}
BOOL DrawFocusRect(VIEW_HDC d,const RECT *r){assert(d&&r);focus_drawn++;return 1;}
BOOL TrackMouseEvent(NAV_TRACKMOUSEEVENT *t){assert(t->cbSize==sizeof(*t)&&t->dwFlags==NAV_TME_LEAVE);tracked=t->hwndTrack;return 1;}
int main(void){
    tabs[0]=(Pane){H(1),H(2),H(3),1};tabs[1]=(Pane){H(4),H(5),H(6),1};
    for(int dir=0;dir<3;dir++)for(int state=0;state<4;state++)navigation_icons[dir][state]=H(10+4*dir+state);
    unsigned cases=0;
    for(int slot=0;slot<2;slot++)for(int dir=0;dir<3;dir++)for(unsigned flags=0;flags<256;flags++){
        HWND target=dir==0?tabs[slot].back:dir==1?tabs[slot].forward:tabs[slot].up;
        UINT id=ID_PANE_BASE+slot*ID_PANE_STRIDE+dir;
        NAV_DRAWITEM d={NAV_ODT_BUTTON,id,0,1,flags,target,H(99),{0,0,25,26},0};
        painted=NULL;focus_drawn=0;background_filled=0;
        assert(draw_navigation_button(id,(LPARAM)(intptr_t)&d));
        int state=flags&NAV_ODS_DISABLED?1:flags&NAV_ODS_SELECTED?3:flags&NAV_ODS_HOTLIGHT?2:0;
        assert(painted==navigation_icons[dir][state]&&background_filled==1&&focus_drawn==!!(flags&NAV_ODS_FOCUS));cases++;
    }
    NAV_DRAWITEM d={NAV_ODT_BUTTON,ID_PANE_BASE,0,1,NAV_ODS_FOCUS|NAV_ODS_NOFOCUSRECT,H(1),H(99),{0,0,25,26},0};
    focus_drawn=0;assert(draw_navigation_button(ID_PANE_BASE,(LPARAM)(intptr_t)&d)&&!focus_drawn);
    assert(!draw_navigation_button(0,(LPARAM)(intptr_t)&d));d.hwndItem=H(4);assert(!draw_navigation_button(ID_PANE_BASE,(LPARAM)(intptr_t)&d));d.hwndItem=H(1);
    d.CtlType=1;assert(!draw_navigation_button(ID_PANE_BASE,(LPARAM)(intptr_t)&d));d.CtlType=NAV_ODT_BUTTON;
    d.itemState=0;assert(nav_button_proc(H(1),WM_MOUSEMOVE,0,0,1,0)==123&&tracked==H(1)&&invalidated==H(1));
    assert(draw_navigation_button(ID_PANE_BASE,(LPARAM)(intptr_t)&d)&&painted==navigation_icons[0][2]);
    assert(nav_button_proc(H(1),NAV_WM_MOUSELEAVE,0,0,1,0)==123&&!nav_hot_button);
    assert(draw_navigation_button(ID_PANE_BASE,(LPARAM)(intptr_t)&d)&&painted==navigation_icons[0][0]);
    nav_button_proc(H(1),WM_MOUSEMOVE,0,0,1,0);nav_button_proc(H(1),0x000a,0,0,1,0);assert(!nav_hot_button);
    nav_button_proc(H(1),WM_MOUSEMOVE,0,0,1,0);nav_button_proc(H(1),WM_NCDESTROY,0,0,1,0);assert(!nav_hot_button&&removed==1);
    navigation_icons[0][0]=NULL;painted=NULL;assert(draw_navigation_button(ID_PANE_BASE,(LPARAM)(intptr_t)&d)&&!painted&&text_drawn==1);
    printf("%u owner-draw state cases; pane routing, focus, hover, disable and fallback rendering passed (mock Win32).\n",cases);
    return 0;
}
