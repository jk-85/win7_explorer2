/* A drop creates shortcuts only. Merge the worker's Favorites snapshot into
   the live branch, leaving all existing tree handles and desktop descendants
   intact. Do not select the active folder or force it into the viewport. */
#define TVGN_FIRSTVISIBLE 5u
static void merge_added_favorites(FavoriteEntry *root){
    NavNode *parent=tree_node(favorites_root);
    if(!parent){free_favorite_entry(root);return;}
    HANDLE top=tree_next(NULL,TVGN_FIRSTVISIBLE);
    NAV_SCROLLINFO scroll={sizeof(scroll),NAV_SIF_CURRENT,0,0,0,0,0};
    BOOL have_scroll=GetScrollInfo(tree_host,NAV_SB_HORZ,&scroll);
    BOOL placeholder=!parent->pidl;
    if(placeholder&&root&&root->pidl){parent->pidl=root->pidl;root->pidl=NULL;}
    free_favorite_entry(root);
    FavoriteEntry *entry=favorite_entries;favorite_entries=NULL;
    BOOL inserted=0;
    while(entry){
        FavoriteEntry *next=entry->next;
        LPCWSTR key=favorite_order_identity(&entry->source);
        HANDLE match=NULL,after=TVI_FIRST;
        BOOL earlier=1;
        for(HANDLE h=tree_next(favorites_root,TVGN_CHILD);h;h=tree_next(h,TVGN_NEXT)){
            NavNode *n=tree_node(h);if(!n)continue;
            LPCWSTR old=favorite_order_identity(&n->source);
            if(key&&old&&!lstrcmpiW(key,old)){match=h;break;}
            if(favorites_manual_order)after=h;
            else if(earlier&&favorite_before_or_equal(n->source.priority,n->label,entry->source.priority,entry->label))after=h;
            else earlier=0;
        }
        if(match){
            NavNode *n=tree_node(match);
            /* A newly added real Desktop/Recent shortcut may replace its
               logical synthetic default. Preserve the row and its handle. */
            if(n&&n->source.kind==FAVORITE_SYNTHETIC&&entry->source.kind!=FAVORITE_SYNTHETIC&&entry->pidl){
                async_cancel(n->icon_job);n->icon_job=NULL;
                async_cancel(n->target_job);n->target_job=NULL;
                if(n->favorite_target)CoTaskMemFree(n->favorite_target);n->favorite_target=NULL;
                if(n->pidl)CoTaskMemFree(n->pidl);
                n->pidl=entry->pidl;entry->pidl=NULL;n->source=entry->source;
                lstrcpynW(n->label,entry->label,260);
                FAV_TVITEMW item={0};item.hItem=match;item.mask=TVIF_TEXT;item.pszText=(LPWSTR)tree_display_label(n->kind,n->source.priority,n->label);
                SendMessageW(tree_host,TVM_SETITEMW,0,(LPARAM)&item);
                queue_tree_icon(match,n,1);queue_favorite_target(match,n);
            }
        }else{
            PIDL p=entry->pidl;entry->pidl=NULL;
            HANDLE h=insert_node(favorites_root,after,p,NULL,entry->label,NODE_FAVORITE_LINK,0);
            NavNode *n=tree_node(h);if(n){n->source=entry->source;localize_favorite_node(h);inserted=1;}
        }
        free_favorite_entry(entry);entry=next;
    }
    FAV_TVITEMW item={0};item.hItem=favorites_root;item.mask=TVIF_CHILDREN;
    item.cChildren=tree_next(favorites_root,TVGN_CHILD)?1:0;
    SendMessageW(tree_host,TVM_SETITEMW,0,(LPARAM)&item);
    if(placeholder&&item.cChildren&&!tree_viewport_hold)SendMessageW(tree_host,TVM_EXPAND,TVE_EXPAND,(LPARAM)favorites_root);
    /* Restore the currently visible top row (captured at application time,
       not when the worker was started). New rows above it must not shift
       the viewport, and horizontal position is preserved where possible. */
    if(top&&tree_next(NULL,TVGN_FIRSTVISIBLE)!=top)SendMessageW(tree_host,TVM_SELECTITEM,TVGN_FIRSTVISIBLE,(LPARAM)top);
    if(have_scroll){
        NAV_SCROLLINFO current={sizeof(current),NAV_SIF_CURRENT,0,0,0,0,0};
        if(GetScrollInfo(tree_host,NAV_SB_HORZ,&current)&&current.nPos!=scroll.nPos)scroll_tree_to(scroll.nPos);
    }
    if(inserted&&favorites_manual_order&&!placeholder)save_favorite_order();
}
