#ifndef EXPLORER2_FRIENDLY_ADDRESS_H
#define EXPLORER2_FRIENDLY_ADDRESS_H
/* Parsing names remain unchanged internally. Only display and aliases differ. */
static const WCHAR computer_path[]=L"::{20D04FE0-3AEA-1069-A2D8-08002B30309D}";
static const WCHAR computer_name[]=L"Computer";
static const WCHAR favorites_path[]=L"::{323CA680-C24D-4099-B94D-446DD2D7249E}";
static const WCHAR favorites_name[]=L"Favoriten";
static const WCHAR recent_places_path[]=L"::{22877A6D-37A1-461A-91B0-DBDA5AAEBC99}";
static const WCHAR recent_places_name[]=L"Kürzlich";
static int address_ascii_lower(int c){return c>=L'A'&&c<=L'Z'?c+L'a'-L'A':c;}
static int namespace_address(LPCWSTR path){
    /* Also accept Shell's alternate shell::: prefix, case-insensitively. */
    if(!path||!*path)return 0;
    if(path[0]==L':'&&path[1]==L':'&&path[2]==L'{')return 1;
    LPCWSTR prefix=L"shell:";
    while(*prefix){if(!*path||address_ascii_lower(*path)!=*prefix)return 0;path++;prefix++;}
    return 1;
}
static LPCWSTR address_namespace_key(LPCWSTR path){
    if(!path)return L"";
    LPCWSTR p=path,prefix=L"shell:";
    while(*prefix&&*p&&address_ascii_lower(*p)==*prefix){p++;prefix++;}
    return !*prefix&&namespace_address(p)?p:path;
}
static LPCWSTR friendly_special_name(LPCWSTR path){
    LPCWSTR key=address_namespace_key(path);
    if(!lstrcmpiW(key,computer_path))return computer_name;
    if(!lstrcmpiW(key,favorites_path))return favorites_name;
    if(!lstrcmpiW(key,recent_places_path))return recent_places_name;
    return 0;
}
static LPCWSTR friendly_address(LPCWSTR path,LPCWSTR shell_label){
    LPCWSTR special=friendly_special_name(path);if(special)return special;
    if(namespace_address(path)||!*path)return shell_label&&*shell_label&&!namespace_address(shell_label)?shell_label:L"Ordner";
    return path;
}
static LPCWSTR resolve_address_alias(LPCWSTR text){
    if(!lstrcmpiW(text,computer_name))return computer_path;
    if(!lstrcmpiW(text,favorites_name)||!lstrcmpiW(text,L"Favorites"))return favorites_path;
    if(!lstrcmpiW(text,recent_places_name)||!lstrcmpiW(text,L"Recent Places"))return recent_places_path;
    return text;
}
#endif
