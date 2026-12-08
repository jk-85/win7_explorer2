/* Mock native scrolling, testing the exact production synchronization code. */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
typedef void *HWND;
typedef unsigned int UINT;
typedef uintptr_t UINT_PTR,WPARAM;
typedef intptr_t LPARAM,LRESULT;
typedef int BOOL;
#define DLL
#define WINAPI
#define WM_HSCROLL 0x114
#define WM_VSCROLL 0x115
#define WM_NCDESTROY 0x82
#define WM_SIZE 5
#define WM_KEYDOWN 0x100
#define WM_MOUSEMOVE 0x200
#define WM_LBUTTONUP 0x202
#define TVM_EXPAND 0x1102
#define TVM_ENSUREVISIBLE 0x1114
#define TVM_SELECTITEM 0x110b
#define TVM_INSERTITEMW 0x1132
#define TVM_DELETEITEM 0x1101
#define TVM_SETITEMW 0x113f
static int closing,tree_syncing;
static HWND tree_host=(HWND)1;
static BOOL IsWindowEnabled(HWND);
static BOOL EnableWindow(HWND,BOOL);
static LRESULT SendMessageW(HWND,UINT,WPARAM,LPARAM);
static LRESULT DefSubclassProc(HWND,UINT,WPARAM,LPARAM);
static BOOL RemoveWindowSubclass(HWND,LRESULT(*)(HWND,UINT,WPARAM,LPARAM,UINT_PTR,UINT_PTR),UINT_PTR);
#include "tree_top_scroll.inc"
static NAV_SCROLLINFO tree,top;
static int tree_exists=1,enabled=1,sets,scrolls,ignore_thumb;
BOOL GetScrollInfo(HWND h,int bar,NAV_SCROLLINFO *out){
    assert((h==tree_host&&bar==NAV_SB_HORZ)||(h==tree_top_scroll&&bar==NAV_SB_CTL));
    if(h==tree_host&&!tree_exists)return 0;
    UINT mask=out->fMask;*out=h==tree_host?tree:top;out->fMask=mask;return 1;
}
int SetScrollInfo(HWND h,int bar,const NAV_SCROLLINFO *in,BOOL redraw){assert(h==tree_top_scroll&&bar==NAV_SB_CTL&&redraw);assert(in->fMask&NAV_SIF_DISABLENOSCROLL);int tracking=top.nTrackPos;top=*in;top.nTrackPos=tracking;sets++;return top.nPos;}
static BOOL IsWindowEnabled(HWND h){assert(h==tree_top_scroll);return enabled;}
static BOOL EnableWindow(HWND h,BOOL e){assert(h==tree_top_scroll);enabled=e;return 1;}
static LRESULT SendMessageW(HWND h,UINT m,WPARAM w,LPARAM l){
    assert(h==tree_host&&m==WM_HSCROLL&&l==0);scrolls++;
    int pos=tree.nPos;switch(w&0xffff){case 0:pos--;break;case 1:pos++;break;case 2:pos-=(int)tree.nPage;break;case 3:pos+=(int)tree.nPage;break;case 4:if(!ignore_thumb)pos=(int)(w>>16);break;case 6:pos=tree.nMin;break;case 7:pos=tree.nMax;break;default:break;}
    tree.nPos=tree_scroll_clamp(pos,tree.nMin,tree.nMax,tree.nPage);sync_tree_scroll();return 0;
}
static LRESULT DefSubclassProc(HWND h,UINT m,WPARAM w,LPARAM l){(void)h;(void)m;(void)w;(void)l;return 17;}
static BOOL RemoveWindowSubclass(HWND h,LRESULT(*p)(HWND,UINT,WPARAM,LPARAM,UINT_PTR,UINT_PTR),UINT_PTR i){(void)h;(void)p;(void)i;return 1;}
static void check(void){assert(top.nMin==tree.nMin&&top.nMax==tree.nMax&&top.nPage==tree.nPage&&top.nPos==tree.nPos);}
int main(void){
    tree_top_scroll=(HWND)2;tree=(NAV_SCROLLINFO){sizeof(tree),NAV_SIF_CURRENT,0,1999,200,0,0};sync_tree_scroll();check();assert(enabled&&sets==1);
    sync_tree_scroll();assert(sets==1);top_tree_scroll(1);check();assert(tree.nPos==1);
    top_tree_scroll(3);check();assert(tree.nPos==201);
    top.nTrackPos=350;top_tree_scroll(5);check();assert(tree.nPos==350);
    top_tree_scroll((WPARAM)900<<16|4);check();assert(tree.nPos==900);
    tree.nPos=345;assert(navigation_tree_proc(tree_host,WM_HSCROLL,0,0,1,0)==17);check();
    top_tree_scroll(7);check();assert(tree.nPos==1800);
    tree.nPage=1000;tree.nPos=1000;sync_tree_scroll();check();assert(enabled);
    tree.nPage=2000;tree.nPos=0;sync_tree_scroll();check();assert(!enabled);
    tree_exists=0;sync_tree_scroll();assert(!enabled&&top.nPos==0&&top.nMax==0);tree_exists=1;
    tree=(NAV_SCROLLINFO){sizeof(tree),NAV_SIF_CURRENT,0,200000,1000,0,0};sync_tree_scroll();check();
    top.nTrackPos=100003;top_tree_scroll(5);check();assert(tree.nPos==100003);
    ignore_thumb=1;tree.nMax=1000;tree.nPage=100;tree.nPos=0;sync_tree_scroll();top.nTrackPos=455;top_tree_scroll(5);check();assert(tree.nPos==455);
    tree_syncing=1;int old=sets;tree.nPos=0;sync_tree_scroll();assert(sets==old);tree_syncing=0;sync_tree_scroll();check();
    unsigned cases=0;
    for(int max=0;max<250;max++)for(unsigned page=0;page<=260;page++){
        int last=tree_scroll_last(0,max,page);assert(last>=0&&last<=max);assert(tree_scroll_clamp(-5,0,max,page)==0);assert(tree_scroll_clamp(max+1,0,max,page)==last);cases++;
    }
    for(int height=1;height<400;height++){int sh=tree_scroll_height(height,17);assert(sh>=0&&sh<height);if(height>=18)assert(sh==17);}
    printf("Tree scrollbar: %u range/page cases, both directions, line/page/thumb input, resize/disable, large range, no-op update and fallback passed.\n",cases);return 0;
}
