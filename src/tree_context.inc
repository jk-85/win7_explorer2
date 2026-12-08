/* Native folder context menu for reachable Favorites, with a guarded
   shortcut-only Delete command. Unavailable targets retain Delete. */
#include "favorite_context_policy.h"
#define FAVORITE_REMOVE_COMMAND 0x7101u
static void forget_removed_favorite(const FavoriteSource *source){
    FavoriteViewport v=capture_favorite_viewport();BOOL old_sync=tree_syncing;tree_syncing=1;navigation_depth++;
    LPCWSTR key=favorite_order_identity(source);
    for(HANDLE h=tree_next(favorites_root,TVGN_CHILD);h;h=tree_next(h,TVGN_NEXT)){
        NavNode *n=tree_node(h);LPCWSTR other=n?favorite_order_identity(&n->source):NULL;
        if(!key||!other||lstrcmpiW(key,other))continue;
        if(v.top==h){v.top=tree_next(h,6u);if(!v.top)v.top=tree_next(h,7u);}
        if(v.caret==h)v.caret=NULL;
        SendMessageW(tree_host,TVM_DELETEITEM,0,(LPARAM)h);break;
    }
    FAV_TVITEMW item={0};item.hItem=favorites_root;item.mask=TVIF_CHILDREN;item.cChildren=tree_next(favorites_root,TVGN_CHILD)?1:0;
    SendMessageW(tree_host,TVM_SETITEMW,0,(LPARAM)&item);
    if(favorites_manual_order)save_favorite_order();
    /* A snapshot started before Delete must never resurrect the row. */
    if(favorites_job){async_cancel(favorites_job);favorites_job=NULL;}
    tree_viewport_hold=1;restore_favorite_viewport(v);navigation_depth--;tree_syncing=old_sync;sync_tree_scroll();
}
#include "favorite_remove.inc"
static ContextMenuEx *tree_menu_ex;
static int tree_menu_exversion;
static ContextMenu *favorite_menu_native;
static UINT favorite_menu_limit;
static void favorite_native_verb(ContextMenu *cm,UINT id,WCHAR *verb){
    verb[0]=0;if(!cm||!id||id>favorite_menu_limit)return;
    HRESULT hr=cm->v->GetCommandString(cm,id-1,4u,NULL,(char*)verb,128);verb[127]=0;
    if(hr==S_OK&&verb[0])return;
    char ansi[128]={0};verb[0]=0;
    hr=cm->v->GetCommandString(cm,id-1,0u,NULL,ansi,sizeof(ansi));ansi[127]=0;
    if(hr==S_OK)for(int i=0;i<128;i++){verb[i]=(WCHAR)(unsigned char)ansi[i];if(!ansi[i])break;}
}
static int favorite_menu_item_action(ContextMenu *cm,UINT id,LPCWSTR label){
    WCHAR verb[128]={0};favorite_native_verb(cm,id,verb);
    return favorite_context_action(verb,label);
}
/* Preserve native menu structure and IDs except Delete. Unidentified leaf
   commands remain disabled; the dispatch guard also covers lazy submenus. */
static BOOL filter_favorite_menu(ContextMenu *cm,HMENU popup,int depth){
    BOOL replaced=0;if(depth>=12)return 0;
    for(int i=GetMenuItemCount(popup)-1;i>=0;i--){
        MENUITEMINFOW info;WCHAR label[256];if(!read_menu_item(popup,(UINT)i,&info,label,256))continue;
        if(info.hSubMenu){if(filter_favorite_menu(cm,info.hSubMenu,depth+1))replaced=1;continue;}
        if(info.wID==FAVORITE_REMOVE_COMMAND){replaced=1;continue;}
        if(info.fType&MF_SEPARATOR)continue;
        int action=favorite_menu_item_action(cm,info.wID,label);
        if(action==FAVORITE_MENU_REMOVE){
            MENUITEMINFOW safe={0};safe.cbSize=sizeof(safe);safe.fMask=MIIM_ID|MIIM_FTYPE|MIIM_STATE|MIIM_STRING;
            safe.wID=FAVORITE_REMOVE_COMMAND;safe.dwTypeData=(LPWSTR)ui_text(FAVORITE_DELETE_LABEL);
            if(InsertMenuItemW(popup,(UINT)i,1,&safe)){RemoveMenu(popup,(UINT)i+1,MF_BYPOSITION);replaced=1;continue;}
        }
        if(action!=FAVORITE_MENU_NATIVE){MENUITEMINFOW disabled={0};disabled.cbSize=sizeof(disabled);disabled.fMask=MIIM_STATE;disabled.fState=info.fState|MFS_DISABLED;SetMenuItemInfoW(popup,(UINT)i,1,&disabled);}
    }
    return replaced;
}
static BOOL forward_tree_menu_message(UINT m,WPARAM w,LPARAM l,LRESULT *result){
    HRESULT hr=E_FAIL;
    if(!tree_menu_ex){if(m==WM_INITMENUPOPUP&&favorite_menu_native)filter_favorite_menu(favorite_menu_native,(HMENU)w,0);return 0;}
    if(tree_menu_exversion==3)hr=tree_menu_ex->v->HandleMenuMsg2(tree_menu_ex,m,w,l,result);
    else if(tree_menu_exversion==2&&m!=WM_MENUCHAR)hr=tree_menu_ex->v->HandleMenuMsg(tree_menu_ex,m,w,l);
    if(m==WM_INITMENUPOPUP&&favorite_menu_native)filter_favorite_menu(favorite_menu_native,(HMENU)w,0);
    return hr==S_OK;
}
/* Right-click is selection, not navigation. Do this after the native
   mouse notification returns (it may use a temporary drop highlight), and
   before any context menu is built. Keep the real caret on the item even
   if the menu is dismissed or its target is offline. Validate the queued
   identity first so a replaced/deleted row cannot receive the wrong menu. */
static BOOL select_tree_context_item(HANDLE h,BOOL favorite,const FavoriteSource *source,PIDL pidl){
    NavNode *n=tree_node(h);if(!n)return 0;
    if(favorite){
        if(n->kind!=NODE_FAVORITE_LINK||n->source.kind!=source->kind||
           n->source.priority!=source->priority||lstrcmpiW(n->source.filename,source->filename))return 0;
    }else if(n->kind!=NODE_SHELL||!pidl||!n->pidl||!ILIsEqual(n->pidl,pidl))return 0;
    FavoriteViewport v=capture_favorite_viewport();BOOL old_sync=tree_syncing;tree_syncing=1;
    cancel_tree_navigation();tree_viewport_hold=1;keep_pending_favorite_refresh();
    SetFocus(tree_host);
    SendMessageW(tree_host,TVM_SELECTITEM,TVGN_DROPHILITE,0);
    v.caret=h;restore_favorite_viewport(v);
    BOOL selected=tree_next(NULL,TVGN_CARET)==h;
    /* Force the new selection to be painted before TrackPopupMenu enters
       its modal loop, including for a Favorite with no cached target. */
    InvalidateRect(tree_host,NULL,0);UpdateWindow(tree_host);
    tree_syncing=old_sync;sync_tree_scroll();return selected;
}
static void run_tree_context(void){
    BOOL favorite=tree_context_is_favorite;FavoriteSource source=tree_context_favorite;tree_context_is_favorite=0;
    HANDLE h=tree_context_node;tree_context_node=NULL;
    PIDL pidl=tree_context_pidl;tree_context_pidl=NULL;
    if(closing||mutating||navigation_depth||menu_loop||menu_preparing||menu_command_running||!valid(active)){if(pidl)CoTaskMemFree(pidl);return;}
    if(!select_tree_context_item(h,favorite,&source,pidl)){if(pidl)CoTaskMemFree(pidl);return;}
    if(!pidl){if(favorite)run_favorite_context(source,tree_context_point);return;}
    navigation_depth++;NavFolder *parent=NULL;PIDL relative=NULL;ContextMenu *cm=NULL;HMENU popup=NULL;BOOL removed=0,shown=0;
    HRESULT hr=E_FAIL;if(*(const unsigned short*)pidl)hr=SHBindToParent(pidl,&IID_NavFolder,(void**)&parent,&relative);
    if(!FAILED(hr)&&parent&&relative)hr=parent->v->GetUIObjectOf(parent,mainwin,1,&relative,&IID_IContextMenu,NULL,(void**)&cm);
    if(!cm&&!*(const unsigned short*)pidl){NavFolder *desktop=NULL;if(!FAILED(SHGetDesktopFolder(&desktop))&&desktop){desktop->v->CreateViewObject(desktop,mainwin,&IID_IContextMenu,(void**)&cm);desktop->v->Release(desktop);}}
    if(cm){popup=CreatePopupMenu();if(popup){hr=cm->v->QueryContextMenu(cm,popup,0,1,0x6fff,CMF_SYNCCASCADEMENU|(favorite?CMF_CANRENAME:0));
        if(!FAILED(hr)){
            UINT limit=(UINT)hr&0xffffu;
            if(favorite){
                favorite_menu_native=cm;favorite_menu_limit=limit;
                if(!filter_favorite_menu(cm,popup,0)){AppendMenuW(popup,MF_SEPARATOR,0,NULL);AppendMenuW(popup,MF_STRING,FAVORITE_REMOVE_COMMAND,ui_text(FAVORITE_DELETE_LABEL));}
            }
            if(!FAILED(cm->v->QueryInterface(cm,&IID_IContextMenu3,(void**)&tree_menu_ex))&&tree_menu_ex)tree_menu_exversion=3;
            else if(!FAILED(cm->v->QueryInterface(cm,&IID_IContextMenu2,(void**)&tree_menu_ex))&&tree_menu_ex)tree_menu_exversion=2;
            shown=1;UINT chosen=TrackPopupMenu(popup,TPM_RETURNCMD|TPM_RIGHTBUTTON|(favorite?0:TPM_NONOTIFY),tree_context_point.x,tree_context_point.y,0,mainwin,NULL);
            if(favorite&&chosen){
                /* Re-evaluate the command on invocation. Never forward a
                   native delete, even if a handler changes its menu. */
                HMENU p=NULL;UINT pos=0;MENUITEMINFOW info;WCHAR label[256]={0};
                if(find_menu_id(popup,chosen,&p,&pos,&info))read_menu_item(p,pos,&info,label,256);
                int action=chosen==FAVORITE_REMOVE_COMMAND?FAVORITE_MENU_REMOVE:favorite_menu_item_action(cm,chosen,label);
                if(action==FAVORITE_MENU_REMOVE){menu_command_running=1;removed=remove_favorite(&source);menu_command_running=0;chosen=0;}
                else if(action!=FAVORITE_MENU_NATIVE)chosen=0;
            }
            if(chosen&&chosen<=limit){
                CMINVOKECOMMANDINFO ci={0};ci.cbSize=sizeof(ci);ci.hwnd=mainwin;ci.lpVerb=(const char*)(UINT_PTR)(chosen-1);ci.nShow=SW_SHOW;
                menu_command_running=1;cm->v->InvokeCommand(cm,&ci);menu_command_running=0;
            }
        }
    }}
    favorite_menu_native=NULL;favorite_menu_limit=0;
    if(popup)DestroyMenu(popup);if(tree_menu_ex)tree_menu_ex->v->base.Release((ContextMenu*)tree_menu_ex);tree_menu_ex=NULL;tree_menu_exversion=0;
    if(cm)cm->v->Release(cm);if(parent)parent->v->Release(parent);CoTaskMemFree(pidl);navigation_depth--;
    if(removed)finish_favorite_removal(&source);
    else if(favorite&&!shown)run_favorite_context(source,tree_context_point);
    else request_tree_sync();
}
/* Delete / Shift+Delete with focus on a Favorite use the same guarded
   source-identity operation. They cannot reach the file pane's command. */
static BOOL delete_selected_favorite(void){
    NavNode *n=tree_node(tree_next(NULL,TVGN_CARET));if(!n||n->kind!=NODE_FAVORITE_LINK)return 0;
    if(closing||mutating||navigation_depth||menu_loop||menu_preparing||menu_command_running)return 1;
    FavoriteSource source=n->source;navigation_depth++;menu_command_running=1;
    BOOL removed=remove_favorite(&source);menu_command_running=0;navigation_depth--;
    if(removed)finish_favorite_removal(&source);return 1;
}
