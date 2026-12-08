/* Native desktop history dispatch. Windows Explorer keeps the undo stack for
   the user session. These legacy Shell view command IDs are not a documented
   undo API. Find the desktop view (including the Win10 WorkerW layout), never
   a random Explorer folder, and queue just one command without stealing focus. */
DLL HWND WINAPI GetShellWindow(void);
DLL HWND WINAPI FindWindowExW(HWND,HWND,LPCWSTR,LPCWSTR);
DLL DWORD WINAPI GetWindowThreadProcessId(HWND,DWORD*);
#define SHELL_HISTORY_UNDO 28699u
#define SHELL_HISTORY_REDO 28704u
static BOOL history_same_process(HWND h,DWORD pid){
    DWORD actual=0;
    return h&&pid&&GetWindowThreadProcessId(h,&actual)&&actual==pid;
}
static HWND history_child_view(HWND parent,DWORD pid){
    if(!history_same_process(parent,pid))return NULL;
    HWND view=FindWindowExW(parent,NULL,L"SHELLDLL_DefView",NULL);
    return history_same_process(view,pid)?view:NULL;
}
static HWND history_worker_view(HWND parent,DWORD pid){
    HWND worker=NULL;
    /* The desktop view can be hosted in a WorkerW instead of Progman. */
    for(int i=0;i<512;i++){
        worker=FindWindowExW(parent,worker,L"WorkerW",NULL);
        if(!worker)break;
        HWND view=history_child_view(worker,pid);if(view)return view;
    }
    return NULL;
}
static HWND desktop_history_view(void){
    HWND shell=GetShellWindow();DWORD pid=0;
    if(!shell||!GetWindowThreadProcessId(shell,&pid)||!pid)return NULL;
    HWND view=history_child_view(shell,pid);if(view)return view;
    view=history_worker_view(shell,pid);if(view)return view;
    return history_worker_view(NULL,pid);
}
static BOOL desktop_history_dispatch(BOOL redo){
    HWND view=desktop_history_view();
    return view&&PostMessageW(view,WM_COMMAND,redo?SHELL_HISTORY_REDO:SHELL_HISTORY_UNDO,0);
}
