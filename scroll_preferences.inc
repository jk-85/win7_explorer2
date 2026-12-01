/* Private per-user setting; no change to global Windows mouse settings.
   Persist immediately, so normal close and even a subsequent crash retain it. */
static const WCHAR scroll_settings_key[]=L"Software\\Explorer2";
static const WCHAR scroll_setting_name[]=L"ScrollWindowUnderCursor";
static BOOL scroll_under_cursor=1;
static void load_scroll_preference(void){
    DWORD value=1,size=sizeof(value);
    LONG result=RegGetValueW(FAVORITE_HKCU,scroll_settings_key,scroll_setting_name,0x10u,NULL,&value,&size);
    scroll_under_cursor=result==0&&size==sizeof(value)?value!=0:1;
}
static BOOL save_scroll_preference(BOOL enabled){
    DWORD value=enabled?1u:0u;
    scroll_under_cursor=enabled!=0;
    return RegSetKeyValueW(FAVORITE_HKCU,scroll_settings_key,scroll_setting_name,4,&value,sizeof(value))==0;
}
