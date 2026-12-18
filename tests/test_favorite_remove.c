/* Exercise the exact removal policy and action against mocked Win32 calls. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint16_t WCHAR;
typedef const WCHAR *LPCWSTR;
typedef WCHAR *LPWSTR;
typedef uint32_t DWORD,UINT;
typedef int32_t LONG;
typedef uintptr_t UINT_PTR;
typedef int BOOL;
typedef void *HANDLE,*HWND,*HMENU;
typedef struct {LONG x,y;} POINT;
#define DLL
#define WINAPI
#define PATH_CAP 32768
#define MB_OK 0
#define MB_ICONWARNING 0x30
#define MF_STRING 0
#define TPM_RETURNCMD 0x100
#define TPM_NONOTIFY 0x80
#define TPM_RIGHTBUTTON 2
static int lstrlenW(LPCWSTR s){int n=0;while(s[n])n++;return n;}
static WCHAR fold(WCHAR c){return c>=L'A'&&c<=L'Z'?c+32:c;}
static int lstrcmpiW(LPCWSTR a,LPCWSTR b){while(*a&&fold(*a)==fold(*b)){a++;b++;}return (int)fold(*a)-(int)fold(*b);}
static LPWSTR lstrcpynW(LPWSTR d,LPCWSTR s,int cap){int i=0;while(i<cap-1&&s[i]){d[i]=s[i];i++;}d[i]=0;return d;}
#include "favorite_visibility.inc"
static BOOL registry_fail;
static int saved_defaults,registry_writes;
static WCHAR saved_hidden[260];
LONG RegGetValueW(HANDLE h,LPCWSTR key,LPCWSTR name,DWORD mask,DWORD *type,void *data,DWORD *size){
    assert(h==FAVORITE_HKCU&&mask==0x10&&!type&&*size==4);
    DWORD value=0;
    if(!lstrcmpiW(key,favorite_settings_key)){
        if(!lstrcmpiW(name,L"HideRecentFallback"))value=!!(saved_defaults&1);
        else if(!lstrcmpiW(name,L"HideDesktopFallback"))value=!!(saved_defaults&2);else assert(0);
    }else{assert(!lstrcmpiW(key,favorite_hidden_files_key));value=*saved_hidden&&!lstrcmpiW(name,saved_hidden);}
    if(!value)return 2;
    *(DWORD*)data=value;return 0;
}
LONG RegSetKeyValueW(HANDLE h,LPCWSTR key,LPCWSTR name,DWORD type,const void *data,DWORD size){
    assert(h==FAVORITE_HKCU&&type==4&&size==4&&*(const DWORD*)data==1);registry_writes++;
    if(registry_fail)return 5;
    if(!lstrcmpiW(key,favorite_settings_key)){
        if(!lstrcmpiW(name,L"HideRecentFallback"))saved_defaults|=1;
        else if(!lstrcmpiW(name,L"HideDesktopFallback"))saved_defaults|=2;else assert(0);
    }else{assert(!lstrcmpiW(key,favorite_hidden_files_key));lstrcpynW(saved_hidden,name,260);}
    return 0;
}
static HWND mainwin=(HWND)1;
static int closing,mutating,navigation_depth,menu_loop,menu_preparing,menu_command_running,active;
static struct {BOOL favorite_view;} tabs[4];
static int choice=1,answer=6,confirmations,warnings,delete_calls,attr_calls,refreshes[4],tree_refresh,tree_sync,counts,menus;
static BOOL delete_ok=1,no_directory,change_attrs;
static DWORD attrs;
static WCHAR expected[PATH_CAP];
static WCHAR directory[]=L"C:\\Users\\Test\\Links";
static LPWSTR links_directory(void){return no_directory?NULL:directory;}
static void CoTaskMemFree(void *p){assert(p==directory);}
static DWORD GetFileAttributesW(LPCWSTR p){assert(!lstrcmpiW(p,expected));attr_calls++;return change_attrs&&attr_calls>=2?FAVORITE_ATTR_DIRECTORY:attrs;}
static BOOL DeleteFileW(LPCWSTR p){assert(!lstrcmpiW(p,expected)&&attr_calls>=2&&answer==6);delete_calls++;return delete_ok;}
static int MessageBoxW(HWND h,LPCWSTR message,LPCWSTR title,UINT flags){assert(h==mainwin&&*message&&*title);if(flags&4){assert(flags&0x100);confirmations++;return answer;}warnings++;return 1;}
static HMENU CreatePopupMenu(void){menus++;return (HMENU)2;}
static int rename_items;
static BOOL AppendMenuW(HMENU h,UINT flags,UINT_PTR id,LPCWSTR text){
    assert(h==(HMENU)2&&flags==0);
    if(id==1)assert(!lstrcmpiW(text,L"&Löschen"));
    else {assert(id==0x7102u&&!lstrcmpiW(text,L"&Umbenennen"));rename_items++;}
    return 1;
}
static UINT TrackPopupMenu(HMENU h,UINT flags,int x,int y,int z,HWND owner,void *rect){assert(h==(HMENU)2&&flags==(TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON)&&x==30&&y==40&&!z&&owner==mainwin&&!rect);assert(navigation_depth==1);return choice;}
static void DestroyMenu(HMENU h){assert(h==(HMENU)2);menus--;}
static BOOL valid(int i){return i>=0&&i<4;}
static int root_of(int i){return i&~1;}
static void refresh_pane(int i){assert(!navigation_depth);refreshes[i]++;}
static void request_favorite_refresh(void){tree_refresh++;}
static void request_tree_sync(void){tree_sync++;}
static void update_item_counts(void){counts++;}
static void forget_removed_favorite(const FavoriteSource *s){assert(s&&!navigation_depth);}
static int lstrcmpW(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b)a++,b++;return *a-*b;}
#include "localization.h"
#include "favorite_remove.inc"
static FavoriteSource src(LPCWSTR filename,int kind,int priority){FavoriteSource s={0};lstrcpynW(s.filename,filename,260);s.kind=kind;s.priority=priority;return s;}
static void reset(void){
    rename_items=0;
    registry_fail=0;saved_defaults=registry_writes=0;saved_hidden[0]=0;favorite_hidden_defaults_session=0;
    closing=mutating=navigation_depth=menu_loop=menu_preparing=menu_command_running=0;active=1;
    choice=1;answer=6;confirmations=warnings=delete_calls=attr_calls=tree_refresh=tree_sync=counts=menus=0;
    delete_ok=1;no_directory=change_attrs=0;attrs=0x80;memset(refreshes,0,sizeof(refreshes));
    tabs[0].favorite_view=1;tabs[1].favorite_view=0;tabs[2].favorite_view=1;tabs[3].favorite_view=0;
    lstrcpynW(expected,L"C:\\Users\\Test\\Links\\Project.lnk",PATH_CAP);
}
int main(void){
    unsigned safety=0;
    FavoriteSource link=src(L"Project.lnk",FAVORITE_SHORTCUT,3),real=src(L"Real Folder",FAVORITE_HIDE_ONLY,3),recent=src(L"",FAVORITE_SYNTHETIC,0),desktop=src(L"",FAVORITE_SYNTHETIC,2);
    const LPCWSTR bad[]={L"",L".",L"..",L"..\\Project.lnk",L"C:\\Project.lnk",L"*.lnk",L"Project?.lnk",L"Project.lnk ",L"Project.lnk.",L"a/b.lnk",L"a:b.lnk",L"bad\".lnk",L"bad<.lnk",L"bad>.lnk",L"bad|.lnk",L"x\t.lnk"};
    for(unsigned i=0;i<sizeof(bad)/sizeof(*bad);i++){
        FavoriteSource malformed=src(bad[i],FAVORITE_SHORTCUT,3);assert(!favorite_safe_filename(bad[i]));
        assert(!favorite_build_source_path(favorite_removal_path,PATH_CAP,directory,bad[i]));assert(!favorite_can_delete(&malformed,0));safety++;
    }
    for(DWORD a=0;a<2048;a++){
        assert(!!favorite_can_delete(&link,a)==!(a&(FAVORITE_ATTR_DIRECTORY|FAVORITE_ATTR_REPARSE)));
        assert(!favorite_can_delete(&real,a));assert(!favorite_can_delete(&recent,a));safety+=3;
    }
    assert(!favorite_can_delete(&link,FAVORITE_BAD_ATTRIBUTES));
    assert(favorite_is_shortcut_name(L"Kürzlich.LNK"));assert(!favorite_is_shortcut_name(L"real.txt"));
    assert(favorite_build_source_path(favorite_removal_path,PATH_CAP,L"C:\\Links\\",L"A.lnk"));assert(!lstrcmpiW(favorite_removal_path,L"C:\\Links\\A.lnk"));
    assert(!favorite_build_source_path(favorite_removal_path,4,L"C:\\Links",L"A.lnk"));
    reset();run_favorite_context(link,(POINT){30,40});assert(delete_calls==1&&confirmations==1&&!warnings&&!registry_writes&&tree_refresh==1&&tree_sync==1&&counts==1&&refreshes[0]==1&&!refreshes[1]&&!refreshes[2]&&!menus&&!navigation_depth&&!menu_command_running);
    reset();choice=0;assert(!run_favorite_context(link,(POINT){30,40}));assert(!delete_calls&&!confirmations&&!tree_refresh&&!menus);
    reset();choice=TREE_RENAME_COMMAND;assert(run_favorite_context(link,(POINT){30,40}));
    assert(rename_items==1&&!delete_calls&&!confirmations&&!navigation_depth&&!menus);
    reset();choice=TREE_RENAME_COMMAND;assert(!run_favorite_context(recent,(POINT){30,40}));
    assert(!rename_items&&!delete_calls&&!confirmations&&!navigation_depth&&!menus);
    reset();answer=7;run_favorite_context(link,(POINT){30,40});assert(!delete_calls&&confirmations==1&&!warnings&&!tree_refresh);
    reset();attrs=FAVORITE_ATTR_DIRECTORY;assert(!remove_favorite(&link)&&!delete_calls&&!confirmations&&warnings==1);
    reset();attrs=FAVORITE_ATTR_REPARSE;assert(!remove_favorite(&link)&&!delete_calls&&!confirmations&&warnings==1);
    reset();attrs=FAVORITE_BAD_ATTRIBUTES;assert(!remove_favorite(&link)&&!delete_calls&&warnings==1);
    reset();change_attrs=1;assert(!remove_favorite(&link)&&!delete_calls&&confirmations==1&&warnings==1);
    reset();delete_ok=0;assert(!remove_favorite(&link)&&delete_calls==1&&warnings==1&&!registry_writes);
    reset();no_directory=1;assert(!remove_favorite(&link)&&!attr_calls&&!delete_calls&&warnings==1);
    reset();assert(remove_favorite(&real)&&!delete_calls&&!attr_calls&&favorite_read_hidden(favorite_hidden_files_key,L"Real Folder"));assert(!favorite_default_hidden(0)&&!favorite_default_hidden(2));
    reset();registry_fail=1;assert(!remove_favorite(&real)&&!delete_calls&&warnings==1);
    reset();assert(remove_favorite(&recent)&&!delete_calls&&!attr_calls&&favorite_default_hidden(0)&&!favorite_default_hidden(2));favorite_hidden_defaults_session=0;assert(favorite_default_hidden(0));assert(remove_favorite(&desktop)&&favorite_default_hidden(2));favorite_hidden_defaults_session=0;assert(favorite_default_hidden(2));
    reset();link.priority=1;assert(remove_favorite(&link)&&delete_calls==1&&favorite_default_hidden(0));favorite_hidden_defaults_session=0;assert(favorite_default_hidden(0));
    reset();registry_fail=1;assert(remove_favorite(&recent)&&favorite_default_hidden(0)&&warnings==1&&!delete_calls);favorite_hidden_defaults_session=0;assert(!favorite_default_hidden(0));
    reset();answer=7;assert(!remove_favorite(&recent)&&!favorite_default_hidden(0)&&!registry_writes);
    reset();navigation_depth=1;run_favorite_context(link,(POINT){30,40});assert(!menus&&!confirmations&&!delete_calls&&navigation_depth==1);
    printf("Favorites removal: %u file-safety assertions; context cancellation, directory/reparse protection, delete failures, default persistence, private hiding and pane refresh passed.\n",safety);
    return 0;
}
