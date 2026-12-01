/* Native, independent status parts aligned with the two current file panes. */
#include "status_count_policy.h"
#define SB_SETTEXTW 0x040bu
#define SB_SETPARTS 0x0404u
#define SB_SETTIPTEXTW 0x0411u
#define SBT_NOBORDERS 0x0100u
#define TIMER_UI_SYNC 0xe215u
static int displayed_counts[2]={-100,-100};
static void status_message(LPCWSTR text){
    if(!statusbar||closing)return;
    text=ui_text(text);
    SendMessageW(statusbar,SB_SETTEXTW,SBT_NOBORDERS,(LPARAM)text);
    SendMessageW(statusbar,SB_SETTIPTEXTW,0,(LPARAM)text);
}
static void set_count_part(int side,int number){
    if(!statusbar||closing||side<0||side>1||displayed_counts[side]==number)return;
    WCHAR text[32];format_item_count_lang(number,text,ui_english);
    SendMessageW(statusbar,SB_SETTEXTW,(WPARAM)(side+1)|SBT_NOBORDERS,(LPARAM)text);
    SendMessageW(statusbar,SB_SETTIPTEXTW,side+1,(LPARAM)text);
    displayed_counts[side]=number;
}
static void layout_status_parts(SplitGeometry g){
    if(!statusbar)return;
    if(!valid(active)){
        int edge=-1;SendMessageW(statusbar,SB_SETPARTS,1,(LPARAM)&edge);
        displayed_counts[0]=displayed_counts[1]=-100;
        return;
    }
    int edges[3]={g.pane_x-INNER_MARGIN,g.right_x-INNER_MARGIN,-1};
    SendMessageW(statusbar,SB_SETPARTS,3,(LPARAM)edges);
}
static int pane_item_count(int slot){
    if(!valid(slot))return COUNT_EMPTY_PART;
    Pane *t=&tabs[slot];if(t->busy)return COUNT_LOADING;
    if(archive_is_active(slot))return archive_count(slot);
    if(!t->browser)return COUNT_UNKNOWN;
    FolderView *f=NULL;int items=-1;
    if(FAILED(t->browser->v->GetCurrentView(t->browser,&IID_IFolderView,(void**)&f))||!f)return COUNT_UNKNOWN;
    HRESULT hr=f->v->ItemCount(f,SVGIO_ALLVIEW,&items);
    f->v->Release(f);
    return FAILED(hr)||items<0?COUNT_UNKNOWN:items;
}
static void update_item_counts(void){
    if(closing||mutating||navigation_depth||menu_loop||menu_preparing||menu_command_running||!status_visible||!valid(active))return;
    int root=root_of(active);navigation_depth++;
    int left=pane_item_count(root),right=pane_item_count(root+1);
    navigation_depth--;
    if(!closing&&root==root_of(active)&&valid(root)&&valid(root+1)){
        set_count_part(0,left);set_count_part(1,right);
    }
}
static void invalidate_item_counts(void){
    if(!valid(active))return;
    set_count_part(0,COUNT_LOADING);set_count_part(1,COUNT_LOADING);
}
