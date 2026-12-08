#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint16_t WCHAR;typedef const WCHAR *LPCWSTR;typedef int BOOL;
static WCHAR fold(WCHAR x){return x>=L'A'&&x<=L'Z'?x+32:x==L'Ö'?L'ö':x;}
static int lstrcmpiW(LPCWSTR a,LPCWSTR b){while(*a&&fold(*a)==fold(*b)){a++;b++;}return (int)fold(*a)-(int)fold(*b);}
#include "favorite_context_policy.h"
int main(void){
    const LPCWSTR deletion[]={L"delete",L"DELETE",L"permanentdelete",L"deletepermanently",L"recycle",L"erase",L"remove",L"Löschen",L"&Löschen\tEntf",L"&Delete...",L"Endgültig löschen"};
    const LPCWSTR allowed[]={L"open",L"explore",L"copy",L"cut",L"paste",L"properties",L"rename",L"link",L"opennewwindow",L"share"};
    for(unsigned i=0;i<sizeof(deletion)/sizeof(*deletion);i++)assert(favorite_context_action(deletion[i],L"")==FAVORITE_MENU_REMOVE);
    for(unsigned i=0;i<sizeof(allowed)/sizeof(*allowed);i++){
        assert(favorite_context_action(allowed[i],L"Normal")==FAVORITE_MENU_NATIVE);
        assert(favorite_context_action(allowed[i],L"&Löschen\tEntf")==FAVORITE_MENU_REMOVE);
        assert(favorite_context_action(allowed[i],L"&Delete")==FAVORITE_MENU_REMOVE);
    }
    assert(favorite_context_action(L"",L"Unknown")==FAVORITE_MENU_BLOCK);
    assert(favorite_context_action(NULL,L"Unknown")==FAVORITE_MENU_BLOCK);
    assert(favorite_context_action(L"shred",L"Shred")==FAVORITE_MENU_BLOCK);
    assert(favorite_context_action(L"",L"&Delete")==FAVORITE_MENU_REMOVE);
    puts("Favorites context policy: native Delete aliases, German/English labels, safe standard verbs, unknown/extension verbs blocked passed.");return 0;
}
