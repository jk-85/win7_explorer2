/* Per-user Explorer2 setting, not a Windows UI-language setting. */
static const WCHAR language_setting_name[]=L"LanguageEnglish";
static void load_language_preference(void){
    DWORD value=0,size=sizeof(value);
    LONG result=RegGetValueW(FAVORITE_HKCU,scroll_settings_key,language_setting_name,0x10u,NULL,&value,&size);
    /* Windows display language, not its date/number locale. The two
       available translations are German and English; non-German falls
       back to English. A valid explicit choice always takes precedence. */
    if(result==0&&size==sizeof(value)&&value<=1)ui_english=value==1;
    else ui_english=(GetUserDefaultUILanguage()&0x03ffu)!=0x0007u;
}
static BOOL save_language_preference(void){
    DWORD value=ui_english?1u:0u;
    return RegSetKeyValueW(FAVORITE_HKCU,scroll_settings_key,language_setting_name,4,&value,sizeof(value))==0;
}
