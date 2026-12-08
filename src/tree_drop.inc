/* OLE drop target for the unified sidebar. Native Shell targets handle
   file operations; the Favorites root only creates non-destructive links. */
#include "tree_drop_policy.h"
#define ERROR_FILE_EXISTS 80u
#define ERROR_ALREADY_EXISTS 183u
#define CLSCTX_INPROC_SERVER 1u
static const GUID IID_TreeDropTarget={0x00000122,0,0,{0xc0,0,0,0,0,0,0,0x46}};
static const GUID IID_DropItemArray={0xb63ea76d,0x1f85,0x456f,{0xa1,0x9c,0x48,0x15,0x9e,0xfa,0x85,0x8b}};
static const GUID CLSID_FavoriteShellLink={0x00021401,0,0,{0xc0,0,0,0,0,0,0,0x46}};
static const GUID IID_FavoriteShellLink={0x000214f9,0,0,{0xc0,0,0,0,0,0,0,0x46}};
static const GUID IID_FavoritePersistFile={0x0000010b,0,0,{0xc0,0,0,0,0,0,0,0x46}};
typedef struct DragData DragData;
typedef struct {
    HRESULT (WINAPI *QueryInterface)(DragData*,const GUID*,void**);
    ULONG (WINAPI *AddRef)(DragData*);
    ULONG (WINAPI *Release)(DragData*);
} DragDataVtbl;
struct DragData{const DragDataVtbl *v;};
typedef struct TreeDrop TreeDrop;
typedef struct {
    HRESULT (WINAPI *QueryInterface)(TreeDrop*,const GUID*,void**);
    ULONG (WINAPI *AddRef)(TreeDrop*);
    ULONG (WINAPI *Release)(TreeDrop*);
    HRESULT (WINAPI *DragEnter)(TreeDrop*,DragData*,DWORD,POINT,DWORD*);
    HRESULT (WINAPI *DragOver)(TreeDrop*,DWORD,POINT,DWORD*);
    HRESULT (WINAPI *DragLeave)(TreeDrop*);
    HRESULT (WINAPI *Drop)(TreeDrop*,DragData*,DWORD,POINT,DWORD*);
} TreeDropVtbl;
struct TreeDrop{const TreeDropVtbl *v;};
typedef struct DropItemArray DropItemArray;
typedef struct {
    HRESULT (WINAPI *QueryInterface)(DropItemArray*,const GUID*,void**);
    ULONG (WINAPI *AddRef)(DropItemArray*);
    ULONG (WINAPI *Release)(DropItemArray*);
    HRESULT (WINAPI *BindToHandler)(DropItemArray*,void*,const GUID*,const GUID*,void**);
    HRESULT (WINAPI *GetPropertyStore)(DropItemArray*,DWORD,const GUID*,void**);
    HRESULT (WINAPI *GetPropertyDescriptionList)(DropItemArray*,const void*,const GUID*,void**);
    HRESULT (WINAPI *GetAttributes)(DropItemArray*,DWORD,DWORD,DWORD*);
    HRESULT (WINAPI *GetCount)(DropItemArray*,DWORD*);
    HRESULT (WINAPI *GetItemAt)(DropItemArray*,DWORD,ShellItem**);
    HRESULT (WINAPI *EnumItems)(DropItemArray*,void**);
} DropItemArrayVtbl;
struct DropItemArray{const DropItemArrayVtbl *v;};
typedef struct FavoriteLink FavoriteLink;
typedef struct {
    HRESULT (WINAPI *QueryInterface)(FavoriteLink*,const GUID*,void**);
    ULONG (WINAPI *AddRef)(FavoriteLink*);
    ULONG (WINAPI *Release)(FavoriteLink*);
    HRESULT (WINAPI *GetPath)(FavoriteLink*,LPWSTR,int,void*,DWORD);
    HRESULT (WINAPI *GetIDList)(FavoriteLink*,PIDL*);
    HRESULT (WINAPI *SetIDList)(FavoriteLink*,PIDL);
} FavoriteLinkVtbl;
struct FavoriteLink{const FavoriteLinkVtbl *v;};
typedef struct FavoritePersist FavoritePersist;
typedef struct {
    HRESULT (WINAPI *QueryInterface)(FavoritePersist*,const GUID*,void**);
    ULONG (WINAPI *AddRef)(FavoritePersist*);
    ULONG (WINAPI *Release)(FavoritePersist*);
    HRESULT (WINAPI *GetClassID)(FavoritePersist*,GUID*);
    HRESULT (WINAPI *IsDirty)(FavoritePersist*);
    HRESULT (WINAPI *Load)(FavoritePersist*,LPCWSTR,DWORD);
    HRESULT (WINAPI *Save)(FavoritePersist*,LPCWSTR,BOOL);
    HRESULT (WINAPI *SaveCompleted)(FavoritePersist*,LPCWSTR);
    HRESULT (WINAPI *GetCurFile)(FavoritePersist*,LPWSTR*);
} FavoritePersistVtbl;
struct FavoritePersist{const FavoritePersistVtbl *v;};
_Static_assert(sizeof(POINT)==8 && __builtin_offsetof(TreeDropVtbl,Drop)==6*8 && __builtin_offsetof(DropItemArrayVtbl,GetItemAt)==8*8 && __builtin_offsetof(FavoriteLinkVtbl,SetIDList)==5*8 && __builtin_offsetof(FavoritePersistVtbl,Save)==6*8,"Drop COM ABI");
DLL HRESULT WINAPI RegisterDragDrop(HWND,TreeDrop*);
DLL HRESULT WINAPI RevokeDragDrop(HWND);
DLL HRESULT WINAPI SHCreateShellItemArrayFromDataObject(DragData*,const GUID*,void**);
DLL DWORD WINAPI GetTickCount(void);
DLL HANDLE WINAPI CreateFileW(LPCWSTR,DWORD,DWORD,void*,DWORD,DWORD,HANDLE);
DLL BOOL WINAPI CloseHandle(HANDLE);
DLL BOOL WINAPI DeleteFileW(LPCWSTR);
static BOOL drop_registered,drop_session,drop_refresh_pending,drop_favorite_added,drop_touched_favorites,drop_insert_after;
static FavoriteViewport drop_viewport;
static ULONG drop_refcount=1;
static DragData *drop_data;
static TreeDrop *drop_delegate;
static HANDLE drop_node;
static DWORD drop_allowed,drop_since,drop_scroll_tick;
static BOOL drop_folder_candidate; /* source classification only, not a target probe */
static WCHAR drop_link_path[PATH_CAP];
static LPWSTR links_directory(void){
    PIDL p=NULL;LPWSTR path=NULL;
    if(!FAILED(SHGetKnownFolderIDList(&FOLDERID_Links,0,NULL,&p))&&p)SHGetNameFromIDList(p,SIGDN_FILESYSPATH,&path);
    if(p)CoTaskMemFree(p);return path;
}
/* The navigation resolver is deliberately permissive for unusual providers.
   A drop that creates a shortcut must positively identify a folder. */
static BOOL resolve_drop_folder(PIDL *p){
    if(!p||!*p||FAILED(resolve_tree_link(p)))return 0;
    ShellItem *item=NULL;DWORD attrs=0;
    BOOL good=!FAILED(SHCreateItemFromIDList(*p,&IID_IShellItem,(void**)&item))&&item&&
        !FAILED(item->v->GetAttributes(item,SFGAO_FOLDER,&attrs))&&(attrs&SFGAO_FOLDER)!=0;
    if(item)item->v->Release(item);return good;
}
/* Inspect source attributes once on DragEnter. Links are candidates until
   final validation on Drop. No target PIDL is inspected by this function. */
static BOOL possible_drop_folders(DragData *data){
    DropItemArray *array=NULL;DWORD count=0;BOOL good=0;
    if(data&&!FAILED(SHCreateShellItemArrayFromDataObject(data,&IID_DropItemArray,(void**)&array))&&array){
        good=!FAILED(array->v->GetCount(array,&count))&&count>0;
        for(DWORD i=0;good&&i<count;i++){
            ShellItem *item=NULL;DWORD attrs=0;
            good=!FAILED(array->v->GetItemAt(array,i,&item))&&item;
            if(good&&!FAILED(item->v->GetAttributes(item,SFGAO_FOLDER|SFGAO_LINK,&attrs)))good=(attrs&(SFGAO_FOLDER|SFGAO_LINK))!=0;
            if(item)item->v->Release(item);
        }
    }
    if(array)array->v->Release(array);return good;
}
/* Save a new .lnk, not a folder copy. CREATE_NEW reserves the name and
   never overwrites an existing user shortcut, including on name conflicts. */
static FavoriteEntry *create_favorite_link(PIDL pidl,LPCWSTR directory){
    LPWSTR display=NULL;WCHAR name[164];favorite_basename(L"Ordner",name);
    if(!FAILED(SHGetNameFromIDList(pidl,SIGDN_NORMALDISPLAY,&display))&&display&&*display)favorite_basename(display,name);
    if(display)CoTaskMemFree(display);
    int prefix=lstrlenW(directory),len=lstrlenW(name);
    if(prefix<1||prefix+len+24>=PATH_CAP)return NULL;
    FavoriteEntry *entry=favorite_entry(ILClone(pidl),name,3);if(!entry||!entry->pidl){free_favorite_entry(entry);return NULL;}
    lstrcpynW(drop_link_path,directory,PATH_CAP);if(drop_link_path[prefix-1]!=L'\\')drop_link_path[prefix++]=L'\\';
    FavoriteLink *link=NULL;FavoritePersist *persist=NULL;BOOL saved=0;
    HRESULT hr=CoCreateInstance(&CLSID_FavoriteShellLink,NULL,CLSCTX_INPROC_SERVER,&IID_FavoriteShellLink,(void**)&link);
    if(!FAILED(hr)&&link)hr=link->v->SetIDList(link,pidl);
    if(!FAILED(hr)&&link)hr=link->v->QueryInterface(link,&IID_FavoritePersistFile,(void**)&persist);
    if(!FAILED(hr)&&persist){
        for(UINT attempt=favorite_name_priority(name)<3?2:1;attempt<=9999;attempt++){
            lstrcpynW(drop_link_path+prefix,name,PATH_CAP-prefix);int end=prefix+len;
            if(attempt>1){WCHAR digits[5];int nd=0;UINT number=attempt;do{digits[nd++]=(WCHAR)(L'0'+number%10);number/=10;}while(number);drop_link_path[end++]=L' ';drop_link_path[end++]=L'(';while(nd)drop_link_path[end++]=digits[--nd];drop_link_path[end++]=L')';}
            lstrcpynW(drop_link_path+end,L".lnk",PATH_CAP-end);
            HANDLE file=CreateFileW(drop_link_path,0x40000000u,0,NULL,1,0x80u,NULL); /* GENERIC_WRITE, CREATE_NEW */
            if(file==INVALID_HANDLE_VALUE){DWORD error=GetLastError();if(error==ERROR_FILE_EXISTS||error==ERROR_ALREADY_EXISTS)continue;break;}
            CloseHandle(file);hr=persist->v->Save(persist,drop_link_path,1);
            if(FAILED(hr))DeleteFileW(drop_link_path);else{
                saved=1;lstrcpynW(entry->source.filename,drop_link_path+prefix,260);
                entry->source.kind=FAVORITE_SHORTCUT;
                lstrcpynW(entry->label,drop_link_path+prefix,260);entry->label[lstrlenW(entry->label)-4]=0;
                /* Keep a shortcut PIDL when the Shell supplies one; if not,
                   the verified original target is still navigable. */
                PIDL shortcut=NULL;
                if(!FAILED(SHParseDisplayName(drop_link_path,NULL,&shortcut,0,NULL))&&shortcut){CoTaskMemFree(entry->pidl);entry->pidl=shortcut;}
                else if(shortcut)CoTaskMemFree(shortcut);
            }
            break;
        }
    }
    if(persist)persist->v->Release(persist);if(link)link->v->Release(link);if(!saved){free_favorite_entry(entry);return NULL;}return entry;
}
static FavoriteEntry *save_dropped_favorites(DragData *data,DWORD *created,BOOL *partial){
    *created=0;*partial=0;DWORD count=0;DropItemArray *array=NULL;FavoriteEntry *entries=NULL,**tail=&entries;
    LPWSTR directory=links_directory();if(!directory)return NULL;
    if(!FAILED(SHCreateShellItemArrayFromDataObject(data,&IID_DropItemArray,(void**)&array))&&array&&!FAILED(array->v->GetCount(array,&count))&&count){
        /* Validate the entire selection before writing any shortcuts. */
        typedef struct DropSource {struct DropSource *next;PIDL pidl;} DropSource;
        DropSource *sources=NULL,**last=&sources;BOOL valid_folders=1;
        for(DWORD i=0;valid_folders&&i<count;i++){
            ShellItem *item=NULL;PIDL p=NULL;
            valid_folders=!FAILED(array->v->GetItemAt(array,i,&item))&&item&&!FAILED(SHGetIDListFromObject(item,&p))&&p&&resolve_drop_folder(&p);
            if(valid_folders){DropSource *source=CoTaskMemAlloc(sizeof(*source));if(source){source->pidl=p;source->next=NULL;*last=source;last=&source->next;p=NULL;}else valid_folders=0;}
            if(p)CoTaskMemFree(p);if(item)item->v->Release(item);
        }
        while(sources){DropSource *source=sources;sources=source->next;
            if(valid_folders){FavoriteEntry *e=create_favorite_link(source->pidl,directory);if(e){*tail=e;tail=&e->next;(*created)++;}}
            CoTaskMemFree(source->pidl);CoTaskMemFree(source);
        }
    }
    if(array)array->v->Release(array);CoTaskMemFree(directory);*partial=*created<count;return entries;
}
/* Tree-originated drops never use a Shell file-operation target. Only
   the explicit release over Favorites resolves the source and saves a link. */
static BOOL add_tree_folder_favorite(HANDLE source,HANDLE target,BOOL after){
    NavNode *from=tree_node(source),*to=tree_node(target);
    if(!from||from->kind!=NODE_SHELL||!from->pidl||!to||
       (to->kind!=NODE_FAVORITES&&to->kind!=NODE_FAVORITE_LINK))return 0;
    FavoriteViewport viewport=capture_favorite_viewport();
    PIDL p=ILClone(from->pidl);FavoriteEntry *entry=NULL;
    if(p&&resolve_drop_folder(&p)){
        LPWSTR directory=links_directory();
        if(directory){entry=create_favorite_link(p,directory);CoTaskMemFree(directory);}
    }
    if(p)CoTaskMemFree(p);
    if(!entry){set_status(active,L"Favoriten konnten nicht erstellt werden.");return 0;}
    DWORD inserted=insert_dropped_favorites(entry,target,after);
    keep_pending_favorite_refresh();tree_viewport_hold=1;
    if(inserted!=1)queue_favorite_refresh(1);
    restore_favorite_viewport(viewport);sync_tree_scroll();
    set_status(active,inserted==1?L"Favoriten hinzugefügt.":L"Favorit konnte nicht angezeigt werden.");return 1;
}
static TreeDrop *shell_drop_target(HANDLE node){
    NavNode *n=tree_node(node);if(!n||!n->pidl||n->kind==NODE_FAVORITES)return NULL;
    /* For Favorites, only use a worker-verified target, and only on Drop.
       A failed or pending probe never leads to a Shell call on hover. */
    PIDL p=n->kind==NODE_FAVORITE_LINK?(n->favorite_target?ILClone(n->favorite_target):NULL):ILClone(n->pidl);
    if(!p)return NULL;TreeDrop *target=NULL;
    if(n->kind==NODE_FAVORITE_LINK||resolve_drop_folder(&p)){
        NavFolder *folder=NULL;PIDL relative=NULL;
        if(*(const unsigned short*)p&&!FAILED(SHBindToParent(p,&IID_NavFolder,(void**)&folder,&relative))&&folder&&relative)
            folder->v->GetUIObjectOf(folder,mainwin,1,&relative,&IID_TreeDropTarget,NULL,(void**)&target);
        if(folder)folder->v->Release(folder);folder=NULL;
        if(!target&&!FAILED(bind_folder(p,&folder))&&folder)folder->v->CreateViewObject(folder,mainwin,&IID_TreeDropTarget,(void**)&target);
        if(folder)folder->v->Release(folder);
    }
    CoTaskMemFree(p);return target;
}
static HANDLE hit_drop_node(POINT pt){
    if(!tree_host||!ScreenToClient(tree_host,&pt))return NULL;
    RECT rect={0};if(!GetClientRect(tree_host,&rect)||pt.x<0||pt.y<0||pt.x>=rect.right||pt.y>=rect.bottom)return NULL;
    FAV_TVHITTESTINFO hit={0};hit.pt=pt;SendMessageW(tree_host,TVM_HITTEST,0,(LPARAM)&hit);
    return (hit.flags&0x00feu)?hit.hItem:NULL;
}
static void leave_delegate(void){
    TreeDrop *t=drop_delegate;drop_delegate=NULL;if(t){t->v->DragLeave(t);t->v->Release(t);}
}
static void clear_drop_marks(void){
    if(!tree_host)return;
    SendMessageW(tree_host,TVM_SETINSERTMARK,0,0);
    SendMessageW(tree_host,TVM_SELECTITEM,TVGN_DROPHILITE,0);
}
static void end_tree_drop(void){
    BOOL had_session=drop_session,added=drop_favorite_added,touched=drop_touched_favorites;
    leave_delegate();drop_node=NULL;clear_drop_marks();
    DragData *data=drop_data;drop_data=NULL;if(data)data->v->Release(data);
    if(drop_session){drop_session=0;navigation_depth--;}
    drop_folder_candidate=0;drop_allowed=0;drop_favorite_added=0;drop_touched_favorites=0;drop_insert_after=0;
    if(added){
        drop_refresh_pending=0;keep_pending_favorite_refresh();tree_viewport_hold=1;
        restore_favorite_viewport(drop_viewport);sync_tree_scroll();
    }else if(drop_refresh_pending){drop_refresh_pending=0;release_tree_viewport();request_favorite_refresh();if(had_session)request_tree_sync();}
    else if(had_session&&touched)tree_viewport_hold=1;
    else if(had_session)request_tree_sync();
}
static DWORD favorite_file_effect(DWORD effect,DWORD keys){
    /* Provisional only: native negotiation occurs on the explicit drop. */
    if((keys&12u)==12u&&(effect&DROP_LINK))return DROP_LINK;
    if((keys&4u)&&(effect&DROP_MOVE))return DROP_MOVE;
    if(effect&DROP_COPY)return DROP_COPY;
    if(effect&DROP_MOVE)return DROP_MOVE;
    return effect&DROP_LINK;
}
static DWORD update_drop_target(DWORD keys,POINT pt,DWORD allowed,BOOL hover){
    if(!drop_session||!tree_host||!drop_data)return DROP_NONE;
    DWORD now=GetTickCount();POINT local=pt;RECT rect={0};
    BOOL inside=ScreenToClient(tree_host,&local)&&GetClientRect(tree_host,&rect)&&local.x>=0&&local.x<rect.right&&local.y>=0&&local.y<rect.bottom;
    BOOL after=0;HANDLE favorite=inside?favorite_hover_row(local,&after):NULL;
    HANDLE hit=inside?hit_drop_node(pt):NULL;
    /* Prefer the native hit-test for the star/icon/label, even if row
       geometry is temporarily unavailable. The root is never a Shell drop. */
    if(hit&&hit==favorites_root){favorite=hit;after=0;}
    if(hover&&inside&&favorite!=favorites_root&&now-drop_scroll_tick>=150u&&(local.y<18||local.y>=rect.bottom-18)){
        SendMessageW(tree_host,WM_VSCROLL,local.y<18?0:1,0);drop_scroll_tick=now;
        favorite=favorite_hover_row(local,&after);hit=hit_drop_node(pt);
        if(hit&&hit==favorites_root){favorite=hit;after=0;}
    }
    HANDLE node=favorite?favorite:hit;BOOL changed=node!=drop_node;
    if(changed){leave_delegate();drop_node=node;drop_since=now;}
    NavNode *n=tree_node(node);DWORD effect=allowed&drop_allowed&7u;
    if(favorite){
        drop_touched_favorites=1;drop_insert_after=after;
        /* Pure local geometry and cached state. No native target creation,
           DragEnter, DragOver, network resolution or automatic expansion. */
        if(drop_folder_candidate){
            effect=favorite_effect(effect,1);
            if(favorite==favorites_root){
                drop_insert_after=0;
                SendMessageW(tree_host,TVM_SETINSERTMARK,0,0);
                SendMessageW(tree_host,TVM_SELECTITEM,TVGN_DROPHILITE,(LPARAM)(effect?favorite:NULL));
            }else{
                SendMessageW(tree_host,TVM_SELECTITEM,TVGN_DROPHILITE,0);
                SendMessageW(tree_host,TVM_SETINSERTMARK,after,(LPARAM)(effect?favorite:NULL));
            }
        }else{
            effect=n&&n->kind==NODE_FAVORITE_LINK&&n->favorite_target?favorite_file_effect(effect,keys):0;
            SendMessageW(tree_host,TVM_SETINSERTMARK,0,0);
            SendMessageW(tree_host,TVM_SELECTITEM,TVGN_DROPHILITE,(LPARAM)(effect?node:NULL));
        }
        return effect;
    }
    SendMessageW(tree_host,TVM_SETINSERTMARK,0,0);
    if(!n||n->kind!=NODE_SHELL)effect=0;
    else if(changed){
        drop_delegate=shell_drop_target(node);
        if(!drop_delegate)effect=0;
        else if(FAILED(drop_delegate->v->DragEnter(drop_delegate,drop_data,keys,pt,&effect))){leave_delegate();effect=0;}
    }else if(!drop_delegate||FAILED(drop_delegate->v->DragOver(drop_delegate,keys,pt,&effect)))effect=0;
    effect&=allowed&drop_allowed&7u;
    SendMessageW(tree_host,TVM_SELECTITEM,TVGN_DROPHILITE,(LPARAM)(effect?node:NULL));
    if(hover&&effect&&node&&now-drop_since>=750u&&!tree_expanded(node)){
        FAV_TVITEMW item={0};item.hItem=node;item.mask=TVIF_CHILDREN;
        if(SendMessageW(tree_host,TVM_GETITEMW,0,(LPARAM)&item)&&item.cChildren)expand_node(node);
        drop_since=now;
    }
    return effect;
}
static HRESULT WINAPI drop_qi(TreeDrop *self,const GUID *iid,void **out){
    if(!out)return E_POINTER;*out=NULL;if(!iid)return E_POINTER;
    if(guid_equal(iid,&IID_IUnknown)||guid_equal(iid,&IID_TreeDropTarget)){*out=self;self->v->AddRef(self);return S_OK;}return E_NOINTERFACE;
}
static ULONG WINAPI drop_addref(TreeDrop *self){(void)self;return ++drop_refcount;}
static ULONG WINAPI drop_release(TreeDrop *self){(void)self;return drop_refcount>1?--drop_refcount:1;}
static HRESULT WINAPI drop_enter(TreeDrop *self,DragData *data,DWORD keys,POINT pt,DWORD *effect){
    (void)self;if(!effect)return E_POINTER;DWORD allowed=*effect;*effect=0;end_tree_drop();
    if(!data||closing||mutating||navigation_depth||menu_loop||menu_preparing||menu_command_running)return S_OK;
    drop_session=1;navigation_depth++;cancel_tree_navigation();drop_data=data;data->v->AddRef(data);drop_allowed=allowed&7u;drop_scroll_tick=drop_since=GetTickCount();
    drop_folder_candidate=possible_drop_folders(data);
    *effect=update_drop_target(keys,pt,allowed,0);return S_OK;
}
static HRESULT WINAPI drop_over(TreeDrop *self,DWORD keys,POINT pt,DWORD *effect){(void)self;if(!effect)return E_POINTER;*effect=update_drop_target(keys,pt,*effect,1);return S_OK;}
static HRESULT WINAPI drop_leave(TreeDrop *self){(void)self;end_tree_drop();return S_OK;}
static HRESULT WINAPI drop_finish(TreeDrop *self,DragData *data,DWORD keys,POINT pt,DWORD *effect){
    (void)self;if(!effect)return E_POINTER;DWORD allowed=*effect&drop_allowed&7u;*effect=0;
    if(drop_session&&data){
        DWORD selected=update_drop_target(keys,pt,allowed,0);NavNode *n=tree_node(drop_node);
        if(n&&(n->kind==NODE_FAVORITES||n->kind==NODE_FAVORITE_LINK)&&selected&&drop_folder_candidate){
            BOOL partial=0;DWORD created=0;drop_viewport=capture_favorite_viewport();
            FavoriteEntry *entries=save_dropped_favorites(data,&created,&partial);
            if(created){
                clear_drop_marks();DWORD inserted=insert_dropped_favorites(entries,drop_node,drop_insert_after);
                *effect=favorite_effect(allowed,1);drop_favorite_added=1;
                if(inserted!=created){queue_favorite_refresh(1);partial=1;}
                set_status(active,partial?L"Einige Favoriten konnten nicht erstellt oder angezeigt werden.":L"Favoriten hinzugefügt.");
            }else set_status(active,L"Favoriten konnten nicht erstellt werden.");
        }else if(n&&n->kind==NODE_FAVORITE_LINK&&selected&&!drop_folder_candidate){
            TreeDrop *target=shell_drop_target(drop_node);DWORD native_effect=allowed;
            if(target){
                if(!FAILED(target->v->DragEnter(target,data,keys,pt,&native_effect))&&native_effect){
                    if(!FAILED(target->v->Drop(target,data,keys,pt,&native_effect))) *effect=native_effect&allowed;
                }else target->v->DragLeave(target);
                target->v->Release(target);
            }
        }else if(n&&n->kind==NODE_SHELL&&drop_delegate&&selected){
            TreeDrop *target=drop_delegate;drop_delegate=NULL;DWORD native_effect=allowed;
            if(!FAILED(target->v->Drop(target,data,keys,pt,&native_effect))){*effect=native_effect&allowed;if(*effect)drop_refresh_pending=1;}
            target->v->Release(target);
        }
    }
    end_tree_drop();return S_OK;
}
static const TreeDropVtbl tree_drop_vtable={drop_qi,drop_addref,drop_release,drop_enter,drop_over,drop_leave,drop_finish};
static TreeDrop tree_drop_object={&tree_drop_vtable};
static HRESULT register_tree_drop(void){HRESULT hr=RegisterDragDrop(tree_host,&tree_drop_object);drop_registered=!FAILED(hr);return hr;}
static void revoke_tree_drop(void){if(drop_registered&&tree_host)RevokeDragDrop(tree_host);drop_registered=0;end_tree_drop();}
