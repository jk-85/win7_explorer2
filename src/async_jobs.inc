/* All blocking preparation happens in private worker apartments. The UI owns
   the queue, HWNDs, browser objects and result application. Workers receive only
   private data/PIDL copies; a zero-timeout wait publishes completed results. */
DLL void *WINAPI CoTaskMemAlloc(UINT_PTR);
DLL HANDLE WINAPI CreateThread(void*,UINT_PTR,DWORD (WINAPI *)(void*),void*,DWORD,DWORD*);
DLL DWORD WINAPI WaitForSingleObject(HANDLE,DWORD);
DLL BOOL WINAPI CloseHandle(HANDLE);
DLL BOOL WINAPI CancelSynchronousIo(HANDLE);
DLL BOOL WINAPI SetThreadErrorMode(DWORD,DWORD*);
typedef struct AsyncJob AsyncJob;
struct AsyncJob {
    AsyncJob *next;
    HANDLE thread;
    void (*work)(AsyncJob*);
    void (*finish)(AsyncJob*);
    void (*dispose)(AsyncJob*);
    HRESULT result;
    unsigned lane;
    BOOL cancelled;
};
enum {ASYNC_NAV,ASYNC_TREE,ASYNC_ICON,ASYNC_METADATA,ASYNC_FAVORITE,ASYNC_ARCHIVE,ASYNC_LANES};
static const unsigned async_limits[ASYNC_LANES]={8,4,4,2,4,1};
static unsigned async_running[ASYNC_LANES];
static AsyncJob *async_head,*async_tail;
static BOOL async_polling;
static DWORD WINAPI async_worker(void *arg){
    AsyncJob *j=arg;
    DWORD previous=0;SetThreadErrorMode(0x8001u,&previous);
    HRESULT hr=OleInitialize(NULL);j->result=hr;
    if(!FAILED(hr)){j->work(j);OleUninitialize();}
    SetThreadErrorMode(previous,NULL);return 0;
}
static void async_submit(AsyncJob *j){
    j->next=NULL;j->thread=NULL;j->result=E_FAIL;j->cancelled=0;
    if(async_tail)async_tail->next=j;else async_head=j;
    async_tail=j;
}
static void async_cancel(AsyncJob *j){
    if(!j||j->cancelled)return;
    j->cancelled=1;
    if(j->thread)CancelSynchronousIo(j->thread); /* best effort; never join */
}
static void async_poll(void){
    if(async_polling||archive_ole_drag||closing||mutating||navigation_depth||menu_loop||menu_preparing||menu_command_running)return;
    async_polling=1;
    AsyncJob **link=&async_head,*previous=NULL;
    while(*link){
        AsyncJob *j=*link;BOOL complete=0;
        /* An enumeration can replace the row containing the native editor. */
        if(tree_edit_item&&j->lane==ASYNC_TREE&&!j->cancelled){previous=j;link=&j->next;continue;}
        if(j->thread){
            if(WaitForSingleObject(j->thread,0)==0){CloseHandle(j->thread);j->thread=NULL;async_running[j->lane]--;complete=1;}
        }else if(j->cancelled)complete=1;
        else if(async_running[j->lane]<async_limits[j->lane]){
            j->thread=CreateThread(NULL,0,async_worker,j,0,NULL);
            if(j->thread)async_running[j->lane]++;else complete=1;
        }
        if(!complete){previous=j;link=&j->next;continue;}
        *link=j->next;if(async_tail==j)async_tail=previous;
        if(!j->cancelled)j->finish(j);
        j->dispose(j);
        if(closing||mutating||navigation_depth||menu_loop||menu_preparing||menu_command_running)break;
        /* A callback may append new jobs, but does not unlink queued jobs. */
    }
    async_polling=0;
}
static void async_shutdown(void){
    AsyncJob *j=async_head;async_head=async_tail=NULL;
    while(j){AsyncJob *next=j->next;async_cancel(j);
        if(j->thread){
            if(WaitForSingleObject(j->thread,0)==0){CloseHandle(j->thread);j->thread=NULL;j->dispose(j);}
            /* Running worker owns its private memory until process exit. Do
               not free it or wait for an offline server during WM_CLOSE. */
            else CloseHandle(j->thread);
        }else j->dispose(j);
        j=next;
    }
}
