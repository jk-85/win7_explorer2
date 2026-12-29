/* One Explorer-themed Win32 tree for Favorites and the Desktop namespace.
 * Folder nodes are populated on demand via public Windows Shell interfaces. */
#define WM_APP_TREE_SYNC 0x8003
#define WM_APP_TREE_NAV  0x8004
#define WM_APP_TREE_CONTEXT 0x8006
#define WM_APP_TREE_RENAME 0x8008
#define SICHINT_CANONICAL 0x10000000u
#define SHCONTF_FOLDERS 0x20u
#define SFGAO_LINK 0x00010000u
#define E_NOTIMPL ((HRESULT)0x80004001)
#define S_FALSE ((HRESULT)1)
DLL HRESULT WINAPI SHGetSpecialFolderLocation(HWND,int,PIDL*);
DLL HRESULT WINAPI SHGetIDListFromObject(void*,PIDL*);
DLL HRESULT WINAPI SHCreateItemFromParsingName(LPCWSTR,void*,const GUID*,void**);
DLL PIDL WINAPI ILClone(PIDL);
DLL PIDL WINAPI ILCombine(PIDL,PIDL);
DLL BOOL WINAPI ILIsEqual(PIDL,PIDL);
DLL BOOL WINAPI ILIsParent(PIDL,PIDL,BOOL);
static const GUID BHID_LinkTargetItem={0x3981e228,0xf559,0x11d3,{0x8e,0x3a,0x00,0xc0,0x4f,0x68,0x37,0xd5}};
#include "ordered_favorites.inc"
#define TVS_EDITLABELS 0x0008u
#define TVM_EDITLABELW 0x1141u
#define TVN_BEGINLABELEDITW ((UINT)-459)
#define TVN_ENDLABELEDITW ((UINT)-460)
typedef struct {NMHDR hdr;FAV_TVITEMW item;} TreeLabelInfo;
_Static_assert(sizeof(TreeLabelInfo)==80,"NMTVDISPINFOW ABI");
static LRESULT tree_rename_notify(UINT,FAV_TVITEMW*);
static void reset_tree_rename(void);
#define TVM_SETITEMW 0x113f
#define TVM_ENSUREVISIBLE 0x1114
#define TVM_SORTCHILDRENCB 0x1115
#define TVGN_ROOT 0u
#define TVGN_NEXT 1u
#define TVGN_CHILD 4u
#define TVIF_CHILDREN 0x40u
#define TVN_ITEMEXPANDINGW ((UINT)-454)
#define TVN_DELETEITEMW ((UINT)-458)
#define NM_RCLICK ((UINT)-5)
#define TVI_ROOT ((HANDLE)(UINT_PTR)-65536)
#define TVI_FIRST ((HANDLE)(UINT_PTR)-65535)
#define TVI_LAST ((HANDLE)(UINT_PTR)-65534)
#define SHGFI_ICON 0x100u
#define NODE_FAVORITES 1
#define NODE_FAVORITE_LINK 2
#define NODE_SHELL 3
#define NODE_ARCHIVE 4
#define NODE_ARCHIVE_FOLDER 5
#include "archive_entry.h"
#define SFGAO_HASSUBFOLDER 0x80000000u
#define SHCONTF_NAVIGATION_ENUM 0x1000u
/* IShellFolder and IEnumIDList ABI (Windows SDK). */
typedef struct NavFolder NavFolder;
typedef struct NavEnum NavEnum;
typedef struct {
    HRESULT (WINAPI *QueryInterface)(NavEnum*,const GUID*,void**);
    ULONG (WINAPI *AddRef)(NavEnum*);
    ULONG (WINAPI *Release)(NavEnum*);
    HRESULT (WINAPI *Next)(NavEnum*,ULONG,PIDL*,ULONG*);
    HRESULT (WINAPI *Skip)(NavEnum*,ULONG);
    HRESULT (WINAPI *Reset)(NavEnum*);
    HRESULT (WINAPI *Clone)(NavEnum*,NavEnum**);
} NavEnumVtbl;
struct NavEnum {const NavEnumVtbl *v;};
typedef struct {
    HRESULT (WINAPI *QueryInterface)(NavFolder*,const GUID*,void**);
    ULONG (WINAPI *AddRef)(NavFolder*);
    ULONG (WINAPI *Release)(NavFolder*);
    HRESULT (WINAPI *ParseDisplayName)(NavFolder*,HWND,void*,LPWSTR,ULONG*,PIDL*,ULONG*);
    HRESULT (WINAPI *EnumObjects)(NavFolder*,HWND,DWORD,NavEnum**);
    HRESULT (WINAPI *BindToObject)(NavFolder*,PIDL,void*,const GUID*,void**);
    HRESULT (WINAPI *BindToStorage)(NavFolder*,PIDL,void*,const GUID*,void**);
    HRESULT (WINAPI *CompareIDs)(NavFolder*,LPARAM,PIDL,PIDL);
    HRESULT (WINAPI *CreateViewObject)(NavFolder*,HWND,const GUID*,void**);
    HRESULT (WINAPI *GetAttributesOf)(NavFolder*,UINT,PIDL*,DWORD*);
    HRESULT (WINAPI *GetUIObjectOf)(NavFolder*,HWND,UINT,PIDL*,const GUID*,UINT*,void**);
    HRESULT (WINAPI *GetDisplayNameOf)(NavFolder*,PIDL,DWORD,void*);
    HRESULT (WINAPI *SetNameOf)(NavFolder*,HWND,PIDL,LPCWSTR,DWORD,PIDL*);
} NavFolderVtbl;
struct NavFolder {const NavFolderVtbl *v;};
_Static_assert(__builtin_offsetof(NavFolderVtbl,GetUIObjectOf)==10*8,"IShellFolder ABI");
static const GUID IID_NavFolder={0x000214e6,0,0,{0xc0,0,0,0,0,0,0,0x46}};
DLL HRESULT WINAPI SHGetDesktopFolder(NavFolder**);
DLL HRESULT WINAPI SHBindToParent(PIDL,const GUID*,void**,PIDL*);
DLL UINT WINAPI ExtractIconExW(LPCWSTR,int,HICON*,HICON*,UINT);
DLL HANDLE WINAPI ImageList_Create(int,int,UINT,int,int);
DLL int WINAPI ImageList_ReplaceIcon(HANDLE,int,HICON);
DLL BOOL WINAPI ImageList_Destroy(HANDLE);
DLL HICON WINAPI ImageList_GetIcon(HANDLE,int,UINT);
DLL BOOL WINAPI DestroyIcon(HICON);
typedef struct NavNode {PIDL pidl,relative,favorite_target;int kind;BOOL loaded,load_failed,computer_root,portable_branch;DWORD shell_actions;AsyncJob *load_job,*icon_job,*target_job;int favorite_rank;WCHAR label[260];FavoriteSource source;LPWSTR archive_path;HANDLE archive_root;ArcEntry *archive_entries;} NavNode;
typedef struct {HANDLE parent;int (WINAPI *compare)(LPARAM,LPARAM,LPARAM);LPARAM param;} NAV_SORT;
_Static_assert(sizeof(NAV_SORT)==24,"TVSORTCB ABI");
static HWND tree_host; /* tree_host is the sole navigation TreeView */
static HANDLE favorites_root,desktop_root,computer_node,tree_icons;
static BOOL tree_pending_direct;
/* Keep the manually positioned sidebar stationary until actual navigation. */
static BOOL tree_viewport_hold;
static DWORD computer_poll_tick;
DLL DWORD WINAPI GetTickCount(void);
static int favorites_star=-1,tree_generic_icon=-1;
static BOOL tree_sync_posted,tree_nav_posted,tree_syncing,favorites_refresh_posted;
static PIDL tree_pending,favorite_selected_target,tree_context_pidl;
static LPWSTR tree_pending_archive,tree_pending_archive_folder;
static HANDLE tree_pending_favorite,favorite_selected_node,tree_context_node,menu_tree_item;
static POINT tree_context_point;
static FavoriteSource tree_context_favorite;
static BOOL tree_context_is_favorite;
static int tree_target=-1;
static void layout(void);
static HRESULT register_tree_drop(void);
static void revoke_tree_drop(void);
static HRESULT resolve_tree_link(PIDL *pidl);
static void queue_tree_icon(HANDLE,NavNode*,BOOL);
static void queue_favorite_target(HANDLE,NavNode*);
static BOOL populate_archive_node(HANDLE,BOOL);
static void arc_free_entries(ArcEntry*);
static LPWSTR arc_dup(LPCWSTR);
static void release_tree_viewport(void){tree_viewport_hold=0;}
static HANDLE tree_next(HANDLE node,UINT direction){return (HANDLE)SendMessageW(tree_host,TVM_GETNEXTITEM,direction,(LPARAM)node);}
static NavNode *tree_node(HANDLE handle){
    if(!handle)return NULL;FAV_TVITEMW item={0};item.hItem=handle;item.mask=TVIF_PARAM;
    return SendMessageW(tree_host,TVM_GETITEMW,0,(LPARAM)&item)?(NavNode*)item.lParam:NULL;
}
static void free_nav_node(NavNode *n){if(n){async_cancel(n->load_job);async_cancel(n->icon_job);async_cancel(n->target_job);if(n->archive_path)CoTaskMemFree(n->archive_path);arc_free_entries(n->archive_entries);if(n->favorite_target)CoTaskMemFree(n->favorite_target);if(n->pidl)CoTaskMemFree(n->pidl);if(n->relative)CoTaskMemFree(n->relative);CoTaskMemFree(n);}}
static void load_generic_tree_icon(void){
    tree_generic_icon=-1;FAV_FILEINFO info={0};
    if(tree_icons&&SHGetFileInfoW(L"Ordner",0x10u,&info,sizeof(info),0x10u|SHGFI_ICON|SHGFI_SMALLICON)&&info.hIcon){
        tree_generic_icon=ImageList_ReplaceIcon(tree_icons,-1,info.hIcon);DestroyIcon(info.hIcon);
    }
}
static void load_star(void){
    if(!tree_icons)return;
    WCHAR filename[260];DWORD n=ExpandEnvironmentStringsW(L"%SystemRoot%\\System32\\imageres.dll",filename,260);
    if(n&&n<=260){HICON small=NULL;UINT result=ExtractIconExW(filename,-1024,NULL,&small,1);
        if(result!=0&&result!=(UINT)-1&&small)favorites_star=ImageList_ReplaceIcon(tree_icons,-1,small);
        if(small)DestroyIcon(small);
    }
}
#include "favorite_text.inc"
static HANDLE insert_node(HANDLE parent,HANDLE after,PIDL pidl,PIDL relative,LPCWSTR label,int kind,BOOL expandable){
    NavNode *n=CoTaskMemAlloc(sizeof(*n));if(!n){if(pidl)CoTaskMemFree(pidl);if(relative)CoTaskMemFree(relative);return NULL;}
    n->pidl=pidl;n->relative=relative;n->kind=kind;n->loaded=kind!=NODE_SHELL&&kind!=NODE_ARCHIVE&&kind!=NODE_ARCHIVE_FOLDER;n->archive_path=NULL;n->archive_root=NULL;n->archive_entries=NULL;n->load_failed=0;n->computer_root=n->portable_branch=0;n->shell_actions=0;n->load_job=n->icon_job=n->target_job=NULL;n->favorite_target=NULL;n->favorite_rank=0;n->source=(FavoriteSource){0};n->source.priority=-1;lstrcpynW(n->label,label,260);
    FAV_TVINSERTSTRUCTW ins={0};ins.hParent=parent;ins.hInsertAfter=after;
    ins.item.mask=TVIF_TEXT|TVIF_PARAM|TVIF_CHILDREN;ins.item.pszText=(LPWSTR)tree_display_label(n->kind,n->source.priority,n->label);ins.item.lParam=(LPARAM)n;ins.item.cChildren=expandable?1:0;
    int icon=kind==NODE_FAVORITES&&favorites_star>=0?favorites_star:tree_generic_icon;
    if(icon>=0){ins.item.mask|=TVIF_IMAGE|TVIF_SELECTEDIMAGE;ins.item.iImage=ins.item.iSelectedImage=icon;}
    HANDLE handle=(HANDLE)SendMessageW(tree_host,TVM_INSERTITEMW,0,(LPARAM)&ins);
    if(!handle)free_nav_node(n);else if(kind!=NODE_FAVORITES||favorites_star<0)queue_tree_icon(handle,n,kind==NODE_FAVORITE_LINK);if(handle&&kind==NODE_FAVORITE_LINK)queue_favorite_target(handle,n);return handle;
}
static void forget_favorite_selection(void){
    if(favorite_selected_target)CoTaskMemFree(favorite_selected_target);
    favorite_selected_target=NULL;favorite_selected_node=NULL;
}
static void cancel_tree_navigation(void){if(tree_pending)CoTaskMemFree(tree_pending);tree_pending=NULL;if(tree_pending_archive)CoTaskMemFree(tree_pending_archive);if(tree_pending_archive_folder)CoTaskMemFree(tree_pending_archive_folder);tree_pending_archive=tree_pending_archive_folder=NULL;tree_target=-1;tree_pending_favorite=NULL;tree_pending_direct=0;}
static void request_tree_sync(void){if(!closing&&tree_host&&!tree_sync_posted)tree_sync_posted=PostMessageW(mainwin,WM_APP_TREE_SYNC,0,0);}
static BOOL tree_queue_node(HANDLE handle){
    if(closing||mutating||tree_syncing||navigation_depth||menu_loop||menu_preparing||menu_command_running||!valid(active))return 0;
    NavNode *n=tree_node(handle);if(!n)return 0;
    if(n->kind==NODE_ARCHIVE||n->kind==NODE_ARCHIVE_FOLDER){
        NavNode *root=tree_node(n->archive_root);if(!root||!root->archive_path||!n->archive_path)return 0;
        LPWSTR file=arc_dup(root->archive_path),folder=arc_dup(n->kind==NODE_ARCHIVE_FOLDER?n->archive_path:L"");
        if(!file||!folder){if(file)CoTaskMemFree(file);if(folder)CoTaskMemFree(folder);return 0;}
        release_tree_viewport();cancel_tree_navigation();tree_pending_archive=file;tree_pending_archive_folder=folder;tree_target=active;
        if(!tree_nav_posted){tree_nav_posted=PostMessageW(mainwin,WM_APP_TREE_NAV,0,0);if(!tree_nav_posted){cancel_tree_navigation();return 0;}}
        return 1;
    }
    if(!n->pidl)return 0;PIDL p=ILClone(n->pidl);if(!p)return 0;
    release_tree_viewport();cancel_tree_navigation();tree_pending=p;tree_target=active;tree_pending_favorite=n->kind==NODE_SHELL?NULL:handle;tree_pending_direct=n->portable_branch;
    if(!tree_nav_posted){tree_nav_posted=PostMessageW(mainwin,WM_APP_TREE_NAV,0,0);if(!tree_nav_posted){cancel_tree_navigation();return 0;}}
    return 1;
}
static HRESULT bind_folder(PIDL pidl,NavFolder **out){
    *out=NULL;NavFolder *desktop=NULL;HRESULT hr=SHGetDesktopFolder(&desktop);
    if(FAILED(hr)||!desktop)return FAILED(hr)?hr:E_FAIL;
    if(!*(const unsigned short*)pidl){*out=desktop;return S_OK;}
    hr=desktop->v->BindToObject(desktop,pidl,NULL,&IID_NavFolder,(void**)out);desktop->v->Release(desktop);return hr;
}
static void follow_tree_delete(PIDL,PIDL);
/* Expand only requested branches. No folder enumeration is done for Favorites
   shortcuts; those are navigated through their Shell targets instead. */
#include "async_tree.inc"
#include "favorite_target.inc"
static BOOL tree_expanded(HANDLE node){FAV_TVITEMW i={0};i.hItem=node;i.mask=TVIF_STATE;i.stateMask=TVIS_EXPANDED;return node&&SendMessageW(tree_host,TVM_GETITEMW,0,(LPARAM)&i)&&(i.state&TVIS_EXPANDED);}
/* Poll only an already opened Computer branch. USB/PTP providers do not
   consistently broadcast volume arrival; periodic reconciliation covers them
   without rebuilding Favorites, disturbing selection, or blocking the UI. */
static void poll_computer_tree(void){
    if(!tree_host||!computer_node||closing||mutating||navigation_depth||tree_syncing||menu_loop||menu_preparing||menu_command_running||!IsWindowVisible(tree_host))return;
    NavNode *n=tree_node(computer_node);if(!n||!n->loaded||n->load_job||!tree_expanded(computer_node))return;
    DWORD now=GetTickCount();if((DWORD)(now-computer_poll_tick)<5000u)return;
    computer_poll_tick=now;queue_tree_request(computer_node,0,1);
}
static void expand_node(HANDLE node){if(node&&populate_node(node,1))SendMessageW(tree_host,TVM_EXPAND,TVE_EXPAND,(LPARAM)node);}
#include "tree_top_scroll.inc"
#include "favorite_order_store.inc"
#include "favorite_reorder.inc"
#include "favorite_drop_refresh.inc"
#include "favorite_insert.inc"
static void fill_favorites(BOOL expanded,FavoriteEntry *root){
    PIDL p=root?root->pidl:NULL;if(root)root->pidl=NULL;
    favorites_root=insert_node(TVI_ROOT,TVI_FIRST,p,NULL,L"Favoriten",NODE_FAVORITES,1);free_favorite_entry(root);
    FavoriteEntry *entry=favorite_entries;favorite_entries=NULL;
    while(entry){FavoriteEntry *next=entry->next;if(favorites_root){p=entry->pidl;entry->pidl=NULL;HANDLE h=insert_node(favorites_root,TVI_LAST,p,NULL,entry->label,NODE_FAVORITE_LINK,0);NavNode *n=tree_node(h);if(n){n->source=entry->source;localize_favorite_node(h);}}free_favorite_entry(entry);entry=next;}
    if(favorites_root&&!tree_next(favorites_root,TVGN_CHILD)){FAV_TVITEMW item={0};item.hItem=favorites_root;item.mask=TVIF_CHILDREN;item.cChildren=0;SendMessageW(tree_host,TVM_SETITEMW,0,(LPARAM)&item);}
    if(expanded&&favorites_root)SendMessageW(tree_host,TVM_EXPAND,TVE_EXPAND,(LPARAM)favorites_root);
}
typedef struct {
    AsyncJob job;FavoriteEntry *root,*entries;
    PIDL desktop,recent,links,space;
    BOOL hidden_recent,hidden_desktop,add_only;
} FavoritesRequest;
static AsyncJob *favorites_job;
static void keep_pending_favorite_refresh(void){if(favorites_job)((FavoritesRequest*)favorites_job)->add_only=1;}
static void free_favorites_list(FavoriteEntry *e){while(e){FavoriteEntry *next=e->next;free_favorite_entry(e);e=next;}}
static void favorites_job_dispose(AsyncJob *base){
    FavoritesRequest *r=(FavoritesRequest*)base;free_favorite_entry(r->root);free_favorites_list(r->entries);
    if(r->desktop)CoTaskMemFree(r->desktop);if(r->recent)CoTaskMemFree(r->recent);if(r->links)CoTaskMemFree(r->links);if(r->space)CoTaskMemFree(r->space);CoTaskMemFree(r);
}
static void favorites_job_work(AsyncJob *base){
    FavoritesRequest *r=(FavoritesRequest*)base;
    r->root=collect_favorites(&r->entries,r->hidden_recent,r->hidden_desktop);
    SHGetSpecialFolderLocation(NULL,0,&r->desktop);
    SHGetKnownFolderIDList(&FOLDERID_Recent,0,NULL,&r->recent);
    SHGetKnownFolderIDList(&FOLDERID_Links,0,NULL,&r->links);
    SHParseDisplayName(favorites_path,NULL,&r->space,0,NULL);
    base->result=r->root&&r->desktop?S_OK:E_FAIL;
}
static void reset_tree_icons(void){
    if(tree_icons){SendMessageW(tree_host,TVM_SETIMAGELIST,0,0);ImageList_Destroy(tree_icons);}
    int cx=GetSystemMetrics(49),cy=GetSystemMetrics(50);if(cx<1)cx=16;if(cy<1)cy=16;
    tree_icons=ImageList_Create(cx,cy,0x21u,16,16);favorites_star=-1;tree_generic_icon=-1;
    if(tree_icons){SendMessageW(tree_host,TVM_SETIMAGELIST,0,(LPARAM)tree_icons);load_star();load_generic_tree_icon();}
}
static void favorites_job_finish(AsyncJob *base){
    FavoritesRequest *r=(FavoritesRequest*)base;if(favorites_job!=base)return;favorites_job=NULL;
    if(FAILED(base->result)||!tree_host||closing)return;
    BOOL expanded=!favorites_root||!tree_node(favorites_root)||!tree_node(favorites_root)->pidl||tree_expanded(favorites_root),desktop_open=!desktop_root||tree_expanded(desktop_root)||!tree_node(desktop_root)||!tree_node(desktop_root)->loaded;
    tree_syncing=1;navigation_depth++;
    favorite_entries=r->entries;r->entries=NULL;if(restore_saved_favorite_order())favorites_manual_order=1;else retain_favorite_order();
    BOOL incremental=r->add_only&&tree_node(favorites_root);
    if(incremental){merge_added_favorites(r->root);r->root=NULL;}
    else{
        SendMessageW(tree_host,0x000b,0,0);forget_favorite_selection();
        SendMessageW(tree_host,TVM_DELETEITEM,0,(LPARAM)TVI_ROOT);favorites_root=desktop_root=NULL;
        reset_tree_icons();
        fill_favorites(expanded,r->root);r->root=NULL;
        desktop_root=insert_node(TVI_ROOT,TVI_LAST,r->desktop,NULL,L"Desktop",NODE_SHELL,1);r->desktop=NULL;
        if(desktop_open)expand_node(desktop_root);
    }
    if(r->recent){if(recent_fallback_pidl)CoTaskMemFree(recent_fallback_pidl);recent_fallback_pidl=r->recent;r->recent=NULL;}
    if(r->links){if(links_folder_pidl)CoTaskMemFree(links_folder_pidl);links_folder_pidl=r->links;r->links=NULL;}
    if(r->space){if(favorites_namespace_pidl)CoTaskMemFree(favorites_namespace_pidl);favorites_namespace_pidl=r->space;r->space=NULL;}
    if(!incremental)SendMessageW(tree_host,0x000b,1,0);InvalidateRect(tree_host,NULL,1);
    navigation_depth--;tree_syncing=0;sync_tree_scroll();if(!incremental)request_tree_sync();
}
static BOOL queue_favorite_refresh(BOOL add_only){
    if(!tree_host||closing)return 0;
    FavoritesRequest *r=CoTaskMemAlloc(sizeof(*r));if(!r)return 0;*r=(FavoritesRequest){0};
    r->hidden_recent=favorite_default_hidden(0);r->hidden_desktop=favorite_default_hidden(2);r->add_only=add_only;
    r->job.lane=ASYNC_TREE;r->job.work=favorites_job_work;r->job.finish=favorites_job_finish;r->job.dispose=favorites_job_dispose;
    if(favorites_job)async_cancel(favorites_job);favorites_job=&r->job;async_submit(&r->job);return 1;
}
static void favorite_refresh(void){
    favorites_refresh_posted=0;if(favorite_drag_source){favorite_refresh_deferred=1;return;}
    if(!tree_host||closing||tree_syncing||tree_pending||tree_pending_archive||navigation_depth||mutating||menu_loop||menu_preparing||menu_command_running)return;
    queue_favorite_refresh(tree_viewport_hold);
}
static HRESULT init_shared_tree(void){
    /* Exactly one HWND of class SysTreeView32 for the complete sidebar.
       TVS_SHOWSELALWAYS (0x0020) keeps the selection visible during popups. */
    tree_host=CreateWindowExW(0,L"SysTreeView32",L"",WS_CHILD|WS_CLIPSIBLINGS|WS_TABSTOP|0x0001u|0x0004u|0x0020u|0x1000u|TVS_EDITLABELS,0,0,1,1,mainwin,NULL,instance,NULL);
    if(!tree_host)return E_FAIL;
    tree_top_scroll=CreateWindowExW(0,L"SCROLLBAR",L"",WS_CHILD|WS_CLIPSIBLINGS|WS_TABSTOP,0,0,1,1,mainwin,NULL,instance,NULL);
    if(!tree_top_scroll||!SetWindowSubclass(tree_host,navigation_tree_proc,1,0))return E_FAIL;
    SetWindowTheme(tree_host,L"Explorer",NULL);SendMessageW(tree_host,0x2005,1,0);
    /* Show usable local placeholders immediately; redirected Links and
       namespace enumeration are worker tasks and never delay window creation. */
    reset_tree_icons();
    favorites_root=insert_node(TVI_ROOT,TVI_FIRST,NULL,NULL,L"Favoriten",NODE_FAVORITES,1);
    PIDL desktop=CoTaskMemAlloc(sizeof(unsigned short));if(desktop)*(unsigned short*)desktop=0;
    if(desktop)desktop_root=insert_node(TVI_ROOT,TVI_LAST,desktop,NULL,L"Desktop",NODE_SHELL,1);
    if(!desktop_root||!favorites_root)return E_FAIL;
    favorite_refresh();expand_node(desktop_root);
    return register_tree_drop();
}
static void request_favorite_refresh(void){if(tree_host&&!closing&&!favorites_refresh_posted)favorites_refresh_posted=PostMessageW(mainwin,WM_APP_FAVORITES_REFRESH,0,0);}
/* Follow the actual namespace hierarchy; the direct PIDL parent is fast,
   with a canonical Shell-item comparison fallback for equivalent PIDLs. */
static HANDLE find_descendant(HANDLE parent,PIDL target,int depth){
    if(!parent||depth>=64)return NULL;NavNode *n=tree_node(parent);if(!n||!n->pidl)return NULL;
    if(ILIsEqual(n->pidl,target))return parent;
    if(!n->loaded&&!populate_node(parent,0))return NULL;
    HANDLE ancestor=NULL;
    for(HANDLE h=tree_next(parent,TVGN_CHILD);h;h=tree_next(h,TVGN_NEXT)){
        NavNode *c=tree_node(h);if(c&&c->pidl){if(ILIsEqual(c->pidl,target))return h;if(ILIsParent(c->pidl,target,0))ancestor=h;}
    }
    return ancestor?find_descendant(ancestor,target,depth+1):NULL;
}
static void sync_tree_now(void){
    tree_sync_posted=0;if(tree_viewport_hold||tree_edit_item||!tree_host||closing||mutating||tree_syncing||tree_pending||tree_pending_archive||navigation_depth||menu_loop||menu_command_running||menu_preparing)return;
    if(!valid(active)||tabs[active].busy)return;
    tree_syncing=1;navigation_depth++;HWND focus=GetFocus();PIDL pidl=tabs[active].search_result&&tabs[active].search_scope?tabs[active].search_scope:tabs[active].location;HANDLE h=NULL;
    if(archive_is_active(active))h=archive_tree_selection(active);
    else if(pidl){
        if(favorite_selected_node&&favorite_selected_target&&ILIsEqual(pidl,favorite_selected_target))h=favorite_selected_node;
        else {NavNode *fav=tree_node(favorites_root);if(fav&&fav->pidl&&ILIsEqual(pidl,fav->pidl))h=favorites_root;}
        if(!h)h=find_descendant(desktop_root,pidl,0);
    }
    if(h){SendMessageW(tree_host,TVM_ENSUREVISIBLE,0,(LPARAM)h);SendMessageW(tree_host,TVM_SELECTITEM,TVGN_CARET,(LPARAM)h);}
    if(focus&&IsWindow(focus)&&IsWindowVisible(focus)&&GetFocus()!=focus)SetFocus(focus);
    navigation_depth--;tree_syncing=0;
}
/* Resolve a favorite shortcut in the deferred navigation handler, not
   inside a tree notification. Never launch a non-folder shortcut here. */
static HRESULT resolve_tree_link(PIDL *pidl){
    ShellItem *item=NULL,*target=NULL;
    DWORD attrs=0,target_attrs=0;
    PIDL target_pidl=NULL;
    HRESULT hr=SHCreateItemFromIDList(*pidl,&IID_IShellItem,(void**)&item);
    if(!FAILED(hr)&&item){
        hr=item->v->GetAttributes(item,SFGAO_LINK|SFGAO_FOLDER,&attrs);
        if(!FAILED(hr)&&(attrs&SFGAO_LINK)){
            hr=item->v->BindToHandler(item,NULL,&BHID_LinkTargetItem,&IID_IShellItem,(void**)&target);
            if(!FAILED(hr)&&target){
                hr=target->v->GetAttributes(target,SFGAO_FOLDER,&target_attrs);
                if(!FAILED(hr)){
                    if(target_attrs&SFGAO_FOLDER)hr=SHGetIDListFromObject(target,&target_pidl);
                    else hr=E_FAIL;
                }
            }else if(!FAILED(hr))hr=E_FAIL;
            if(!FAILED(hr)&&!target_pidl)hr=E_FAIL;
            if(!FAILED(hr)){
                CoTaskMemFree(*pidl);*pidl=target_pidl;target_pidl=NULL;
            }else if(attrs&SFGAO_FOLDER){
                /* Some namespace junctions are already browsable folders. */
                hr=S_OK;
            }
        }else if(!FAILED(hr)&&!(attrs&SFGAO_FOLDER))hr=E_FAIL;
        else if(FAILED(hr))hr=S_OK; /* Preserve browsing of unusual shell providers. */
    }else if(!FAILED(hr))hr=E_FAIL;
    if(target_pidl)CoTaskMemFree(target_pidl);
    if(target)target->v->Release(target);
    if(item)item->v->Release(item);
    return hr;
}
static void run_tree_navigation(void){
    tree_nav_posted=0;PIDL pidl=tree_pending;int slot=tree_target;HANDLE fav=tree_pending_favorite;BOOL direct=tree_pending_direct;tree_pending=NULL;tree_target=-1;tree_pending_favorite=NULL;tree_pending_direct=0;
    LPWSTR file=tree_pending_archive,folder=tree_pending_archive_folder;tree_pending_archive=tree_pending_archive_folder=NULL;
    if(file){
        if(!closing&&!mutating&&!navigation_depth&&!menu_loop&&!menu_preparing&&!menu_command_running&&slot==active&&visible(slot)&&!tabs[slot].busy){
            cancel_timer(slot);tabs[slot].editing=0;forget_favorite_selection();
            if(!archive_tree_navigate(slot,file,folder))set_status(slot,L"7z-Archiv konnte nicht geöffnet werden.");
        }
        CoTaskMemFree(file);if(folder)CoTaskMemFree(folder);if(pidl)CoTaskMemFree(pidl);return;
    }
    if(!pidl)return;
    if(!closing&&!mutating&&!navigation_depth&&!menu_loop&&!menu_preparing&&!menu_command_running&&slot==active&&visible(slot)&&tabs[slot].browser&&!tabs[slot].busy){
        Pane *t=&tabs[slot];cancel_timer(slot);t->editing=0;t->last_attempt[0]=0;nav_history_failed(&t->history);t->travel_flags=0;
        if(!queue_nav(slot,NULL,pidl,!direct,0,fav,0,0))set_status(slot,L"Ordnerprüfung konnte nicht gestartet werden.");
    }
    CoTaskMemFree(pidl);
}
static HANDLE tree_hit(POINT pt,BOOL context){
    FAV_TVHITTESTINFO hit={0};hit.pt=pt;if(!ScreenToClient(tree_host,&hit.pt))return NULL;
    SendMessageW(tree_host,TVM_HITTEST,0,(LPARAM)&hit);
    /* Right-click also covers the part of a full row beyond its label. */
    return (hit.flags&(context?0x66u:0x46u))?hit.hItem:NULL;
}
static void queue_tree_context(HANDLE h,POINT pt){
    NavNode *n=tree_node(h);if(!n||(n->kind!=NODE_FAVORITE_LINK&&((n->kind!=NODE_SHELL&&n->kind!=NODE_ARCHIVE)||!n->pidl))||closing||mutating||navigation_depth||menu_loop||menu_preparing||menu_command_running||!valid(active))return;
    if(tree_context_pidl)CoTaskMemFree(tree_context_pidl);tree_context_pidl=NULL;tree_context_node=h;tree_context_point=pt;
    tree_context_is_favorite=n->kind==NODE_FAVORITE_LINK;
    if(tree_context_is_favorite){
        tree_context_favorite=n->source;
        if(n->favorite_target)tree_context_pidl=ILClone(n->favorite_target);else queue_favorite_target(h,n);
    }else tree_context_pidl=ILClone(n->pidl);
    if((tree_context_is_favorite||tree_context_pidl)&&PostMessageW(mainwin,WM_APP_TREE_CONTEXT,0,0)){
        /* Protect every clicked row, not just Favorites, from a queued
           navigation, tree synchronization or full Favorites/tree rebuild. */
        cancel_tree_navigation();tree_viewport_hold=1;keep_pending_favorite_refresh();
    }else{
        if(tree_context_pidl)CoTaskMemFree(tree_context_pidl);tree_context_pidl=NULL;tree_context_is_favorite=0;tree_context_node=NULL;
    }
}
static LRESULT tree_notify(NMHDR *hdr){
    if(hdr->code==TVN_BEGINLABELEDITW||hdr->code==TVN_ENDLABELEDITW)
        return tree_rename_notify(hdr->code,&((TreeLabelInfo*)hdr)->item);
    if(hdr->code==TVN_DELETEITEMW){FAV_NMTREEVIEWW *event=(FAV_NMTREEVIEWW*)hdr;
        if(tree_edit_item==event->itemOld.hItem)reset_tree_rename();
        if(computer_node==event->itemOld.hItem)computer_node=NULL;
        if(favorite_selected_node==event->itemOld.hItem)forget_favorite_selection();
        if(tree_pending_favorite==event->itemOld.hItem)tree_pending_favorite=NULL;
        if(tree_context_node==event->itemOld.hItem)tree_context_node=NULL;
        if(menu_tree_item==event->itemOld.hItem)menu_tree_item=NULL;
        free_nav_node((NavNode*)event->itemOld.lParam);return 0;
    }
    if(closing)return 0;
    if(hdr->code==TVN_ITEMEXPANDINGW){FAV_NMTREEVIEWW *event=(FAV_NMTREEVIEWW*)hdr;
        if(event->action==TVE_EXPAND){
            if(!populate_node(event->itemNew.hItem,1))return 1;
            if(event->itemNew.hItem==computer_node&&!tree_syncing){computer_poll_tick=GetTickCount();queue_tree_request(computer_node,0,1);}
        }return 0;
    }
    if(tree_syncing)return 0;
    if(hdr->code==TVN_BEGINDRAGW){begin_favorite_drag(((FAV_NMTREEVIEWW*)hdr)->itemNew.hItem);return 0;}
    if(hdr->code==TVN_SELCHANGEDW){FAV_NMTREEVIEWW *event=(FAV_NMTREEVIEWW*)hdr;
        if(GetFocus()==tree_host&&event->action&&GetKeyState(2)>=0)tree_queue_node(event->itemNew.hItem);
    }else if(hdr->code==NM_RETURN){if(GetFocus()==tree_host)tree_queue_node(tree_next(NULL,TVGN_CARET));}
    else if(hdr->code==NM_CLICK){POINT pt;if(GetCursorPos(&pt))tree_queue_node(tree_hit(pt,0));}
    else if(hdr->code==NM_RCLICK){
        POINT pt;if(GetCursorPos(&pt)){
            HANDLE h=tree_hit(pt,1);
            if(h){queue_tree_context(h,pt);return 1;}
        }
    }
    return 0;
}
static void release_shared_tree(void){
    reset_tree_rename();
    cancel_favorite_drag();revoke_tree_drop();if(favorites_job){async_cancel(favorites_job);favorites_job=NULL;}
    if(tree_top_scroll){DestroyWindow(tree_top_scroll);tree_top_scroll=NULL;}
    cancel_tree_navigation();forget_favorite_selection();tree_syncing=1;
    if(tree_context_pidl)CoTaskMemFree(tree_context_pidl);tree_context_pidl=NULL;tree_context_is_favorite=0;tree_context_node=NULL;
    if(tree_host){SendMessageW(tree_host,TVM_DELETEITEM,0,(LPARAM)TVI_ROOT);SendMessageW(tree_host,TVM_SETIMAGELIST,0,0);DestroyWindow(tree_host);tree_host=NULL;}
    if(tree_icons)ImageList_Destroy(tree_icons);tree_icons=NULL;favorites_root=desktop_root=computer_node=NULL;tree_syncing=0;
}
static void layout_shared_tree(int x,int width,int height,BOOL show){
    if(!tree_host)return;ShowWindow(tree_host,show?SW_SHOW:SW_HIDE);
    if(tree_top_scroll)ShowWindow(tree_top_scroll,show?SW_SHOW:SW_HIDE);
    if(show){
        int bh=height-ADDRESS_TOP_FOR(tabbar_visible)-CONTENT_BOTTOM(status_visible);if(bh<1)bh=1;
        int sh=tree_top_scroll?tree_scroll_height(bh,GetSystemMetrics(3)):0; /* SM_CYHSCROLL */
        if(tree_top_scroll)MoveWindow(tree_top_scroll,x,ADDRESS_TOP_FOR(tabbar_visible),width,sh,1);
        MoveWindow(tree_host,x,ADDRESS_TOP_FOR(tabbar_visible)+sh,width,bh-sh,1);sync_tree_scroll();
    }
}
