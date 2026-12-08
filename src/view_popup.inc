/* Windows 7 Explorer-style view selector, drawn from the supplied screenshot.
   The menu is an owned, keyboard-operable window, not a static image. */
#include "view_popup_geometry.h"
#define WM_ACTIVATE 0x0006
#define WM_PAINT 0x000f
#define WM_ERASEBKGND 0x0014
#define WM_MOUSEWHEEL 0x020a
#define WS_BORDER 0x00800000u
#define WS_EX_TOOLWINDOW 0x00000080u
#define MONITOR_DEFAULTTONEAREST 2u
#define VIEW_RGB(r,g,b) ((DWORD)((r)|((g)<<8)|((b)<<16)))
#define VIEW_SAME_RGB(v) VIEW_RGB(v,v,v)
#define VIEW_VK_DOWN 40
#define VIEW_VK_HOME 36
#define VIEW_VK_END 35
#define VIEW_VK_SPACE 32
DLL BOOL WINAPI GetWindowRect(HWND,RECT*);
DLL HANDLE WINAPI MonitorFromRect(const RECT*,DWORD);
typedef struct {DWORD cbSize;RECT rcMonitor,rcWork;DWORD dwFlags;} VIEW_MONITORINFO;
DLL BOOL WINAPI GetMonitorInfoW(HANDLE,VIEW_MONITORINFO*);
DLL BOOL WINAPI SetForegroundWindow(HWND);
DLL BOOL WINAPI AdjustWindowRectEx(RECT*,DWORD,BOOL,DWORD);
typedef HANDLE VIEW_HDC;
typedef struct {VIEW_HDC hdc;BOOL fErase;RECT rcPaint;BOOL fRestore,fIncUpdate;unsigned char rgbReserved[32];} VIEW_PAINTSTRUCT;
_Static_assert(sizeof(VIEW_PAINTSTRUCT)==72,"Win64 PAINTSTRUCT ABI");
DLL VIEW_HDC WINAPI BeginPaint(HWND,VIEW_PAINTSTRUCT*);
DLL BOOL WINAPI EndPaint(HWND,const VIEW_PAINTSTRUCT*);
DLL int WINAPI FillRect(VIEW_HDC,const RECT*,HBRUSH);
DLL int WINAPI DrawTextW(VIEW_HDC,LPCWSTR,int,RECT*,UINT);
DLL BOOL WINAPI DrawIconEx(VIEW_HDC,int,int,HICON,int,int,UINT,HBRUSH,UINT);
DLL HBRUSH WINAPI CreateSolidBrush(DWORD);
DLL BOOL WINAPI DeleteObject(HANDLE);
DLL HANDLE WINAPI SelectObject(VIEW_HDC,HANDLE);
DLL int WINAPI SetBkMode(VIEW_HDC,int);
DLL DWORD WINAPI SetTextColor(VIEW_HDC,DWORD);
DLL HFONT WINAPI CreateFontW(int,int,int,int,int,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,LPCWSTR);
DLL VIEW_HDC WINAPI CreateCompatibleDC(VIEW_HDC);
DLL BOOL WINAPI DeleteDC(VIEW_HDC);
DLL HANDLE WINAPI CreateCompatibleBitmap(VIEW_HDC,int,int);
DLL BOOL WINAPI BitBlt(VIEW_HDC,int,int,int,int,VIEW_HDC,int,int,DWORD);
static const WCHAR view_popup_class[]=L"Explorer2.Native.ViewSelector";
static const LPCWSTR view_labels[VIEW_COUNT]={L"Extra große Symbole",L"Große Symbole",L"Mittelgroße Symbole",L"Kleine Symbole",L"Liste",L"Details",L"Kacheln",L"Inhalt"};
static HWND view_popup;
static int view_popup_slot=-1,view_pos,view_hot=-1,view_pressed=-1,view_drag_offset;
static UINT view_applied_mode;
static int view_applied_size;
static BOOL view_popup_building,view_popup_applying,view_dragging;
static BOOL read_pane_view(int slot,UINT *mode,int *size){
    if(!valid(slot)||tabs[slot].archive||!tabs[slot].browser||tabs[slot].busy||closing)return 0;
    Browser *b=tabs[slot].browser;FolderView2 *f=NULL;*mode=0;*size=-1;
    if(!FAILED(b->v->GetCurrentView(b,&IID_IFolderView2,(void**)&f))&&f){
        HRESULT hr=f->v->GetViewModeAndIconSize(f,mode,size);f->v->base.Release((FolderView*)f);
        if(!FAILED(hr)&&*mode>=1&&*mode<=8)return 1;
    }
    *mode=0;*size=-1;
    FolderView *base=NULL;if(FAILED(b->v->GetCurrentView(b,&IID_IFolderView,(void**)&base))||!base)return 0;
    HRESULT hr=base->v->GetCurrentViewMode(base,mode);base->v->Release(base);return !FAILED(hr)&&*mode>=1&&*mode<=8;
}
static void update_view_button(int slot){
    if(!valid(slot)||!tabs[slot].view_button)return;
    UINT mode;int size;if(!read_pane_view(slot,&mode,&size))return;
    unsigned i=view_index(mode,size);Pane *t=&tabs[slot];
    /* Reassert the policy after mode changes and restored folder settings. */
    apply_browser_header_policy(t->browser);
    if(i!=t->view_icon_index&&view_button_icons[i]){t->view_icon_index=i;SendMessageW(t->view_button,BM_SETIMAGE,IMAGE_ICON,(LPARAM)view_button_icons[i]);}
}
#include "view_native.inc"
static BOOL apply_pane_view(int slot,UINT mode,int size,BOOL report,BOOL alternate){
    if(!visible(slot)||tabs[slot].archive||!tabs[slot].browser||tabs[slot].busy||closing||navigation_depth)return 0;
    navigation_depth++;
    HRESULT hr=request_native_view(tabs[slot].browser,mode,size,alternate);
    navigation_depth--;
    if(FAILED(hr)&&report)set_status(slot,L"Diese Ansicht ist hier nicht verfügbar.");
    if(!FAILED(hr)){apply_favorite_positioning(slot);sync_type_columns(&tabs[slot]);remember_ordinary_view(&tabs[slot]);}
    update_view_button(slot);return !FAILED(hr);
}
static BOOL set_pane_view(int slot,UINT mode,int size,BOOL report){return apply_pane_view(slot,mode,size,report,0);}
static void cycle_view_button(int slot){
    cancel_view_wheel_steps(slot);
    UINT mode;int size;if(!read_pane_view(slot,&mode,&size))return;
    unsigned i=view_index(mode,size);
    /* Skip unavailable modes, e.g. for specialized virtual folders. */
    for(unsigned j=0;j<5;j++){i=next_view_index(i);if(set_pane_view(slot,view_modes[i],view_sizes[i],0))return;}
    set_status(slot,L"Keine weitere Ansicht verfügbar.");
}
static void close_view_popup(void){
    HWND p=view_popup;view_popup=NULL;view_popup_slot=-1;
    view_hot=-1;view_pressed=-1;view_dragging=0;
    if(p&&GetCapture()==p)ReleaseCapture();
    if(p&&IsWindow(p))DestroyWindow(p);
}
static void close_view_popup_focus(void){
    int slot=view_popup_slot;close_view_popup();
    if(visible(slot)&&tabs[slot].view_button)SetFocus(tabs[slot].view_button);
}
static void view_fill(VIEW_HDC dc,int l,int t,int r,int b,DWORD color){
    RECT rc={l,t,r,b};HBRUSH brush=CreateSolidBrush(color);
    if(brush){FillRect(dc,&rc,brush);DeleteObject(brush);}
}
static void view_draw(VIEW_HDC dc){
    /* Reference colors and exact geometry; no radio circles or trackbar ticks. */
    view_fill(dc,0,0,VIEW_POPUP_WIDTH,VIEW_POPUP_HEIGHT,VIEW_SAME_RGB(240));
    view_fill(dc,0,0,31,VIEW_POPUP_HEIGHT,VIEW_SAME_RGB(241));
    view_fill(dc,31,0,32,VIEW_POPUP_HEIGHT,VIEW_RGB(226,227,227));
    view_fill(dc,32,0,33,VIEW_POPUP_HEIGHT,VIEW_SAME_RGB(255));
    for(unsigned i=0;i<4;i++){
        int y=view_separators[i];
        view_fill(dc,33,y,181,y+1,VIEW_SAME_RGB(224));
        view_fill(dc,33,y+1,181,y+2,VIEW_SAME_RGB(255));
    }
    view_fill(dc,14,12,15,250,VIEW_SAME_RGB(176));
    view_fill(dc,15,13,17,250,VIEW_RGB(231,234,234));
    view_fill(dc,17,13,18,251,VIEW_SAME_RGB(253));
    view_fill(dc,14,12,15,13,VIEW_RGB(155,156,156));
    view_fill(dc,15,12,17,13,VIEW_SAME_RGB(176));
    view_fill(dc,17,12,18,13,VIEW_RGB(238,239,239));
    view_fill(dc,14,250,17,251,VIEW_SAME_RGB(240));
    int thumb_y=view_popup_y_from_position(view_pos)-VIEW_THUMB_HEIGHT/2;
    if(view_slider_thumb)DrawIconEx(dc,VIEW_THUMB_X,thumb_y,view_slider_thumb,VIEW_THUMB_WIDTH,VIEW_THUMB_HEIGHT,0,NULL,3);
    else{view_fill(dc,8,thumb_y,26,thumb_y+11,VIEW_SAME_RGB(112));view_fill(dc,9,thumb_y+1,25,thumb_y+10,VIEW_SAME_RGB(236));}
    HFONT font=CreateFontW(-12,0,0,0,400,0,0,0,1,0,0,5,0,L"Segoe UI");
    HANDLE oldfont=SelectObject(dc,font?font:GetStockObject(17));
    SetBkMode(dc,1);SetTextColor(dc,0);
    for(unsigned i=0;i<VIEW_COUNT;i++){
        if(view_hot==(int)i){
            int top=view_row_top[i],bottom=view_row_bottom[i];
            view_fill(dc,34,top,181,bottom,VIEW_RGB(126,180,234));
            view_fill(dc,35,top+1,180,bottom-1,VIEW_RGB(220,237,252));
            view_fill(dc,36,top+2,179,top+3,VIEW_RGB(249,253,255));
        }
        if(view_button_icons[i])DrawIconEx(dc,VIEW_ICON_X,view_row_y[i]-8,view_button_icons[i],16,16,0,NULL,3);
        RECT text={VIEW_LABEL_X,view_row_y[i]-9,VIEW_POPUP_WIDTH-1,view_row_y[i]+9};
        DrawTextW(dc,ui_text(view_labels[i]),-1,&text,0x20u|4u|0x800u); /* single line, vertically centered, no mnemonic */
    }
    if(oldfont)SelectObject(dc,oldfont);if(font)DeleteObject(font);
}
static void view_paint(HWND h){
    VIEW_PAINTSTRUCT ps={0};VIEW_HDC dc=BeginPaint(h,&ps);
    if(dc){
        VIEW_HDC mem=CreateCompatibleDC(dc);HANDLE bitmap=mem?CreateCompatibleBitmap(dc,VIEW_POPUP_WIDTH,VIEW_POPUP_HEIGHT):NULL;
        if(mem&&bitmap){HANDLE old=SelectObject(mem,bitmap);view_draw(mem);BitBlt(dc,0,0,VIEW_POPUP_WIDTH,VIEW_POPUP_HEIGHT,mem,0,0,0x00cc0020u);if(old)SelectObject(mem,old);}
        else view_draw(dc);
        if(bitmap)DeleteObject(bitmap);if(mem)DeleteDC(mem);
    }
    EndPaint(h,&ps);
}
static void view_set_hot(int row){
    if(view_hot==row)return;view_hot=row;
    if(view_popup)InvalidateRect(view_popup,NULL,0);
}
static void view_commit_row(unsigned row){
    if(row>=VIEW_COUNT)return;
    int slot=view_popup_slot;
    cancel_view_wheel_steps(slot);close_view_popup();set_pane_view(slot,view_modes[row],view_sizes[row],1);
    if(visible(slot)&&tabs[slot].view_button)SetFocus(tabs[slot].view_button);
}
static void view_apply_slider(int pos,BOOL snap){
    HWND h=view_popup;if(!h||view_popup_applying||view_popup_building)return;
    int slot=view_popup_slot;cancel_view_wheel_steps(slot);UINT mode;int size;view_slider_choice(pos,&mode,&size);
    view_pos=pos;view_popup_applying=1;
    BOOL ok=(mode==view_applied_mode&&(size<0||size==view_applied_size));
    if(!ok)ok=set_pane_view(slot,mode,size,0);
    if(view_popup==h){
        if(ok){view_applied_mode=mode;view_applied_size=size;}
        if(snap){
            /* Read back the actual Shell choice, including rounded icon sizes. */
            if(read_pane_view(slot,&mode,&size)){
                view_applied_mode=mode;view_applied_size=size;
                view_pos=view_slider_position(mode,size);
            }else if(ok)view_pos=view_slider_position(view_applied_mode,view_applied_size);
            if(!ok)set_status(slot,L"Diese Ansicht ist hier nicht verfügbar.");
        }
        InvalidateRect(h,NULL,0);
    }
    view_popup_applying=0;
}
static LRESULT WINAPI view_popup_proc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_PAINT){view_paint(h);return 0;}
    if(m==WM_ERASEBKGND)return 1;
    if(m==WM_ACTIVATE&&(w&0xffffu)==0&&!view_popup_building&&view_popup==h){close_view_popup();return 0;}
    if(m==WM_CLOSE||m==WM_CANCELMODE){if(view_popup==h)close_view_popup();return 0;}
    if(m==WM_CAPTURECHANGED&&view_popup==h&&!view_popup_building){close_view_popup();return 0;}
    if(view_popup==h&&(m==WM_MOUSEMOVE||m==WM_LBUTTONDOWN||m==WM_LBUTTONUP||m==WM_RBUTTONDOWN)){
        int x=(short)(l&0xffffu),y=(short)((l>>16)&0xffffu);
        BOOL inside=x>=0&&x<VIEW_POPUP_WIDTH&&y>=0&&y<VIEW_POPUP_HEIGHT;
        int row=view_popup_row_at(x,y);
        if(m==WM_MOUSEMOVE){
            if(view_dragging)view_apply_slider(view_popup_position_from_y(y-view_drag_offset),0);
            else view_set_hot(row);
        }else if(m==WM_LBUTTONDOWN){
            if(!inside){close_view_popup();return 0;}
            if(x<VIEW_RAIL_WIDTH){
                int thumb_center=view_popup_y_from_position(view_pos);
                view_drag_offset=(x>=VIEW_THUMB_X&&x<VIEW_THUMB_X+VIEW_THUMB_WIDTH&&y>=thumb_center-5&&y<=thumb_center+5)?y-thumb_center:0;
                view_pressed=-1;view_dragging=1;view_set_hot(-1);
                view_apply_slider(view_popup_position_from_y(y-view_drag_offset),0);
            }else {view_pressed=row;view_set_hot(row);}
        }else if(m==WM_LBUTTONUP){
            if(view_dragging){view_dragging=0;view_apply_slider(view_popup_position_from_y(y-view_drag_offset),1);}
            else if(row>=0&&row==view_pressed)view_commit_row((unsigned)row);
            view_pressed=-1;
        }else if(m==WM_RBUTTONDOWN){close_view_popup();}
        return 0;
    }
    if(m==WM_MOUSEWHEEL&&view_popup==h){
        int pos=view_pos-((short)((w>>16)&0xffffu)>0?VIEW_SLIDER_STEP:-VIEW_SLIDER_STEP);
        if(pos<0)pos=0;if(pos>VIEW_SLIDER_MAX)pos=VIEW_SLIDER_MAX;
        view_set_hot(-1);view_apply_slider(pos,1);return 0;
    }
    if(m==WM_NCDESTROY&&view_popup==h){view_popup=NULL;view_popup_slot=-1;view_dragging=0;view_pressed=-1;view_hot=-1;}
    return DefWindowProcW(h,m,w,l);
}
static BOOL register_view_popup(void){
    WNDCLASSEXW wc={0};wc.cbSize=sizeof(wc);wc.style=0x00020000u; /* CS_DROPSHADOW */
    wc.lpfnWndProc=view_popup_proc;wc.hInstance=instance;wc.hCursor=LoadCursorW(NULL,(LPCWSTR)(UINT_PTR)32512);wc.hbrBackground=(HBRUSH)(UINT_PTR)16;wc.lpszClassName=view_popup_class;
    return RegisterClassExW(&wc)!=0;
}
static void show_view_popup(int slot){
    if(!visible(slot)||closing||tabs[slot].busy)return;
    if(view_popup&&view_popup_slot==slot){close_view_popup_focus();return;}
    UINT mode;int size;if(!read_pane_view(slot,&mode,&size))return;
    close_view_popup();
    RECT anchor;if(!GetWindowRect(tabs[slot].view_button,&anchor))return;
    DWORD style=WS_POPUP|WS_BORDER,exstyle=WS_EX_TOOLWINDOW|WS_EX_TOPMOST;
    RECT frame={0,0,VIEW_POPUP_WIDTH,VIEW_POPUP_HEIGHT};AdjustWindowRectEx(&frame,style,0,exstyle);
    int width=frame.right-frame.left,height=frame.bottom-frame.top,x=anchor.right-width,y=anchor.bottom;
    VIEW_MONITORINFO monitor={0};monitor.cbSize=sizeof(monitor);
    HANDLE m=MonitorFromRect(&anchor,MONITOR_DEFAULTTONEAREST);
    if(m&&GetMonitorInfoW(m,&monitor)){
        if(x+width>monitor.rcWork.right)x=monitor.rcWork.right-width;if(x<monitor.rcWork.left)x=monitor.rcWork.left;
        if(y+height>monitor.rcWork.bottom)y=anchor.top-height;if(y<monitor.rcWork.top)y=monitor.rcWork.top;
    }
    view_popup_slot=slot;view_popup_building=1;view_pos=view_slider_position(mode,size);
    view_applied_mode=mode;view_applied_size=size;
    HWND h=CreateWindowExW(exstyle,view_popup_class,tip_view,style,x,y,width,height,mainwin,NULL,instance,NULL);
    view_popup=h;
    if(!h){view_popup_slot=-1;view_popup_building=0;return;}
    ShowWindow(h,SW_SHOW);
    if(view_popup==h)SetForegroundWindow(h);
    if(view_popup==h)SetFocus(h);
    if(view_popup==h)SetCapture(h);
    view_popup_building=0;
}
static BOOL view_popup_key(MSG *msg){
    if(!view_popup||(msg->message!=WM_KEYDOWN&&msg->message!=WM_SYSKEYDOWN)||GetFocus()!=view_popup)return 0;
    if(msg->wParam==VK_ESCAPE){close_view_popup_focus();return 1;}
    if(msg->wParam==VK_RETURN||msg->wParam==VIEW_VK_SPACE){if(view_hot>=0)view_commit_row((unsigned)view_hot);else close_view_popup_focus();return 1;}
    if(msg->wParam==VIEW_VK_HOME){view_set_hot(0);return 1;}
    if(msg->wParam==VIEW_VK_END){view_set_hot(VIEW_COUNT-1);return 1;}
    if(msg->wParam==VK_UP||msg->wParam==VIEW_VK_DOWN||msg->wParam==VK_TAB){
        int i=view_hot>=0?view_hot:(view_pos+VIEW_SLIDER_STEP/2)/VIEW_SLIDER_STEP;
        int step=(msg->wParam==VK_UP||(msg->wParam==VK_TAB&&GetKeyState(VK_SHIFT)<0))?-1:1;
        view_set_hot((i+(int)VIEW_COUNT+step)%(int)VIEW_COUNT);return 1;
    }
    if(msg->wParam==VK_LEFT||msg->wParam==VK_RIGHT){
        int pos=view_pos+(msg->wParam==VK_LEFT?-1:1);
        if(view_pos>=3*VIEW_SLIDER_STEP)pos=view_pos+(msg->wParam==VK_LEFT?-VIEW_SLIDER_STEP:VIEW_SLIDER_STEP);
        if(pos<0)pos=0;if(pos>VIEW_SLIDER_MAX)pos=VIEW_SLIDER_MAX;
        view_set_hot(-1);view_apply_slider(pos,1);return 1;
    }
    return 0;
}
