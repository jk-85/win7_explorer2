/* Windows 7 ExplorerBrowser default-command service. Regular .7z files
   open in Explorer2's internal archive pane, never in the association. */
#include "archive_open_policy.h"
#define ARCHIVE_S_FALSE ((HRESULT)1)
#define ARCHIVE_E_NOTIMPL ((HRESULT)0x80004001)
static const GUID IID_ArchiveServiceProvider={0x6d5140c1,0x7436,0x11ce,{0x80,0x34,0x00,0xaa,0x00,0x60,0x09,0xfa}};
static const GUID IID_ArchiveObjectWithSite={0xfc4801a3,0x2ba9,0x11cf,{0xa2,0x29,0x00,0xaa,0x00,0x3d,0x73,0x52}};
static const GUID IID_ArchiveCommDlgBrowser={0x000214f1,0,0,{0xc0,0,0,0,0,0,0,0x46}};
static const GUID IID_ArchiveCommDlgBrowser2={0x10339516,0x2894,0x11d2,{0x90,0x39,0x00,0xc0,0x4f,0x8e,0xeb,0x3e}};
typedef struct ArchiveProvider ArchiveProvider;
typedef struct ArchiveDialog ArchiveDialog;
typedef struct ArchiveObjectWithSite ArchiveObjectWithSite;
typedef struct {
    HRESULT (WINAPI *QueryInterface)(ArchiveProvider*,const GUID*,void**);
    ULONG (WINAPI *AddRef)(ArchiveProvider*);
    ULONG (WINAPI *Release)(ArchiveProvider*);
    HRESULT (WINAPI *QueryService)(ArchiveProvider*,const GUID*,const GUID*,void**);
} ArchiveProviderVtbl;
struct ArchiveProvider{const ArchiveProviderVtbl *v;};
typedef struct {
    HRESULT (WINAPI *QueryInterface)(ArchiveDialog*,const GUID*,void**);
    ULONG (WINAPI *AddRef)(ArchiveDialog*);
    ULONG (WINAPI *Release)(ArchiveDialog*);
    HRESULT (WINAPI *OnDefaultCommand)(ArchiveDialog*,ShellView*);
    HRESULT (WINAPI *OnStateChange)(ArchiveDialog*,ShellView*,ULONG);
    HRESULT (WINAPI *IncludeObject)(ArchiveDialog*,ShellView*,PIDL);
    HRESULT (WINAPI *Notify)(ArchiveDialog*,ShellView*,DWORD);
    HRESULT (WINAPI *GetDefaultMenuText)(ArchiveDialog*,ShellView*,LPWSTR,int);
    HRESULT (WINAPI *GetViewFlags)(ArchiveDialog*,DWORD*);
} ArchiveDialogVtbl;
struct ArchiveDialog{const ArchiveDialogVtbl *v;};
typedef struct {
    HRESULT (WINAPI *QueryInterface)(ArchiveObjectWithSite*,const GUID*,void**);
    ULONG (WINAPI *AddRef)(ArchiveObjectWithSite*);
    ULONG (WINAPI *Release)(ArchiveObjectWithSite*);
    HRESULT (WINAPI *SetSite)(ArchiveObjectWithSite*,void*);
    HRESULT (WINAPI *GetSite)(ArchiveObjectWithSite*,const GUID*,void**);
} ArchiveObjectWithSiteVtbl;
struct ArchiveObjectWithSite{const ArchiveObjectWithSiteVtbl *v;};
struct ArchiveSite{ArchiveProvider provider;ArchiveDialog dialog;ULONG refs;int slot;};
static ArchiveSite *archive_from_provider(ArchiveProvider *p){return (ArchiveSite*)p;}
static ArchiveSite *archive_from_dialog(ArchiveDialog *d){return (ArchiveSite*)((unsigned char*)d-__builtin_offsetof(ArchiveSite,dialog));}
static ULONG archive_addref(ArchiveSite *s){return ++s->refs;}
static ULONG archive_release(ArchiveSite *s){ULONG refs=--s->refs;if(!refs)CoTaskMemFree(s);return refs;}
static HRESULT archive_query(ArchiveSite *s,const GUID *iid,void **out){
    if(!out)return E_POINTER;*out=NULL;
    if(guid_equal(iid,&IID_IUnknown)||guid_equal(iid,&IID_ArchiveServiceProvider))*out=&s->provider;
    else if(guid_equal(iid,&IID_ArchiveCommDlgBrowser)||guid_equal(iid,&IID_ArchiveCommDlgBrowser2))*out=&s->dialog;
    else return E_NOINTERFACE;
    archive_addref(s);return S_OK;
}
static HRESULT WINAPI archive_provider_query(ArchiveProvider *p,const GUID *i,void **o){return archive_query(archive_from_provider(p),i,o);}
static ULONG WINAPI archive_provider_addref(ArchiveProvider *p){return archive_addref(archive_from_provider(p));}
static ULONG WINAPI archive_provider_release(ArchiveProvider *p){return archive_release(archive_from_provider(p));}
static HRESULT WINAPI archive_provider_service(ArchiveProvider *p,const GUID *sid,const GUID *iid,void **out){
    if(!out)return E_POINTER;*out=NULL;
    if(!guid_equal(sid,&IID_ArchiveCommDlgBrowser))return E_NOINTERFACE; /* SID_SExplorerBrowserFrame */
    return archive_query(archive_from_provider(p),iid,out);
}
static HRESULT WINAPI archive_dialog_query(ArchiveDialog *d,const GUID *i,void **o){return archive_query(archive_from_dialog(d),i,o);}
static ULONG WINAPI archive_dialog_addref(ArchiveDialog *d){return archive_addref(archive_from_dialog(d));}
static ULONG WINAPI archive_dialog_release(ArchiveDialog *d){return archive_release(archive_from_dialog(d));}
/* Consume the default action for a single folder or 7z file. The native
   Shell may otherwise honor the system-wide open-in-new-window preference.
   Explicit new-window verbs and ordinary file launches remain native. */
static HRESULT archive_default_command_impl(ArchiveDialog *d,ShellView *view,BOOL folders){
    ArchiveSite *s=archive_from_dialog(d);int slot=s->slot;
    if(closing||!visible(slot)||tabs[slot].archive_site!=s||!view||tabs[slot].busy)return ARCHIVE_S_FALSE;
    FolderView *fv=NULL;DropItemArray *array=NULL;ShellItem *item=NULL;LPWSTR name=NULL,path=NULL;
    HRESULT result=ARCHIVE_S_FALSE;DWORD count=0,attrs=0;PIDL folder=NULL;
    if(FAILED(view->v->QueryInterface(view,&IID_IFolderView,(void**)&fv))||!fv)goto done;
    if(FAILED(fv->v->Items(fv,SVGIO_SELECTION,&IID_DropItemArray,(void**)&array))||!array)goto done;
    if(FAILED(array->v->GetCount(array,&count))||count!=1)goto done;
    if(FAILED(array->v->GetItemAt(array,0,&item))||!item)goto done;
    item->v->GetDisplayName(item,0x80018001u,&name); /* SIGDN_PARENTRELATIVEPARSING */
    if(FAILED(item->v->GetAttributes(item,SFGAO_FOLDER|SFGAO_LINK,&attrs)))goto done;
    if(archive_7z_name(name)){
        /* The worker distinguishes a real directory from an archive. */
        if(!FAILED(item->v->GetDisplayName(item,SIGDN_FILESYSPATH_NAV,&path))&&path&&queue_archive(slot,path)){path=NULL;result=S_OK;goto done;}
    }
    if(folders&&(attrs&SFGAO_FOLDER)){
        /* The selected item's absolute PIDL also works for search results,
           Desktop, Computer and virtual folders. Queue a normal same-pane
           navigation; never change Explorer.exe's global settings. */
        result=S_OK; /* Do not fall back to opening an external folder on error. */
        if(FAILED(SHGetIDListFromObject(item,&folder))||!folder||!queue_nav(slot,NULL,folder,(attrs&SFGAO_LINK)!=0,0,NULL,0,0))
            set_status(slot,L"Ordner konnte nicht geöffnet werden.");
    }
 done:
    if(folder)CoTaskMemFree(folder);if(path)CoTaskMemFree(path);if(name)CoTaskMemFree(name);if(item)item->v->Release(item);
    if(array)array->v->Release(array);if(fv)fv->v->Release(fv);return result;
}
static HRESULT WINAPI archive_default_command(ArchiveDialog *d,ShellView *view){return archive_default_command_impl(d,view,1);}
static HRESULT WINAPI archive_state(ArchiveDialog *d,ShellView *v,ULONG u){(void)d;(void)v;(void)u;return S_OK;}
static HRESULT WINAPI archive_include(ArchiveDialog *d,ShellView *v,PIDL p){(void)d;(void)v;(void)p;return S_OK;}
static HRESULT WINAPI archive_notify(ArchiveDialog *d,ShellView *v,DWORD f){(void)d;(void)v;(void)f;return S_OK;}
static HRESULT WINAPI archive_menu_text(ArchiveDialog *d,ShellView *v,LPWSTR p,int n){(void)d;(void)v;(void)p;(void)n;return ARCHIVE_E_NOTIMPL;}
static HRESULT WINAPI archive_view_flags(ArchiveDialog *d,DWORD *out){(void)d;if(!out)return E_POINTER;*out=0x10u;return S_OK;} /* CDB2GVF_NOINCLUDEITEM */
static const ArchiveProviderVtbl archive_provider_vtbl={archive_provider_query,archive_provider_addref,archive_provider_release,archive_provider_service};
static const ArchiveDialogVtbl archive_dialog_vtbl={archive_dialog_query,archive_dialog_addref,archive_dialog_release,archive_default_command,archive_state,archive_include,archive_notify,archive_menu_text,archive_view_flags};
static void install_archive_site(int slot){
    Pane *t=&tabs[slot];ArchiveObjectWithSite *object=NULL;
    if(FAILED(t->browser->v->QueryInterface(t->browser,&IID_ArchiveObjectWithSite,(void**)&object))||!object)return;
    ArchiveSite *s=CoTaskMemAlloc(sizeof(*s));
    if(s){*s=(ArchiveSite){.provider={&archive_provider_vtbl},.dialog={&archive_dialog_vtbl},.refs=1,.slot=slot};
        t->archive_site=s;
        if(FAILED(object->v->SetSite(object,&s->provider))){t->archive_site=NULL;s->slot=-1;archive_release(s);}
    }
    object->v->Release(object);
}
static void remove_archive_site(Pane *t){
    ArchiveSite *s=t->archive_site;if(!s)return;t->archive_site=NULL;s->slot=-1;
    ArchiveObjectWithSite *object=NULL;
    if(t->browser&&!FAILED(t->browser->v->QueryInterface(t->browser,&IID_ArchiveObjectWithSite,(void**)&object))&&object){
        object->v->SetSite(object,NULL);object->v->Release(object);
    }
    archive_release(s);
}
