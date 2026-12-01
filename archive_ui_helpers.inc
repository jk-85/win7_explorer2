/* Real system small-icon indices from the file's registered extension. The
   list view shares the Windows-owned image list; it must never destroy it.
   USEFILEATTRIBUTES prevents opening a file or accessing the archive path. */
#define ARC_SHGFI_USEFILEATTRIBUTES 0x10u
#define ARC_LVM_SETIMAGELIST (ARC_LVM_FIRST+3)
#define ARC_LVIF_IMAGE 2u
#define ARC_LVS_SHAREIMAGELISTS 0x40u
static int arc_generic_icon,arc_folder_icon;
static HANDLE arc_system_icons;
static struct {WCHAR extension[256];int image;BOOL valid;} arc_icon_cache[64];
static void archive_init_icons(ArchiveView *v){
    FAV_FILEINFO info={0};HANDLE icons=(HANDLE)SHGetFileInfoW(L"Explorer2File",ARC_NORMAL,&info,sizeof(info),SHGFI_SYSICONINDEX|SHGFI_SMALLICON|ARC_SHGFI_USEFILEATTRIBUTES);
    if(!icons)return;
    if(icons!=arc_system_icons){for(int i=0;i<64;i++)arc_icon_cache[i].valid=0;arc_system_icons=icons;}
    arc_generic_icon=info.iIcon;arc_folder_icon=arc_generic_icon;
    if(SHGetFileInfoW(L"Ordner",ARC_DIR,&info,sizeof(info),SHGFI_SYSICONINDEX|SHGFI_SMALLICON|ARC_SHGFI_USEFILEATTRIBUTES))arc_folder_icon=info.iIcon;
    SendMessageW(v->list,ARC_LVM_SETIMAGELIST,1,(LPARAM)icons);v->icons=1;
}
static int archive_file_icon(const ArcEntry *e){
    if(e->directory)return arc_folder_icon;
    LPCWSTR name=arc_basename(e->path),dot=NULL;for(LPCWSTR p=name;*p;p++)if(*p==L'.')dot=p;
    if(!dot||!dot[1])return arc_generic_icon;
    /* Case-fold ASCII for cache placement; lstrcmpiW checks full key. */
    unsigned key=0;for(LPCWSTR p=dot;*p;p++)key=key*31u+arc_upper(*p);key%=64;
    if(arc_icon_cache[key].valid&&!lstrcmpiW(arc_icon_cache[key].extension,dot))return arc_icon_cache[key].image;
    WCHAR probe[272];lstrcpynW(probe,L"Explorer2File",14);lstrcpynW(probe+lstrlenW(probe),dot,272-lstrlenW(probe));
    FAV_FILEINFO info={0};int idx=arc_generic_icon;
    if(SHGetFileInfoW(probe,ARC_NORMAL,&info,sizeof(info),SHGFI_SYSICONINDEX|SHGFI_SMALLICON|ARC_SHGFI_USEFILEATTRIBUTES))idx=info.iIcon;
    lstrcpynW(arc_icon_cache[key].extension,dot,256);arc_icon_cache[key].image=idx;arc_icon_cache[key].valid=1;return idx;
}
DLL HANDLE WINAPI GlobalAlloc(UINT,UINT_PTR);
DLL void *WINAPI GlobalLock(HANDLE);
DLL BOOL WINAPI GlobalUnlock(HANDLE);
DLL HANDLE WINAPI GlobalFree(HANDLE);
DLL BOOL WINAPI OpenClipboard(HWND);
DLL BOOL WINAPI CloseClipboard(void);
DLL BOOL WINAPI EmptyClipboard(void);
DLL HANDLE WINAPI SetClipboardData(UINT,HANDLE);
static BOOL archive_copy_sha(LPCWSTR digest){
    HANDLE data=GlobalAlloc(2u,65*sizeof(WCHAR));if(!data)return 0;LPWSTR text=GlobalLock(data);if(!text){GlobalFree(data);return 0;}
    lstrcpynW(text,digest,65);GlobalUnlock(data);BOOL ok=0;
    if(OpenClipboard(mainwin)){ok=EmptyClipboard()&&SetClipboardData(13u,data)!=NULL;CloseClipboard();}
    if(!ok)GlobalFree(data);return ok;
}
/* Native, owner-modal name prompt built from a standard DLGTEMPLATE. */
typedef LPARAM (WINAPI *ArcDlgProc)(HWND,UINT,WPARAM,LPARAM);
DLL LPARAM WINAPI DialogBoxIndirectParamW(HINSTANCE,const void*,HWND,ArcDlgProc,LPARAM);
DLL BOOL WINAPI EndDialog(HWND,LPARAM);
DLL HWND WINAPI GetDlgItem(HWND,int);
static __declspec(align(4)) unsigned short arc_dialog_template[1024];
static unsigned arc_dialog_words;
static LPWSTR arc_dialog_name;
static void arc_dlg_word(unsigned w){arc_dialog_template[arc_dialog_words++]=(unsigned short)w;}
static void arc_dlg_dword(DWORD w){arc_dlg_word(w&0xffff);arc_dlg_word(w>>16);}
static void arc_dlg_string(LPCWSTR p){while(*p)arc_dlg_word(*p++);arc_dlg_word(0);}
static void arc_dlg_item(DWORD style,int x,int y,int cx,int cy,int id,LPCWSTR cls,LPCWSTR text){
    if(arc_dialog_words&1)arc_dlg_word(0);arc_dlg_dword(style|WS_CHILD|WS_VISIBLE);arc_dlg_dword(0);arc_dlg_word(x);arc_dlg_word(y);arc_dlg_word(cx);arc_dlg_word(cy);arc_dlg_word(id);arc_dlg_string(cls);arc_dlg_string(text);arc_dlg_word(0);
}
static LPARAM WINAPI arc_name_proc(HWND h,UINT m,WPARAM w,LPARAM l){
    (void)l;
    if(m==0x110u){HWND edit=GetDlgItem(h,101);if(!edit){EndDialog(h,2);return 1;}SendMessageW(edit,EM_SETLIMITTEXT,255,0);SetWindowTextW(edit,arc_dialog_name);SetFocus(edit);SendMessageW(edit,EM_SETSEL,0,-1);return 0;}
    if(m==WM_CLOSE){EndDialog(h,2);return 1;}
    if(m==WM_COMMAND){UINT id=(UINT)w&0xffffu;if(id==2){EndDialog(h,2);return 1;}if(id==1){WCHAR name[256]={0};GetWindowTextW(GetDlgItem(h,101),name,256);if(!arc_component_valid(name,lstrlenW(name))){MessageBoxW(h,ui_text(L"Ungültiger Datei- oder Ordnername."),app_title,MB_OK|MB_ICONWARNING);return 1;}lstrcpynW(arc_dialog_name,name,256);EndDialog(h,1);return 1;}}
    return 0;
}
static BOOL archive_prompt_name(LPCWSTR title,LPWSTR name){
    arc_dialog_words=0;arc_dlg_dword(0x80c800c0u|0x0800u);arc_dlg_dword(0);arc_dlg_word(4);arc_dlg_word(0);arc_dlg_word(0);arc_dlg_word(245);arc_dlg_word(70);
    arc_dlg_word(0);arc_dlg_word(0);arc_dlg_string(title);arc_dlg_word(9);arc_dlg_string(L"Segoe UI");
    arc_dlg_item(0,7,7,231,11,100,L"Static",L"Name:");arc_dlg_item(WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,7,21,231,14,101,L"Edit",L"");
    arc_dlg_item(WS_TABSTOP|1u,132,47,51,14,1,L"Button",L"OK");arc_dlg_item(WS_TABSTOP,187,47,51,14,2,L"Button",ui_text(L"Abbrechen"));
    BOOL saved=menu_command_running;menu_command_running=1;arc_dialog_name=name;LPARAM result=DialogBoxIndirectParamW(instance,arc_dialog_template,mainwin,arc_name_proc,0);arc_dialog_name=NULL;menu_command_running=saved;return result==1;
}
