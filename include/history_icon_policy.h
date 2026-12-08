#ifndef EXPLORER2_HISTORY_ICON_POLICY_H
#define EXPLORER2_HISTORY_ICON_POLICY_H
/* Classify only the stored string. Never resolve a path while painting a
   history list. Drive mappings are detected from local registry data. */
enum {HIST_FOLDER,HIST_DRIVE,HIST_MAPPED_DRIVE,HIST_SERVER,HIST_SHARE,HIST_ZIP,HIST_7Z,HIST_COMPUTER,HIST_ICON_COUNT};
static BOOL history_separator(WCHAR c){return c==L'\\'||c==L'/';}
static int history_drive_letter(LPCWSTR path){
    if(!path||!*path||path[1]!=L':')return -1;WCHAR c=path[0];if(c>=L'a'&&c<=L'z')c-=L'a'-L'A';return c>=L'A'&&c<=L'Z'?c-L'A':-1;
}
static int history_icon_kind(LPCWSTR path,BOOL mapped){
    if(!path||!*path)return HIST_FOLDER;
    int n=lstrlenW(path);while(n&&history_separator(path[n-1]))n--;
    if(n==2&&history_drive_letter(path)>=0)return mapped?HIST_MAPPED_DRIVE:HIST_DRIVE;
    if(n>=2&&history_separator(path[0])&&history_separator(path[1])&&path[2]!=L'?'&&path[2]!=L'.'){
        int components=0;BOOL in_component=0;
        for(int i=2;i<n;i++){if(history_separator(path[i]))in_component=0;else if(!in_component){components++;in_component=1;}}
        if(components<=1)return HIST_SERVER;if(components==2)return HIST_SHARE;
    }
    if(n>=4&&!history_separator(path[n-1])){
        WCHAR ext[5]={path[n-4],path[n-3],path[n-2],path[n-1],0};
        if(!lstrcmpiW(ext,L".zip"))return HIST_ZIP;
    }
    if(n>=3){WCHAR ext[4]={path[n-3],path[n-2],path[n-1],0};if(!lstrcmpiW(ext,L".7z"))return HIST_7Z;}
    if(!lstrcmpiW(path,L"::{20D04FE0-3AEA-1069-A2D8-08002B30309D}")||!lstrcmpiW(path,L"Computer"))return HIST_COMPUTER;
    return HIST_FOLDER;
}
#endif
