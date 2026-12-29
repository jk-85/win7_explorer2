/* Worker-only Shell enumeration and icon lookup. A job identity on each node
   protects against recycled HTREEITEM values and refresh/close races. */
#include "portable_tree_policy.h"
#define SFGAO_CANRENAME 0x10u
#define SFGAO_CANDELETE 0x20u
#define SFGAO_HASPROPSHEET 0x40u
#define ITEM_ACTIONS (SFGAO_CANRENAME|SFGAO_CANDELETE|SFGAO_HASPROPSHEET)
typedef struct TreeChild {
    struct TreeChild *next;
    PIDL full,relative;LPWSTR archive_path;
    BOOL expandable,computer_root,portable_branch;DWORD shell_actions;
    WCHAR label[260];
} TreeChild;
typedef struct {
    AsyncJob job;HANDLE handle,deleted_item;PIDL parent;
    TreeChild *children;BOOL expand,refresh,computer_root,portable_branch,desktop;
} TreeRequest;
static void free_tree_children(TreeChild *c){
    while(c){TreeChild *next=c->next;if(c->archive_path)CoTaskMemFree(c->archive_path);if(c->full)CoTaskMemFree(c->full);if(c->relative)CoTaskMemFree(c->relative);CoTaskMemFree(c);c=next;}
}
static void tree_request_dispose(AsyncJob *base){
    TreeRequest *r=(TreeRequest*)base;free_tree_children(r->children);if(r->parent)CoTaskMemFree(r->parent);CoTaskMemFree(r);
}
static int child_compare(NavFolder *f,TreeChild *a,TreeChild *b){
    HRESULT hr=f->v->CompareIDs(f,0,a->relative,b->relative);
    return FAILED(hr)?lstrcmpiW(a->label,b->label):(short)(hr&0xffff);
}
static TreeChild *sort_children(NavFolder *f,TreeChild *head){
    if(!head||!head->next)return head;
    TreeChild *slow=head,*fast=head->next;
    while(fast&&fast->next){slow=slow->next;fast=fast->next->next;}
    TreeChild *right=slow->next;slow->next=NULL;
    TreeChild *a=sort_children(f,head),*b=sort_children(f,right),*sorted=NULL,**tail=&sorted;
    while(a&&b){if(child_compare(f,a,b)<=0){*tail=a;a=a->next;}else{*tail=b;b=b->next;}tail=&(*tail)->next;}
    *tail=a?a:b;return sorted;
}
/* Match both classic and category-view Control Panel namespace identities.
   Never hide a filesystem directory based on its localized display name. */
static BOOL tree_is_control_panel_path(LPCWSTR path){
    LPCWSTR key=address_namespace_key(path);
    return !lstrcmpiW(key,L"::{21EC2020-3AEA-1069-A2DD-08002B30309D}")||
           !lstrcmpiW(key,L"::{26EE0668-A00A-44D7-9371-BEB064C98683}");
}
/* Get the real filesystem path, not a display label (extensions may be hidden). */
static LPWSTR tree_7z_path(PIDL full){
    LPWSTR path=NULL;if(FAILED(SHGetNameFromIDList(full,SIGDN_FILESYSPATH,&path))||!path){if(path)CoTaskMemFree(path);return NULL;}
    if(archive_7z_name(path)&&archive_absolute_path(path)){
        DWORD attr=GetFileAttributesW(path);if(attr!=0xffffffffu&&!(attr&(0x10u|0x400u)))return path;
    }
    CoTaskMemFree(path);return NULL;
}
static BOOL tree_filesystem_directory(PIDL full){
    LPWSTR path=NULL;BOOL result=0;
    if(!FAILED(SHGetNameFromIDList(full,SIGDN_FILESYSPATH,&path))&&path){DWORD attr=GetFileAttributesW(path);result=attr!=0xffffffffu&&(attr&0x10u)!=0;}
    if(path)CoTaskMemFree(path);return result;
}
static void tree_request_work(AsyncJob *base){
    TreeRequest *r=(TreeRequest*)base;NavFolder *folder=NULL;NavEnum *items=NULL;
    PIDL computer=NULL,control_panel=NULL;
    if(r->desktop){
        SHGetKnownFolderIDList(&FOLDERID_Computer,0,NULL,&computer);
        SHGetKnownFolderIDList(&FOLDERID_ControlPanelFolder,0,NULL,&control_panel);
    }
    BOOL broad=r->computer_root||r->portable_branch;
    BOOL show_archives=r->desktop||(!broad&&tree_filesystem_directory(r->parent));
    HRESULT hr=bind_folder(r->parent,&folder);
    if(!FAILED(hr)&&!folder)hr=E_FAIL;
    if(!FAILED(hr)&&folder)hr=folder->v->EnumObjects(folder,NULL,show_archives?0x60u:tree_enum_flags(r->computer_root,r->portable_branch),&items);
    if(!FAILED(hr)&&items){
        TreeChild **tail=&r->children;PIDL rel=NULL;ULONG got=0;HRESULT step=S_OK;
        while((step=items->v->Next(items,1,&rel,&got))==S_OK&&got==1&&rel){
            PIDL full=ILCombine(r->parent,rel);LPWSTR name=NULL;
            BOOL is_computer=r->desktop&&full&&computer&&ILIsEqual(computer,full);
            BOOL hidden=r->desktop&&full&&control_panel&&ILIsEqual(control_panel,full);
            if(r->desktop&&full&&!hidden&&!is_computer){
                LPWSTR parsing=NULL;
                if(!FAILED(SHGetNameFromIDList(full,SIGDN_DESKTOPABSOLUTEPARSING,&parsing))&&parsing){
                    hidden=tree_is_control_panel_path(parsing);is_computer=is_computer_path(parsing);
                }
                if(parsing)CoTaskMemFree(parsing);
            }
            if(hidden){CoTaskMemFree(full);CoTaskMemFree(rel);rel=NULL;got=0;continue;}
            DWORD attrs=ITEM_ACTIONS|SFGAO_HASSUBFOLDER|SFGAO_FOLDER|PORTABLE_FILESYSTEM|PORTABLE_STREAM;
            if(broad)attrs|=PORTABLE_BROWSABLE|PORTABLE_FILESYSTEM|PORTABLE_STREAM|PORTABLE_STORAGE_ANCESTOR;
            HRESULT ah=folder->v->GetAttributesOf(folder,1,&rel,&attrs);
            BOOL candidate=tree_container_candidate(broad,FAILED(ah),attrs);
            if(show_archives&&FAILED(ah))candidate=0;
            /* Some older PTP/WPD namespace extensions report neither FOLDER
               nor BROWSABLE. A successful folder binding establishes that
               the item can actually be traversed; never include plain files. */
            if(!candidate&&tree_try_bind_candidate(broad,FAILED(ah),attrs)){
                NavFolder *child=NULL;HRESULT bh=folder->v->BindToObject(folder,rel,NULL,&IID_NavFolder,(void**)&child);
                candidate=!FAILED(bh)&&child;if(child)child->v->Release(child);
            }
            LPWSTR archive_path=show_archives&&full&&!candidate&&!is_computer&&(FAILED(ah)||(attrs&PORTABLE_FILESYSTEM))?tree_7z_path(full):NULL;
            HRESULT name_hr=full&&(candidate||is_computer||archive_path)?SHGetNameFromIDList(full,SIGDN_NORMALDISPLAY,&name):E_FAIL;
            if(!full||(r->refresh&&(candidate||is_computer||archive_path)&&(FAILED(name_hr)||!name||!*name)))hr=E_FAIL;
            if(!FAILED(name_hr)&&name&&*name&&lstrcmpiW(name,L"desktop.ini")&&(candidate||is_computer||archive_path)){
                TreeChild *c=CoTaskMemAlloc(sizeof(*c));
                if(c){c->full=full;c->relative=rel;c->archive_path=archive_path;archive_path=NULL;c->computer_root=is_computer;c->portable_branch=tree_portable_child(broad,FAILED(ah),attrs);
                    c->shell_actions=FAILED(ah)?0:attrs&ITEM_ACTIONS;
                    /* A real directory may contain only 7z files, invisible to SFGAO_HASSUBFOLDER. */
                    c->expandable=c->archive_path||tree_child_expandable(is_computer,c->portable_branch,FAILED(ah),attrs)||(!FAILED(ah)&&(attrs&PORTABLE_FILESYSTEM)&&(attrs&SFGAO_FOLDER)&&!(attrs&PORTABLE_STREAM));
                    c->next=NULL;lstrcpynW(c->label,name,260);*tail=c;tail=&c->next;full=NULL;rel=NULL;}
                else hr=E_FAIL;
            }
            if(archive_path)CoTaskMemFree(archive_path);if(name)CoTaskMemFree(name);if(full)CoTaskMemFree(full);if(rel)CoTaskMemFree(rel);rel=NULL;got=0;
            if(FAILED(hr))break;
        }
        if(rel)CoTaskMemFree(rel);if(FAILED(step))hr=step;
    }
    if(computer)CoTaskMemFree(computer);
    if(control_panel)CoTaskMemFree(control_panel);
    if(items)items->v->Release(items);
    if(folder){if(!FAILED(hr))r->children=sort_children(folder,r->children);folder->v->Release(folder);}
    base->result=hr;
}
static int WINAPI compare_computer_rank(LPARAM a,LPARAM b,LPARAM arg){
    (void)arg;const NavNode *x=(const NavNode*)a,*y=(const NavNode*)b;
    return (x->favorite_rank>y->favorite_rank)-(x->favorite_rank<y->favorite_rank);
}
static void tree_request_finish(AsyncJob *base){
    TreeRequest *r=(TreeRequest*)base;NavNode *node=tree_node(r->handle);
    if(!node||node->load_job!=base)return;
    node->load_job=NULL;
    if(node->computer_root)computer_poll_tick=GetTickCount();
    if(FAILED(base->result)){node->load_failed=1;return;}
    node->loaded=1;node->load_failed=0;BOOL old_sync=tree_syncing;tree_syncing=1;navigation_depth++;
    NavNode *fav=tree_node(favorites_root);BOOL changed=0;int rank=0;
    if(r->refresh)for(HANDLE h=tree_next(r->handle,TVGN_CHILD);h;h=tree_next(h,TVGN_NEXT)){
        NavNode *n=tree_node(h);if(n)n->favorite_rank=-1;
    }
    for(TreeChild *c=r->children;c;c=c->next){
        if(r->handle==desktop_root&&fav&&fav->pidl&&ILIsEqual(c->full,fav->pidl))continue;
        HANDLE h=NULL;NavNode *n=NULL;
        if(r->refresh)for(HANDLE item=tree_next(r->handle,TVGN_CHILD);item;item=tree_next(item,TVGN_NEXT)){
            NavNode *old=tree_node(item);if(old&&old->kind==(c->archive_path?NODE_ARCHIVE:NODE_SHELL)&&old->pidl&&old->favorite_rank<0&&ILIsEqual(old->pidl,c->full)){h=item;n=old;break;}
        }
        if(!h){h=insert_node(r->handle,TVI_LAST,c->full,c->relative,c->label,c->archive_path?NODE_ARCHIVE:NODE_SHELL,c->expandable);c->full=c->relative=NULL;n=tree_node(h);changed=1;
            if(n&&c->archive_path){n->archive_path=c->archive_path;c->archive_path=NULL;n->archive_root=h;}}
        else if(lstrcmpW(n->label,c->label)){
            lstrcpynW(n->label,c->label,260);FAV_TVITEMW item={0};item.hItem=h;item.mask=TVIF_TEXT;item.pszText=n->label;SendMessageW(tree_host,TVM_SETITEMW,0,(LPARAM)&item);
        }
        if(n){n->shell_actions=c->shell_actions;n->computer_root=c->computer_root;n->portable_branch=c->portable_branch;n->favorite_rank=rank++;if(n->computer_root){computer_node=h;computer_poll_tick=GetTickCount();}}
    }
    if(r->refresh){
        int previous=-1;
        for(HANDLE h=tree_next(r->handle,TVGN_CHILD);h;){
            HANDLE next=tree_next(h,TVGN_NEXT);NavNode *n=tree_node(h);
            if(n&&n->favorite_rank<0){
                if(h==r->deleted_item&&n->pidl)follow_tree_delete(n->pidl,r->parent);
                SendMessageW(tree_host,TVM_DELETEITEM,0,(LPARAM)h);changed=1;
            }
            else if(n){if(n->favorite_rank<previous)changed=1;previous=n->favorite_rank;}
            h=next;
        }
        if(changed){NAV_SORT sort={r->handle,compare_computer_rank,0};SendMessageW(tree_host,TVM_SORTCHILDRENCB,0,(LPARAM)&sort);}
    }
    FAV_TVITEMW item={0};item.hItem=r->handle;item.mask=TVIF_CHILDREN;item.cChildren=node->computer_root||tree_next(r->handle,TVGN_CHILD)?1:0;SendMessageW(tree_host,TVM_SETITEMW,0,(LPARAM)&item);
    if(r->expand&&tree_next(r->handle,TVGN_CHILD))SendMessageW(tree_host,TVM_EXPAND,TVE_EXPAND,(LPARAM)r->handle);
    navigation_depth--;tree_syncing=old_sync;if(!r->refresh||changed)request_tree_sync();
}
static BOOL queue_tree_request(HANDLE handle,BOOL expand,BOOL refresh){
    NavNode *n=tree_node(handle);if(!n||n->kind!=NODE_SHELL||!n->pidl||n->load_job)return 0;
    TreeRequest *r=CoTaskMemAlloc(sizeof(*r));if(!r)return 0;
    *r=(TreeRequest){0};r->parent=ILClone(n->pidl);if(!r->parent){CoTaskMemFree(r);return 0;}
    r->job.lane=ASYNC_TREE;r->job.work=tree_request_work;r->job.finish=tree_request_finish;r->job.dispose=tree_request_dispose;
    r->handle=handle;r->expand=expand;r->refresh=refresh;r->computer_root=n->computer_root;r->portable_branch=n->portable_branch;r->desktop=handle==desktop_root;n->load_job=&r->job;n->load_failed=0;async_submit(&r->job);return 1;
}
static BOOL populate_node(HANDLE handle,BOOL expand){
    NavNode *n=tree_node(handle);if(!n||n->loaded)return 1;
    if(n->kind==NODE_ARCHIVE||n->kind==NODE_ARCHIVE_FOLDER)return populate_archive_node(handle,expand);
    if(n->kind!=NODE_SHELL)return 1;
    if(n->load_job){if(expand)((TreeRequest*)n->load_job)->expand=1;return 0;}
    if(!expand&&n->load_failed)return 0; /* retry only on explicit expansion or F5 */
    queue_tree_request(handle,expand,0);return 0;
}
typedef struct {AsyncJob job;HANDLE handle;PIDL pidl;BOOL without_overlay;HICON icon;} IconRequest;
static void icon_request_work(AsyncJob *base){
    IconRequest *r=(IconRequest*)base;FAV_FILEINFO info={0};
    if(r->without_overlay){
        HANDLE sys=(HANDLE)SHGetFileInfoW((LPCWSTR)r->pidl,0,&info,sizeof(info),SHGFI_PIDL|SHGFI_SYSICONINDEX|SHGFI_SMALLICON);
        r->icon=sys?ImageList_GetIcon(sys,info.iIcon&0x00ffffff,1u):NULL;
        if(!r->icon){PIDL target=ILClone(r->pidl);if(target){if(!FAILED(resolve_tree_link(&target))&&!ILIsEqual(target,r->pidl))SHGetFileInfoW((LPCWSTR)target,0,&info,sizeof(info),SHGFI_PIDL|SHGFI_ICON|SHGFI_SMALLICON);CoTaskMemFree(target);r->icon=info.hIcon;}}
    }else {SHGetFileInfoW((LPCWSTR)r->pidl,0,&info,sizeof(info),SHGFI_PIDL|SHGFI_ICON|SHGFI_SMALLICON);r->icon=info.hIcon;}
    if(win10_compat&&!r->icon&&!*(const unsigned short*)r->pidl){
        PIDL desktop=NULL;
        if(!FAILED(win10_known_folder_target(KNOWN_DESKTOP,&desktop))&&desktop){
            info=(FAV_FILEINFO){0};SHGetFileInfoW((LPCWSTR)desktop,0,&info,sizeof(info),SHGFI_PIDL|SHGFI_ICON|SHGFI_SMALLICON);r->icon=info.hIcon;
        }
        if(desktop)CoTaskMemFree(desktop);
    }
    base->result=r->icon?S_OK:E_FAIL;
}
static void icon_request_dispose(AsyncJob *base){IconRequest *r=(IconRequest*)base;if(r->icon)DestroyIcon(r->icon);if(r->pidl)CoTaskMemFree(r->pidl);CoTaskMemFree(r);}
static void icon_request_finish(AsyncJob *base){
    IconRequest *r=(IconRequest*)base;NavNode *n=tree_node(r->handle);if(!n||n->icon_job!=base)return;n->icon_job=NULL;
    if(!r->icon||!tree_icons)return;
    int index=ImageList_ReplaceIcon(tree_icons,-1,r->icon);if(index<0)return;
    FAV_TVITEMW item={0};item.hItem=r->handle;item.mask=TVIF_IMAGE|TVIF_SELECTEDIMAGE;item.iImage=item.iSelectedImage=index;
    SendMessageW(tree_host,TVM_SETITEMW,0,(LPARAM)&item);
}
static void queue_tree_icon(HANDLE handle,NavNode *n,BOOL without_overlay){
    if(!n||!n->pidl||!tree_icons)return;
    IconRequest *r=CoTaskMemAlloc(sizeof(*r));if(!r)return;
    *r=(IconRequest){0};r->pidl=ILClone(n->pidl);if(!r->pidl){CoTaskMemFree(r);return;}
    r->job.lane=ASYNC_ICON;r->job.work=icon_request_work;r->job.finish=icon_request_finish;r->job.dispose=icon_request_dispose;
    r->handle=handle;r->without_overlay=without_overlay;n->icon_job=&r->job;async_submit(&r->job);
}
