/* Browse ordinary 7z files in the shared navigation tree. Only validated
   directory metadata is cached; archive files are never extracted to expand a
   node. The same serialized archive worker lane is used as the file pane. */
typedef struct {
    AsyncJob job;HANDLE handle;LPWSTR file;ArcEntry *entries;BOOL expand;
} ArchiveTreeRequest;

static BOOL archive_tree_navigate(int slot,LPCWSTR file,LPCWSTR folder){
    if(!visible(slot)||closing||archive_write_pending(slot)||!archive_absolute_path(file)||!archive_7z_name(file)||!folder||(*folder&&!arc_relative_valid(folder)))return 0;
    ArchiveView *v=tabs[slot].archive;
    if(v&&!lstrcmpiW(v->file,file)){
        cancel_archive(slot);cancel_nav_request(slot);return archive_set_folder(slot,folder);
    }
    ArchiveRequest *r=archive_new_job(slot,ARC_OP_OPEN,file);if(!r)return 0;
    if(*folder){r->folder=arc_dup(folder);if(!r->folder){archive_job_dispose(&r->job);return 0;}}
    cancel_archive(slot);cancel_nav_request(slot);archive_submit(r);return 1;
}
static void archive_tree_indicator(HANDLE h,BOOL children){
    FAV_TVITEMW item={0};item.hItem=h;item.mask=TVIF_CHILDREN;item.cChildren=children?1:0;SendMessageW(tree_host,TVM_SETITEMW,0,(LPARAM)&item);
}
static void archive_tree_remove_children(HANDLE h){
    for(HANDLE child=tree_next(h,TVGN_CHILD);child;child=tree_next(h,TVGN_CHILD))SendMessageW(tree_host,TVM_DELETEITEM,0,(LPARAM)child);
}
static BOOL archive_tree_fill(HANDLE h,NavNode *node,NavNode *root){
    LPCWSTR folder=node->kind==NODE_ARCHIVE?L"":node->archive_path;
    if(!folder)return 0;
    BOOL old_sync=tree_syncing;tree_syncing=1;navigation_depth++;
    BOOL ok=1;
    for(ArcEntry *e=root->archive_entries;e;e=e->next){
        LPCWSTR child=e->directory?arc_child(e->path,folder):NULL;if(!child)continue;
        LPWSTR path=arc_dup(e->path);if(!path){ok=0;break;}
        BOOL expandable=0;
        /* The cached directory list is sorted by full path, so descendants
           (if any) are in the contiguous prefix range following this entry. */
        for(ArcEntry *next=e->next;next&&arc_prefix(next->path,e->path);next=next->next)if(arc_descendant(next->path,e->path)){expandable=1;break;}
        HANDLE item=insert_node(h,TVI_LAST,NULL,NULL,child,NODE_ARCHIVE_FOLDER,expandable);NavNode *n=tree_node(item);
        if(!n){CoTaskMemFree(path);ok=0;break;}
        n->archive_path=path;n->archive_root=node->archive_root;
    }
    if(!ok)archive_tree_remove_children(h);
    node->loaded=ok;node->load_failed=!ok;archive_tree_indicator(h,!ok||tree_next(h,TVGN_CHILD)!=NULL);
    navigation_depth--;tree_syncing=old_sync;return ok;
}
static BOOL archive_tree_copy_directories(NavNode *root,ArcEntry *entries){
    ArcEntry *head=NULL,**tail=&head;
    for(ArcEntry *e=entries;e;e=e->next)if(e->directory){
        ArcEntry *n=CoTaskMemAlloc(sizeof(*n));if(!n){arc_free_entries(head);return 0;}
        *n=(ArcEntry){0};n->directory=1;n->path=arc_dup(e->path);if(!n->path){CoTaskMemFree(n);arc_free_entries(head);return 0;}
        *tail=n;tail=&n->next;
    }
    arc_free_entries(root->archive_entries);root->archive_entries=head;return 1;
}
static void archive_tree_work(AsyncJob *base){
    ArchiveTreeRequest *r=(ArchiveTreeRequest*)base;ArcStamp stamp={0};BOOL encrypted=0,special=0;
    HANDLE h=arc_open_original(r->file,&stamp);if(h==INVALID_HANDLE_VALUE){base->result=E_FAIL;return;}
    LPWSTR exe=CoTaskMemAlloc(PATH_CAP*sizeof(WCHAR));ArcTemp *tmp=NULL;
    BOOL ok=exe&&arc_find_engine(exe,PATH_CAP)&&(tmp=arc_new_temp())&&arc_list(exe,r->file,tmp,&r->entries,&encrypted,&special)&&arc_current_stamp(r->file,&stamp);
    if(tmp)arc_free_temp(tmp);if(exe)CoTaskMemFree(exe);CloseHandle(h);base->result=ok?S_OK:E_FAIL;
}
static void archive_tree_dispose(AsyncJob *base){
    ArchiveTreeRequest *r=(ArchiveTreeRequest*)base;arc_free_entries(r->entries);if(r->file)CoTaskMemFree(r->file);CoTaskMemFree(r);
}
static void archive_tree_finish(AsyncJob *base){
    ArchiveTreeRequest *r=(ArchiveTreeRequest*)base;NavNode *root=tree_node(r->handle);
    if(!root||root->kind!=NODE_ARCHIVE||root->load_job!=base)return;
    root->load_job=NULL;if(FAILED(base->result)){root->load_failed=1;if(r->expand&&valid(active))set_status(active,L"7z-Archiv konnte nicht gelesen werden (7-Zip, Datei oder Passwort prüfen).");return;}
    if(!archive_tree_copy_directories(root,r->entries)){root->load_failed=1;return;}
    if(archive_tree_fill(r->handle,root,root)&&r->expand&&tree_next(r->handle,TVGN_CHILD)){
        BOOL old_sync=tree_syncing;tree_syncing=1;SendMessageW(tree_host,TVM_EXPAND,TVE_EXPAND,(LPARAM)r->handle);tree_syncing=old_sync;
    }
    request_tree_sync();
}
static BOOL populate_archive_node(HANDLE h,BOOL expand){
    NavNode *n=tree_node(h);if(!n||n->loaded)return 1;
    NavNode *root=tree_node(n->archive_root);if(!root||root->kind!=NODE_ARCHIVE||!root->archive_path)return 0;
    if(n!=root)return root->loaded&&archive_tree_fill(h,n,root);
    if(root->load_job){if(expand)((ArchiveTreeRequest*)root->load_job)->expand=1;return 0;}
    if(!expand&&root->load_failed)return 0;
    /* If the archive is already open, reuse its verified listing instead of
       calling 7z.exe a second time just to synchronize the tree. */
    ArchiveView *v=valid(active)?tabs[active].archive:NULL;
    if(v&&!lstrcmpiW(v->file,root->archive_path)&&archive_tree_copy_directories(root,v->entries))return archive_tree_fill(h,root,root);
    ArchiveTreeRequest *r=CoTaskMemAlloc(sizeof(*r));if(!r)return 0;*r=(ArchiveTreeRequest){0};
    r->file=arc_dup(root->archive_path);if(!r->file){CoTaskMemFree(r);return 0;}
    r->handle=h;r->expand=expand;r->job.lane=ASYNC_ARCHIVE;r->job.work=archive_tree_work;r->job.finish=archive_tree_finish;r->job.dispose=archive_tree_dispose;
    root->load_job=&r->job;root->load_failed=0;async_submit(&r->job);return 0;
}
/* Follow the file PIDL through the real directory tree, then the validated
   archive-relative directory paths. No Shell calls on virtual 7z subpaths. */
static HANDLE archive_tree_selection(int slot){
    ArchiveView *v=tabs[slot].archive;if(!v||!v->file_pidl)return NULL;
    HANDLE h=find_descendant(desktop_root,v->file_pidl,0);NavNode *n=tree_node(h);
    if(!n||n->kind!=NODE_ARCHIVE||!*v->folder)return h;
    for(int depth=0;depth<128;depth++){
        if(!populate_node(h,0))return h;
        HANDLE next=NULL;
        for(HANDLE child=tree_next(h,TVGN_CHILD);child;child=tree_next(child,TVGN_NEXT)){
            NavNode *c=tree_node(child);if(!c||!c->archive_path)continue;
            if(!lstrcmpiW(c->archive_path,v->folder))return child;
            if(arc_descendant(v->folder,c->archive_path))next=child;
        }
        if(!next)return h;h=next;
    }
    return h;
}
static void archive_tree_refresh(int slot){
    ArchiveView *v=tabs[slot].archive;if(!v||!v->file_pidl||!tree_host)return;
    HANDLE h=find_descendant(desktop_root,v->file_pidl,0);NavNode *n=tree_node(h);
    if(!n||n->kind!=NODE_ARCHIVE)return;
    BOOL expanded=tree_expanded(h),old_sync=tree_syncing;tree_syncing=1;navigation_depth++;
    async_cancel(n->load_job);n->load_job=NULL;archive_tree_remove_children(h);arc_free_entries(n->archive_entries);n->archive_entries=NULL;n->loaded=n->load_failed=0;archive_tree_indicator(h,1);
    if(archive_tree_copy_directories(n,v->entries)&&archive_tree_fill(h,n,n)&&expanded&&tree_next(h,TVGN_CHILD))SendMessageW(tree_host,TVM_EXPAND,TVE_EXPAND,(LPARAM)h);
    navigation_depth--;tree_syncing=old_sync;if(slot==active)request_tree_sync();
}
