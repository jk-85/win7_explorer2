#ifndef EXPLORER2_KNOWN_FOLDER_NAMES_H
#define EXPLORER2_KNOWN_FOLDER_NAMES_H
/* Only the two reported folders are given special treatment. */
enum { KNOWN_NONE, KNOWN_DESKTOP, KNOWN_DOWNLOADS };
static int known_folder_name(LPCWSTR s){
    if(!s)return KNOWN_NONE;
    if(!lstrcmpiW(s,L"Desktop")||!lstrcmpiW(s,L"shell:Desktop")||
       !lstrcmpiW(s,L"::{B4BFCC3A-DB2C-424C-B029-7FE99A87C641}")||
       !lstrcmpiW(s,L"shell:::{B4BFCC3A-DB2C-424C-B029-7FE99A87C641}"))return KNOWN_DESKTOP;
    if(!lstrcmpiW(s,L"Downloads")||!lstrcmpiW(s,L"shell:Downloads")||
       !lstrcmpiW(s,L"::{374DE290-123F-4565-9164-39C4925E467B}")||
       !lstrcmpiW(s,L"shell:::{374DE290-123F-4565-9164-39C4925E467B}"))return KNOWN_DOWNLOADS;
    return KNOWN_NONE;
}
#endif
