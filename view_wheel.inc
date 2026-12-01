/* Ctrl+wheel uses the same eight presets and the same view setter as the
   toolbar selector. Intercept before native dispatch to avoid double zoom.
   One full notch = one adjacent preset. Do not skip a mode just because a
   native view reports its previous state while rebuilding its child window. */
#define VIEW_WHEEL_CONTROL 0x0008u /* MK_CONTROL */
#define VIEW_WHEEL_DELTA 120
#define VIEW_WHEEL_SETTLE_MS 750u
#define VIEW_WHEEL_QUEUE_LIMIT 32
static int view_wheel_slot=-1,view_wheel_remainder;
static HWND view_wheel_host;
static DWORD view_wheel_epoch,view_wheel_time;
typedef struct {
    HWND host;
    DWORD epoch,started;
    int remaining,pending; /* pending is one plus the requested preset index */
    BOOL retried;
} ViewWheelQueue;
static ViewWheelQueue view_wheel_queues[MAX_PANES];
static BOOL view_wheel_processing;
static void reset_view_wheel(void){view_wheel_slot=-1;view_wheel_host=NULL;view_wheel_remainder=0;}
static void cancel_view_wheel_steps(int slot){
    if(slot>=0&&slot<MAX_PANES)view_wheel_queues[slot]=(ViewWheelQueue){0};
    if(view_wheel_slot==slot)reset_view_wheel();
}
static BOOL view_wheel_ready(int slot){
    return visible(slot)&&tabs[slot].host&&tabs[slot].browser&&!tabs[slot].archive&&!tabs[slot].busy;
}
static BOOL view_wheel_blocked(void){
    return closing||mutating||navigation_depth||menu_loop||menu_preparing||menu_command_running||view_popup||GetCapture();
}
static void process_view_wheel(int slot){
    ViewWheelQueue *q=&view_wheel_queues[slot];
    if(!q->pending&&!q->remaining)return;
    if(!view_wheel_ready(slot)||q->host!=tabs[slot].host||q->epoch!=tabs[slot].type_epoch){cancel_view_wheel_steps(slot);return;}
    if(view_wheel_processing||view_wheel_blocked())return;
    view_wheel_processing=1;
    /* Synchronous views can consume all queued notches immediately. For a
       delayed transition, the UI timer will resume this same queue. */
    for(int n=0;n<=VIEW_WHEEL_QUEUE_LIMIT;n++){
        UINT mode;int size;
        if(!view_wheel_ready(slot)||q->host!=tabs[slot].host||q->epoch!=tabs[slot].type_epoch){cancel_view_wheel_steps(slot);break;}
        if(view_wheel_blocked())break;
        BOOL known=read_pane_view(slot,&mode,&size);
        int current=known?(int)view_index(mode,size):-1;
        if(q->pending){
            int expected=q->pending-1;
            if(current==expected){
                q->pending=0;q->retried=0;
                update_view_button(slot);
                remember_ordinary_view(&tabs[slot]);
            }else{
                if((DWORD)(GetTickCount()-q->started)<VIEW_WHEEL_SETTLE_MS)break;
                if(!q->retried){
                    q->retried=1;q->started=GetTickCount();
                    if(apply_pane_view(slot,view_modes[expected],view_sizes[expected],0,1))continue;
                }
                /* A genuinely unsupported view must not cause an invisible
                   jump over a requested preset. Leave the last actual mode. */
                set_status(slot,L"Diese Ansicht ist hier nicht verfügbar.");
                cancel_view_wheel_steps(slot);break;
            }
        }
        if(!q->remaining){q->host=NULL;break;}
        if(!known){cancel_view_wheel_steps(slot);break;}
        int direction=q->remaining>0?1:-1;
        int next=current+direction;
        if(next<0||next>=(int)VIEW_COUNT){q->remaining=0;q->host=NULL;break;}
        q->remaining-=direction;q->pending=next+1;q->started=GetTickCount();q->retried=0;
        if(!set_pane_view(slot,view_modes[next],view_sizes[next],0)){
            q->retried=1;q->started=GetTickCount();
            if(!apply_pane_view(slot,view_modes[next],view_sizes[next],0,1)){
                set_status(slot,L"Diese Ansicht ist hier nicht verfügbar.");cancel_view_wheel_steps(slot);break;
            }
        }
    }
    view_wheel_processing=0;
}
static void poll_view_wheel(void){
    if(view_wheel_processing)return;
    for(int slot=0;slot<MAX_PANES;slot++)if(view_wheel_queues[slot].pending||view_wheel_queues[slot].remaining)process_view_wheel(slot);
}
static BOOL handle_view_wheel(const MSG *msg){
    if((msg->message==0x0101u||msg->message==0x0105u)&&msg->wParam==VK_CONTROL)reset_view_wheel(); /* WM_KEYUP/WM_SYSKEYUP */
    if(msg->message!=HOVER_WM_MOUSEWHEEL)return 0;
    if(!(msg->wParam&VIEW_WHEEL_CONTROL)||view_wheel_blocked()||!wheel_window_inside(msg->hwnd)){
        reset_view_wheel();return 0;
    }
    /* Match the existing scroll-under-cursor preference, without taking
       keyboard focus or selecting the pane. Win7 sends wheel input to focus. */
    HWND target=scroll_under_cursor?WindowFromPoint(point_from_lparam(msg->lParam)):msg->hwnd;
    if(!wheel_window_inside(target)||!IsWindowVisible(target)||!IsWindowEnabled(target)){reset_view_wheel();return 0;}
    int slot=pane_for_window(target);
    if(!view_wheel_ready(slot)){reset_view_wheel();return 0;}
    Pane *t=&tabs[slot];
    if(target!=t->host&&!IsChild(t->host,target)){reset_view_wheel();return 0;}
    if(slot!=view_wheel_slot||t->host!=view_wheel_host||t->type_epoch!=view_wheel_epoch||(DWORD)(msg->time-view_wheel_time)>1000u){
        reset_view_wheel();view_wheel_slot=slot;view_wheel_host=t->host;view_wheel_epoch=t->type_epoch;
    }
    view_wheel_time=msg->time;
    view_wheel_remainder+=(short)((msg->wParam>>16)&0xffffu);
    int steps=view_wheel_remainder/VIEW_WHEEL_DELTA;
    view_wheel_remainder%=VIEW_WHEEL_DELTA;
    if(steps){
        ViewWheelQueue *q=&view_wheel_queues[slot];
        if(q->host!=t->host||q->epoch!=t->type_epoch){*q=(ViewWheelQueue){.host=t->host,.epoch=t->type_epoch};}
        q->remaining-=steps;
        if(q->remaining>VIEW_WHEEL_QUEUE_LIMIT)q->remaining=VIEW_WHEEL_QUEUE_LIMIT;
        if(q->remaining< -VIEW_WHEEL_QUEUE_LIMIT)q->remaining=-VIEW_WHEEL_QUEUE_LIMIT;
        process_view_wheel(slot);
    }
    return 1;
}
