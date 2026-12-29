/* File > Rename belongs to the control that owned the selection when the
   menu opened. A Shell context-menu verb cannot start the host's editor. */
#define SIGDN_PARENTRELATIVEEDITING 0x80031001u
#define SHGDN_EDIT_IN_FOLDER 0x1001u
#define TVGN_PARENT 3u
DLL PIDL WINAPI ILFindChild(PIDL,PIDL);

static BOOL can_rename_tree_node(const NavNode *n){
    if(!n)return 0;
    if(n->kind==NODE_FAVORITE_LINK)
        return n->source.kind!=FAVORITE_SYNTHETIC&&favorite_safe_filename(n->source.filename);
    return (n->kind==NODE_SHELL||n->kind==NODE_ARCHIVE)&&(n->shell_actions&SFGAO_CANRENAME)&&n->pidl&&*(const unsigned short*)n->pidl;
}
static DWORD tree_item_actions(const NavNode *n){
    if(!n||tree_edit_item)return 0;
    if(n->kind==NODE_FAVORITE_LINK){
        DWORD actions=n->favorite_target&&*(const unsigned short*)n->favorite_target?SFGAO_HASPROPSHEET:0;
        if(n->source.kind==FAVORITE_SHORTCUT||favorite_can_hide(&n->source))actions|=SFGAO_CANDELETE;
        if(can_rename_tree_node(n))actions|=SFGAO_CANRENAME;
        return actions;
    }
    if(!n->pidl||!*(const unsigned short*)n->pidl)return 0;
    return n->kind==NODE_SHELL||n->kind==NODE_ARCHIVE?n->shell_actions:0;
}
static DWORD selection_actions(HWND focus,int count){
    if(!valid(active)||is_edit(focus))return 0;
    if(focus==tree_host)return tree_item_actions(tree_node(menu_tree_item));
    if(archive_is_active(active))return archive_can_edit(active)&&archive_selected_count(tabs[active].archive)==1?SFGAO_CANRENAME:0;
    if(count<1||tabs[active].busy||tabs[active].pending_nav)return 0;
    FolderView *view=current_folder_view();if(!view)return 0;
    DropItemArray *items=NULL;DWORD allowed=SFGAO_CANRENAME;
    if(!FAILED(view->v->Items(view,SVGIO_SELECTION,&IID_DropItemArray,(void**)&items))&&items){
        DWORD attrs=0;
        if(!FAILED(items->v->GetAttributes(items,1u,ITEM_ACTIONS,&attrs))) /* SIATTRIBFLAGS_AND */
            allowed=attrs&ITEM_ACTIONS;
        items->v->Release(items);
    }
    view->v->Release(view);return allowed;
}
static HRESULT rename_in_pane(int slot){
    focus_file_pane(slot);
    FolderView2 *view=current_folder_view2();
    if(!view)return E_NOINTERFACE;
    int count=0;
    HRESULT hr=view->v->base.ItemCount((FolderView*)view,SVGIO_SELECTION,&count);
    if(!FAILED(hr)&&count>0)hr=view->v->DoRename(view);
    view->v->base.Release((FolderView*)view);
    return hr;
}
/* Standard Favorites may browse a registered folder instead of the .lnk.
   Reconstruct the entry in Links so a rename always acts on its source. */
static PIDL tree_rename_source(const NavNode *n){
    if(n->kind==NODE_SHELL||n->kind==NODE_ARCHIVE)return ILClone(n->pidl);
    LPWSTR dir=links_directory(),path=dir?arc_join(dir,n->source.filename):NULL;
    if(dir)CoTaskMemFree(dir);
    if(!path)return NULL;
    DWORD attrs=GetFileAttributesW(path);PIDL source=NULL;
    if(attrs!=FAVORITE_BAD_ATTRIBUTES&&((attrs&FAVORITE_ATTR_DIRECTORY)||favorite_is_shortcut_name(n->source.filename))&&
       favorite_source_kind(n->source.filename,attrs)==n->source.kind)
        SHParseDisplayName(path,NULL,&source,0,NULL);
    CoTaskMemFree(path);return source;
}
static void follow_tree_rename(PIDL before,PIDL after){
    for(int slot=0;slot<MAX_PANES;slot++){
        Pane *t=&tabs[slot];
        if(!t->used||!t->browser||t->busy||t->archive||t->search_result)continue;
        PIDL location=t->pending_nav?t->pending_nav->input:t->location;
        if(!location)continue;
        if(ILIsEqual(before,location))queue_nav(slot,NULL,after,0,0,NULL,0,0);
        else{
            PIDL suffix=ILFindChild(before,location);
            PIDL updated=suffix?ILCombine(after,suffix):NULL;
            if(updated){queue_nav(slot,NULL,updated,0,0,NULL,0,0);CoTaskMemFree(updated);}
        }
    }
}
/* Take ownership of the replacement identifiers. Discard enumeration
   results and descendants whose absolute identifiers contain the old name. */
static void update_renamed_node(HANDLE h,NavNode *n,PIDL full,PIDL relative,LPCWSTR name){
    BOOL favorite=n->kind==NODE_FAVORITE_LINK;
    async_cancel(n->icon_job);n->icon_job=NULL;
    if(n->pidl)CoTaskMemFree(n->pidl);
    if(n->relative)CoTaskMemFree(n->relative);
    n->pidl=full;n->relative=relative;
    LPWSTR label=NULL;
    SHGetNameFromIDList(full,SIGDN_NORMALDISPLAY,&label);
    lstrcpynW(n->label,label&&*label?label:name,260);
    if(label)CoTaskMemFree(label);
    if(favorite){
        LPWSTR path=NULL;
        if(!FAILED(SHGetNameFromIDList(full,SIGDN_FILESYSPATH,&path))&&path){
            lstrcpynW(n->source.filename,arc_basename(path),260);
            n->source.priority=favorite_name_priority(n->label);
            if(favorites_manual_order)save_favorite_order();
        }
        if(path)CoTaskMemFree(path);
        async_cancel(n->target_job);n->target_job=NULL;
        queue_favorite_target(h,n);
        if(favorites_job){async_cancel(favorites_job);favorites_job=NULL;}
    }else{
        /* A .7z row names the physical file. Its virtual children have no PIDL. */
        if(n->kind==NODE_ARCHIVE){
            LPWSTR path=tree_7z_path(full);
            ArchiveView *v=valid(active)?tabs[active].archive:NULL;
            if(path&&v&&n->archive_path&&!lstrcmpiW(v->file,n->archive_path))archive_tree_navigate(active,path,v->folder);
            if(n->archive_path)CoTaskMemFree(n->archive_path);
            n->archive_path=path;
        }
        keep_pending_favorite_refresh();
        BOOL expanded=tree_expanded(h),had_children=tree_next(h,TVGN_CHILD)!=NULL;
        async_cancel(n->load_job);n->load_job=NULL;n->loaded=0;n->load_failed=0;
        SendMessageW(tree_host,TVM_EXPAND,0x8001u,(LPARAM)h); /* TVE_COLLAPSE | TVE_COLLAPSERESET */
        if(had_children){
            FAV_TVITEMW item={0};item.hItem=h;item.mask=TVIF_CHILDREN;item.cChildren=1;
            SendMessageW(tree_host,TVM_SETITEMW,0,(LPARAM)&item);
        }
        if(expanded)expand_node(h);
        HANDLE parent=tree_next(h,TVGN_PARENT);NavNode *p=tree_node(parent);
        if(p){async_cancel(p->load_job);p->load_job=NULL;queue_tree_request(parent,0,1);}
    }
    localize_favorite_node(h);
    queue_tree_icon(h,n,favorite);
}
/* Keep the Shell identity of the row while the TreeView owns its edit box.
   The display label can differ from the editable name, e.g. for shortcuts. */
static NavNode *tree_edit_node;
static PIDL tree_edit_source;
static LPWSTR tree_edit_original;
static WCHAR tree_edit_name[256];

static void reset_tree_rename(void){
    if(tree_edit_source)CoTaskMemFree(tree_edit_source);
    if(tree_edit_original)CoTaskMemFree(tree_edit_original);
    tree_edit_source=NULL;tree_edit_original=NULL;tree_edit_name[0]=0;
    tree_edit_item=NULL;tree_edit_node=NULL;
}
static HRESULT rename_in_tree(void){
    HANDLE h=tree_next(NULL,TVGN_CARET);NavNode *n=tree_node(h);
    if(tree_edit_item||!can_rename_tree_node(n))return S_FALSE;
    PIDL source=tree_rename_source(n);LPWSTR original=NULL;
    if(!source)return E_FAIL;
    HRESULT hr=SHGetNameFromIDList(source,SIGDN_PARENTRELATIVEEDITING,&original);
    if(FAILED(hr)||!original||!*original||lstrlenW(original)>=256||tree_node(h)!=n){
        if(original)CoTaskMemFree(original);
        CoTaskMemFree(source);return FAILED(hr)?hr:E_FAIL;
    }
    SetFocus(tree_host);
    tree_edit_item=h;tree_edit_node=n;tree_edit_source=source;tree_edit_original=original;
    HWND editor=(HWND)SendMessageW(tree_host,TVM_EDITLABELW,0,(LPARAM)h);
    if(!editor||tree_edit_item!=h){reset_tree_rename();return E_FAIL;}
    SendMessageW(editor,EM_SETLIMITTEXT,255,0);
    SetWindowTextW(editor,original);
    SendMessageW(editor,EM_SETSEL,0,-1);
    return S_OK;
}
static LRESULT tree_rename_notify(UINT code,FAV_TVITEMW *item){
    /* Only the menu and F2 initiate editing. Keep ordinary clicks for navigation. */
    if(code==TVN_BEGINLABELEDITW)
        return closing||!tree_edit_item||tree_edit_item!=item->hItem||tree_node(item->hItem)!=tree_edit_node;
    if(!tree_edit_item||tree_edit_item!=item->hItem||tree_edit_name[0])return 0;
    LPCWSTR name=item->pszText;
    if(!closing&&name&&lstrcmpW(name,tree_edit_original)&&tree_node(item->hItem)==tree_edit_node){
        if(arc_component_valid(name,lstrlenW(name))){
            /* Finish after the native editor closes. A successful rename may
               rebuild the subtree and replace the text with a Shell label. */
            lstrcpynW(tree_edit_name,name,256);
            if(PostMessageW(mainwin,WM_APP_TREE_RENAME,0,0))return 0;
            set_status(active,L"Das Element konnte nicht umbenannt werden.");
        }else set_status(active,L"Ungültiger Datei- oder Ordnername.");
    }
    reset_tree_rename();request_tree_sync();return 0;
}
static HRESULT apply_tree_rename(HANDLE h,NavNode *n,PIDL source,LPCWSTR name){
    PIDL child=NULL,renamed=NULL,base=NULL;
    NavFolder *folder=NULL;
    HRESULT hr=SHBindToParent(source,&IID_NavFolder,(void**)&folder,&child);
    if(FAILED(hr))goto done;
    if(!folder||!child){hr=E_FAIL;goto done;}
    DWORD attrs=SFGAO_CANRENAME;
    hr=folder->v->GetAttributesOf(folder,1,&child,&attrs);
    if(FAILED(hr))goto done;
    if(!(attrs&SFGAO_CANRENAME)){hr=E_FAIL;goto done;}
    base=ILClone(source);
    if(!base||!ILRemoveLastID(base)){hr=E_FAIL;goto done;}
    if(tree_node(h)!=n){hr=S_FALSE;goto done;}
    hr=folder->v->SetNameOf(folder,mainwin,child,name,SHGDN_EDIT_IN_FOLDER,&renamed);
    if(hr==S_OK){
        PIDL full=renamed?ILCombine(base,renamed):NULL;
        if(full){
            if(tree_node(h)==n){
                update_renamed_node(h,n,full,renamed,name);renamed=NULL;
                follow_tree_rename(source,full);
            }else CoTaskMemFree(full);
        }else queue_favorite_refresh(0);
    }
done:
    if(renamed)CoTaskMemFree(renamed);
    if(base)CoTaskMemFree(base);
    if(folder)folder->v->Release(folder);
    return hr;
}
static void finish_tree_rename(void){
    if(!tree_edit_item||!tree_edit_name[0])return;
    HANDLE h=tree_edit_item;NavNode *n=tree_edit_node;
    PIDL source=tree_edit_source;tree_edit_source=NULL;
    WCHAR name[256];lstrcpynW(name,tree_edit_name,256);
    reset_tree_rename();
    if(!closing&&tree_node(h)==n&&can_rename_tree_node(n)){
        BOOL saved=menu_command_running;menu_command_running=1;
        PIDL current=tree_rename_source(n);
        HRESULT hr=current&&ILIsEqual(current,source)?apply_tree_rename(h,n,source,name):E_FAIL;
        if(current)CoTaskMemFree(current);
        if(FAILED(hr)&&hr!=(HRESULT)0x800704c7)set_status(active,L"Das Element konnte nicht umbenannt werden.");
        menu_command_running=saved;
    }
    CoTaskMemFree(source);request_tree_sync();
}
static void rename_selection(HWND focus,int slot){
    if(!valid(slot)||slot!=active||closing||navigation_depth||is_edit(focus))return;
    if(focus!=tree_host&&archive_is_active(slot)){archive_edit_command(slot,ARC_OP_RENAME);return;}
    if(focus!=tree_host&&(tabs[slot].pending_nav||tabs[slot].busy))return;
    menu_command_running=1;
    HRESULT hr=focus==tree_host?rename_in_tree():rename_in_pane(slot);
    if(FAILED(hr)&&hr!=(HRESULT)0x800704c7){
        if(focus==tree_host)set_status(active,L"Das Element konnte nicht umbenannt werden.");
        else report_hr(L"Das Element konnte nicht umbenannt werden.",hr);
    }
    menu_command_running=0;
}
