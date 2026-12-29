/* Tree menus use Shell verbs, except for inline Rename and the guarded
   Delete command on a Favorite's shortcut. */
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
static ContextMenu *tree_menu_native;
static HMENU tree_menu_root;
static BOOL tree_menu_favorite,tree_menu_editable;
static UINT tree_menu_limit;
static DWORD tree_menu_actions;
static void tree_native_verb(ContextMenu *cm,UINT id,WCHAR *verb){
    verb[0]=0;if(!cm||!id||id>tree_menu_limit)return;
    HRESULT hr=cm->v->GetCommandString(cm,id-1,4u,NULL,(char*)verb,128);verb[127]=0;
    if(hr==S_OK&&verb[0])return;
    char ansi[128]={0};verb[0]=0;
    hr=cm->v->GetCommandString(cm,id-1,0u,NULL,ansi,sizeof(ansi));ansi[127]=0;
    if(hr==S_OK)for(int i=0;i<128;i++){verb[i]=(WCHAR)(unsigned char)ansi[i];if(!ansi[i])break;}
}
static int tree_menu_item_action(ContextMenu *cm,UINT id,LPCWSTR label,BOOL favorite){
    if(id==TREE_RENAME_COMMAND)return TREE_RENAME_COMMAND;
    if(favorite&&id==FAVORITE_REMOVE_COMMAND)return FAVORITE_MENU_REMOVE;
    WCHAR verb[128]={0};tree_native_verb(cm,id,verb);
    int action=favorite?favorite_context_action(verb,label):FAVORITE_MENU_NATIVE;
    if(action==FAVORITE_MENU_REMOVE)return action;
    if(!lstrcmpiW(verb,L"rename")||frame_label_eq(label,L"Umbenennen"))return TREE_RENAME_COMMAND;
    return action;
}
/* Own the complete Rename entry, including its command ID. Do not rely on
   changing the ID or state of an owner-drawn Shell item in place. */
static void prepare_tree_commands(ContextMenu *cm,HMENU popup,BOOL favorite,BOOL editable){
    UINT pos=0;BOOL found=0,ready=0;
    for(int i=GetMenuItemCount(popup)-1;i>=0;i--){
        MENUITEMINFOW info;WCHAR label[256];
        if(!read_menu_item(popup,(UINT)i,&info,label,256)||info.hSubMenu||(info.fType&MF_SEPARATOR))continue;
        if(info.wID==TREE_RENAME_COMMAND&&editable&&!ready&&!(info.fState&MFS_DISABLED)&&
           !info.fType&&!lstrcmpW(label,TREE_RENAME_LABEL)){ready=1;continue;}
        int action=tree_menu_item_action(cm,info.wID,label,favorite);
        if(action==FAVORITE_MENU_NATIVE&&(info.fState&MFS_DISABLED)){
            WCHAR verb[128];tree_native_verb(cm,info.wID,verb);
            BOOL remove=!favorite&&(!lstrcmpiW(verb,L"delete")||(!*verb&&frame_label_eq(label,L"Löschen")));
            BOOL properties=!lstrcmpiW(verb,L"properties")||(!*verb&&frame_label_eq(label,L"Eigenschaften"));
            if((remove&&(tree_menu_actions&SFGAO_CANDELETE))||(properties&&(tree_menu_actions&SFGAO_HASPROPSHEET))){
                info.fMask=MIIM_STATE;info.fState&=~MFS_DISABLED;
                SetMenuItemInfoW(popup,(UINT)i,1,&info);
            }
        }
        if(action!=TREE_RENAME_COMMAND)continue;
        if(RemoveMenu(popup,(UINT)i,MF_BYPOSITION)){pos=(UINT)i;found=1;}
    }
    if(!editable||ready)return;
    if(!found){
        if(find_menu_label(popup,L"Löschen",0,0,NULL,&pos,NULL))pos++;
        else pos=(UINT)GetMenuItemCount(popup);
    }
    MENUITEMINFOW entry={0};entry.cbSize=sizeof(entry);entry.fMask=MIIM_ID|MIIM_STRING|MIIM_FTYPE|MIIM_STATE;
    entry.wID=TREE_RENAME_COMMAND;entry.dwTypeData=(LPWSTR)TREE_RENAME_LABEL;
    if(!InsertMenuItemW(popup,pos,1,&entry))AppendMenuW(popup,MF_STRING,TREE_RENAME_COMMAND,TREE_RENAME_LABEL);
}
/* Preserve native menu structure and IDs except Delete and Rename. Unidentified leaf
   commands remain disabled; the dispatch guard also covers lazy submenus. */
static BOOL filter_favorite_menu(ContextMenu *cm,HMENU popup,int depth){
    BOOL replaced=0;if(depth>=12)return 0;
    for(int i=GetMenuItemCount(popup)-1;i>=0;i--){
        MENUITEMINFOW info;WCHAR label[256];if(!read_menu_item(popup,(UINT)i,&info,label,256))continue;
        if(info.hSubMenu){if(filter_favorite_menu(cm,info.hSubMenu,depth+1))replaced=1;continue;}
        if(info.wID==FAVORITE_REMOVE_COMMAND){replaced=1;continue;}
        if(info.fType&MF_SEPARATOR)continue;
        int action=tree_menu_item_action(cm,info.wID,label,1);
        if(action==TREE_RENAME_COMMAND)continue;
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
    if(tree_menu_ex&&tree_menu_exversion==3)hr=tree_menu_ex->v->HandleMenuMsg2(tree_menu_ex,m,w,l,result);
    else if(tree_menu_ex&&tree_menu_exversion==2&&m!=WM_MENUCHAR)hr=tree_menu_ex->v->HandleMenuMsg(tree_menu_ex,m,w,l);
    if(m==WM_INITMENUPOPUP&&tree_menu_native){
        if(tree_menu_favorite)filter_favorite_menu(tree_menu_native,(HMENU)w,0);
        /* Shell handlers can rebuild or disable entries when the popup opens.
           Apply the same eligibility as F2 after the handler has finished. */
        if((HMENU)w==tree_menu_root)
            prepare_tree_commands(tree_menu_native,tree_menu_root,tree_menu_favorite,tree_menu_editable);
    }
    return hr==S_OK;
}
/* Files enumerated under the virtual Desktop can have a one-part PIDL.
   Give filesystem verbs their real parent, keeping namespace items intact. */
static PIDL tree_desktop_file(HANDLE h,PIDL pidl){
    if(!pidl||tree_next(h,TVGN_PARENT)!=desktop_root)return NULL;
    LPWSTR path=NULL;PIDL file=NULL;
    if(!FAILED(SHGetNameFromIDList(pidl,SIGDN_DESKTOPABSOLUTEPARSING,&path))&&archive_absolute_path(path))
        SHParseDisplayName(path,NULL,&file,0,NULL);
    if(path)CoTaskMemFree(path);
    return file;
}
/* Only leave an open folder or archive once its parent confirms removal. */
static void follow_tree_delete(PIDL deleted,PIDL parent){
    if(!valid(active))return;
    Pane *t=&tabs[active];PIDL current=t->archive?t->archive->file_pidl:t->location;
    if(!t->busy&&!t->pending_nav&&!t->pending_archive&&!t->search_result&&current&&ILIsEqual(deleted,current))
        queue_nav(active,NULL,parent,0,0,NULL,0,0);
}
static void refresh_tree_delete(HANDLE h){
    HANDLE parent=tree_next(h,TVGN_PARENT);NavNode *p=tree_node(parent);
    if(!p)return;
    async_cancel(p->load_job);p->load_job=NULL;
    if(queue_tree_request(parent,0,1))((TreeRequest*)p->load_job)->deleted_item=h;
}
/* Right-click is selection, not navigation. Do this after the native
   mouse notification returns (it may use a temporary drop highlight), and
   before any context menu is built. Keep the real caret on the item even
   if the menu is dismissed or its target is offline. Validate the queued
   identity first so a replaced/deleted row cannot receive the wrong menu. */
static BOOL tree_context_matches(HANDLE h,BOOL favorite,const FavoriteSource *source,PIDL pidl){
    NavNode *n=tree_node(h);if(!n)return 0;
    if(favorite){
        if(n->kind!=NODE_FAVORITE_LINK||n->source.kind!=source->kind||
           n->source.priority!=source->priority||lstrcmpiW(n->source.filename,source->filename))return 0;
    }else if((n->kind!=NODE_SHELL&&n->kind!=NODE_ARCHIVE)||!pidl||!n->pidl||!ILIsEqual(n->pidl,pidl))return 0;
    return 1;
}
static BOOL select_tree_context_item(HANDLE h,BOOL favorite,const FavoriteSource *source,PIDL pidl){
    if(!tree_context_matches(h,favorite,source,pidl))return 0;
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
    BOOL editable=can_rename_tree_node(tree_node(h)),rename=0;
    tree_menu_actions=tree_item_actions(tree_node(h));
    navigation_depth++;NavFolder *parent=NULL;PIDL relative=NULL;ContextMenu *cm=NULL;HMENU popup=NULL;BOOL removed=0,shown=0;
    PIDL physical=favorite?NULL:tree_desktop_file(h,pidl);
    HRESULT hr=E_FAIL;if(pidl&&*(const unsigned short*)pidl)hr=SHBindToParent(physical?physical:pidl,&IID_NavFolder,(void**)&parent,&relative);
    if(!FAILED(hr)&&parent&&relative){
        /* A provider can omit capabilities from the combined enumeration query. */
        if(!favorite&&tree_menu_actions!=ITEM_ACTIONS){
            DWORD attrs=ITEM_ACTIONS;
            if(!FAILED(parent->v->GetAttributesOf(parent,1,&relative,&attrs))&&tree_context_matches(h,0,&source,pidl)){
                NavNode *n=tree_node(h);
                n->shell_actions|=attrs&ITEM_ACTIONS;
                tree_menu_actions=tree_item_actions(n);editable=can_rename_tree_node(n);
            }
        }
        hr=parent->v->GetUIObjectOf(parent,mainwin,1,&relative,&IID_IContextMenu,NULL,(void**)&cm);
    }
    if(!cm&&pidl&&!*(const unsigned short*)pidl){NavFolder *desktop=NULL;if(!FAILED(SHGetDesktopFolder(&desktop))&&desktop){desktop->v->CreateViewObject(desktop,mainwin,&IID_IContextMenu,(void**)&cm);desktop->v->Release(desktop);}}
    if(cm){popup=CreatePopupMenu();if(popup){hr=cm->v->QueryContextMenu(cm,popup,0,1,0x6fff,CMF_SYNCCASCADEMENU);
        if(!FAILED(hr)){
            UINT limit=(UINT)hr&0xffffu;tree_menu_limit=limit;
            if(favorite){
                if(!filter_favorite_menu(cm,popup,0)){AppendMenuW(popup,MF_SEPARATOR,0,NULL);AppendMenuW(popup,MF_STRING,FAVORITE_REMOVE_COMMAND,ui_text(FAVORITE_DELETE_LABEL));}
            }
            prepare_tree_commands(cm,popup,favorite,editable);
            if(!FAILED(cm->v->QueryInterface(cm,&IID_IContextMenu3,(void**)&tree_menu_ex))&&tree_menu_ex)tree_menu_exversion=3;
            else if(!FAILED(cm->v->QueryInterface(cm,&IID_IContextMenu2,(void**)&tree_menu_ex))&&tree_menu_ex)tree_menu_exversion=2;
            tree_menu_native=cm;tree_menu_root=popup;tree_menu_favorite=favorite;tree_menu_editable=editable;
            shown=1;UINT chosen=TrackPopupMenu(popup,TPM_RETURNCMD|TPM_RIGHTBUTTON,tree_context_point.x,tree_context_point.y,0,mainwin,NULL);
            tree_menu_native=NULL;tree_menu_root=NULL;
            if(chosen==TREE_RENAME_COMMAND){rename=editable;chosen=0;}
            else if(chosen){
                /* Check again for commands supplied by a lazy submenu. */
                HMENU p=NULL;UINT pos=0;MENUITEMINFOW info;WCHAR label[256]={0};
                if(find_menu_id(popup,chosen,&p,&pos,&info))read_menu_item(p,pos,&info,label,256);
                int action=tree_menu_item_action(cm,chosen,label,favorite);
                if(action==TREE_RENAME_COMMAND){rename=editable;chosen=0;}
                else if(action==FAVORITE_MENU_REMOVE){menu_command_running=1;removed=remove_favorite(&source);menu_command_running=0;chosen=0;}
                else if(action!=FAVORITE_MENU_NATIVE)chosen=0;
            }
            if(chosen&&chosen<=limit){
                CMINVOKECOMMANDINFO ci={0};ci.cbSize=sizeof(ci);ci.hwnd=mainwin;ci.lpVerb=(const char*)(UINT_PTR)(chosen-1);ci.nShow=SW_SHOW;
                WCHAR verb[128];tree_native_verb(cm,chosen,verb);
                menu_command_running=1;hr=cm->v->InvokeCommand(cm,&ci);menu_command_running=0;
                if(!favorite&&!FAILED(hr)&&!lstrcmpiW(verb,L"delete"))refresh_tree_delete(h);
            }
        }
    }}
    tree_menu_limit=0;tree_menu_actions=0;
    if(popup)DestroyMenu(popup);if(tree_menu_ex)tree_menu_ex->v->base.Release((ContextMenu*)tree_menu_ex);tree_menu_ex=NULL;tree_menu_exversion=0;
    if(cm)cm->v->Release(cm);if(parent)parent->v->Release(parent);
    if(physical)CoTaskMemFree(physical);
    if(!shown&&!favorite&&editable){
        popup=CreatePopupMenu();
        if(popup){
            if(AppendMenuW(popup,MF_STRING,TREE_RENAME_COMMAND,TREE_RENAME_LABEL))
                rename=TrackPopupMenu(popup,TPM_RETURNCMD|TPM_RIGHTBUTTON|TPM_NONOTIFY,tree_context_point.x,tree_context_point.y,0,mainwin,NULL)==TREE_RENAME_COMMAND;
            DestroyMenu(popup);
        }
    }
    navigation_depth--;
    if(favorite&&!shown)rename=run_favorite_context(source,tree_context_point);
    if(rename&&select_tree_context_item(h,favorite,&source,pidl))rename_selection(tree_host,active);
    if(pidl)CoTaskMemFree(pidl);
    if(removed)finish_favorite_removal(&source);
    else if(shown&&!rename)request_tree_sync();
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

static void invoke_tree_item(HANDLE h,NavNode *n,BOOL remove){
    DWORD flag=remove?SFGAO_CANDELETE:SFGAO_HASPROPSHEET;
    PIDL pidl=ILClone(n->kind==NODE_FAVORITE_LINK?n->favorite_target:n->pidl);
    if(!pidl)return;
    menu_command_running=1;
    NavFolder *folder=NULL;PIDL child=NULL;ContextMenu *cm=NULL;
    PIDL physical=tree_desktop_file(h,pidl);
    HRESULT hr=SHBindToParent(physical?physical:pidl,&IID_NavFolder,(void**)&folder,&child);
    if(!FAILED(hr)&&folder&&child){
        DWORD attrs=flag;
        hr=folder->v->GetAttributesOf(folder,1,&child,&attrs);
        if(!FAILED(hr)&&!(attrs&flag))hr=E_FAIL;
        if(!FAILED(hr))hr=folder->v->GetUIObjectOf(folder,mainwin,1,&child,&IID_IContextMenu,NULL,(void**)&cm);
        if(!FAILED(hr)&&cm&&tree_node(h)==n&&tree_next(NULL,TVGN_CARET)==h){
            hr=invoke_shell_verb(cm,remove?"delete":"properties");
            if(remove&&!FAILED(hr)&&tree_node(h)==n)refresh_tree_delete(h);
        }
    }
    if(cm)cm->v->Release(cm);
    if(folder)folder->v->Release(folder);
    if(physical)CoTaskMemFree(physical);
    CoTaskMemFree(pidl);menu_command_running=0;
    if(FAILED(hr)&&hr!=(HRESULT)0x800704c7)set_status(active,L"Befehl ist für die aktuelle Auswahl nicht verfügbar.");
}
/* Capture the tree row at menu-open time. Never fall through to a selected
   file or archive entry if that row disappears or is no longer current. */
static BOOL tree_item_command(UINT id){
    BOOL remove=id==28689||id==ID_DELETE;
    if(!remove&&id!=28691&&id!=ID_PROPERTIES)return 0;
    BOOL from_menu=(id==28689||id==28691)&&menu_slot>=0;
    if(!tree_host||(from_menu?menu_focus:GetFocus())!=tree_host)return 0;
    HANDLE h=tree_next(NULL,TVGN_CARET);
    if(from_menu&&(active!=menu_slot||h!=menu_tree_item))return 1;
    if(!valid(active)||closing||mutating||navigation_depth||menu_loop||menu_preparing||menu_command_running)return 1;
    NavNode *n=tree_node(h);
    DWORD flag=remove?SFGAO_CANDELETE:SFGAO_HASPROPSHEET;
    if(!(tree_item_actions(n)&flag))return 1;
    if(remove&&n->kind==NODE_FAVORITE_LINK){delete_selected_favorite();return 1;}
    invoke_tree_item(h,n,remove);return 1;
}
