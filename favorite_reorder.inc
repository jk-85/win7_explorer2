/* Local TreeView drags: reorder existing Favorites, or create a shortcut
   to an ordinary tree folder. No original folder is ever moved. */
#include "favorite_move_policy.h"
#define TVM_GETITEMRECT 0x1104u
#define TVM_SETINSERTMARK 0x111au
#define TVGN_DROPHILITE 8u
#define TVN_BEGINDRAGW ((UINT)-456)
#define TIMER_FAVORITE_DRAG 0xe216u
static HANDLE favorite_drag_source,favorite_drag_target;
static BOOL favorite_drag_after,favorites_manual_order;
static BOOL favorite_refresh_deferred;
static void request_favorite_refresh(void);
static BOOL add_tree_folder_favorite(HANDLE source,HANDLE target,BOOL after);
/* When a user has set an order, extract the new entries in the old tree's
   order; newly added favorites append in their normal default order. */
static void retain_favorite_order(void){
    if(!favorites_manual_order||!favorites_root)return;
    FavoriteEntry *ordered=NULL,**tail=&ordered;
    for(HANDLE h=tree_next(favorites_root,TVGN_CHILD);h;h=tree_next(h,TVGN_NEXT)){
        NavNode *old=tree_node(h);if(!old)continue;
        FavoriteEntry **match=&favorite_entries;
        while(*match){
            FavoriteEntry *entry=*match;
            if(old->pidl&&entry->pidl&&ILIsEqual(old->pidl,entry->pidl))break;
            /* Kürzlich and Desktop may switch between a synthetic item and
               a real .lnk file. Retain the same position in that case. */
            if(entry->priority<=2&&!lstrcmpiW(old->label,entry->label))break;
            match=&entry->next;
        }
        if(*match){FavoriteEntry *entry=*match;*match=entry->next;entry->next=NULL;*tail=entry;tail=&entry->next;}
    }
    *tail=favorite_entries;favorite_entries=ordered;
}
static int WINAPI compare_favorite_rank(LPARAM a,LPARAM b,LPARAM arg){
    (void)arg;const NavNode *x=(const NavNode*)a,*y=(const NavNode*)b;
    return (x->favorite_rank>y->favorite_rank)-(x->favorite_rank<y->favorite_rank);
}
static void commit_favorite_move(HANDLE source,HANDLE target,BOOL after){
    NavNode *from_node=tree_node(source),*to_node=tree_node(target);
    if(!from_node||!to_node||from_node->kind!=NODE_FAVORITE_LINK||to_node->kind!=NODE_FAVORITE_LINK)return;
    int count=0,from=-1,gap=-1;
    for(HANDLE h=tree_next(favorites_root,TVGN_CHILD);h;h=tree_next(h,TVGN_NEXT)){
        NavNode *n=tree_node(h);if(!n)return;
        n->favorite_rank=count;
        if(h==source)from=count;
        if(h==target)gap=count+(after?1:0);
        count++;
    }
    int to=favorite_drop_rank(count,from,gap);if(to<0||to==from)return;
    for(HANDLE h=tree_next(favorites_root,TVGN_CHILD);h;h=tree_next(h,TVGN_NEXT)){
        NavNode *n=tree_node(h);if(n)n->favorite_rank=favorite_rank_after_move(n->favorite_rank,from,to);
    }
    NAV_SORT sort={favorites_root,compare_favorite_rank,0};
    if(SendMessageW(tree_host,TVM_SORTCHILDRENCB,0,(LPARAM)&sort)){favorites_manual_order=1;save_favorite_order();}
    sync_tree_scroll();
}
static BOOL favorite_row_rect(HANDLE item,RECT *out){
    /* TVM_GETITEMRECT expects the HTREEITEM in the first bytes of RECT. */
    union {RECT rect;HANDLE handle;} value={0};value.handle=item;
    if(!item||!SendMessageW(tree_host,TVM_GETITEMRECT,0,(LPARAM)&value))return 0;
    *out=value.rect;return 1;
}
#include "favorite_hit.inc"
static void favorite_drop_mark(HANDLE target,BOOL after){
    if(target==favorite_drag_target&&after==favorite_drag_after)return;
    favorite_drag_target=target;favorite_drag_after=after;
    SendMessageW(tree_host,TVM_SETINSERTMARK,after,(LPARAM)(target==favorites_root?NULL:target));
    SendMessageW(tree_host,TVM_SELECTITEM,TVGN_DROPHILITE,(LPARAM)(target==favorites_root?target:NULL));
}
static void update_favorite_drag(BOOL autoscroll){
    if(!favorite_drag_source||!tree_host)return;
    POINT pt;RECT client;
    if(!GetCursorPos(&pt)||!ScreenToClient(tree_host,&pt)||!GetClientRect(tree_host,&client)||
       pt.x<client.left||pt.x>=client.right||pt.y<client.top||pt.y>=client.bottom){
        favorite_drop_mark(NULL,0);SetCursor(LoadCursorW(NULL,(LPCWSTR)(UINT_PTR)32648));return; /* IDC_NO */
    }
    BOOL after=0;HANDLE target=favorite_hover_row(pt,&after);
    /* The star is a direct drop target; edge scrolling must not move it
       out from under the pointer. Gap drops keep their existing behavior. */
    if(autoscroll&&target!=favorites_root){
        if(pt.y<client.top+16)SendMessageW(tree_host,WM_VSCROLL,0,0);
        else if(pt.y>=client.bottom-16)SendMessageW(tree_host,WM_VSCROLL,1,0);
        target=favorite_hover_row(pt,&after);
    }
    favorite_drop_mark(target,after);
    SetCursor(LoadCursorW(NULL,(LPCWSTR)(UINT_PTR)(target?32512:32648)));
}
static void cancel_favorite_drag(void){
    if(!favorite_drag_source)return;
    favorite_drag_source=NULL;favorite_drop_mark(NULL,0);KillTimer(mainwin,TIMER_FAVORITE_DRAG);
    if(navigation_depth>0)navigation_depth--;
    if(GetCapture()==mainwin)ReleaseCapture();
    if(!closing){
        request_tree_sync();
        if(favorite_refresh_deferred){favorite_refresh_deferred=0;request_favorite_refresh();}
    }
}
static void finish_favorite_drag(void){
    if(!favorite_drag_source)return;
    update_favorite_drag(0);
    if(favorite_drag_target){
        NavNode *source=tree_node(favorite_drag_source);
        if(source&&source->kind==NODE_FAVORITE_LINK){
            HANDLE target=favorite_drag_target==favorites_root?tree_next(favorites_root,TVGN_CHILD):favorite_drag_target;
            if(target)commit_favorite_move(favorite_drag_source,target,favorite_drag_after);
        }else if(source&&source->kind==NODE_SHELL){
            HANDLE target=favorite_drag_target;BOOL after=favorite_drag_after;
            favorite_drop_mark(NULL,0);
            add_tree_folder_favorite(favorite_drag_source,target,after);
        }
    }
    cancel_favorite_drag();
}
static void begin_favorite_drag(HANDLE source){
    if(closing||mutating||navigation_depth||tree_syncing||menu_loop||menu_command_running||menu_preparing||favorite_drag_source)return;
    NavNode *n=tree_node(source);if(!n||(n->kind!=NODE_FAVORITE_LINK&&(n->kind!=NODE_SHELL||!n->pidl)))return;
    cancel_tree_navigation();favorite_drag_source=source;navigation_depth++;
    SetCapture(mainwin);
    if(GetCapture()!=mainwin){cancel_favorite_drag();return;}
    SetTimer(mainwin,TIMER_FAVORITE_DRAG,100,NULL);update_favorite_drag(0);
}
