/* Resolve registered, possibly redirected user folders. All calls that can
   consult the filesystem are made in the navigation worker. */
#define KF_FLAG_NO_ALIAS 0x1000u
#define KF_FLAG_DONT_VERIFY 0x4000u
static const GUID *known_folder_guid(int kind){
    return kind==KNOWN_DESKTOP?&FOLDERID_Desktop:kind==KNOWN_DOWNLOADS?&FOLDERID_Downloads:NULL;
}
static HRESULT known_folder_target(int kind,PIDL *out){
    *out=NULL;const GUID *id=known_folder_guid(kind);if(!id)return E_FAIL;
    LPWSTR path=NULL;DWORD attrs=0;
    HRESULT hr=SHGetKnownFolderPath(id,KF_FLAG_DONT_VERIFY,NULL,&path);
    if(!FAILED(hr)&&path&&*path){
        hr=SHParseDisplayName(path,NULL,out,SFGAO_FOLDER,&attrs);
        if(!FAILED(hr)&&*out&&(attrs&SFGAO_FOLDER)){CoTaskMemFree(path);return S_OK;}
        if(*out)CoTaskMemFree(*out);*out=NULL;
    }
    if(path)CoTaskMemFree(path);
    hr=SHGetKnownFolderIDList(id,KF_FLAG_NO_ALIAS,NULL,out);
    if(!FAILED(hr)&&*out)return S_OK;
    if(*out)CoTaskMemFree(*out);*out=NULL;
    hr=SHGetKnownFolderIDList(id,0,NULL,out);
    if(!FAILED(hr)&&*out)return S_OK;
    if(*out)CoTaskMemFree(*out);*out=NULL;return FAILED(hr)?hr:E_FAIL;
}
/* Prefer the registered physical PIDL (including redirected folders), not
   Win10's This PC alias or the potentially obsolete shortcut target. */
static HRESULT win10_known_folder_target(int kind,PIDL *out){
    *out=NULL;const GUID *id=known_folder_guid(kind);if(!id)return E_FAIL;
    HRESULT hr=SHGetKnownFolderIDList(id,KF_FLAG_NO_ALIAS,NULL,out);
    if(!FAILED(hr)&&*out)return S_OK;
    if(*out)CoTaskMemFree(*out);*out=NULL;
    return known_folder_target(kind,out);
}
static BOOL approved_destination(Pane *t,PIDL p){
    if(!p||!t->approved_pidl)return 0;
    if(ILIsEqual(t->approved_pidl,p))return 1;
    for(int i=0;i<KNOWN_ALTERNATES;i++)if(t->approved_alternates[i]&&ILIsEqual(t->approved_alternates[i],p))return 1;
    return 0;
}
static void keep_known_alternate(NavRequest *r,PIDL p){
    if(!p)return;
    if(ILIsEqual(p,r->target)){CoTaskMemFree(p);return;}
    for(int i=0;i<KNOWN_ALTERNATES;i++){
        if(!r->alternates[i]){r->alternates[i]=p;return;}
        if(ILIsEqual(p,r->alternates[i]))break;
    }
    CoTaskMemFree(p);
}
static void prepare_known_alternates(NavRequest *r,BOOL win10){
    LPWSTR filesystem=NULL,parsing=NULL;
    SHGetNameFromIDList(r->target,SIGDN_FILESYSPATH_NAV,&filesystem);
    SHGetNameFromIDList(r->target,SIGDN_DESKTOPABSOLUTEPARSING,&parsing);
    int kind=known_folder_name(parsing);
    if(win10&&!kind)kind=win10_known_folder_alias(parsing);
    /* The desktop namespace PIDL is valid even though its first cb is zero. */
    if(!*(const unsigned short*)r->target)kind=KNOWN_DESKTOP;
    for(int k=KNOWN_DESKTOP;k<=KNOWN_DOWNLOADS;k++){
        const GUID *id=known_folder_guid(k);LPWSTR path=NULL;
        HRESULT hr=SHGetKnownFolderPath(id,KF_FLAG_DONT_VERIFY,NULL,&path);
        BOOL matches=kind==k||(!FAILED(hr)&&filesystem&&path&&!lstrcmpiW(filesystem,path));
        if(matches){
            PIDL p=NULL;
            if(!FAILED(SHGetKnownFolderIDList(id,0,NULL,&p)))keep_known_alternate(r,p);else if(p)CoTaskMemFree(p);
            p=NULL;if(!FAILED(SHGetKnownFolderIDList(id,KF_FLAG_NO_ALIAS,NULL,&p)))keep_known_alternate(r,p);else if(p)CoTaskMemFree(p);
            p=NULL;if(path&&*path&&!FAILED(SHParseDisplayName(path,NULL,&p,0,NULL)))keep_known_alternate(r,p);else if(p)CoTaskMemFree(p);
            p=NULL;if(!FAILED(SHParseDisplayName(k==KNOWN_DESKTOP?L"shell:Desktop":L"shell:Downloads",NULL,&p,0,NULL)))keep_known_alternate(r,p);else if(p)CoTaskMemFree(p);
            if(win10){
                /* Win10 This PC uses a second Downloads namespace CLSID. */
                p=NULL;if(!FAILED(SHParseDisplayName(win10_known_this_pc(k),NULL,&p,0,NULL)))keep_known_alternate(r,p);else if(p)CoTaskMemFree(p);
                if(k==KNOWN_DOWNLOADS){
                    p=NULL;if(!FAILED(SHParseDisplayName(L"::{088E3905-0323-4B02-9826-5D99428E115F}",NULL,&p,0,NULL)))keep_known_alternate(r,p);else if(p)CoTaskMemFree(p);
                    p=NULL;if(!FAILED(SHParseDisplayName(L"::{20D04FE0-3AEA-1069-A2D8-08002B30309D}\\::{374DE290-123F-4565-9164-39C4925E467B}",NULL,&p,0,NULL)))keep_known_alternate(r,p);else if(p)CoTaskMemFree(p);
                }
            }
        }
        if(path)CoTaskMemFree(path);
    }
    if(filesystem)CoTaskMemFree(filesystem);if(parsing)CoTaskMemFree(parsing);
}
