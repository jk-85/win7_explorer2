/* Favorites never resolve a target from DragOver. Cache an independently
   verified folder PIDL on a worker; stale/cancelled results are discarded. */
typedef struct {AsyncJob job;HANDLE handle;PIDL source,target;} FavoriteTargetRequest;
/* GetFileAttributesW may fail on an otherwise reachable UNC share root.
   Check directory enumeration on the same worker, never on a drag callback. */
static BOOL favorite_share_root_available(LPCWSTR path){
    if(path[0]!=L'\\'||path[1]!=L'\\')return 0;
    int i=2;while(path[i]&&path[i]!=L'\\')i++;
    if(i==2||!path[i])return 0;int share=++i;while(path[i]&&path[i]!=L'\\')i++;
    if(i==share||(path[i]&&path[i+1]))return 0;
    int n=lstrlenW(path);WCHAR *pattern=CoTaskMemAlloc((UINT_PTR)(n+3)*sizeof(WCHAR));if(!pattern)return 0;
    lstrcpynW(pattern,path,n+3);if(pattern[n-1]!=L'\\')pattern[n++]=L'\\';pattern[n++]=L'*';pattern[n]=0;
    FAV_FIND_DATA fd={0};HANDLE find=FindFirstFileW(pattern,&fd);DWORD error=find==INVALID_HANDLE_VALUE?GetLastError():0;
    if(find!=INVALID_HANDLE_VALUE)FindClose(find);CoTaskMemFree(pattern);
    return find!=INVALID_HANDLE_VALUE||error==2u;
}
static void favorite_target_work(AsyncJob *base){
    FavoriteTargetRequest *r=(FavoriteTargetRequest*)base;
    PIDL p=ILClone(r->source);if(!p)return;
    if(!(win10_compat&&!*(const unsigned short*)p)&&FAILED(resolve_tree_link(&p))){CoTaskMemFree(p);return;}
    LPWSTR path=NULL;BOOL ok=0;
    if(!FAILED(SHGetNameFromIDList(p,SIGDN_FILESYSPATH,&path))&&path&&*path){
        DWORD attrs=GetFileAttributesW(path);
        ok=attrs!=0xffffffffu?(attrs&0x10u)!=0:favorite_share_root_available(path);
    }else{
        NavFolder *folder=NULL;ok=!FAILED(bind_folder(p,&folder))&&folder;
        if(folder)folder->v->Release(folder);
    }
    if(path)CoTaskMemFree(path);
    if(ok){r->target=p;base->result=S_OK;}else CoTaskMemFree(p);
}
static void favorite_target_dispose(AsyncJob *base){
    FavoriteTargetRequest *r=(FavoriteTargetRequest*)base;
    if(r->source)CoTaskMemFree(r->source);if(r->target)CoTaskMemFree(r->target);CoTaskMemFree(r);
}
static void favorite_target_finish(AsyncJob *base){
    FavoriteTargetRequest *r=(FavoriteTargetRequest*)base;NavNode *n=tree_node(r->handle);
    if(!n||n->target_job!=base)return;
    n->target_job=NULL;
    if(n->favorite_target)CoTaskMemFree(n->favorite_target);
    n->favorite_target=r->target;r->target=NULL;
}
static void queue_favorite_target(HANDLE h,NavNode *n){
    if(!n||n->kind!=NODE_FAVORITE_LINK||!n->pidl||n->target_job)return;
    FavoriteTargetRequest *r=CoTaskMemAlloc(sizeof(*r));if(!r)return;*r=(FavoriteTargetRequest){0};
    r->source=ILClone(n->pidl);if(!r->source){CoTaskMemFree(r);return;}
    r->handle=h;r->job.lane=ASYNC_FAVORITE;r->job.work=favorite_target_work;r->job.finish=favorite_target_finish;r->job.dispose=favorite_target_dispose;
    n->target_job=&r->job;async_submit(&r->job);
}
