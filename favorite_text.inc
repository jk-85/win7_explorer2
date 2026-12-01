static LPCWSTR tree_display_label(int kind,int priority,LPCWSTR label){
    if(kind==NODE_FAVORITES||(kind==NODE_FAVORITE_LINK&&priority>=0&&priority<=1))return ui_text(label);
    return label;
}
static void localize_favorite_node(HANDLE h){
    NavNode *n=tree_node(h);if(!n)return;
    FAV_TVITEMW item={0};item.hItem=h;item.mask=TVIF_TEXT;
    item.pszText=(LPWSTR)tree_display_label(n->kind,n->source.priority,n->label);
    SendMessageW(tree_host,TVM_SETITEMW,0,(LPARAM)&item);
}
