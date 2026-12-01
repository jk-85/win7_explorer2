/* Native, read-only Windows property sheet with a General page. All values
   are copied from the cached archive listing before entering the modal loop.
   Never extract, invoke Shell properties on a temporary file, or touch disk. */
#include "archive_properties_policy.h"
/* PROPSHEETPAGEW_V1 and PROPSHEETHEADERW_V2 layouts (Prsht.h). */
typedef struct {DWORD size,flags;HINSTANCE instance;const void *resource;HICON icon;LPCWSTR title;ArcDlgProc proc;LPARAM param;void *callback;UINT *refparent;} ArcPropPage;
typedef struct {DWORD size,flags;HWND parent;HINSTANCE instance;HICON icon;LPCWSTR caption;UINT pages;UINT_PTR start;const ArcPropPage *page;void *callback;HANDLE watermark,palette,header;} ArcPropHeader;
_Static_assert(sizeof(ArcPropPage)==72&&sizeof(ArcPropHeader)==96,"Win64 property sheet ABI");
DLL LPARAM WINAPI PropertySheetW(const ArcPropHeader*);
typedef struct {LPWSTR name,location;WCHAR type[264],size[80],packed[80],contents[80],modified[20],created[20],accessed[20],attributes[64],encrypted[20];HICON icon;} ArcPropData;
static LPCWSTR arc_prop_value(LPCWSTR text){return *text?text:L"\x2013";}
static LPARAM WINAPI archive_properties_proc(HWND h,UINT message,WPARAM w,LPARAM l){
    (void)w;if(message!=0x110u||!l)return 0;const ArcPropPage *page=(const ArcPropPage*)l;const ArcPropData *p=(const ArcPropData*)page->param;if(!p)return 0;
    LPCWSTR values[]={p->name,p->type,p->location,p->size,p->packed,p->contents,p->modified,p->created,p->accessed,p->attributes,p->encrypted};
    for(int i=0;i<11;i++){HWND control=GetDlgItem(h,201+i);if(control){SetWindowTextW(control,arc_prop_value(values[i]));SendMessageW(control,EM_SETSEL,0,0);}}
    if(p->icon)SendMessageW(GetDlgItem(h,190),0x0170u,(WPARAM)p->icon,0); /* STM_SETICON */
    return 1;
}
static void archive_properties_template(void){
    arc_dialog_words=0;arc_dlg_dword(WS_CHILD|WS_VISIBLE|0x440u);arc_dlg_dword(0);arc_dlg_word(23);arc_dlg_word(0);arc_dlg_word(0);arc_dlg_word(330);arc_dlg_word(211);
    arc_dlg_word(0);arc_dlg_word(0);arc_dlg_string(ui_text(L"Allgemein"));arc_dlg_word(9);arc_dlg_string(L"Segoe UI");
    arc_dlg_item(3u,9,7,24,16,190,L"Static",L""); /* SS_ICON */
    static const LPCWSTR labels[]={L"Name:",L"Dateityp:",L"Ort:",L"Größe:",L"Komprimierte Größe:",L"Enthält:",L"Geändert am:",L"Erstellt am:",L"Letzter Zugriff:",L"Attribute:",L"Verschlüsselt:"};
    for(int i=0;i<11;i++){int y=9+i*18;arc_dlg_item(0x80u,i?9:37,y+2,i?90:62,13,300+i,L"Static",ui_text(labels[i]));
        arc_dlg_item(WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL|0x800u,103,y,218,14,201+i,L"Edit",L"");} /* ES_READONLY */
}
static BOOL archive_properties(int slot){
    if(!archive_is_active(slot)||tabs[slot].pending_archive)return 0;ArchiveView *v=tabs[slot].archive;int count=archive_selected_count(v);if(count<1||count>(int)ARC_MAX_ITEMS)return 0;
    unsigned cap=arc_property_capacity((unsigned)count);ArcEntry **set=CoTaskMemAlloc((UINT_PTR)cap*sizeof(*set));if(!set){archive_status_error(slot,ARC_FAIL);return 0;}
    for(unsigned i=0;i<cap;i++)set[i]=NULL;ArcEntry *one=NULL;int selected=0;
    for(int row=-1;;){row=(int)SendMessageW(v->list,ARC_LVM_GETNEXTITEM,row,ARC_LVNI_SELECTED);if(row<0)break;ArcEntry *e=archive_row(v,row);if(!e||selected>=count)break;arc_property_add(set,cap,e);one=e;selected++;}
    if(selected!=count){CoTaskMemFree(set);return 0;}
    if(count!=1)one=NULL;ArcPropertyTotals totals=arc_property_totals(v->entries,v->folder,set,cap,one&&one->directory);CoTaskMemFree(set);
    ArcPropData d={0};WCHAR name[64]={0};if(!one){arc_property_number_lang((unsigned)count,name,ui_english);lstrcpynW(name+lstrlenW(name),ui_text(L" Elemente"),64-lstrlenW(name));}
    d.name=arc_dup(one?arc_basename(one->path):name);if(one){LPWSTR parent=arc_dup(one->path);if(parent){LPWSTR base=(LPWSTR)arc_basename(parent);if(base==parent)*parent=0;else base[-1]=0;d.location=arc_join(v->file,parent);CoTaskMemFree(parent);}}else d.location=arc_join(v->file,v->folder);if(!d.name||!d.location){if(d.name)CoTaskMemFree(d.name);if(d.location)CoTaskMemFree(d.location);archive_status_error(slot,ARC_FAIL);return 0;}
    if(totals.overflow)lstrcpynW(d.size,ui_text(L"Größe zu groß für Summenanzeige"),80);else arc_property_size_lang(totals.bytes,d.size,ui_english);
    if(!one||one->directory){arc_property_number_lang(totals.files,d.contents,ui_english);LPWSTR p=d.contents+lstrlenW(d.contents);lstrcpynW(p,totals.files==1?ui_text(L" Datei, "):ui_text(L" Dateien, "),80-(int)(p-d.contents));p=d.contents+lstrlenW(d.contents);arc_property_number_lang(totals.folders,p,ui_english);lstrcpynW(d.contents+lstrlenW(d.contents),UI(L" Ordner",totals.folders==1?L" folder":L" folders"),80-lstrlenW(d.contents));}
    if(one){arc_type_text_lang(one,d.type,ui_english);FAV_FILEINFO info={0};
        if(SHGetFileInfoW(arc_basename(one->path),one->directory?ARC_DIR:ARC_NORMAL,&info,sizeof(info),0x400u|ARC_SHGFI_USEFILEATTRIBUTES)&&*info.type)lstrcpynW(d.type,info.type,264);
        if(v->icons&&arc_system_icons)d.icon=ImageList_GetIcon(arc_system_icons,archive_file_icon(one),1u);
        unsigned long long packed=0;if(arc_property_packed(v->entries,one,&packed))arc_property_size_lang(packed,d.packed,ui_english);
        else if(!one->directory)lstrcpynW(d.packed,ui_text(L"Nicht einzeln verfügbar"),80);
        lstrcpynW(d.modified,one->meta.modified,20);lstrcpynW(d.created,one->meta.created,20);lstrcpynW(d.accessed,one->meta.accessed,20);lstrcpynW(d.attributes,one->meta.attributes,64);
        if(!one->directory)lstrcpynW(d.encrypted,one->encrypted?ui_text(L"Ja"):ui_text(L"Nein"),20);
    }else lstrcpynW(d.type,ui_text(L"Mehrere Elemente"),264);
    /* The page and all strings live until the native modal sheet closes. */
    archive_properties_template();ArcPropPage page={0};page.size=sizeof(page);page.flags=0x9u;page.instance=instance;page.resource=arc_dialog_template;page.title=ui_text(L"Allgemein");page.proc=archive_properties_proc;page.param=(LPARAM)&d;
    ArcPropHeader header={0};header.size=sizeof(header);header.flags=0x02000089u;header.parent=mainwin;header.instance=instance;header.caption=d.name;header.pages=1;header.page=&page;
    BOOL saved=menu_command_running;menu_command_running=1;LPARAM result=PropertySheetW(&header);menu_command_running=saved;
    if(d.icon)DestroyIcon(d.icon);CoTaskMemFree(d.location);CoTaskMemFree(d.name);
    if(result==-1){MessageBoxW(mainwin,ui_text(L"Eigenschaften konnten nicht angezeigt werden."),app_title,MB_OK|MB_ICONWARNING);return 0;}return 1;
}
