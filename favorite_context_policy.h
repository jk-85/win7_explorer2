#ifndef EXPLORER2_FAVORITE_CONTEXT_POLICY_H
#define EXPLORER2_FAVORITE_CONTEXT_POLICY_H
/* A native Delete command must never be passed through to the target.
   Canonical verbs are language-independent; visible labels are a second
   guard for Shell handlers that omit or misreport their canonical verb. */
#define FAVORITE_MENU_BLOCK 0
#define FAVORITE_MENU_NATIVE 1
#define FAVORITE_MENU_REMOVE 2
static BOOL favorite_delete_text(LPCWSTR text){
    WCHAR clean[128];int n=0;
    for(int i=0;text&&text[i]&&text[i]!=L'\t'&&n<127;i++)if(text[i]!=L'&')clean[n++]=text[i];
    while(n&&(clean[n-1]==L' '||clean[n-1]==L'.'||clean[n-1]==0x2026))n--;clean[n]=0;
    LPCWSTR p=clean;while(*p==L' ')p++;
    return !lstrcmpiW(p,L"delete")||!lstrcmpiW(p,L"löschen")||!lstrcmpiW(p,L"loeschen")||
        !lstrcmpiW(p,L"permanently delete")||!lstrcmpiW(p,L"endgültig löschen")||
        !lstrcmpiW(p,L"remove")||!lstrcmpiW(p,L"entfernen");
}
static int favorite_context_action(LPCWSTR verb,LPCWSTR label){
    if(favorite_delete_text(label)||favorite_delete_text(verb)||
       (verb&&(!lstrcmpiW(verb,L"permanentdelete")||!lstrcmpiW(verb,L"deletepermanently")||!lstrcmpiW(verb,L"recycle")||!lstrcmpiW(verb,L"erase"))))return FAVORITE_MENU_REMOVE;
    /* If a handler cannot identify an action, do not invoke its numeric
       command against the real folder. It might be the native Delete verb. */
    static const LPCWSTR safe[]={L"open",L"explore",L"find",L"search",L"copy",L"cut",L"paste",L"pastelink",L"link",L"properties",L"rename",L"opennewwindow",L"opennewprocess",L"opennewtab",L"pintohome",L"unpinfromhome",L"pintostartscreen",L"unpintostartscreen",L"sendto",L"share",L"runas",L"copyaspath",L"pin",L"unpin",L"previousversions",L"restorepreviousversions",L"makeavailableoffline",L"sync",L"openinnewwindow",L"openinnewtab"};
    if(verb&&*verb)for(unsigned i=0;i<sizeof(safe)/sizeof(*safe);i++)if(!lstrcmpiW(verb,safe[i]))return FAVORITE_MENU_NATIVE;
    return FAVORITE_MENU_BLOCK;
}
#endif
