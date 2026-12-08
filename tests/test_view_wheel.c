/* Exercise the actual wheel handler and view preset policy against a mocked
   two-pane window tree and Shell view API. No native Windows UI is assumed. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stddef.h>
#include "view_policy.h"
typedef int HWND, BOOL;
typedef uint32_t UINT, DWORD;
typedef uint64_t WPARAM;
typedef int64_t LPARAM;
typedef struct {int x,y;} POINT;
typedef struct {HWND hwnd;UINT message;WPARAM wParam;LPARAM lParam;DWORD time;POINT pt;DWORD lPrivate;} MSG;
/* Model NULL as the Win32 zero handle. */
#undef NULL
#define NULL 0
#define VK_CONTROL 17u
#define HOVER_WM_MOUSEWHEEL 0x020au
#define HOVER_WM_MOUSEHWHEEL 0x020eu
static int scroll_under_cursor=1,closing,mutating,navigation_depth,menu_loop,menu_preparing,menu_command_running;
static HWND view_popup,capture,hover;
static int active_root,hidden,disabled;
#define MAX_PANES 4
typedef struct {HWND host;int browser,archive,busy;DWORD type_epoch;} Pane;
static Pane tabs[4]={{10,1,0,0,1},{20,1,0,0,1},{30,1,0,0,1},{40,1,0,0,1}};
static unsigned actual[4],reject_mask,unchanged_mask,alternate_only_mask,delay_mask;
static int deferred[4]={-1,-1,-1,-1};
static int reads,sets,last_slot=-1,alternate_calls,statuses,saves,updates;
static DWORD now;
static DWORD GetTickCount(void){return now;}
static void update_view_button(int slot){assert(slot>=0&&slot<MAX_PANES);updates++;}
static void remember_ordinary_view(Pane *t){assert(t>=tabs&&t<tabs+MAX_PANES);saves++;}
static void set_status(int slot,const wchar_t *text){assert(slot>=0&&slot<MAX_PANES&&text);statuses++;}
static BOOL wheel_window_inside(HWND h){return h>=1&&h<=49;}
static BOOL IsWindowVisible(HWND h){return h&&h!=hidden;}
static BOOL IsWindowEnabled(HWND h){return h&&h!=disabled;}
static BOOL IsChild(HWND h,HWND c){return c>h&&c<h+5;}
static HWND GetCapture(void){return capture;}
static POINT point_from_lparam(LPARAM p){return (POINT){(int16_t)p,(int16_t)(p>>16)};}
static HWND WindowFromPoint(POINT p){assert(p.x==-143&&p.y==257);return hover;}
static int pane_for_window(HWND h){return h>=10&&h<50?h/10-1:-1;}
static BOOL visible(int slot){return slot>=active_root&&slot<active_root+2;}
static BOOL read_pane_view(int slot,UINT *mode,int *size){
    assert(visible(slot));reads++;*mode=view_modes[actual[slot]];*size=view_sizes[actual[slot]];return 1;
}
static BOOL apply_pane_view(int slot,UINT mode,int size,BOOL report,BOOL alternate){
    assert(visible(slot)&&!report);unsigned i=view_index(mode,size);sets++;last_slot=slot;
    if(alternate)alternate_calls++;
    if(reject_mask&(1u<<i))return 0;
    if(!alternate&&(alternate_only_mask&(1u<<i)))return 1;
    if(delay_mask&(1u<<i))deferred[slot]=(int)i;
    else if(!(unchanged_mask&(1u<<i)))actual[slot]=i;
    return 1;
}
static BOOL set_pane_view(int slot,UINT mode,int size,BOOL report){return apply_pane_view(slot,mode,size,report,0);}
#include "view_wheel.inc"
static void complete(int slot){assert(deferred[slot]>=0);actual[slot]=(unsigned)deferred[slot];deferred[slot]=-1;now+=100;poll_view_wheel();}
static MSG msg(HWND source,UINT message,int delta,UINT flags){
    return (MSG){source,message,((uint64_t)(uint16_t)delta<<16)|flags,(LPARAM)((uint32_t)(uint16_t)-143|((uint32_t)257<<16)),++now,{-143,257},0};
}
static BOOL send(HWND source,HWND target,UINT message,int delta,UINT flags){
    hover=target;MSG m=msg(source,message,delta,flags);return handle_view_wheel(&m);
}
static BOOL wheel(HWND source,HWND target,int delta){return send(source,target,HOVER_WM_MOUSEWHEEL,delta,VIEW_WHEEL_CONTROL);}
int main(void){
    for(int s=0;s<2;s++)for(unsigned i=0;i<VIEW_COUNT;i++)for(int dir=-1;dir<=1;dir+=2){
        reset_view_wheel();actual[0]=actual[1]=i;int old=sets;
        assert(wheel(11,s?21:11,dir*120));
        int expected=(int)i-dir;if(expected<0)expected=0;if(expected>=(int)VIEW_COUNT)expected=VIEW_COUNT-1;
        assert(actual[s]==(unsigned)expected&&actual[1-s]==i);
        assert(sets==old+(expected!=(int)i));
    }
    /* Direction, multiple notches, boundaries, and sub-notch deltas. */
    reset_view_wheel();actual[0]=5;actual[1]=5;
    assert(wheel(11,21,30)&&actual[1]==5);
    assert(wheel(11,21,60)&&actual[1]==5);
    assert(wheel(11,21,30)&&actual[1]==4&&actual[0]==5&&last_slot==1);
    assert(wheel(11,21,240)&&actual[1]==2);
    assert(wheel(11,21,360)&&actual[1]==0);
    assert(wheel(11,21,-960)&&actual[1]==7);
    assert(wheel(11,21,-120)&&actual[1]==7);
    /* Fractions cannot leak across panes, tabs, navigation or key releases. */
    reset_view_wheel();actual[0]=actual[1]=actual[2]=5;
    assert(wheel(11,11,60)&&wheel(11,21,60)&&wheel(11,11,60));assert(actual[0]==5&&actual[1]==5);
    tabs[0].type_epoch++;assert(wheel(11,11,60)&&actual[0]==5);
    MSG key=msg(11,0x0101u,0,VK_CONTROL);assert(!handle_view_wheel(&key));assert(wheel(11,11,60)&&actual[0]==5);
    now+=2000;assert(wheel(11,11,60)&&actual[0]==5);
    active_root=2;assert(wheel(31,31,60)&&actual[2]==5);active_root=0;
    assert(wheel(11,11,60)&&actual[0]==5);
    assert(wheel(11,11,-60)&&actual[0]==5);
    assert(wheel(11,11,-120)&&actual[0]==6);
    /* Respect the existing hover preference and signed screen coordinates. */
    scroll_under_cursor=0;actual[0]=actual[1]=5;
    assert(wheel(11,21,120)&&actual[0]==4&&actual[1]==5);scroll_under_cursor=1;
    assert(wheel(15,21,120)&&actual[1]==4); /* focus on address/search, hover on file view */
    assert(wheel(11,20,120)&&actual[1]==3); /* host itself */
    int old=sets;
    assert(!wheel(11,25,120));assert(!wheel(11,2,120));assert(!wheel(11,99,120));assert(!wheel(99,11,120));
    assert(!wheel(11,31,120));assert(!send(11,21,HOVER_WM_MOUSEWHEEL,120,0));
    assert(!send(11,21,HOVER_WM_MOUSEHWHEEL,120,VIEW_WHEEL_CONTROL));
    hidden=21;assert(!wheel(11,21,120));hidden=0;
    disabled=21;assert(!wheel(11,21,120));disabled=0;
    tabs[1].archive=1;assert(!wheel(11,21,120));tabs[1].archive=0;
    tabs[1].busy=1;assert(!wheel(11,21,120));tabs[1].busy=0;
    tabs[1].browser=0;assert(!wheel(11,21,120));tabs[1].browser=1;
    int *guards[]={&closing,&mutating,&navigation_depth,&menu_loop,&menu_preparing,&menu_command_running,&view_popup,&capture};
    for(unsigned i=0;i<sizeof(guards)/sizeof(*guards);i++){*guards[i]=1;assert(!wheel(11,21,120));*guards[i]=0;}
    assert(sets==old);
    /* A rejected preset is retried, not skipped. */
    actual[0]=5;reject_mask=1u<<4;old=sets;int errors=statuses;
    assert(wheel(11,11,120)&&actual[0]==5&&sets==old+2&&statuses==errors+1);
    reject_mask=0;
    /* A Shell may return success but expose its old view for several
       message-loop iterations. Every queued notch must still visit its
       adjacent preset, with no request for a later one before confirmation. */
    for(int s=0;s<2;s++)for(int dir=-1;dir<=1;dir+=2){
        cancel_view_wheel_steps(s);actual[s]=dir==1?7:0;actual[1-s]=5;
        delay_mask=0xff;old=sets;errors=statuses;
        assert(wheel(11,s?21:11,dir*840));
        assert(sets==old+1&&actual[s]==(unsigned)(dir==1?7:0));
        for(int i=1;i<=7;i++){
            unsigned expected=(unsigned)(dir==1?7-i:i);
            assert(deferred[s]==(int)expected);
            now+=10;poll_view_wheel();assert(sets==old+i);
            complete(s);assert(actual[s]==expected&&actual[1-s]==5);
            assert(sets==old+i+(i<7));
        }
        assert(!view_wheel_queues[s].pending&&!view_wheel_queues[s].remaining&&statuses==errors);
    }
    delay_mask=0;
    /* A mode accepted but not applied must get the alternate method for
       that same preset, never a request for the next one. */
    actual[0]=4;alternate_only_mask=1u<<3;old=sets;int alt=alternate_calls;
    assert(wheel(11,11,120)&&actual[0]==4&&sets==old+1);
    now+=VIEW_WHEEL_SETTLE_MS-20;poll_view_wheel();assert(sets==old+1);
    now+=20;poll_view_wheel();assert(actual[0]==3&&sets==old+2&&alternate_calls==alt+1);
    alternate_only_mask=0;
    /* Permanently ignored requests stop with a localized status rather
       than jumping to another mode or repeatedly requesting forever. */
    actual[0]=5;unchanged_mask=1u<<4;old=sets;errors=statuses;
    assert(wheel(11,11,240)&&actual[0]==5&&sets==old+1);
    now+=VIEW_WHEEL_SETTLE_MS;poll_view_wheel();assert(sets==old+2);
    now+=VIEW_WHEEL_SETTLE_MS;poll_view_wheel();assert(actual[0]==5&&statuses==errors+1&&sets==old+2);
    now+=10000;poll_view_wheel();assert(sets==old+2);
    unchanged_mask=0;
    /* Pending requests and fractional input do not cross a folder
       navigation, a manual view selection, or a switch to another tab. */
    delay_mask=0xff;actual[0]=5;old=sets;
    assert(wheel(11,11,240)&&deferred[0]==4);tabs[0].type_epoch++;poll_view_wheel();assert(!view_wheel_queues[0].pending);
    deferred[0]=-1;assert(wheel(11,11,240));cancel_view_wheel_steps(0);assert(!view_wheel_queues[0].pending);deferred[0]=-1;
    assert(wheel(11,11,240));active_root=2;poll_view_wheel();assert(!view_wheel_queues[0].pending);active_root=0;deferred[0]=-1;
    delay_mask=0;
    assert(saves>0&&updates==saves);
    puts("Ctrl+wheel: eight presets, both directions, boundaries, precision deltas, independent pane routing, guards, delayed transitions, alternate retry, timeout and cancellation passed.");
    return 0;
}
