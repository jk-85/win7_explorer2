/* Shared local drag geometry; the full width of a visible Favorites row is a target. */
static HANDLE favorite_hover_row(POINT local,BOOL *after){
    RECT r;*after=0;
    if(favorite_row_rect(favorites_root,&r)&&local.y>=r.top&&local.y<r.bottom)return favorites_root;
    if(!tree_expanded(favorites_root))return NULL;
    for(HANDLE h=tree_next(favorites_root,TVGN_CHILD);h;h=tree_next(h,TVGN_NEXT)){
        if(favorite_row_rect(h,&r)&&local.y>=r.top&&local.y<r.bottom){*after=local.y>=r.top+(r.bottom-r.top)/2;return h;}
    }
    return NULL;
}
