/* Exercise the exact splitter message-routing and drag logic from the EXE,
   with a mock Win32 mouse queue, capture state and window geometry. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "splitter_layout.h"
#include "splitter_hit_policy.h"
typedef int HWND,HCURSOR,BOOL;
typedef unsigned UINT,DWORD;
typedef uint64_t WPARAM;
typedef int64_t LPARAM,LRESULT;
typedef struct {int x,y;} POINT;
typedef struct {int left,top,right,bottom;} RECT;
typedef struct {HWND hwnd;UINT message;WPARAM wParam;LPARAM lParam;DWORD time;POINT pt;} MSG;
#undef NULL
#define NULL 0
#define WINAPI
#define WM_SETCURSOR 0x20
#define WM_NCMOUSEMOVE 0xa0
#define WM_NCLBUTTONDOWN 0xa1
#define WM_NCLBUTTONDBLCLK 0xa3
#define WM_NCRBUTTONDOWN 0xa4
#define WM_NCRBUTTONDBLCLK 0xa6
#define WM_NCMBUTTONDOWN 0xa7
#define WM_NCMBUTTONDBLCLK 0xa9
#define WM_NCXBUTTONDOWN 0xab
#define WM_NCXBUTTONDBLCLK 0xad
#define WM_MOUSEMOVE 0x200
#define WM_LBUTTONDOWN 0x201
#define WM_LBUTTONUP 0x202
#define WM_LBUTTONDBLCLK 0x203
#define WM_RBUTTONDOWN 0x204
#define WM_RBUTTONDBLCLK 0x206
#define WM_MBUTTONDOWN 0x207
#define WM_MBUTTONDBLCLK 0x209
#define WM_XBUTTONDOWN 0x20b
#define WM_XBUTTONDBLCLK 0x20d
#define WM_KEYDOWN 0x100
#define WM_SYSKEYDOWN 0x104
#define WM_CANCELMODE 0x1f
#define WM_CAPTURECHANGED 0x215
#define WM_NCDESTROY 0x82
#define SM_CXDOUBLECLK 36
#define SM_CYDOUBLECLK 37
static HWND mainwin=1,tree_splitter=2,splitter=3,view_popup,dragged_splitter,split_last_click;
static HCURSOR split_resize_cursor=99;
static BOOL split_dragging,split_click_candidate,split_double_pending;
static POINT split_press_pt,split_last_pt,cursor;
static DWORD split_press_time,split_last_time,now;
static int split_drag_offset,tree_width=TREE_DEFAULT_WIDTH,split_ratio=SPLITTER_CENTER;
static HWND capture;static BOOL available=1,shown=1;
static int width=1000,height=700,origin_x=-1600,origin_y=80,cursor_changes;
static BOOL splitter_available(void){return available;}
static BOOL IsChild(HWND parent,HWND child){return parent==mainwin&&child>=2&&child<=7;}
static BOOL IsWindowVisible(HWND h){return shown&&(h==tree_splitter||h==splitter);}
static BOOL GetWindowRect(HWND h,RECT *r){
    SplitGeometry g=split_geometry(width,split_ratio,tree_width);
    int x=h==tree_splitter?g.tree_split_x:g.split_x;
    *r=(RECT){origin_x+x,origin_y+ADDRESS_TOP,origin_x+x+SPLITTER_WIDTH,origin_y+height-CONTENT_BOTTOM(1)};return 1;
}
static BOOL GetClientRect(HWND h,RECT *r){assert(h==mainwin);*r=(RECT){0,0,width,height};return 1;}
static POINT origin(HWND h){if(h==mainwin)return(POINT){origin_x,origin_y};RECT r;GetWindowRect(h,&r);return(POINT){r.left,r.top};}
static BOOL ScreenToClient(HWND h,POINT *p){POINT o=origin(h);p->x-=o.x;p->y-=o.y;return 1;}
static BOOL ClientToScreen(HWND h,POINT *p){POINT o=origin(h);p->x+=o.x;p->y+=o.y;return 1;}
static BOOL GetCursorPos(POINT *p){*p=cursor;return 1;}
static HCURSOR SetCursor(HCURSOR c){assert(c==split_resize_cursor);cursor_changes++;return c;}
static HWND GetCapture(void){return capture;}
static HWND SetCapture(HWND h){HWND old=capture;capture=h;return old;}
static BOOL ReleaseCapture(void){capture=0;return 1;}
static DWORD GetMessageTime(void){return now;}
static UINT GetDoubleClickTime(void){return 500;}
static int GetSystemMetrics(int m){assert(m==SM_CXDOUBLECLK||m==SM_CYDOUBLECLK);return 4;}
static void resize_tree_splitter(int w){tree_width=clamp_tree_width(width,w);}
static void resize_splitter(int r){split_ratio=r;}
static POINT point_from_lparam(LPARAM l){return(POINT){(int16_t)(l&65535),(int16_t)((l>>16)&65535)};}
static LPARAM pack(POINT p){return (LPARAM)((uint16_t)p.x|((uint32_t)(uint16_t)p.y<<16));}
static LRESULT DefWindowProcW(HWND h,UINT m,WPARAM w,LPARAM l){(void)h;(void)m;(void)w;(void)l;return 0;}
static LRESULT splitter_proc(HWND,UINT,WPARAM,LPARAM);
static LRESULT SendMessageW(HWND h,UINT m,WPARAM w,LPARAM l){return splitter_proc(h,m,w,l);}
#include "splitter_input.inc"
static BOOL message(HWND h,UINT m,POINT pt,DWORD t){
    now=t;cursor=pt;MSG msg={h,m,0,0,t,pt};
    if(route_splitter_mouse(&msg))return 1;
    if(h==splitter||h==tree_splitter){POINT loc=pt;ScreenToClient(h,&loc);splitter_proc(h,m,0,pack(loc));}
    return 0;
}
static POINT at(HWND h,int offset,int y){RECT r;GetWindowRect(h,&r);return(POINT){r.left+offset,r.top+y};}
static void reset(void){stop_split_drag();capture=0;tree_width=260;split_ratio=4400;shown=available=1;view_popup=0;}
int main(void){
    _Static_assert(SPLITTER_WIDTH==1,"Visual width unchanged");
    _Static_assert(SPLITTER_HIT_MARGIN==5,"Five invisible pixels on each side");
    unsigned long hits=0,drags=0;
    for(int left=-2000;left<=2000;left+=10){
        for(int dx=-8;dx<=8;dx++)for(int dy=-1;dy<=21;dy++){
            assert(splitter_hit_rect(left+dx,100+dy,left,100,left+1,120)==(dx>=-5&&dx<=5&&dy>=0&&dy<20));hits++;
        }
    }
    for(HWND h=tree_splitter;h<=splitter;h++){
        for(int dx=-7;dx<=7;dx++)for(int y=-1;y<height;y++){
            reset();POINT p=at(h,dx,y);RECT r;GetWindowRect(h,&r);
            BOOL hit=dx>=-5&&dx<=5&&p.y>=r.top&&p.y<r.bottom;
            assert((splitter_at_point(4,p)==h)==hit);hits++;
        }
        for(int dx=-5;dx<=5;dx++)for(int step=-50;step<=50;step++){
            reset();POINT p=at(h,dx,100);RECT old,after;GetWindowRect(h,&old);
            assert(message(4,dx<0?WM_NCLBUTTONDOWN:WM_LBUTTONDOWN,p,1000));
            assert(capture==h&&split_dragging&&split_drag_offset==dx);
            GetWindowRect(h,&after);assert(old.left==after.left);
            message(h,WM_MOUSEMOVE,(POINT){p.x+step,p.y},1001);
            GetWindowRect(h,&after);assert(after.left==old.left+step);
            message(h,WM_LBUTTONUP,(POINT){p.x+step,p.y},1002);
            assert(!capture&&!split_dragging);GetWindowRect(h,&after);assert(after.left==old.left+step);drags++;
        }
        /* Double click across two different underlying child HWNDs. */
        reset();POINT p=at(h,-1,50),p2=at(h,1,50);
        assert(message(4,WM_NCLBUTTONDOWN,p,1000));message(h,WM_LBUTTONUP,p,1010);
        assert(message(5,WM_LBUTTONDOWN,p2,1050));message(h,WM_LBUTTONUP,p2,1060);
        assert(h==tree_splitter?tree_width==TREE_DEFAULT_WIDTH:split_ratio==SPLITTER_CENTER);
        /* The native double-click message also works. */
        reset();p=at(h,0,50);assert(message(h,WM_LBUTTONDOWN,p,1000));message(h,WM_LBUTTONUP,p,1010);
        assert(message(h,WM_LBUTTONDBLCLK,p,1050));message(h,WM_LBUTTONUP,p,1060);
        assert(h==tree_splitter?tree_width==TREE_DEFAULT_WIDTH:split_ratio==SPLITTER_CENTER);
        /* Long delay and an intervening drag must not reset either divider. */
        reset();p=at(h,5,50);assert(message(4,WM_LBUTTONDOWN,p,1000));message(h,WM_LBUTTONUP,p,1010);
        assert(message(4,WM_LBUTTONDOWN,p,1501));message(h,WM_LBUTTONUP,p,1510);
        assert(tree_width==260&&split_ratio==4400);
        reset();p=at(h,5,50);assert(message(4,WM_LBUTTONDOWN,p,1000));p.x+=20;message(h,WM_LBUTTONUP,p,1010);
        assert(message(4,WM_LBUTTONDOWN,p,1020));message(h,WM_LBUTTONUP,p,1030);
        assert(h==tree_splitter?tree_width==280:split_ratio!=SPLITTER_CENTER);
        /* Cursor and routing are constrained to the visible span and correct windows. */
        reset();p=at(h,5,50);cursor_changes=0;cursor=p;
        assert(splitter_set_cursor(4)&&cursor_changes==1);
        assert(message(4,WM_MOUSEMOVE,p,1000)&&cursor_changes==2);
        assert(!message(8,WM_LBUTTONDOWN,p,1001));
        capture=5;assert(!message(4,WM_LBUTTONDOWN,p,1002));assert(capture==5&&!split_dragging);
        assert(!splitter_set_cursor(4));capture=0;
        view_popup=9;assert(!message(4,WM_NCLBUTTONDOWN,p,1003));view_popup=0;
        available=0;assert(!message(4,WM_LBUTTONDOWN,p,1004));available=1;
        shown=0;assert(!message(4,WM_LBUTTONDOWN,p,1005));shown=1;
        assert(message(4,WM_LBUTTONDOWN,p,1006));splitter_proc(h,WM_CANCELMODE,0,0);assert(!capture&&!split_dragging);
        assert(message(4,WM_LBUTTONDOWN,p,1007));capture=5;splitter_proc(h,WM_CAPTURECHANGED,0,5);assert(!split_dragging&&capture==5);
    }
    assert(splitter_double_click(20,UINT32_MAX-10,500,0,0,0,0,4,4));
    puts("Mock Win32 input: both 11px hit zones, client/nonclient routing, cross-control double click, cursor, capture and cancellation passed.");
    printf("%lu hit-test cases and %lu offset-preserving drag sequences passed.\n",hits,drags);
    return 0;
}
