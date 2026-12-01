/* Native owner-drawn BUTTON controls keep Win32 keyboard, capture, focus and
   command semantics; artwork replaces the rectangular push-button frame. */
#define NAV_ODS_SELECTED 0x0001u
#define NAV_ODS_DISABLED 0x0004u
#define NAV_ODS_FOCUS 0x0010u
#define NAV_ODS_HOTLIGHT 0x0040u
#define NAV_ODS_NOFOCUSRECT 0x0200u
#define NAV_ODT_BUTTON 4u
#define NAV_WM_MOUSELEAVE 0x02a3u
#define NAV_TME_LEAVE 2u
DLL HBRUSH WINAPI GetSysColorBrush(int);
DLL BOOL WINAPI DrawFocusRect(VIEW_HDC,const RECT*);
typedef struct {DWORD cbSize,dwFlags;HWND hwndTrack;DWORD dwHoverTime;} NAV_TRACKMOUSEEVENT;
DLL BOOL WINAPI TrackMouseEvent(NAV_TRACKMOUSEEVENT*);
typedef struct {UINT CtlType,CtlID,itemID,itemAction,itemState;HWND hwndItem;VIEW_HDC hDC;RECT rcItem;UINT_PTR itemData;} NAV_DRAWITEM;
_Static_assert(sizeof(NAV_DRAWITEM)==64&&sizeof(NAV_TRACKMOUSEEVENT)==24,"Win64 navigation button ABI");
static HWND nav_hot_button;
static LRESULT WINAPI nav_button_proc(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR id,UINT_PTR data){
    (void)data;
    if(m==WM_MOUSEMOVE&&IsWindowEnabled(h)&&nav_hot_button!=h){
        HWND old=nav_hot_button;NAV_TRACKMOUSEEVENT t={sizeof(t),NAV_TME_LEAVE,h,0};
        if(TrackMouseEvent(&t)){nav_hot_button=h;if(old&&IsWindow(old))InvalidateRect(old,NULL,0);InvalidateRect(h,NULL,0);}
    }else if(m==NAV_WM_MOUSELEAVE||(m==0x000au&&!w)||m==WM_NCDESTROY){
        if(nav_hot_button==h){nav_hot_button=NULL;if(m!=WM_NCDESTROY)InvalidateRect(h,NULL,0);}
    }
    if(m==WM_NCDESTROY)RemoveWindowSubclass(h,nav_button_proc,id);
    return DefSubclassProc(h,m,w,l);
}
static BOOL draw_navigation_button(WPARAM id,LPARAM param){
    const NAV_DRAWITEM *d=(const NAV_DRAWITEM*)param;
    if(!d||d->CtlType!=NAV_ODT_BUTTON||id<ID_PANE_BASE||id>=ID_PANE_BASE+MAX_PANES*ID_PANE_STRIDE)return 0;
    int slot=(int)(id-ID_PANE_BASE)/ID_PANE_STRIDE,dir=(int)(id-ID_PANE_BASE)%ID_PANE_STRIDE;
    if(!valid(slot)||dir<0||dir>2)return 0;
    Pane *t=&tabs[slot];HWND target=dir==0?t->back:dir==1?t->forward:t->up;
    if(d->hwndItem!=target)return 0;
    RECT r=d->rcItem;
    FillRect(d->hDC,&r,GetSysColorBrush(15)); /* COLOR_BTNFACE; same as the host. */
    unsigned state=(d->itemState&NAV_ODS_DISABLED)?1:(d->itemState&NAV_ODS_SELECTED)?3:
        ((d->itemState&NAV_ODS_HOTLIGHT)||nav_hot_button==target)?2:0;
    HICON icon=navigation_icons[dir][state];
    if(!icon)icon=navigation_icons[dir][0];
    if(icon){
        int x=r.left+(r.right-r.left-NAV_ICON_SIZE)/2,y=r.top+(r.bottom-r.top-NAV_ICON_SIZE)/2;
        DrawIconEx(d->hDC,x,y,icon,NAV_ICON_SIZE,NAV_ICON_SIZE,0,NULL,3);
    }else {
        const LPCWSTR arrows[]={L"←",L"→",L"↑"};
        SetBkMode(d->hDC,1);SetTextColor(d->hDC,state==1?0x00808080u:0);
        DrawTextW(d->hDC,arrows[dir],1,&r,0x25u); /* CENTER | VCENTER | SINGLELINE */
    }
    if((d->itemState&NAV_ODS_FOCUS)&&!(d->itemState&NAV_ODS_NOFOCUSRECT))DrawFocusRect(d->hDC,&r);
    return 1;
}
