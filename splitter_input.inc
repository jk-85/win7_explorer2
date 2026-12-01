static void stop_split_drag(void){
    HWND h=dragged_splitter;split_dragging=0;dragged_splitter=NULL;
    split_last_click=NULL;split_click_candidate=0;split_double_pending=0;
    if(h&&GetCapture()==h)ReleaseCapture();
}

/* Keep the actual splitter child windows at 1px. The adjacent 5px on
   either side belong to the resize mouse zone, not to the visual layout.
   Routing queued input also catches Shell controls and nonclient scrollbars
   without subclassing the dynamically recreated ExplorerBrowser children. */
static HWND splitter_at_point(HWND target,POINT pt){
    if(!splitter_available()||view_popup||!target||
       (target!=mainwin&&!IsChild(mainwin,target)))return NULL;
    HWND dividers[]={tree_splitter,splitter};
    for(int i=0;i<2;i++){
        RECT r;HWND h=dividers[i];
        if(h&&IsWindowVisible(h)&&GetWindowRect(h,&r)&&
           splitter_hit_rect(pt.x,pt.y,r.left,r.top,r.right,r.bottom))return h;
    }
    return NULL;
}
static BOOL route_splitter_mouse(const MSG *msg){
    UINT m=msg->message;
    BOOL down=m==WM_LBUTTONDOWN||m==WM_LBUTTONDBLCLK||m==WM_NCLBUTTONDOWN||m==WM_NCLBUTTONDBLCLK;
    BOOL move=m==WM_MOUSEMOVE||m==WM_NCMOUSEMOVE;
    /* Never take over an existing selection, OLE drag, scrollbar drag,
       view-menu slider, or any other control's mouse capture. */
    if(!down&&!move){
        if(m==WM_RBUTTONDOWN||m==WM_RBUTTONDBLCLK||m==WM_MBUTTONDOWN||m==WM_MBUTTONDBLCLK||m==WM_XBUTTONDOWN||m==WM_XBUTTONDBLCLK||
           m==WM_NCRBUTTONDOWN||m==WM_NCRBUTTONDBLCLK||m==WM_NCMBUTTONDOWN||m==WM_NCMBUTTONDBLCLK||m==WM_NCXBUTTONDOWN||m==WM_NCXBUTTONDBLCLK||m==WM_KEYDOWN||m==WM_SYSKEYDOWN)split_last_click=NULL;
        return 0;
    }
    if(GetCapture()){if(down)split_last_click=NULL;return 0;}
    HWND h=splitter_at_point(msg->hwnd,msg->pt);
    if(!h){if(down)split_last_click=NULL;return 0;}
    SetCursor(split_resize_cursor);
    if(move)return 1;
    POINT pt=msg->pt;if(!ScreenToClient(h,&pt))return 0;
    /* Preserve signed coordinates: grabbing 5px to the left means -5.
       Normalize native double clicks as well, so a pair spanning different
       underlying controls still resets the same divider. */
    LPARAM l=(LPARAM)((unsigned short)pt.x|((UINT)(unsigned short)pt.y<<16));
    SendMessageW(h,WM_LBUTTONDOWN,1,l);
    return 1;
}
static void drag_splitter_to(HWND h,LPARAM l){
    if(!split_dragging||GetCapture()!=h||!splitter_available())return;
    POINT pt=point_from_lparam(l);RECT r;
    /* Convert from the moving splitter to stable coordinates. Keep the
       signed grab offset, so a click beside the line never makes it jump. */
    if(!ClientToScreen(h,&pt))return;
    if(pt.x!=split_press_pt.x||!splitter_click_near(pt.x,pt.y,split_press_pt.x,split_press_pt.y,GetSystemMetrics(SM_CXDOUBLECLK),GetSystemMetrics(SM_CYDOUBLECLK))){
        split_click_candidate=0;split_double_pending=0;
    }
    if(!ScreenToClient(mainwin,&pt)||!GetClientRect(mainwin,&r))return;
    SplitGeometry g=split_geometry(r.right,split_ratio,tree_width);
    int x=pt.x-split_drag_offset;
    if(h==tree_splitter){if(x!=g.tree_split_x)resize_tree_splitter(x-INNER_MARGIN);}
    else if(x!=g.split_x)resize_splitter(split_ratio_from_x(g,x));
}
static LRESULT WINAPI splitter_proc(HWND h,UINT m,WPARAM w,LPARAM l){
    switch(m){
    case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:
        if(splitter_available()){
            POINT pt=point_from_lparam(l);if(!ClientToScreen(h,&pt))return 0;
            DWORD now=(DWORD)GetMessageTime();
            split_double_pending=split_last_click==h&&splitter_double_click(now,split_last_time,GetDoubleClickTime(),pt.x,pt.y,split_last_pt.x,split_last_pt.y,GetSystemMetrics(SM_CXDOUBLECLK),GetSystemMetrics(SM_CYDOUBLECLK));
            split_last_click=NULL;split_press_pt=pt;split_press_time=now;split_click_candidate=1;
            split_drag_offset=(int)(short)(l&0xffff);SetCapture(h);
            split_dragging=GetCapture()==h;dragged_splitter=split_dragging?h:NULL;
            if(!split_dragging){split_click_candidate=0;split_double_pending=0;}
            SetCursor(split_resize_cursor);
        }return 0;
    case WM_MOUSEMOVE:
        if(split_dragging&&GetCapture()==h)SetCursor(split_resize_cursor);
        drag_splitter_to(h,l);return 0;
    case WM_LBUTTONUP:{
        BOOL owned=split_dragging&&GetCapture()==h&&dragged_splitter==h;
        drag_splitter_to(h,l);
        BOOL clicked=owned&&split_click_candidate&&splitter_available(),reset=clicked&&split_double_pending;
        stop_split_drag();
        if(reset){if(h==tree_splitter)resize_tree_splitter(TREE_DEFAULT_WIDTH);else resize_splitter(SPLITTER_CENTER);}
        else if(clicked){split_last_click=h;split_last_pt=split_press_pt;split_last_time=split_press_time;}
        return 0;}
    case WM_CANCELMODE:stop_split_drag();return 0;
    case WM_CAPTURECHANGED:if(dragged_splitter==h){split_dragging=0;dragged_splitter=NULL;split_last_click=NULL;split_click_candidate=0;split_double_pending=0;}return 0;
    case WM_NCDESTROY:stop_split_drag();break;
    }
    return DefWindowProcW(h,m,w,l);
}
static BOOL splitter_set_cursor(HWND target){
    HWND capture=GetCapture();POINT pt;
    if((split_dragging&&capture&&capture==dragged_splitter)||
       (!capture&&GetCursorPos(&pt)&&splitter_at_point(target,pt))){SetCursor(split_resize_cursor);return 1;}
    return 0;
}
