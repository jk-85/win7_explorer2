/* Host-side test of the exact ordering/filter functions in the Windows build.
   clang -std=c11 -fshort-wchar -O2 -Wall -Wextra -Werror test_favorites.c -o /tmp/test_favorites */
#include <assert.h>
#include <stdio.h>
typedef unsigned short WCHAR;
typedef const WCHAR *LPCWSTR;
typedef int BOOL;
typedef unsigned int DWORD;
static int lstrlenW(LPCWSTR s){int n=0;while(s[n])n++;return n;}
static WCHAR fold(WCHAR c){if(c>=L'A'&&c<=L'Z')return c+32;if(c==L'Ü')return L'ü';return c;}
static int lstrcmpiW(LPCWSTR a,LPCWSTR b){while(*a&&fold(*a)==fold(*b)){a++;b++;}return (int)fold(*a)-(int)fold(*b);}
#include "favorites_order.h"
int main(void){
    assert(favorite_name_priority(L"Kürzlich")==0);
    assert(favorite_name_priority(L"KÜRZLICH")==0);
    assert(favorite_name_priority(L"RecentPlaces")==1);
    assert(favorite_name_priority(L"Zuletzt besucht")==1);
    assert(favorite_name_priority(L"Desktop")==2);
    assert(favorite_name_priority(L"Downloads")==3);
    assert(favorite_name_priority(L"Aardvark")==3);
    assert(favorite_before_or_equal(0,L"Kürzlich",2,L"Desktop"));
    assert(favorite_before_or_equal(2,L"Desktop",3,L"Aardvark"));
    assert(!favorite_before_or_equal(3,L"Aardvark",2,L"Desktop"));
    assert(favorite_before_or_equal(3,L"Archiv",3,L"Downloads"));
    assert(!favorite_before_or_equal(3,L"Downloads",3,L"Archiv"));
    for(DWORD attr=0;attr<256;attr++){
        assert(!favorite_visible_file(L"desktop.ini",attr));
        assert(!favorite_visible_file(L"DESKTOP.INI",attr));
        assert(!favorite_visible_file(L".",attr));
        assert(!favorite_visible_file(L"..",attr));
        assert(favorite_visible_file(L"Kürzlich.lnk",attr));
        assert(favorite_visible_file(L"Desktop.LNK",attr));
        assert(favorite_visible_file(L"Downloads.lnk",attr));
    }
    assert(favorite_visible_file(L"A folder",0x10));
    assert(!favorite_visible_file(L"file.txt",0));
    puts("Favorites priority, alphabetical remainder, and 1792 attribute/filter assertions passed.");return 0;
}
