/* Exercise the exact namespace-name and native travel-history state policies. */
#include <assert.h>
#include <stdio.h>
typedef unsigned short WCHAR;
typedef const WCHAR *LPCWSTR;
static WCHAR fold(WCHAR c){if(c>=L'A'&&c<=L'Z')return c+32;if(c==L'Ü')return L'ü';return c;}
static int lstrcmpiW(LPCWSTR a,LPCWSTR b){while(*a&&fold(*a)==fold(*b)){a++;b++;}return (int)fold(*a)-(int)fold(*b);}
#include "friendly_address.h"
#include "navigation_history.h"
static void eq(LPCWSTR a,LPCWSTR b){assert(!lstrcmpiW(a,b));}
static void counts(NavigationHistory *h,unsigned back,unsigned forward){assert(h->back==back&&h->forward==forward&&h->pending==NAV_TRAVEL_NORMAL);}
int main(void){
    const LPCWSTR disk=L"C:\\Users\\Test\\Pictures",unc=L"\\\\Server\\Share\\Folder",ext=L"\\\\?\\C:\\LongPath";
    eq(friendly_address(disk,L"Pictures"),disk);eq(friendly_address(unc,L"Folder"),unc);eq(friendly_address(ext,L"LongPath"),ext);
    eq(friendly_address(computer_path,L"This PC"),L"Computer");eq(friendly_address(favorites_path,L"Favorites"),L"Favoriten");
    eq(friendly_address(recent_places_path,L"Recent Places"),L"Kürzlich");
    eq(friendly_address(L"SHELL:::{22877a6d-37a1-461a-91b0-dbda5aaebc99}",L"Recent Places"),L"Kürzlich");
    eq(friendly_address(L"::{11111111-2222-3333-4444-555555555555}",L"Bibliotheken"),L"Bibliotheken");
    eq(friendly_address(L"::{11111111-2222-3333-4444-555555555555}\\Pictures",L"Bilder"),L"Bilder");
    eq(friendly_address(L"shell:Libraries",L"Bibliotheken"),L"Bibliotheken");
    eq(friendly_address(L"::{11111111-2222-3333-4444-555555555555}",L"::{11111111-2222-3333-4444-555555555555}"),L"Ordner");
    eq(friendly_address(L"shell:Unknown",L""),L"Ordner");
    eq(resolve_address_alias(L"KÜRZLICH"),recent_places_path);eq(resolve_address_alias(L"Computer"),computer_path);eq(resolve_address_alias(L"Favoriten"),favorites_path);
    assert(resolve_address_alias(disk)==disk&&resolve_address_alias(unc)==unc);
    eq(address_namespace_key(L"shell:::{22877A6D-37A1-461A-91B0-DBDA5AAEBC99}"),recent_places_path);
    assert(!namespace_address(L"")&&!namespace_address(L":")&&!namespace_address(L"::")&&!namespace_address(L"C:\\Folder")&&!namespace_address(L"shell"));
    assert(namespace_address(L"::{")&&namespace_address(L"SHELL:Desktop"));
    NavigationHistory h,other;nav_history_reset(&h);nav_history_reset(&other);
    nav_history_complete(&h,0,0);counts(&h,0,0);nav_history_complete(&h,1,1);counts(&h,0,0);
    nav_history_complete(&h,1,0);nav_history_complete(&h,1,0);counts(&h,2,0);
    nav_history_begin(&h,NAV_TRAVEL_BACK);nav_history_complete(&h,1,0);counts(&h,1,1);
    nav_history_begin(&h,NAV_TRAVEL_BACK);nav_history_complete(&h,1,0);counts(&h,0,2);
    nav_history_begin(&h,NAV_TRAVEL_FORWARD);nav_history_complete(&h,1,0);counts(&h,1,1);
    nav_history_begin(&h,NAV_TRAVEL_FORWARD);nav_history_failed(&h);counts(&h,1,1);
    nav_history_complete(&h,1,1);counts(&h,1,1);nav_history_complete(&h,1,0);counts(&h,2,0);
    counts(&other,0,0);nav_history_reset(&h);counts(&h,0,0);
    unsigned long cases=0;
    for(unsigned b=0;b<=64;b++)for(unsigned f=0;f<=64;f++)for(unsigned direction=0;direction<3;direction++){
        for(int success=0;success<2;success++)for(int same=0;same<2;same++){
            h=(NavigationHistory){b,f,NAV_TRAVEL_NORMAL};nav_history_begin(&h,direction);
            if(!success){nav_history_failed(&h);counts(&h,b,f);}
            else {nav_history_complete(&h,1,same);
                if(direction==NAV_TRAVEL_BACK)counts(&h,b?b-1:0,f+1);
                else if(direction==NAV_TRAVEL_FORWARD)counts(&h,b+1,f?f-1:0);
                else counts(&h,b+(same?0:1),same?f:0);
            }cases++;
        }
    }
    h=(NavigationHistory){~0u,~0u,0};nav_history_begin(&h,NAV_TRAVEL_BACK);nav_history_complete(&h,1,0);counts(&h,~0u-1,~0u);
    h=(NavigationHistory){~0u,~0u,0};nav_history_complete(&h,1,0);counts(&h,~0u,0);
    printf("Friendly namespace display, Kürzlich alias, filesystem paths, independent panes and %lu travel-history transitions passed.\n",cases);
    return 0;
}
