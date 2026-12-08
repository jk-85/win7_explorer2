/* Host-side unit tests for non-destructive Favorites effect and name policy. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef unsigned short WCHAR;
typedef const WCHAR *LPCWSTR;
typedef WCHAR *LPWSTR;
typedef unsigned int DWORD;
typedef int BOOL;
static int lstrlenW(LPCWSTR s){int n=0;while(s[n])n++;return n;}
static WCHAR fold(WCHAR c){return c>=L'A'&&c<=L'Z'?c+32:c;}
static int lstrcmpiW(LPCWSTR a,LPCWSTR b){while(*a&&fold(*a)==fold(*b)){a++;b++;}return (int)fold(*a)-(int)fold(*b);}
#include "tree_drop_policy.h"
int main(void){
    unsigned checks=0;
    for(DWORD allowed=0;allowed<256;allowed++)for(BOOL folders=0;folders<=1;folders++){
        DWORD effect=favorite_effect(allowed,folders);
        assert(!(effect&DROP_MOVE));assert(!(effect&~allowed));
        assert(effect==(!folders?DROP_NONE:(allowed&DROP_LINK)?DROP_LINK:(allowed&DROP_COPY)?DROP_COPY:DROP_NONE));checks++;
    }
    const struct {LPCWSTR input,expected;} cases[]={
        {L"Projekte",L"Projekte"},{L"C:\\",L"C__"},{L"a:b/c\\d*?<>|\"",L"a_b_c_d______"},
        {L"Test.  ",L"Test"},{L"...",L"Ordner"},{L"",L"Ordner"},
        {L"CON",L"_CON"},{L"nul.txt",L"_nul.txt"},{L"COM9",L"_COM9"},
        {L"lpt1.abc",L"_lpt1.abc"},{L"COM10",L"COM10"},{L"CONOUT$",L"_CONOUT$"},
        {L"Kürzlich",L"Kürzlich"},{L"desktop.ini",L"desktop.ini"}
    };
    WCHAR name[164];
    for(unsigned i=0;i<sizeof(cases)/sizeof(*cases);i++){
        favorite_basename(cases[i].input,name);
        assert(lstrlenW(name)==lstrlenW(cases[i].expected));assert(!memcmp(name,cases[i].expected,(lstrlenW(name)+1)*sizeof(WCHAR)));checks++;
    }
    WCHAR longname[300];for(int i=0;i<299;i++)longname[i]=L'a';longname[299]=0;
    favorite_basename(longname,name);assert(lstrlenW(name)==160);checks++;
    printf("%u Favorites drop-policy and filename tests passed.\n",checks);return 0;
}
