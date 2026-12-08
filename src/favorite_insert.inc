/* Exact insertion gap, stable handles and viewport. No Shell calls here. */
#define TVGN_FIRSTVISIBLE 5u
#define NAV_WM_SETREDRAW 0x000bu
static HANDLE favorite_gap_after(HANDLE target,BOOL after){
    if(target==favorites_root)return TVI_FIRST;
    HANDLE previous=TVI_FIRST;
    for(HANDLE h=tree_next(favorites_root,TVGN_CHILD);h;h=tree_next(h,TVGN_NEXT)){
        if(h==target)return after?h:previous;
        previous=h;
    }
    return TVI_LAST;
}
typedef struct {HANDLE top,caret;int horizontal;BOOL have_horizontal;} FavoriteViewport;
static FavoriteViewport capture_favorite_viewport(void){
    NAV_SCROLLINFO scroll={sizeof(scroll),NAV_SIF_CURRENT,0,0,0,0,0};
    FavoriteViewport v={tree_next(NULL,TVGN_FIRSTVISIBLE),tree_next(NULL,TVGN_CARET),0,0};
    v.have_horizontal=GetScrollInfo(tree_host,NAV_SB_HORZ,&scroll);v.horizontal=scroll.nPos;return v;
}
static void restore_favorite_viewport(FavoriteViewport v){
    BOOL old_sync=tree_syncing;tree_syncing=1;
    if(v.caret&&tree_node(v.caret)&&tree_next(NULL,TVGN_CARET)!=v.caret)SendMessageW(tree_host,TVM_SELECTITEM,TVGN_CARET,(LPARAM)v.caret);
    if(v.top&&tree_node(v.top)&&tree_next(NULL,TVGN_FIRSTVISIBLE)!=v.top)SendMessageW(tree_host,TVM_SELECTITEM,TVGN_FIRSTVISIBLE,(LPARAM)v.top);
    NAV_SCROLLINFO scroll={sizeof(scroll),NAV_SIF_CURRENT,0,0,0,0,0};
    if(v.have_horizontal&&GetScrollInfo(tree_host,NAV_SB_HORZ,&scroll)&&scroll.nPos!=v.horizontal)scroll_tree_to(v.horizontal);
    tree_syncing=old_sync;
}
static DWORD insert_dropped_favorites(FavoriteEntry *entries,HANDLE target,BOOL after){
    FavoriteViewport v=capture_favorite_viewport();HANDLE preceding=favorite_gap_after(target,after);
    DWORD count=0;BOOL old_sync=tree_syncing;tree_syncing=1;
    SendMessageW(tree_host,NAV_WM_SETREDRAW,0,0);
    while(entries){
        FavoriteEntry *e=entries;entries=e->next;
        PIDL p=e->pidl;e->pidl=NULL;
        HANDLE h=insert_node(favorites_root,preceding,p,NULL,e->label,NODE_FAVORITE_LINK,0);
        NavNode *n=tree_node(h);if(n){n->source=e->source;localize_favorite_node(h);preceding=h;count++;}
        free_favorite_entry(e);
    }
    if(count){
        FAV_TVITEMW item={0};item.hItem=favorites_root;item.mask=TVIF_CHILDREN;item.cChildren=1;
        SendMessageW(tree_host,TVM_SETITEMW,0,(LPARAM)&item);
        favorites_manual_order=1;save_favorite_order();
    }
    SendMessageW(tree_host,NAV_WM_SETREDRAW,1,0);
    restore_favorite_viewport(v);tree_syncing=old_sync;
    InvalidateRect(tree_host,NULL,1);sync_tree_scroll();return count;
}
