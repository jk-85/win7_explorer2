/* Exercise production persistence and wheel retargeting with a mocked Win32 API. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef int BOOL;typedef int32_t LONG;typedef uint32_t DWORD,UINT;typedef unsigned short WCHAR;typedef const WCHAR *LPCWSTR;
typedef uintptr_t UINT_PTR,WPARAM;typedef intptr_t LPARAM;typedef void *HANDLE,*HWND;
typedef struct {LONG x,y;} POINT;
typedef struct {HWND hwnd;UINT message;WPARAM wParam;LPARAM lParam;DWORD time;POINT pt;DWORD lPrivate;} MSG;
#define DLL
#define WINAPI
#define FAVORITE_HKCU ((HANDLE)(uintptr_t)0x80000001u)
static int stored,read_error,write_error,wrong_size,read_calls,write_calls;static DWORD stored_value;
static int weq(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b)a++,b++;return *a==*b;}
static LONG RegGetValueW(HANDLE k,LPCWSTR key,LPCWSTR name,DWORD flags,DWORD *type,void *v,DWORD *size){
    assert(k==FAVORITE_HKCU&&weq(key,L"Software\\Explorer2")&&weq(name,L"ScrollWindowUnderCursor")&&flags==0x10u&&!type&&*size==4);read_calls++;
    if(read_error||!stored)return 2;
    *(DWORD*)v=stored_value;*size=wrong_size?2:4;return 0;
}
static LONG RegSetKeyValueW(HANDLE k,LPCWSTR key,LPCWSTR name,DWORD type,const void *v,DWORD size){
    assert(k==FAVORITE_HKCU&&weq(key,L"Software\\Explorer2")&&weq(name,L"ScrollWindowUnderCursor")&&type==4&&size==4);write_calls++;
    DWORD value=*(const DWORD*)v;assert(value<=1);
    if(write_error)return 5;
    stored=1;stored_value=value;return 0;
}
#include "scroll_preferences.inc"
static HWND mainwin=(HWND)1,tree_host=(HWND)2,tree_top_scroll=(HWND)3,view_popup,capture,hover;
static int closing,mutating,navigation_depth,menu_loop,menu_preparing,menu_command_running,hidden,disabled,no_view,hit_calls;
static POINT hit_pt;
typedef struct {HWND host;} Pane;
static Pane tabs[2]={{(HWND)5},{(HWND)9}};
static BOOL IsChild(HWND p,HWND c){return p==mainwin&&(uintptr_t)c>=2&&(uintptr_t)c<=12;}
static BOOL IsWindowVisible(HWND h){return h&&(uintptr_t)h!=(uintptr_t)hidden;}
static BOOL IsWindowEnabled(HWND h){return h&&(uintptr_t)h!=(uintptr_t)disabled;}
static HWND GetCapture(void){return capture;}
static int pane_for_window(HWND h){uintptr_t i=(uintptr_t)h;return i>=4&&i<=7?0:i>=8&&i<=11?1:-1;}
static HWND pane_view_window(int slot){assert(slot==0||slot==1);return no_view?NULL:(HWND)(uintptr_t)(slot?10:6);}
static POINT point_from_lparam(LPARAM p){POINT q={(int16_t)p,(int16_t)(p>>16)};return q;}
static HWND WindowFromPoint(POINT pt){hit_calls++;hit_pt=pt;return hover;}
#include "hover_wheel.inc"
static LPARAM pack(int x,int y){return (LPARAM)((uint16_t)x|((uint32_t)(uint16_t)y<<16));}
static MSG msg(HWND h,UINT m){return (MSG){h,m,0xff88000cu,pack(-143,257),27,{-143,257},0};}
static void check(HWND origin,HWND hovered,UINT m,HWND expected){
    hover=hovered;MSG a=msg(origin,m),b=a;int change=retarget_hover_wheel(&a);
    assert(a.hwnd==expected&&change==(origin!=expected));b.hwnd=expected;
    assert(a.message==b.message&&a.wParam==b.wParam&&a.lParam==b.lParam&&a.time==b.time&&a.pt.x==b.pt.x&&a.pt.y==b.pt.y&&a.lPrivate==b.lPrivate);
}
int main(void){
    scroll_under_cursor=0;load_scroll_preference();assert(scroll_under_cursor&&read_calls==1);
    assert(save_scroll_preference(0)&&stored&&stored_value==0&&!scroll_under_cursor);
    scroll_under_cursor=1;load_scroll_preference();assert(!scroll_under_cursor);
    assert(save_scroll_preference(1)&&stored_value==1&&scroll_under_cursor);
    scroll_under_cursor=0;load_scroll_preference();assert(scroll_under_cursor);
    wrong_size=1;stored_value=0;load_scroll_preference();assert(scroll_under_cursor);wrong_size=0;
    read_error=1;load_scroll_preference();assert(scroll_under_cursor);read_error=0;
    write_error=1;assert(!save_scroll_preference(1)&&scroll_under_cursor&&stored_value==0);load_scroll_preference();assert(!scroll_under_cursor);write_error=0;
    assert(save_scroll_preference(1)&&write_calls==4);
    /* Both wheel directions, exact delta/modifiers, negative screen coordinates,
       direct descendants, host to view, tree scrollbar to tree. */
    const HWND targets[]={(HWND)1,(HWND)2,(HWND)2,(HWND)4,(HWND)6,(HWND)6,(HWND)7,(HWND)8,(HWND)10,(HWND)10,(HWND)11,(HWND)12};
    unsigned n=0;
    for(int dir=0;dir<2;dir++)for(uintptr_t from=1;from<=12;from++)for(uintptr_t to=1;to<=12;to++){
        check((HWND)from,(HWND)to,dir?HOVER_WM_MOUSEHWHEEL:HOVER_WM_MOUSEWHEEL,targets[to-1]);assert(hit_pt.x==-143&&hit_pt.y==257);n++;
    }
    check((HWND)6,(HWND)99,HOVER_WM_MOUSEWHEEL,(HWND)6);check((HWND)99,(HWND)6,HOVER_WM_MOUSEWHEEL,(HWND)99);
    check((HWND)6,NULL,HOVER_WM_MOUSEWHEEL,(HWND)6);
    hidden=10;check((HWND)6,(HWND)10,HOVER_WM_MOUSEWHEEL,(HWND)6);hidden=0;
    disabled=10;check((HWND)6,(HWND)9,HOVER_WM_MOUSEWHEEL,(HWND)6);disabled=0;
    no_view=1;check((HWND)6,(HWND)9,HOVER_WM_MOUSEWHEEL,(HWND)9);no_view=0;
    int *guards[]={&closing,&mutating,&navigation_depth,&menu_loop,&menu_preparing,&menu_command_running};
    for(unsigned i=0;i<sizeof(guards)/sizeof(*guards);i++){*guards[i]=1;int old=hit_calls;check((HWND)6,(HWND)10,HOVER_WM_MOUSEWHEEL,(HWND)6);assert(hit_calls==old);*guards[i]=0;}
    capture=(HWND)6;check((HWND)6,(HWND)10,HOVER_WM_MOUSEWHEEL,(HWND)6);capture=NULL;
    view_popup=(HWND)99;check((HWND)6,(HWND)10,HOVER_WM_MOUSEWHEEL,(HWND)6);view_popup=NULL;
    scroll_under_cursor=0;check((HWND)6,(HWND)10,HOVER_WM_MOUSEWHEEL,(HWND)6);scroll_under_cursor=1;
    check((HWND)6,(HWND)10,0x0200u,(HWND)6);
    printf("Cursor scroll: registry default, persistence across simulated restart, invalid/missing values, write failure; %u routing pairs, guards, exact wheel data, no cross-app routing passed.\n",n);
    return 0;
}
