/* Private Explorer2 settings, not the Windows Explorer registry settings. */
#include "favorite_remove_policy.h"
#define FAVORITE_HKCU ((HANDLE)(UINT_PTR)(long long)(LONG)0x80000001u)
DLL LONG WINAPI RegGetValueW(HANDLE,LPCWSTR,LPCWSTR,DWORD,DWORD*,void*,DWORD*);
DLL LONG WINAPI RegSetKeyValueW(HANDLE,LPCWSTR,LPCWSTR,DWORD,const void*,DWORD);
static const WCHAR favorite_settings_key[]=L"Software\\Explorer2\\Favorites";
static const WCHAR favorite_hidden_files_key[]=L"Software\\Explorer2\\Favorites\\HiddenEntries";
static int favorite_hidden_defaults_session;
static BOOL favorite_read_hidden(LPCWSTR key,LPCWSTR name){
    DWORD value=0,size=sizeof(value);
    return RegGetValueW(FAVORITE_HKCU,key,name,0x10u,NULL,&value,&size)==0&&size==sizeof(value)&&value!=0;
}
static BOOL favorite_write_hidden(LPCWSTR key,LPCWSTR name){
    DWORD value=1;return RegSetKeyValueW(FAVORITE_HKCU,key,name,4,&value,sizeof(value))==0;
}
static LPCWSTR favorite_default_setting(int bit){return bit==1?L"HideRecentFallback":L"HideDesktopFallback";}
static BOOL favorite_default_hidden(int priority){
    int bit=favorite_default_bit(priority);
    return bit&&((favorite_hidden_defaults_session&bit)||favorite_read_hidden(favorite_settings_key,favorite_default_setting(bit)));
}
static BOOL favorite_hide_default(int priority){
    int bit=favorite_default_bit(priority);if(!bit)return 1;
    favorite_hidden_defaults_session|=bit;
    return favorite_write_hidden(favorite_settings_key,favorite_default_setting(bit));
}
