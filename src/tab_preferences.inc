/* Per-user preference, independent of status bar and scroll settings. */
static const WCHAR tabbar_setting_name[]=L"ShowTabBar";
static void load_tabbar_preference(void){
    DWORD value=1,size=sizeof(value);
    LONG result=RegGetValueW(FAVORITE_HKCU,scroll_settings_key,tabbar_setting_name,0x10u,NULL,&value,&size);
    tabbar_visible=result==0&&size==sizeof(value)&&(value==0||value==1)?value!=0:1;
}
static BOOL save_tabbar_preference(BOOL enabled){
    DWORD value=enabled?1u:0u;
    tabbar_visible=enabled!=0;
    return RegSetKeyValueW(FAVORITE_HKCU,scroll_settings_key,tabbar_setting_name,4,&value,sizeof(value))==0;
}
