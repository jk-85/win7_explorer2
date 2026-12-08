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
/* Only exact namespace identifiers; never match ordinary paths by basename. */
static LPCWSTR win10_known_this_pc(int kind){
    return kind==KNOWN_DESKTOP?L"::{20D04FE0-3AEA-1069-A2D8-08002B30309D}\\::{B4BFCC3A-DB2C-424C-B029-7FE99A87C641}":L"::{20D04FE0-3AEA-1069-A2D8-08002B30309D}\\::{088E3905-0323-4B02-9826-5D99428E115F}";
}
static int win10_known_folder_alias(LPCWSTR s){
    if(!s)return KNOWN_NONE;
    if(!lstrcmpiW(s,win10_known_this_pc(KNOWN_DESKTOP)))return KNOWN_DESKTOP;
    if(!lstrcmpiW(s,win10_known_this_pc(KNOWN_DOWNLOADS))||!lstrcmpiW(s,L"::{088E3905-0323-4B02-9826-5D99428E115F}")||!lstrcmpiW(s,L"shell:::{088E3905-0323-4B02-9826-5D99428E115F}")||!lstrcmpiW(s,L"::{20D04FE0-3AEA-1069-A2D8-08002B30309D}\\::{374DE290-123F-4565-9164-39C4925E467B}"))return KNOWN_DOWNLOADS;
    return KNOWN_NONE;
}
#endif
