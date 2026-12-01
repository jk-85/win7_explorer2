/* Native horizontal scrollbar at the top of the navigation tree.  The
   TreeView remains the single source of truth for range, page and position. */
#include "tree_scroll_policy.h"
typedef struct {UINT cbSize,fMask;int nMin,nMax;UINT nPage;int nPos,nTrackPos;} NAV_SCROLLINFO;
_Static_assert(sizeof(NAV_SCROLLINFO)==28,"SCROLLINFO ABI");
DLL BOOL WINAPI GetScrollInfo(HWND,int,NAV_SCROLLINFO*);
DLL int WINAPI SetScrollInfo(HWND,int,const NAV_SCROLLINFO*,BOOL);
#define NAV_SB_HORZ 0
#define NAV_SB_CTL 2
#define NAV_SIF_RANGE 1u
#define NAV_SIF_PAGE 2u
#define NAV_SIF_POS 4u
#define NAV_SIF_DISABLENOSCROLL 8u
#define NAV_SIF_TRACKPOS 0x10u
#define NAV_SIF_CURRENT (NAV_SIF_RANGE|NAV_SIF_PAGE|NAV_SIF_POS)
#define NAV_SB_THUMBPOSITION 4u
#define NAV_SB_THUMBTRACK 5u
#define NAV_SB_ENDSCROLL 8u
static HWND tree_top_scroll;
static BOOL tree_scroll_syncing;
static void sync_tree_scroll(void){
    if(closing||!tree_host||!tree_top_scroll||tree_scroll_syncing||tree_syncing)return;
    tree_scroll_syncing=1;
    NAV_SCROLLINFO source={sizeof(source),NAV_SIF_CURRENT,0,0,1,0,0};
    if(!GetScrollInfo(tree_host,NAV_SB_HORZ,&source)){
        source.nMin=source.nMax=source.nPos=0;source.nPage=1;
    }
    /* The horizontal bar can be absent while the native tree fits. */
    BOOL enabled=tree_scroll_last(source.nMin,source.nMax,source.nPage)>source.nMin;
    source.nPos=tree_scroll_clamp(source.nPos,source.nMin,source.nMax,source.nPage);
    NAV_SCROLLINFO old={sizeof(old),NAV_SIF_CURRENT,0,0,0,0,0};
    if(!GetScrollInfo(tree_top_scroll,NAV_SB_CTL,&old)||source.nMin!=old.nMin||source.nMax!=old.nMax||source.nPage!=old.nPage||source.nPos!=old.nPos){
        source.fMask|=NAV_SIF_DISABLENOSCROLL;
        SetScrollInfo(tree_top_scroll,NAV_SB_CTL,&source,1);
    }
    if(!!IsWindowEnabled(tree_top_scroll)!=enabled)EnableWindow(tree_top_scroll,enabled);
    tree_scroll_syncing=0;
}
static void scroll_tree_to(int pos){
    /* The native TreeView owns its scroll offset. Use its normal horizontal
       messages, not SetScrollInfo on the tree (which would move only the
       thumb). Some common-controls builds use nTrackPos for SB_THUMBTRACK,
       so commit SB_THUMBPOSITION for every tracking update instead. */
    if(pos>=0&&pos<=65535)
        SendMessageW(tree_host,WM_HSCROLL,NAV_SB_THUMBPOSITION|((WPARAM)(unsigned short)pos<<16),0);
    NAV_SCROLLINFO current={sizeof(current),NAV_SIF_CURRENT,0,0,0,0,0};
    /* If a provider ignored the packed thumb request, fall back to normal
       page/line scrolling. Bound iterations and stop at the nearest step. */
    for(int i=0;i<256&&GetScrollInfo(tree_host,NAV_SB_HORZ,&current);i++){
        int old=current.nPos,target=tree_scroll_clamp(pos,current.nMin,current.nMax,current.nPage);
        if(old==target)break;
        int page=current.nPage?(int)current.nPage:1;
        int step=target>old?(target-old>=page?3:1):(old-target>=page?2:0);
        SendMessageW(tree_host,WM_HSCROLL,step,0);
        if(!GetScrollInfo(tree_host,NAV_SB_HORZ,&current)||current.nPos==old)break;
        if((old<target&&current.nPos>=target)||(old>target&&current.nPos<=target))break;
    }
}
static void top_tree_scroll(WPARAM w){
    if(!tree_host||!tree_top_scroll||tree_scroll_syncing||closing)return;
    UINT cmd=(UINT)(w&0xffffu);
    if(cmd>NAV_SB_ENDSCROLL)return;
    /* Avoid reflecting intermediate page positions while forwarding input. */
    tree_scroll_syncing=1;
    if(cmd==NAV_SB_THUMBPOSITION||cmd==NAV_SB_THUMBTRACK){
        NAV_SCROLLINFO info={sizeof(info),NAV_SIF_TRACKPOS|NAV_SIF_CURRENT,0,0,0,0,0};
        int pos=(int)((w>>16)&0xffffu);
        if(GetScrollInfo(tree_top_scroll,NAV_SB_CTL,&info)){
            /* On release, some control versions no longer report nTrackPos;
               the packed message carries the final position in normal ranges. */
            if(cmd==NAV_SB_THUMBTRACK||info.nMax>65535)pos=info.nTrackPos;
            pos=tree_scroll_clamp(pos,info.nMin,info.nMax,info.nPage);
        }
        scroll_tree_to(pos);
    }else SendMessageW(tree_host,WM_HSCROLL,cmd,0);
    tree_scroll_syncing=0;
    sync_tree_scroll();
}
static LRESULT WINAPI navigation_tree_proc(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR id,UINT_PTR ref){
    (void)ref;
    LRESULT result=DefSubclassProc(h,m,w,l);
    if(m==WM_NCDESTROY){RemoveWindowSubclass(h,navigation_tree_proc,id);return result;}
    switch(m){
    case WM_HSCROLL:case WM_VSCROLL:case WM_SIZE:case WM_KEYDOWN:case WM_MOUSEMOVE:
    case WM_LBUTTONUP:case TVM_EXPAND:case TVM_ENSUREVISIBLE:case TVM_SELECTITEM:
    case TVM_INSERTITEMW:case TVM_DELETEITEM:case TVM_SETITEMW:case 0x020au: /* WM_MOUSEWHEEL */
    case 0x020eu: /* WM_MOUSEHWHEEL */
        sync_tree_scroll();break;
    }
    return result;
}
