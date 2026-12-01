/* Retarget queued wheel input inside this application's window tree only.
   Keep the original delta, modifiers and signed screen coordinates; do not
   activate the destination or inject mouse events into another application. */
#define HOVER_WM_MOUSEWHEEL 0x020au
#define HOVER_WM_MOUSEHWHEEL 0x020eu
DLL HWND WINAPI WindowFromPoint(POINT);
static BOOL wheel_window_inside(HWND h){return h&&(h==mainwin||IsChild(mainwin,h));}
static BOOL retarget_hover_wheel(MSG *msg){
    if((msg->message!=HOVER_WM_MOUSEWHEEL&&msg->message!=HOVER_WM_MOUSEHWHEEL)||!scroll_under_cursor||closing||mutating||navigation_depth||menu_loop||menu_preparing||menu_command_running||view_popup||GetCapture()||!wheel_window_inside(msg->hwnd))return 0;
    HWND target=WindowFromPoint(point_from_lparam(msg->lParam));
    if(!wheel_window_inside(target)||!IsWindowVisible(target)||!IsWindowEnabled(target))return 0;
    if(target==tree_top_scroll&&tree_host)target=tree_host;
    int slot=pane_for_window(target);
    if(slot>=0&&(target==tabs[slot].host)){
        HWND view=pane_view_window(slot);if(view)target=view;
    }
    if(!wheel_window_inside(target)||!IsWindowVisible(target)||!IsWindowEnabled(target)||target==msg->hwnd)return 0;
    msg->hwnd=target;return 1;
}
