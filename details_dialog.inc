/* Native Choose Details when exposed by the Shell; fallback editor using the
   documented IColumnManager interface. Try Shell32's own Choose Details
   dialog template first, checking its controls before use. */
#define DD_IDOK 1
#define DD_IDCANCEL 2
#define DD_INITDIALOG 0x0110
#define DD_LVM_FIRST 0x1000
#define DD_LVM_DELETEALLITEMS (DD_LVM_FIRST+9)
#define DD_LVM_GETNEXTITEM (DD_LVM_FIRST+12)
#define DD_LVM_ENSUREVISIBLE (DD_LVM_FIRST+19)
#define DD_LVM_SETITEMSTATE (DD_LVM_FIRST+43)
#define DD_LVM_GETITEMSTATE (DD_LVM_FIRST+44)
#define DD_LVM_SETEXTENDEDLISTVIEWSTYLE (DD_LVM_FIRST+54)
#define DD_LVM_GETHEADER (DD_LVM_FIRST+31)
#define DD_LVM_INSERTITEMW (DD_LVM_FIRST+77)
#define DD_LVM_INSERTCOLUMNW (DD_LVM_FIRST+97)
#define DD_LVM_SETCOLUMNWIDTH (DD_LVM_FIRST+30)
#define DD_LVN_ITEMCHANGED ((UINT)-101)
#define DD_LVIF_TEXT 1u
#define DD_LVIS_SELECTED 2u
#define DD_LVIS_FOCUSED 1u
#define DD_LVIS_STATEIMAGEMASK 0xf000u
#define DD_LVNI_SELECTED 2u
#define DD_CM_ALL 1u
#define DD_CM_VISIBLE 2u
#define DD_CM_WIDTH 1u
#define DD_CM_DEFAULTWIDTH 2u
#define DD_CM_NAME 8u
#define DD_CM_STATE 16u
#define DD_CM_FIXEDWIDTH 2u
#define DD_CM_ALWAYSVISIBLE 8u
#define DD_CM_VISIBLE_STATE 1u
#define DD_MAX_COLUMNS 8192u
#define DD_FALLBACK_TEMPLATE 1096

typedef struct {GUID fmtid;DWORD pid;} PropertyKey;
typedef struct {DWORD cbSize,dwMask,dwState;UINT uWidth,uDefaultWidth,uIdealWidth;WCHAR wszName[80];} ColumnInfo;
typedef struct ColumnManager ColumnManager;
typedef struct {
    HRESULT (WINAPI *QueryInterface)(ColumnManager*,const GUID*,void**);
    ULONG (WINAPI *AddRef)(ColumnManager*);
    ULONG (WINAPI *Release)(ColumnManager*);
    HRESULT (WINAPI *SetColumnInfo)(ColumnManager*,const PropertyKey*,const ColumnInfo*);
    HRESULT (WINAPI *GetColumnInfo)(ColumnManager*,const PropertyKey*,ColumnInfo*);
    HRESULT (WINAPI *GetColumnCount)(ColumnManager*,UINT,UINT*);
    HRESULT (WINAPI *GetColumns)(ColumnManager*,UINT,PropertyKey*,UINT);
    HRESULT (WINAPI *SetColumns)(ColumnManager*,const PropertyKey*,UINT);
} ColumnManagerVtbl;
struct ColumnManager {const ColumnManagerVtbl *v;};
static const GUID IID_IColumnManager={0xd8ec27bb,0x3f3b,0x4042,{0xb1,0x0a,0x4a,0xcf,0xd9,0x24,0xd4,0x53}};
_Static_assert(sizeof(PropertyKey)==20&&sizeof(ColumnInfo)==184,"IColumnManager ABI");
static ColumnManager *column_manager(void){
    ColumnManager *cm=NULL;ShellView *v=current_view();
    if(v){v->v->QueryInterface(v,&IID_IColumnManager,(void**)&cm);v->v->Release(v);}
    return cm;
}
static BOOL can_choose_details(void){ColumnManager *cm=column_manager();if(!cm)return 0;UINT n=0;HRESULT hr=cm->v->GetColumnCount(cm,DD_CM_ALL,&n);cm->v->Release(cm);return !FAILED(hr)&&n>0;}

typedef struct {PropertyKey key;ColumnInfo info;BOOL checked;UINT width;BOOL width_edited;} ColumnRow;
typedef struct {ColumnRow *rows,*original;PropertyKey *keys;UINT count,original_visible;ColumnManager *cm;HWND list,width,up,down,show,hide;int selection;BOOL updating,width_dirty;} DetailsDialog;
static DetailsDialog *details_dialog;
/* Only fields used by LVM_* are populated; full Win7 layout. */
typedef struct {UINT mask;int iItem,iSubItem;UINT state,stateMask;LPWSTR pszText;int cchTextMax,iImage;LPARAM lParam;int iIndent,iGroupId;UINT cColumns;UINT *puColumns;int *piColFmt;int iGroup;} DD_LVITEMW;
typedef struct {UINT mask;int fmt,cx;LPWSTR pszText;int cchTextMax,iSubItem,iImage,iOrder,cxMin,cxDefault,cxIdeal;} DD_LVCOLUMNW;
typedef struct {NMHDR hdr;int iItem,iSubItem;UINT uNewState,uOldState,uChanged;POINT ptAction;LPARAM lParam;} DD_NMLISTVIEW;
_Static_assert(sizeof(DD_LVITEMW)==88&&sizeof(DD_NMLISTVIEW)==64,"ListView Win64 ABI");
typedef LPARAM (WINAPI *DD_DLGPROC)(HWND,UINT,WPARAM,LPARAM);
DLL LPARAM WINAPI DialogBoxParamW(HINSTANCE,LPCWSTR,HWND,DD_DLGPROC,LPARAM);
DLL LPARAM WINAPI DialogBoxIndirectParamW(HINSTANCE,const void*,HWND,DD_DLGPROC,LPARAM);
DLL BOOL WINAPI EndDialog(HWND,LPARAM);
DLL HWND WINAPI GetDlgItem(HWND,int);
DLL int WINAPI GetDlgCtrlID(HWND);
DLL UINT WINAPI GetDlgItemInt(HWND,int,BOOL*,BOOL);
DLL BOOL WINAPI SetDlgItemInt(HWND,int,UINT,BOOL);
DLL BOOL WINAPI EnableWindow(HWND,BOOL);
DLL HWND WINAPI GetWindow(HWND,UINT);
DLL BOOL WINAPI GetWindowRect(HWND,RECT*);
DLL LONG WINAPI GetWindowLongW(HWND,int);
DLL LONG WINAPI SetWindowLongW(HWND,int,LONG);
DLL BOOL WINAPI SHObjectProperties(HWND,DWORD,LPCWSTR,LPCWSTR);
DLL unsigned short WINAPI GetUserDefaultUILanguage(void);
DLL void *WINAPI CoTaskMemAlloc(UINT_PTR);
static BOOL key_equal(const PropertyKey *a,const PropertyKey *b){return a->pid==b->pid&&guid_equal(&a->fmtid,&b->fmtid);}
static int column_index(ColumnRow *rows,UINT n,const PropertyKey *key){for(UINT i=0;i<n;i++)if(key_equal(&rows[i].key,key))return (int)i;return -1;}
static void free_details(DetailsDialog *d){if(d->rows)CoTaskMemFree(d->rows);if(d->original)CoTaskMemFree(d->original);if(d->keys)CoTaskMemFree(d->keys);if(d->cm)d->cm->v->Release(d->cm);}
static BOOL load_details(DetailsDialog *d){
    d->cm=column_manager();if(!d->cm)return 0;
    ColumnManager *cm=d->cm;UINT all=0,vis=0;
    if(FAILED(cm->v->GetColumnCount(cm,DD_CM_ALL,&all))||FAILED(cm->v->GetColumnCount(cm,DD_CM_VISIBLE,&vis))||!all||all>DD_MAX_COLUMNS||vis>all)return 0;
    d->rows=CoTaskMemAlloc((UINT_PTR)all*sizeof(ColumnRow));d->original=CoTaskMemAlloc((UINT_PTR)all*sizeof(ColumnRow));d->keys=CoTaskMemAlloc((UINT_PTR)(all+vis)*sizeof(PropertyKey));
    if(!d->rows||!d->original||!d->keys)return 0;
    PropertyKey *visible_keys=d->keys+all;
    if(FAILED(cm->v->GetColumns(cm,DD_CM_ALL,d->keys,all))||(vis&&FAILED(cm->v->GetColumns(cm,DD_CM_VISIBLE,visible_keys,vis))))return 0;
    /* Preserve the real display order for the checked columns. Remaining
       Shell-provided properties follow alphabetically, as in Explorer. */
    for(UINT pass=0;pass<2;pass++){
        PropertyKey *keys=pass?d->keys:visible_keys;UINT n=pass?all:vis;
        for(UINT i=0;i<n;i++){
            if(column_index(d->rows,d->count,&keys[i])>=0)continue;
            if(d->count>=all)return 0;
            ColumnRow r={0};r.key=keys[i];r.info.cbSize=sizeof(r.info);r.info.dwMask=DD_CM_NAME|DD_CM_WIDTH|DD_CM_STATE|DD_CM_DEFAULTWIDTH;
            if(FAILED(cm->v->GetColumnInfo(cm,&r.key,&r.info))){if(!pass)return 0;continue;}
            if(!r.info.wszName[0]){if(!pass)return 0;continue;}
            r.checked=!pass||(r.info.dwState&DD_CM_ALWAYSVISIBLE)!=0;
            r.width=r.info.uWidth;
            if(!r.width||r.width>65535)r.width=r.info.uDefaultWidth&&r.info.uDefaultWidth<=65535?r.info.uDefaultWidth:160;
            d->rows[d->count++]=r;
        }
        if(!pass)d->original_visible=d->count;
    }
    if(!d->count)return 0;
    for(UINT i=d->original_visible+1;i<d->count;i++){
        ColumnRow r=d->rows[i];UINT j=i;
        while(j>d->original_visible&&lstrcmpiW(d->rows[j-1].info.wszName,r.info.wszName)>0){d->rows[j]=d->rows[j-1];j--;}
        d->rows[j]=r;
    }
    for(UINT i=0;i<d->count;i++)d->original[i]=d->rows[i];
    return 1;
}
static void dd_check(DetailsDialog *d,int i,BOOL checked){
    DD_LVITEMW item={0};item.stateMask=DD_LVIS_STATEIMAGEMASK;item.state=(checked?2u:1u)<<12;
    SendMessageW(d->list,DD_LVM_SETITEMSTATE,(WPARAM)i,(LPARAM)&item);
}
static void dd_read_width(HWND h,DetailsDialog *d){
    if(d->selection<0||!d->width_dirty)return;
    BOOL ok=0;UINT width=GetDlgItemInt(h,GetDlgCtrlID(d->width),&ok,0);
    ColumnRow *r=&d->rows[d->selection];
    if(ok&&width>0&&width<=65535&&!(r->info.dwState&DD_CM_FIXEDWIDTH)&&width!=r->width){r->width=width;r->width_edited=1;}
    d->width_dirty=0;
}
static void dd_update_controls(HWND h,DetailsDialog *d){
    int i=(int)SendMessageW(d->list,DD_LVM_GETNEXTITEM,(WPARAM)-1,DD_LVNI_SELECTED);
    if(i!=d->selection){dd_read_width(h,d);d->selection=i;}
    d->updating=1;BOOL selected=i>=0&&(UINT)i<d->count;
    ColumnRow *r=selected?&d->rows[i]:NULL;
    EnableWindow(d->up,selected&&i>0);EnableWindow(d->down,selected&&(UINT)(i+1)<d->count);
    EnableWindow(d->show,selected&&!r->checked);
    EnableWindow(d->hide,selected&&r->checked&&!(r->info.dwState&DD_CM_ALWAYSVISIBLE));
    EnableWindow(d->width,selected&&!(r->info.dwState&DD_CM_FIXEDWIDTH));
    if(selected&&!d->width_dirty)SetDlgItemInt(h,GetDlgCtrlID(d->width),r->width,0);
    else if(!selected)SetWindowTextW(d->width,L"");
    d->updating=0;
}
static BOOL dd_fill(HWND h,DetailsDialog *d,int selected){
    d->updating=1;SendMessageW(d->list,DD_LVM_DELETEALLITEMS,0,0);
    for(UINT i=0;i<d->count;i++){
        DD_LVITEMW item={0};item.mask=DD_LVIF_TEXT;item.iItem=(int)i;item.pszText=d->rows[i].info.wszName;
        if(SendMessageW(d->list,DD_LVM_INSERTITEMW,0,(LPARAM)&item)!=(LRESULT)i){d->updating=0;return 0;}
        dd_check(d,(int)i,d->rows[i].checked);
    }
    if(selected>=0&&(UINT)selected<d->count){DD_LVITEMW item={0};item.stateMask=DD_LVIS_SELECTED|DD_LVIS_FOCUSED;item.state=item.stateMask;SendMessageW(d->list,DD_LVM_SETITEMSTATE,(WPARAM)selected,(LPARAM)&item);SendMessageW(d->list,DD_LVM_ENSUREVISIBLE,(WPARAM)selected,0);}
    d->selection=-1;d->width_dirty=0;d->updating=0;dd_update_controls(h,d);return 1;
}
/* Match the stock template by control classes and geometry, rather than
   relying on private control IDs. If a Windows version changes the layout,
   the local fallback below is used instead. */
static BOOL dd_find_controls(HWND h,DetailsDialog *d){
    HWND buttons[4]={0};LONG tops[4]={0};int n=0;
    d->list=d->width=d->up=d->down=d->show=d->hide=NULL;
    for(HWND c=GetWindow(h,5);c;c=GetWindow(c,2)){
        WCHAR cls[64];if(!GetClassNameW(c,cls,64))continue;
        if(!lstrcmpiW(cls,L"SysListView32")){if(d->list)return 0;d->list=c;}
        else if(!lstrcmpiW(cls,L"Edit")){if(d->width)return 0;d->width=c;}
        else if(!lstrcmpiW(cls,L"Button")){
            int id=GetDlgCtrlID(c);if(id==DD_IDOK||id==DD_IDCANCEL)continue;
            if(n>=4)return 0;RECT r;if(!GetWindowRect(c,&r))return 0;
            int i=n++;while(i>0&&tops[i-1]>r.top){buttons[i]=buttons[i-1];tops[i]=tops[i-1];i--;}
            buttons[i]=c;tops[i]=r.top;
        }
    }
    if(n!=4||!d->list||!d->width||!GetDlgItem(h,DD_IDOK)||!GetDlgItem(h,DD_IDCANCEL))return 0;
    /* All four action buttons must form the expected vertical stack. */
    for(int i=1;i<4;i++)if(tops[i]<=tops[i-1])return 0;
    d->up=buttons[0];d->down=buttons[1];d->show=buttons[2];d->hide=buttons[3];return 1;
}
static LPARAM WINAPI dd_proc(HWND h,UINT m,WPARAM w,LPARAM l){
    DetailsDialog *d=details_dialog;if(!d)return 0;
    if(m==DD_INITDIALOG){
        WCHAR caption[128];GetWindowTextW(h,caption,128);
        if((!label_eq(caption,L"Details auswählen")&&!label_eq(caption,L"Choose Details"))||!dd_find_controls(h,d)){EndDialog(h,-2);return 1;}
        /* Native checkbox list with one hidden-header column. Do not reuse
           an incompatible owner-data or sorted list template. */
        LONG style=GetWindowLongW(d->list,-16);if(style&0x1000){EndDialog(h,-2);return 1;}
        SetWindowLongW(d->list,-16,(style&~0x33L)|1|4|8|0x4000);
        SendMessageW(d->list,DD_LVM_SETEXTENDEDLISTVIEWSTYLE,4,4);
        RECT r={0};GetClientRect(d->list,&r);DD_LVCOLUMNW col={0};col.mask=2;col.cx=r.right-GetSystemMetrics(2)-2;if(col.cx<1)col.cx=1;
        if(SendMessageW(d->list,DD_LVM_INSERTCOLUMNW,0,(LPARAM)&col)<0||!dd_fill(h,d,0)){EndDialog(h,-2);return 1;}
        SendMessageW(d->width,EM_SETLIMITTEXT,5,0);SetFocus(d->list);return 0;
    }
    if(m==WM_NOTIFY){NMHDR *hdr=(NMHDR*)l;if(!d->updating&&hdr&&hdr->hwndFrom==d->list&&hdr->code==DD_LVN_ITEMCHANGED){
        DD_NMLISTVIEW *ev=(DD_NMLISTVIEW*)hdr;int i=ev->iItem;
        if(i>=0&&(UINT)i<d->count&&((ev->uOldState^ev->uNewState)&DD_LVIS_STATEIMAGEMASK)){
            BOOL check=(ev->uNewState&DD_LVIS_STATEIMAGEMASK)==0x2000;
            if(!check&&(d->rows[i].info.dwState&DD_CM_ALWAYSVISIBLE)){d->updating=1;dd_check(d,i,1);d->updating=0;}
            else d->rows[i].checked=check;
        }
        dd_update_controls(h,d);
    }return 0;}
    if(m==WM_CLOSE){EndDialog(h,DD_IDCANCEL);return 1;}
    if(m==WM_COMMAND){UINT id=(UINT)(w&0xffff),code=(UINT)((w>>16)&0xffff);HWND control=(HWND)l;
        if(control==d->width&&code==EN_CHANGE&&!d->updating){d->width_dirty=1;return 1;}
        if(id==DD_IDCANCEL){EndDialog(h,DD_IDCANCEL);return 1;}
        if(id==DD_IDOK){
            if(d->width_dirty){BOOL ok=0;UINT n=GetDlgItemInt(h,GetDlgCtrlID(d->width),&ok,0);if(!ok||!n||n>65535){MessageBoxW(h,L"Geben Sie eine Spaltenbreite zwischen 1 und 65535 Pixel ein.",L"Details auswählen",MB_ICONWARNING);SetFocus(d->width);return 1;}}
            dd_read_width(h,d);UINT n=0;for(UINT i=0;i<d->count;i++)if(d->rows[i].checked)n++;
            if(!n){MessageBoxW(h,L"Wählen Sie mindestens ein Detail aus.",L"Details auswählen",MB_ICONWARNING);return 1;}EndDialog(h,DD_IDOK);return 1;
        }
        int i=d->selection;if(i<0||(UINT)i>=d->count)return 0;
        if(control==d->up||control==d->down){int j=i+(control==d->up?-1:1);if(j<0||(UINT)j>=d->count)return 1;dd_read_width(h,d);ColumnRow tmp=d->rows[i];d->rows[i]=d->rows[j];d->rows[j]=tmp;if(!dd_fill(h,d,j))EndDialog(h,DD_IDCANCEL);return 1;}
        if(control==d->show||control==d->hide){BOOL checked=control==d->show;if(!checked&&(d->rows[i].info.dwState&DD_CM_ALWAYSVISIBLE))return 1;d->rows[i].checked=checked;d->updating=1;dd_check(d,i,checked);d->updating=0;dd_update_controls(h,d);return 1;}
    }
    return 0;
}
/* Standard Win32 DLGTEMPLATE fallback, based on the stock Choose Details
   layout. Dialog units, native controls, and the system Segoe UI font. */
static __declspec(align(4)) unsigned short dd_template[1024];
static UINT dd_words;
static void dd_word(UINT v){dd_template[dd_words++]=(unsigned short)v;}
static void dd_dword(DWORD v){dd_word(v&0xffff);dd_word(v>>16);}
static void dd_string(LPCWSTR s){while(*s)dd_word(*s++);dd_word(0);}
static void dd_item(DWORD style,DWORD ex,int x,int y,int cx,int cy,int id,LPCWSTR cls,LPCWSTR text){
    if(dd_words&1)dd_word(0);dd_dword(style|WS_CHILD|WS_VISIBLE);dd_dword(ex);dd_word(x);dd_word(y);dd_word(cx);dd_word(cy);dd_word(id);dd_string(cls);dd_string(text);dd_word(0);
}
static const void *dd_make_template(void){
    dd_words=0;dd_dword(0x80c800c0u|0x0800u);dd_dword(0);dd_word(11);dd_word(0);dd_word(0);dd_word(247);dd_word(229);
    dd_word(0);dd_word(0);dd_string(L"Details auswählen");dd_word(9);dd_string(L"Segoe UI");
    dd_item(0,0,7,7,233,22,101,L"Static",L"Wählen Sie die Details aus, die für die Elemente in diesem Ordner angezeigt werden sollen.");
    dd_item(0,0,7,30,164,10,103,L"Static",L"&Details:");
    dd_item(WS_BORDER|WS_TABSTOP|1|4|8|0x4000,0,7,40,164,151,102,L"SysListView32",L"");
    dd_item(WS_TABSTOP,0,178,40,62,14,104,L"Button",L"Nach &oben");
    dd_item(WS_TABSTOP,0,178,57,62,14,105,L"Button",L"Nach &unten");
    dd_item(WS_TABSTOP,0,178,80,62,14,106,L"Button",L"&Anzeigen");
    dd_item(WS_TABSTOP,0,178,97,62,14,107,L"Button",L"&Ausblenden");
    dd_item(0,0,7,196,192,12,109,L"Static",L"Breite der ausgewählten Spalte (in Pixel):");
    dd_item(WS_TABSTOP|WS_BORDER|0x2000|ES_AUTOHSCROLL,0,202,195,38,13,108,L"Edit",L"");
    dd_item(WS_TABSTOP|1,0,132,212,51,14,DD_IDOK,L"Button",L"OK");
    dd_item(WS_TABSTOP,0,189,212,51,14,DD_IDCANCEL,L"Button",L"Abbrechen");
    return dd_template;
}
#include "column_apply.inc"
static void choose_details(void){
    if(!valid(active))return;DetailsDialog d={0};d.selection=-1;
    if(!load_details(&d)){free_details(&d);set_status(active,L"Für diesen Ordner sind keine auswählbaren Details verfügbar.");return;}
    menu_command_running=1;details_dialog=&d;
    HINSTANCE shell=GetModuleHandleW(L"shell32.dll");LPARAM result=-2;
    if(shell)result=DialogBoxParamW(shell,(LPCWSTR)(UINT_PTR)DD_FALLBACK_TEMPLATE,mainwin,dd_proc,0);
    if(result==-1||result==-2){d.selection=-1;d.width_dirty=0;d.updating=0;result=DialogBoxIndirectParamW(instance,dd_make_template(),mainwin,dd_proc,0);}
    details_dialog=NULL;
    if(result==DD_IDOK){HRESULT hr=apply_columns(&d,d.rows,0);if(FAILED(hr)){apply_columns(&d,d.original,1);report_hr(L"Die Spalten konnten nicht vollständig geändert werden.",hr);}else set_status(active,ready);}
    else if(result<0)report_hr(L"Details auswählen konnte nicht geöffnet werden.",E_FAIL);
    free_details(&d);menu_command_running=0;request_tree_sync();
}
/* Folder properties are owned by the Shell, including folder template,
   inheritance, picture/icon picker and Apply/Cancel semantics. */
static BOOL filesystem_folder(void){if(!valid(active))return 0;DWORD attr=GetFileAttributesW(tabs[active].path);return attr!=0xffffffffu&&(attr&0x10u);}
static void customize_folder(void){
    if(!filesystem_folder()){set_status(active,L"Dieser Ordner kann nicht angepasst werden.");return;}
    menu_command_running=1;
    /* Select the actual localized property-sheet page where supported. */
    LPCWSTR page=(GetUserDefaultUILanguage()&0x3ff)==7?L"Anpassen":L"Customize";
    BOOL ok=SHObjectProperties(mainwin,2,tabs[active].path,page); /* SHOP_FILEPATH */
    menu_command_running=0;if(!ok)set_status(active,L"Ordner anpassen ist hier nicht verfügbar.");
}
