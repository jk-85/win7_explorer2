/* Explorer2's internal 7z pane: native list control, independent of the hidden
   physical Shell view. All archive IO runs in the serialized worker lane. */
#include "archive_sort_policy.h"
#define ARC_LVM_FIRST 0x1000u
#define ARC_LVM_GETITEMCOUNT (ARC_LVM_FIRST+4)
#define ARC_LVM_DELETEALLITEMS (ARC_LVM_FIRST+9)
#define ARC_LVM_GETNEXTITEM (ARC_LVM_FIRST+12)
#define ARC_LVM_HITTEST (ARC_LVM_FIRST+18)
#define ARC_LVM_SUBITEMHITTEST (ARC_LVM_FIRST+57)
#define ARC_LVM_GETITEMSTATE (ARC_LVM_FIRST+44)
#define ARC_LVM_GETSELECTEDCOUNT (ARC_LVM_FIRST+50)
#define ARC_LVIS_FOCUSED 1u
#define ARC_MF_DISABLED 3u
#define ARC_LVM_SETITEMSTATE (ARC_LVM_FIRST+43)
#define ARC_LVM_SORTITEMS (ARC_LVM_FIRST+48)
#define ARC_LVM_GETHEADER (ARC_LVM_FIRST+31)
#define ARC_LVM_SETEXTENDEDLISTVIEWSTYLE (ARC_LVM_FIRST+54)
#define ARC_LVM_GETITEMW (ARC_LVM_FIRST+75)
#define ARC_LVM_INSERTITEMW (ARC_LVM_FIRST+77)
#define ARC_LVM_INSERTCOLUMNW (ARC_LVM_FIRST+97)
#define ARC_LVM_SETITEMTEXTW (ARC_LVM_FIRST+116)
#define ARC_LVIF_TEXT 1u
#define ARC_LVIF_PARAM 4u
#define ARC_LVIS_SELECTED 2u
#define ARC_LVIS_DROPHILITED 8u
#define ARC_LVNI_SELECTED 2u
#define ARC_LVN_COLUMNCLICK ((UINT)-108)
#define ARC_LVN_BEGINDRAG ((UINT)-109)
#define ARC_LVN_ITEMCHANGED ((UINT)-101)
#define ARC_NM_DBLCLK ((UINT)-3)
#define ARC_NM_RCLICK ((UINT)-5)
#define ARC_NM_SETFOCUS ((UINT)-7)
#define ARC_WM_REDRAW 0xbu
#define ARC_CF_HDROP 15u
#define ARC_TYMED_HGLOBAL 1u
#define ARC_DRAGDROP_S_DROP ((HRESULT)0x00040100u)
#define ARC_DRAGDROP_S_CANCEL ((HRESULT)0x00040101u)
#define ARC_DRAGDROP_S_USEDEFAULTCURSORS ((HRESULT)0x00040102u)
#define ARC_SW_SHOWNA 8
#define ARC_VK_LBUTTON 1
#define ARC_WM_APP_DRAG 0x8018u
#define ARC_WM_APP_OPEN 0x8019u
#define ARC_WM_APP_CONTEXT 0x801au
#define ARC_OP_OPEN 0
#define ARC_OP_DRAG 2
#define ARC_OP_ENTRY 3
#define ARC_OP_REFRESH 4
#define ARC_FAIL 0
#define ARC_OK 1
#define ARC_NO_ENGINE 2
#define ARC_NO_FILE 3
#define ARC_CHANGED 4
#define ARC_PROTECTED 5
#define ARC_COLLISION 6
#define ARC_IS_FOLDER 7
#define ARC_NOT_SUPPORTED 8
#define ARC_PENDING_TEXT L"7z-Archiv wird verarbeitet ..."

typedef struct {UINT mask;int item,subitem;UINT state,stateMask;LPWSTR text;int textMax,image;LPARAM param;int indent,groupId;UINT columns;UINT *pColumns;int *pColFmt;int group;} ArcLVItem;
typedef struct {UINT mask;int fmt,width;LPWSTR text;int textMax,subitem,image,order,cxMin,cxDefault,cxIdeal;} ArcLVColumn;
typedef struct {UINT mask;int width;LPWSTR text;HANDLE bitmap;int textMax,fmt;LPARAM param;int image,order;UINT type;void *filter;UINT state;} ArcHeaderItem;
_Static_assert(sizeof(ArcHeaderItem)==72,"archive header ABI");
typedef struct {POINT pt;UINT flags;int item,subitem,group;} ArcHit;
typedef struct {NMHDR hdr;int item,subitem;UINT newState,oldState,changed;POINT action;LPARAM param;} ArcNotify;
typedef struct {unsigned short cf;void *target;DWORD aspect;LONG index;DWORD medium;} ArcFormat;
typedef struct {DWORD medium;HANDLE data;void *release;} ArcMedium;
_Static_assert(sizeof(ArcLVItem)==88&&sizeof(ArcLVColumn)==56&&sizeof(ArcNotify)==64&&sizeof(ArcFormat)==32&&sizeof(ArcMedium)==24,"archive list/OLE ABI");
typedef struct {DragDataVtbl base;HRESULT (WINAPI *GetData)(DragData*,ArcFormat*,ArcMedium*);void *GetDataHere;HRESULT (WINAPI *QueryGetData)(DragData*,ArcFormat*);} ArcDataVtbl;
DLL void WINAPI ReleaseStgMedium(ArcMedium*);
DLL UINT WINAPI DragQueryFileW(HANDLE,UINT,LPWSTR,UINT);
DLL HRESULT WINAPI SHCreateDataObject(PIDL,UINT,const PIDL*,DragData*,const GUID*,void**);
DLL PIDL WINAPI ILFindLastID(PIDL);
DLL short WINAPI GetAsyncKeyState(int);
DLL BOOL WINAPI SetWindowPos(HWND,HWND,int,int,int,int,UINT);
DLL LONG WINAPI GetWindowLongW(HWND,int);
DLL LONG WINAPI SetWindowLongW(HWND,int,LONG);
static const GUID IID_ArcData={0x0000010e,0,0,{0xc0,0,0,0,0,0,0,0x46}};
static const GUID IID_ArcDropSource={0x00000121,0,0,{0xc0,0,0,0,0,0,0,0x46}};
typedef struct ArcSource ArcSource;
typedef struct {HRESULT (WINAPI *QueryInterface)(ArcSource*,const GUID*,void**);ULONG (WINAPI *AddRef)(ArcSource*);ULONG (WINAPI *Release)(ArcSource*);HRESULT (WINAPI *QueryContinueDrag)(ArcSource*,BOOL,DWORD);HRESULT (WINAPI *GiveFeedback)(ArcSource*,DWORD);} ArcSourceVtbl;
struct ArcSource{const ArcSourceVtbl *v;ULONG refs;};
DLL HRESULT WINAPI DoDragDrop(DragData*,ArcSource*,DWORD,DWORD*);
typedef struct ArchiveDrop ArchiveDrop;
struct ArchiveDrop{TreeDrop base;ULONG refs;int slot;HWND hwnd;BOOL accepts;int highlight;};
struct ArchiveView{
    HWND list,progress_label,progress_bar;ArchiveDrop *drop;BOOL registered,rendering,encrypted,special,icons;
    int sort_column,shown_progress;BOOL sort_descending,progress_visible,marquee,type_visible;
    LPWSTR file,folder,address;PIDL file_pidl;ArcEntry *entries;ArcStamp stamp;
    ArcTemp *cached;unsigned generation,cached_generation,context_generation;POINT context_point;BOOL context_item;
};
struct ArchiveRequest{AsyncJob job;int slot,op,outcome;LPWSTR path,folder,target;PIDL file_pidl;ArcEntry *entries;ArcInput *inputs;ArcStamp stamp;ArcTemp *temp;BOOL encrypted,special;unsigned generation;int progress;WCHAR digest[65];};
#include "archive_ui_helpers.inc"
static unsigned archive_updates;
static int archive_source_slot=-1;
static BOOL archive_write_pending(int slot){return valid(slot)&&tabs[slot].pending_archive&&arc_write_operation(tabs[slot].pending_archive->op);}
static BOOL archive_updates_pending(void){return archive_updates!=0;}
static BOOL archive_is_active(int slot){return valid(slot)&&tabs[slot].archive!=NULL;}
static LPCWSTR archive_tab_label(int slot){
    Pane *t=&tabs[slot];if(archive_is_active(slot))return arc_basename(t->archive->address);
    if(t->search_result)return *t->search_scope_label?(t->search_scope_generated?ui_text(t->search_scope_label):t->search_scope_label):ui_text(L"Suchergebnisse");
    return t->label_generated?ui_text(t->label):t->label;
}
static LPCWSTR archive_address(int slot){return archive_is_active(slot)?tabs[slot].archive->address:NULL;}
static HWND archive_window(int slot){return archive_is_active(slot)?tabs[slot].archive->list:NULL;}
static int archive_count(int slot){return archive_is_active(slot)?(int)SendMessageW(tabs[slot].archive->list,ARC_LVM_GETITEMCOUNT,0,0):0;}
static void archive_status_error(int slot,int outcome){
    LPCWSTR status=outcome==ARC_NO_ENGINE?L"7-Zip nicht gefunden. Bitte 7-Zip installieren (7z.exe).":outcome==ARC_NO_FILE?L"7z-Archiv nicht erreichbar.":outcome==ARC_CHANGED?L"Archiv wurde geändert. Bitte mit F5 aktualisieren.":outcome==ARC_PROTECTED?L"Verschlüsselte oder spezielle Archive können hier nicht geändert werden.":outcome==ARC_COLLISION?L"Dateiname existiert bereits im Archiv. Nichts wurde überschrieben.":outcome==ARC_NOT_SUPPORTED?L"Archiv enthält nicht unterstützte Pfade oder Einträge.":L"7z-Vorgang fehlgeschlagen (Datei, Pfad, Passwort oder Archiv prüfen).";
    set_status(slot,status);if(visible(slot))MessageBoxW(mainwin,ui_text(status),app_title,MB_OK|MB_ICONWARNING);
}
static void archive_update_address(int slot){
    Pane *p=&tabs[slot];ArchiveView *v=p->archive;if(!v)return;
    LPWSTR s=arc_join(v->file,v->folder);if(s){if(v->address&&lstrcmpiW(v->address,s))p->search_address_locked=0;if(v->address)CoTaskMemFree(v->address);v->address=s;}
    if(slot==active&&!p->search_address_locked){release_tree_viewport();request_tree_sync();}
    recent_record_address(slot,v->address);p->editing=0;refresh_address(slot,1);update_label(slot);if(p->new_folder_button)EnableWindow(p->new_folder_button,0);if(p->view_button)EnableWindow(p->view_button,0);
}
static void archive_size_text(unsigned long long n,WCHAR *out){WCHAR rev[24];int j=0;do{rev[j++]=(WCHAR)(L'0'+n%10);n/=10;}while(n);int k=0;while(j)out[k++]=rev[--j];out[k]=0;}
/* Internal 7z folders use the same explicit per-folder opt-in, with a
   native list-view column instead of IColumnManager. Keep Name/Size indices
   stable by appending Type at index 2. */
static BOOL archive_set_type_column(ArchiveView *v,BOOL show){
    if(v->type_visible==show)return 1;
    if(show){ArcLVColumn c={0};c.mask=1u|2u|4u|8u;c.width=145;c.text=(LPWSTR)ui_text(L"Typ");c.subitem=2;
        if((int)SendMessageW(v->list,ARC_LVM_INSERTCOLUMNW,2,(LPARAM)&c)<0)return 0;}
    else if(!SendMessageW(v->list,ARC_LVM_FIRST+28,2,0))return 0; /* LVM_DELETECOLUMN */
    v->type_visible=show;return 1;
}
static void archive_restore_sort(int slot,ArchiveView *v){
    WCHAR key[68];FolderState state;
    v->sort_column=0;v->sort_descending=0;
    if(!folder_state_key(key,slot,L'A',v->file,v->folder,NULL))key[0]=0;
    archive_set_type_column(v,(load_type_columns(key)&1u)!=0);
    if(folder_state_load(key,&state)&&state.sort_count==1){
        if(state.sort[0].key.pid<=2){v->sort_column=(int)state.sort[0].key.pid;v->sort_descending=state.sort[0].direction<0;}
    }
}
static void archive_save_sort(int slot,ArchiveView *v){
    WCHAR key[68];FolderState state={.version=FOLDER_STATE_VERSION,.mode=FVM_DETAILS,.size=-1,.sort_count=1};
    state.sort[0].key.pid=(DWORD)v->sort_column;state.sort[0].direction=v->sort_descending?-1:1;
    if(folder_state_key(key,slot,L'A',v->file,v->folder,NULL))folder_state_save(key,&state);
}
static int WINAPI archive_compare_items(LPARAM a,LPARAM b,LPARAM context){
    ArchiveView *v=(ArchiveView*)context;return arc_compare_rows((ArcEntry*)a,(ArcEntry*)b,v->sort_column,v->sort_descending);
}
static void archive_sort_rows(ArchiveView *v){
    SendMessageW(v->list,ARC_LVM_SORTITEMS,(WPARAM)v,(LPARAM)archive_compare_items);
    HWND header=(HWND)SendMessageW(v->list,ARC_LVM_GETHEADER,0,0);
    if(header)for(int col=0;col<(v->type_visible?3:2);col++){ArcHeaderItem i={0};i.mask=4u;
        if(SendMessageW(header,0x120bu,col,(LPARAM)&i)){i.fmt&=~0x600;if((col==0?0:col==1?2:1)==v->sort_column)i.fmt|=v->sort_descending?0x200:0x400;SendMessageW(header,0x120cu,col,(LPARAM)&i);}}
}
static ArcEntry *archive_row(ArchiveView *v,int row){
    if(row<0)return NULL;ArcLVItem i={0};i.mask=ARC_LVIF_PARAM;i.item=row;return SendMessageW(v->list,ARC_LVM_GETITEMW,0,(LPARAM)&i)?(ArcEntry*)i.param:NULL;
}
static void archive_type_cell(ArchiveView *v,int row,const ArcEntry *e){
    if(!v->type_visible||!e)return;
    WCHAR text[264];arc_type_text_lang(e,text,ui_english);ArcLVItem i={0};i.subitem=2;i.text=text;
    SendMessageW(v->list,ARC_LVM_SETITEMTEXTW,row,(LPARAM)&i);
}
static void archive_update_type_text(ArchiveView *v){
    if(v->type_visible){int count=(int)SendMessageW(v->list,ARC_LVM_GETITEMCOUNT,0,0);
        for(int row=0;row<count;row++)archive_type_cell(v,row,archive_row(v,row));}
}
static void archive_type_menu(int slot,POINT point){
    if(!archive_is_active(slot)||tabs[slot].pending_archive||menu_command_running)return;
    ArchiveView *v=tabs[slot].archive;HMENU m=CreatePopupMenu();if(!m)return;
    AppendMenuW(m,MF_STRING|(v->type_visible?8u:0),1,ui_text(L"Typ"));
    menu_command_running=1;UINT cmd=TrackPopupMenu(m,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,point.x,point.y,0,mainwin,NULL);DestroyMenu(m);
    if(cmd==1&&tabs[slot].archive==v&&archive_set_type_column(v,!v->type_visible)){
        WCHAR key[68];if(folder_state_key(key,slot,L'A',v->file,v->folder,NULL))save_type_columns(key,v->type_visible?1u:0u);
        archive_update_type_text(v);archive_sort_rows(v);
    }
    menu_command_running=0;
}
static void archive_render(int slot){
    ArchiveView *v=tabs[slot].archive;if(!v||!v->list)return;v->rendering=1;v->generation++;v->cached=NULL;
    SendMessageW(v->list,ARC_WM_REDRAW,0,0);SendMessageW(v->list,ARC_LVM_DELETEALLITEMS,0,0);
    int row=0;for(int folders=1;folders>=0;folders--)for(ArcEntry *e=v->entries;e;e=e->next){
        LPCWSTR child=arc_child(e->path,v->folder);
        if(*tabs[slot].search_query){if(*v->folder&&!arc_descendant(e->path,v->folder))continue;child=e->path+(*v->folder?lstrlenW(v->folder)+1:0);if(!search_filename(arc_basename(child),tabs[slot].search_query))continue;}
        if(!child||!!e->directory!=folders)continue;
        ArcLVItem i={0};i.mask=ARC_LVIF_TEXT|ARC_LVIF_PARAM;i.item=row;i.text=(LPWSTR)child;i.param=(LPARAM)e;
        if(v->icons){i.mask|=ARC_LVIF_IMAGE;i.image=archive_file_icon(e);}
        int inserted=(int)SendMessageW(v->list,ARC_LVM_INSERTITEMW,0,(LPARAM)&i);if(inserted<0)continue;row++;
        WCHAR size[32];if(!e->directory){archive_size_text(arc_display_kb(e->size),size);lstrcpynW(size+lstrlenW(size),L" KB",4);i.subitem=1;i.text=size;SendMessageW(v->list,ARC_LVM_SETITEMTEXTW,inserted,(LPARAM)&i);}
        archive_type_cell(v,inserted,e);
    }
    archive_sort_rows(v);SendMessageW(v->list,ARC_WM_REDRAW,1,0);InvalidateRect(v->list,NULL,1);v->rendering=0;
    archive_update_address(slot);if(visible(slot))set_count_part(slot&1,row);
}
static HWND archive_shell_window(Pane *t){ShellView *s=NULL;HWND h=NULL;if(t->browser&&!FAILED(t->browser->v->GetCurrentView(t->browser,&IID_IShellView,(void**)&s))&&s){s->v->GetWindow(s,&h);s->v->Release(s);}return h;}
static void archive_resize(int slot){if(archive_is_active(slot)){Pane *t=&tabs[slot];ArchiveView *v=t->archive;RECT r={0};GetClientRect(t->host,&r);
    int strip=v->progress_visible&&v->progress_bar&&v->progress_label?44:0;int bottom=r.bottom>strip?r.bottom-strip:0;
    SetWindowPos(v->list,(HWND)0,0,0,r.right,bottom,0x10u);
    if(strip){int width=r.right>12?r.right-12:0;SetWindowPos(v->progress_label,(HWND)0,6,bottom+3,width,19,0x10u);SetWindowPos(v->progress_bar,(HWND)0,6,bottom+23,width,15,0x10u);}
    HWND h=archive_shell_window(t);if(h)ShowWindow(h,SW_HIDE);}}
static void archive_progress_show(int slot){
    if(!archive_is_active(slot))return;ArchiveView *v=tabs[slot].archive;ArchiveRequest *r=tabs[slot].pending_archive;BOOL show=r&&(arc_write_operation(r->op)||r->op==ARC_OP_SHA256);
    if(show!=v->progress_visible){v->progress_visible=show;v->shown_progress=-1;
        if(!show&&v->progress_bar){SendMessageW(v->progress_bar,0x40au,0,0);v->marquee=0;}
        if(v->progress_label)ShowWindow(v->progress_label,show?ARC_SW_SHOWNA:SW_HIDE);
        if(v->progress_bar)ShowWindow(v->progress_bar,show?ARC_SW_SHOWNA:SW_HIDE);archive_resize(slot);
    }
    if(!show)return;int code=arc_progress_read(&r->progress);if(code==v->shown_progress)return;v->shown_progress=code;
    static const LPCWSTR phases[]={L"7z: Wartet auf Verarbeitung",L"7z: Vorbereitung",L"7z: Quelldateien kopieren (je Datei)",L"7z: Archivkopie erstellen",L"7z: Dateien komprimieren",L"7z: Archiv prüfen",L"7z: Archiv übernehmen",L"7z: Temporäre Dateien aufräumen"};
    int phase=arc_progress_phase(code),pct=arc_progress_percent(code);if(phase<0||phase>=8)return;
    WCHAR text[128];lstrcpynW(text,ui_text(r->op==ARC_OP_SHA256?(phase==ARC_STAGE_VERIFY?L"SHA256: Prüfsumme berechnen":L"SHA256: Datei entpacken"):phase==ARC_STAGE_COMPRESS&&arc_edit_operation(r->op)?L"7z: Archiv bearbeiten":phases[phase]),128);if(pct>=0){int n=lstrlenW(text);text[n++]=L' ';text[n++]=L'–';text[n++]=L' ';archive_size_text((unsigned)pct,text+n);n=lstrlenW(text);text[n++]=L'%';text[n]=0;}
    if(v->progress_label&&v->progress_bar){SetWindowTextW(v->progress_label,text);BOOL marquee=pct<0;
        /* PBS_MARQUEE and PBM_SETMARQUEE are available with comctl32 v6 on Win7. */
        LONG style=GetWindowLongW(v->progress_bar,-16);if(marquee!=!!(style&8)){
            SendMessageW(v->progress_bar,0x40au,0,0);SetWindowLongW(v->progress_bar,-16,marquee?style|8:style&~8);v->marquee=0;
        }
        if(marquee){if(!v->marquee){SendMessageW(v->progress_bar,0x40au,1,35);v->marquee=1;}}
        else SendMessageW(v->progress_bar,0x402u,(WPARAM)pct,0);
    }else set_status(slot,ARC_PENDING_TEXT);
}
static void archive_progress_tick(void){for(int slot=0;slot<MAX_PANES;slot++)if(archive_is_active(slot))archive_progress_show(slot);}

static HRESULT WINAPI arc_drop_qi(TreeDrop *self,const GUID *iid,void **out){if(!out)return E_POINTER;*out=NULL;if(guid_equal(iid,&IID_IUnknown)||guid_equal(iid,&IID_TreeDropTarget)){*out=self;self->v->AddRef(self);return S_OK;}return E_NOINTERFACE;}
static ULONG WINAPI arc_drop_ref(TreeDrop *s){return ++((ArchiveDrop*)s)->refs;}
static ULONG WINAPI arc_drop_release(TreeDrop *s){ArchiveDrop *d=(ArchiveDrop*)s;ULONG n=--d->refs;if(!n)CoTaskMemFree(d);return n;}
static ArchiveView *arc_drop_view(ArchiveDrop *d){return archive_is_active(d->slot)&&tabs[d->slot].archive->drop==d?tabs[d->slot].archive:NULL;}
static void arc_drop_mark(ArchiveDrop *d,int row){
    if(d->highlight==row)return;ArcLVItem i={0};i.stateMask=ARC_LVIS_DROPHILITED;
    if(d->highlight>=0)SendMessageW(d->hwnd,ARC_LVM_SETITEMSTATE,d->highlight,(LPARAM)&i);
    d->highlight=row;if(row>=0){i.state=ARC_LVIS_DROPHILITED;SendMessageW(d->hwnd,ARC_LVM_SETITEMSTATE,row,(LPARAM)&i);}
}
static BOOL arc_can_drop(ArchiveDrop *d){ArchiveView *v=arc_drop_view(d);return v&&visible(d->slot)&&!closing&&!tabs[d->slot].pending_archive&&!tabs[d->slot].pending_nav&&!tabs[d->slot].busy&&!v->encrypted&&!v->special&&archive_source_slot!=d->slot;}
static ArcEntry *arc_drop_folder(ArchiveDrop *d,POINT p){
    ArchiveView *v=arc_drop_view(d);if(!v)return NULL;ArcHit h={0};h.pt=p;ScreenToClient(v->list,&h.pt);int row=(int)SendMessageW(v->list,ARC_LVM_HITTEST,0,(LPARAM)&h);ArcEntry *e=archive_row(v,row);if(!e||!e->directory){arc_drop_mark(d,-1);return NULL;}arc_drop_mark(d,row);return e;
}
static ArcFormat arc_hdrop_format(void){ArcFormat f={ARC_CF_HDROP,NULL,1u,-1,ARC_TYMED_HGLOBAL};return f;}
static const ArcDataVtbl *arc_data_vtbl(DragData *d){return (const ArcDataVtbl*)d->v;}
static HRESULT WINAPI arc_drop_enter(TreeDrop *s,DragData *data,DWORD keys,POINT p,DWORD *effect){
    (void)keys;ArchiveDrop *d=(ArchiveDrop*)s;if(!effect)return E_POINTER;ArcFormat f=arc_hdrop_format();d->accepts=data&&arc_can_drop(d)&&arc_data_vtbl(data)->QueryGetData(data,&f)==S_OK;
    *effect=d->accepts?*effect&ARC_COPY:0;if(*effect)arc_drop_folder(d,p);else arc_drop_mark(d,-1);return S_OK;
}
static HRESULT WINAPI arc_drop_over(TreeDrop *s,DWORD keys,POINT p,DWORD *effect){
    (void)keys;ArchiveDrop *d=(ArchiveDrop*)s;if(!effect)return E_POINTER;*effect=d->accepts&&arc_can_drop(d)?*effect&ARC_COPY:0;if(*effect)arc_drop_folder(d,p);else arc_drop_mark(d,-1);return S_OK;
}
static HRESULT WINAPI arc_drop_leave(TreeDrop *s){ArchiveDrop *d=(ArchiveDrop*)s;d->accepts=0;if(arc_drop_view(d))arc_drop_mark(d,-1);return S_OK;}
static void archive_job_work(AsyncJob*);
static void archive_job_finish(AsyncJob*);
static void archive_job_dispose(AsyncJob*);
static ArchiveRequest *archive_new_job(int slot,int op,LPCWSTR path){
    ArchiveRequest *r=CoTaskMemAlloc(sizeof(*r));if(!r)return NULL;*r=(ArchiveRequest){0};r->slot=slot;r->op=op;r->path=arc_dup(path);
    if(!r->path){CoTaskMemFree(r);return NULL;}r->job.lane=ASYNC_ARCHIVE;r->job.work=archive_job_work;r->job.finish=archive_job_finish;r->job.dispose=archive_job_dispose;return r;
}
static void archive_submit(ArchiveRequest *r){int slot=r->slot;tabs[slot].pending_archive=r;if(arc_write_operation(r->op))archive_updates++;async_submit(&r->job);set_status(slot,ARC_PENDING_TEXT);if(arc_write_operation(r->op)||r->op==ARC_OP_SHA256)archive_progress_show(slot);}
static BOOL arc_drop_inputs(ArchiveDrop *d,DragData *data,LPCWSTR folder){
    ArchiveView *v=arc_drop_view(d);if(!v||!data)return 0;ArcFormat f=arc_hdrop_format();ArcMedium m={0};
    if(FAILED(arc_data_vtbl(data)->GetData(data,&f,&m)))return 0;
    ArchiveRequest *r=archive_new_job(d->slot,ARC_OP_ADD,v->file);BOOL ok=r&&m.medium==ARC_TYMED_HGLOBAL&&m.data;int outcome=ARC_FAIL;
    if(ok){r->stamp=v->stamp;r->folder=arc_dup(folder);ok=r->folder!=NULL;}
    UINT n=ok?DragQueryFileW(m.data,0xffffffffu,NULL,0):0;if(!n||n>ARC_MAX_ITEMS)ok=0;
    ArcInput **tail=r?&r->inputs:NULL;
    for(UINT i=0;ok&&i<n;i++){
        UINT len=DragQueryFileW(m.data,i,NULL,0);LPWSTR p=len&&len<PATH_CAP?CoTaskMemAlloc((UINT_PTR)(len+1)*sizeof(WCHAR)):NULL;LPWSTR relative=NULL;
        ok=p&&DragQueryFileW(m.data,i,p,len+1)==len&&archive_absolute_path(p)&&lstrcmpiW(p,v->file)!=0;
        if(ok){LPCWSTR name=arc_basename(p);ok=arc_component_valid(name,lstrlenW(name));if(ok)relative=arc_join(folder,name);ok=ok&&relative&&arc_relative_valid(relative);}
        if(ok&&arc_find_entry(v->entries,relative)){ok=0;outcome=ARC_COLLISION;}
        for(ArcInput *e=r->inputs;ok&&e;e=e->next)if(!lstrcmpiW(e->relative,relative)){ok=0;outcome=ARC_COLLISION;}
        if(ok)ok=arc_push_input(&tail,p,relative,0,0);if(p)CoTaskMemFree(p);if(relative)CoTaskMemFree(relative);
    }
    ReleaseStgMedium(&m);
    if(ok){archive_submit(r);return 1;}
    if(r){r->op=ARC_OP_OPEN;archive_job_dispose(&r->job);}set_status(d->slot,outcome==ARC_COLLISION?L"Name bereits im Archiv vorhanden – nichts überschrieben.":L"Diese Auswahl kann nicht zum Archiv hinzugefügt werden.");return 0;
}
static HRESULT WINAPI arc_drop_drop(TreeDrop *s,DragData *data,DWORD keys,POINT p,DWORD *effect){
    (void)keys;ArchiveDrop *d=(ArchiveDrop*)s;if(!effect)return E_POINTER;DWORD allowed=*effect;*effect=0;
    if((allowed&ARC_COPY)&&arc_can_drop(d)){ArchiveView *v=arc_drop_view(d);ArcEntry *folder=arc_drop_folder(d,p);if(arc_drop_inputs(d,data,folder?folder->path:v->folder))*effect=ARC_COPY;}
    arc_drop_leave(s);return S_OK;
}
static const TreeDropVtbl arc_drop_vtbl={arc_drop_qi,arc_drop_ref,arc_drop_release,arc_drop_enter,arc_drop_over,arc_drop_leave,arc_drop_drop};
static void archive_destroy_view(int slot){
    Pane *t=&tabs[slot];ArchiveView *v=t->archive;if(!v)return;t->archive=NULL;search_reset(slot);
    if(v->drop){v->drop->slot=-1;if(v->registered)RevokeDragDrop(v->list);arc_drop_release(&v->drop->base);}
    if(v->progress_label)DestroyWindow(v->progress_label);if(v->progress_bar)DestroyWindow(v->progress_bar);if(v->list)DestroyWindow(v->list);arc_free_entries(v->entries);if(v->file_pidl)CoTaskMemFree(v->file_pidl);if(v->file)CoTaskMemFree(v->file);if(v->folder)CoTaskMemFree(v->folder);if(v->address)CoTaskMemFree(v->address);CoTaskMemFree(v);
    HWND h=archive_shell_window(t);if(h)ShowWindow(h,ARC_SW_SHOWNA);if(t->new_folder_button)EnableWindow(t->new_folder_button,1);if(t->view_button)EnableWindow(t->view_button,1);
}
static BOOL archive_create_view(int slot,ArchiveRequest *r){
    Pane *t=&tabs[slot];ArchiveView *v=CoTaskMemAlloc(sizeof(*v));if(!v)return 0;*v=(ArchiveView){0};v->file=arc_dup(r->path);v->folder=arc_dup(r->folder?r->folder:L"");v->address=arc_dup(r->path);
    if(!v->file||!v->folder||!v->address)goto fail;
    v->list=CreateWindowExW(0x200u,L"SysListView32",L"",WS_CHILD|WS_TABSTOP|WS_CLIPSIBLINGS|ARC_LVS_SHAREIMAGELISTS|0x0001u|0x0008u,0,0,1,1,t->host,NULL,instance,NULL);if(!v->list)goto fail;
    SendMessageW(v->list,WM_SETFONT,(WPARAM)GetStockObject(17),1);SetWindowTheme(v->list,L"Explorer",NULL);SendMessageW(v->list,ARC_LVM_SETEXTENDEDLISTVIEWSTYLE,0,0x20u|0x10000u);
    archive_init_icons(v);
    static const LPCWSTR names[]={L"Name",L"Größe"};static const int widths[]={220,115};
    for(int i=0;i<2;i++){ArcLVColumn c={0};c.mask=1u|2u|4u|8u;c.width=widths[i];c.text=(LPWSTR)ui_text(names[i]);c.subitem=i;c.fmt=i==1?1:0;SendMessageW(v->list,ARC_LVM_INSERTCOLUMNW,i,(LPARAM)&c);}
    v->progress_label=CreateWindowExW(0,L"STATIC",L"",WS_CHILD|WS_CLIPSIBLINGS|0x80u,0,0,1,1,t->host,NULL,instance,NULL);
    v->progress_bar=CreateWindowExW(0,L"msctls_progress32",L"",WS_CHILD|WS_CLIPSIBLINGS,0,0,1,1,t->host,NULL,instance,NULL);
    if(v->progress_label&&v->progress_bar){SendMessageW(v->progress_label,WM_SETFONT,(WPARAM)GetStockObject(17),1);SendMessageW(v->progress_bar,0x406u,0,100);}
    else {if(v->progress_label)DestroyWindow(v->progress_label);if(v->progress_bar)DestroyWindow(v->progress_bar);v->progress_label=v->progress_bar=NULL;}
    ArchiveDrop *d=CoTaskMemAlloc(sizeof(*d));if(!d)goto fail;*d=(ArchiveDrop){.base={&arc_drop_vtbl},.refs=1,.slot=slot,.hwnd=v->list,.highlight=-1};v->drop=d;
    if(FAILED(RegisterDragDrop(v->list,&d->base)))goto fail;v->registered=1;
    remember_ordinary_view(t);archive_destroy_view(slot);search_reset(slot);t->search_address_locked=0;t->archive=v;archive_restore_sort(slot,v);v->file_pidl=r->file_pidl;r->file_pidl=NULL;v->entries=r->entries;r->entries=NULL;v->stamp=r->stamp;v->encrypted=r->encrypted;v->special=r->special;
    clear_native_menus();reset_selection_metadata(slot);archive_resize(slot);archive_render(slot);ShowWindow(v->list,ARC_SW_SHOWNA);if(visible(slot)){activate_pane(slot);SetFocus(v->list);}return 1;
 fail:if(v->drop){v->drop->slot=-1;if(v->registered)RevokeDragDrop(v->list);arc_drop_release(&v->drop->base);}if(v->progress_label)DestroyWindow(v->progress_label);if(v->progress_bar)DestroyWindow(v->progress_bar);if(v->list)DestroyWindow(v->list);if(v->file)CoTaskMemFree(v->file);if(v->folder)CoTaskMemFree(v->folder);if(v->address)CoTaskMemFree(v->address);CoTaskMemFree(v);return 0;
}
static HRESULT WINAPI arc_src_qi(ArcSource *s,const GUID *iid,void **out){if(!out)return E_POINTER;*out=NULL;if(guid_equal(iid,&IID_IUnknown)||guid_equal(iid,&IID_ArcDropSource)){*out=s;s->v->AddRef(s);return S_OK;}return E_NOINTERFACE;}
static ULONG WINAPI arc_src_ref(ArcSource *s){return ++s->refs;}
static ULONG WINAPI arc_src_release(ArcSource *s){return s->refs>1?--s->refs:1;}
static HRESULT WINAPI arc_src_continue(ArcSource *s,BOOL escape,DWORD keys){(void)s;return escape?ARC_DRAGDROP_S_CANCEL:!(keys&1u)?ARC_DRAGDROP_S_DROP:S_OK;}
static HRESULT WINAPI arc_src_feedback(ArcSource *s,DWORD effect){(void)s;(void)effect;return ARC_DRAGDROP_S_USEDEFAULTCURSORS;}
static const ArcSourceVtbl arc_source_vtbl={arc_src_qi,arc_src_ref,arc_src_release,arc_src_continue,arc_src_feedback};
/* Use the Shell's standard IDataObject so ordinary Explorer, the other
   Explorer2 pane, and the navigation tree all receive real extracted files. */
static BOOL archive_start_drag(int slot,ArcTemp *tmp){
    if(!tmp||!visible(slot)||archive_ole_drag||!(GetAsyncKeyState(ARC_VK_LBUTTON)&0x8000))return 0;
    LPWSTR pat=arc_join(tmp->path,L"*");if(!pat)return 0;FAV_FIND_DATA f={0};HANDLE find=FindFirstFileW(pat,&f);CoTaskMemFree(pat);if(find==INVALID_HANDLE_VALUE)return 0;
    PIDL parent=NULL,*absolute=NULL,*child=NULL;UINT count=0,cap=0;DragData *data=NULL;BOOL ok=!FAILED(SHParseDisplayName(tmp->path,NULL,&parent,0,NULL))&&parent;
    do{if(!ok)break;if(!lstrcmpW(f.name,L".")||!lstrcmpW(f.name,L".."))continue;
        if(count==cap){UINT nc=cap?cap*2:16;PIDL *a=CoTaskMemAlloc((UINT_PTR)nc*sizeof(PIDL)),*b=CoTaskMemAlloc((UINT_PTR)nc*sizeof(PIDL));if(!a||!b){if(a)CoTaskMemFree(a);if(b)CoTaskMemFree(b);ok=0;break;}for(UINT j=0;j<count;j++){a[j]=absolute[j];b[j]=child[j];}if(absolute)CoTaskMemFree(absolute);if(child)CoTaskMemFree(child);absolute=a;child=b;cap=nc;}
        LPWSTR p=arc_join(tmp->path,f.name);PIDL id=NULL;ok=p&&!FAILED(SHParseDisplayName(p,NULL,&id,0,NULL))&&id;if(p)CoTaskMemFree(p);
        if(ok){absolute[count]=id;child[count]=ILFindLastID(id);count++;}else if(id)CoTaskMemFree(id);
    }while(FindNextFileW(find,&f));FindClose(find);
    if(ok&&count&&!FAILED(SHCreateDataObject(parent,count,(const PIDL*)child,NULL,&IID_ArcData,(void**)&data))&&data){
        ArcSource src={&arc_source_vtbl,1};DWORD effect=0;archive_ole_drag=1;archive_source_slot=slot;ReleaseCapture();DoDragDrop(data,&src,ARC_COPY,&effect);archive_source_slot=-1;archive_ole_drag=0;data->v->Release(data);ok=1;
    }else ok=0;
    for(UINT i=0;i<count;i++)CoTaskMemFree(absolute[i]);if(absolute)CoTaskMemFree(absolute);if(child)CoTaskMemFree(child);if(parent)CoTaskMemFree(parent);return ok;
}
static void archive_job_work(AsyncJob *job){
    ArchiveRequest *r=(ArchiveRequest*)job;r->outcome=ARC_FAIL;ArcStamp stamp={0};if(arc_write_operation(r->op)||r->op==ARC_OP_SHA256)arc_report(&r->progress,ARC_STAGE_PREPARE,-1);
    DWORD attr=GetFileAttributesW(r->path);if(attr!=ARC_INVALID&&(attr&ARC_DIR)&&r->op==ARC_OP_OPEN){r->outcome=r->folder?ARC_FAIL:ARC_IS_FOLDER;return;}
    HANDLE h=arc_open_original(r->path,&stamp);if(h==INVALID_HANDLE_VALUE){r->outcome=ARC_NO_FILE;return;}
    LPWSTR exe=CoTaskMemAlloc(PATH_CAP*sizeof(WCHAR));if(!exe||!arc_find_engine(exe,PATH_CAP)){r->outcome=ARC_NO_ENGINE;goto done;}
    if(r->op!=ARC_OP_OPEN&&r->op!=ARC_OP_REFRESH&&!arc_same_stamp(&stamp,&r->stamp)){r->outcome=ARC_CHANGED;goto done;}
    r->temp=arc_new_temp();if(!r->temp)goto done;
    if(r->op==ARC_OP_OPEN||r->op==ARC_OP_REFRESH){
        if(arc_list(exe,r->path,r->temp,&r->entries,&r->encrypted,&r->special)&&arc_current_stamp(r->path,&stamp)){ArcEntry *folder=r->folder?arc_find_entry(r->entries,r->folder):NULL;if(!r->folder||(folder&&folder->directory)){r->stamp=stamp;r->outcome=ARC_OK;}}
    }else if(r->op==ARC_OP_ADD){
        CloseHandle(h);h=INVALID_HANDLE_VALUE;
        if(arc_update(exe,r->path,&r->stamp,r->temp,r->inputs,&r->entries,&r->stamp,&r->encrypted,&r->special,&r->progress))r->outcome=ARC_OK;
    }else if(arc_edit_operation(r->op)){
        CloseHandle(h);h=INVALID_HANDLE_VALUE;
        if(arc_edit_archive(exe,r->path,&r->stamp,r->temp,r->op,r->inputs,r->target,&r->entries,&r->stamp,&r->encrypted,&r->special,&r->progress))r->outcome=ARC_OK;
    }else if(r->op==ARC_OP_SHA256){
        if(r->inputs&&!r->inputs->directory&&!r->inputs->next&&arc_extract_inputs(exe,r->path,r->temp,r->inputs)){
            LPWSTR p=arc_join(r->temp->path,r->inputs->relative);
            if(p&&arc_hash_file(p,r->digest,&r->progress)&&arc_current_stamp(r->path,&stamp))r->outcome=ARC_OK;
            if(p)CoTaskMemFree(p);
        }
    }else if(arc_extract_inputs(exe,r->path,r->temp,r->inputs)&&arc_current_stamp(r->path,&stamp))r->outcome=ARC_OK;
    if(r->outcome==ARC_OK){if(r->op==ARC_OP_OPEN)SHParseDisplayName(r->path,NULL,&r->file_pidl,0,NULL);job->result=S_OK;}
 done:if(exe)CoTaskMemFree(exe);if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);
    if(arc_write_operation(r->op)||r->op==ARC_OP_SHA256||r->op==ARC_OP_OPEN||r->op==ARC_OP_REFRESH||r->outcome!=ARC_OK){arc_free_temp(r->temp);r->temp=NULL;}
}
static void archive_job_dispose(AsyncJob *job){
    ArchiveRequest *r=(ArchiveRequest*)job;if(arc_write_operation(r->op)&&archive_updates)archive_updates--;if(r->path)CoTaskMemFree(r->path);if(r->folder)CoTaskMemFree(r->folder);if(r->target)CoTaskMemFree(r->target);if(r->file_pidl)CoTaskMemFree(r->file_pidl);
    arc_free_entries(r->entries);arc_free_inputs(r->inputs);arc_free_temp(r->temp);CoTaskMemFree(r);
}
static void archive_job_finish(AsyncJob *job){
    ArchiveRequest *r=(ArchiveRequest*)job;int slot=r->slot;if(!valid(slot)||closing||tabs[slot].pending_archive!=r)return;Pane *t=&tabs[slot];t->pending_archive=NULL;if(arc_write_operation(r->op)||r->op==ARC_OP_SHA256)archive_progress_show(slot);
    if(r->outcome==ARC_IS_FOLDER){queue_nav(slot,r->path,NULL,0,0,NULL,0,0);return;}
    if(r->outcome!=ARC_OK){archive_status_error(slot,r->outcome);refresh_address(slot,1);return;}
    if(r->op==ARC_OP_OPEN){if(!archive_create_view(slot,r)){archive_status_error(slot,ARC_FAIL);return;}archive_tree_refresh(slot);set_status(slot,t->archive->encrypted||t->archive->special?L"7z-Archiv – besondere oder verschlüsselte Einträge, nur Ansicht.":L"7z-Archiv – Dateien per Drag & Drop hinzufügen oder herausziehen.");return;}
    ArchiveView *v=t->archive;if(!v||lstrcmpiW(v->file,r->path))return;
    if(arc_write_operation(r->op)||r->op==ARC_OP_REFRESH){
        arc_free_entries(v->entries);v->entries=r->entries;r->entries=NULL;v->stamp=r->stamp;v->encrypted=r->encrypted;v->special=r->special;
        if(*v->folder&&!arc_find_entry(v->entries,v->folder)){CoTaskMemFree(v->folder);v->folder=arc_dup(L"");archive_restore_sort(slot,v);}
        archive_tree_refresh(slot);archive_render(slot);
        if(r->target&&(r->op==ARC_OP_RENAME||r->op==ARC_OP_MKDIR))for(int row=0;row<archive_count(slot);row++){ArcEntry *e=archive_row(v,row);if(e&&!lstrcmpW(e->path,r->target)){ArcLVItem i={0};i.state=i.stateMask=ARC_LVIS_SELECTED|ARC_LVIS_FOCUSED;SendMessageW(v->list,ARC_LVM_SETITEMSTATE,row,(LPARAM)&i);SendMessageW(v->list,ARC_LVM_FIRST+19,row,0);break;}}
        set_status(slot,arc_write_operation(r->op)?L"7z-Archiv erfolgreich aktualisiert.":L"7z-Archiv aktualisiert.");return;
    }
    if(r->op==ARC_OP_SHA256){if(archive_copy_sha(r->digest))set_status(slot,L"SHA256 Summe in Zwischenablage kopiert.");else {set_status(slot,L"Zwischenablage nicht verfügbar.");if(visible(slot))MessageBoxW(mainwin,r->digest,ui_text(L"SHA256 – Zwischenablage nicht verfügbar"),MB_OK|MB_ICONWARNING);}return;}
    ArcTemp *tmp=arc_retain_temp(r->temp);r->temp=NULL;
    if(r->op==ARC_OP_ENTRY){LPWSTR p=arc_join(tmp->path,r->inputs->relative);if(p){if((UINT_PTR)ShellExecuteW(mainwin,L"open",p,NULL,tmp->path,SW_SHOW)<=32)archive_status_error(slot,ARC_FAIL);else set_status(slot,L"Datei aus temporärer Kopie geöffnet.");CoTaskMemFree(p);}return;}
    if(v->generation==r->generation){v->cached=tmp;v->cached_generation=r->generation;set_status(slot,L"Dateien zum Kopieren bereit. Bei Bedarf erneut ziehen.");if(visible(slot)&&(GetAsyncKeyState(ARC_VK_LBUTTON)&0x8000)){
        /* async_poll owns the current callback; start the OLE loop only after
           the job has been disposed and the queue is no longer locked. */
        PostMessageW(mainwin,ARC_WM_APP_DRAG,slot,(LPARAM)v->list);}}
}
static void cancel_archive(int slot){if(valid(slot)&&tabs[slot].pending_archive&&!archive_write_pending(slot)){async_cancel(&tabs[slot].pending_archive->job);tabs[slot].pending_archive=NULL;}}
/* Consume path on successful queue, not on failure. Never launch the system
   association, even when the 7-Zip command-line engine is missing. */
static BOOL queue_archive(int slot,LPWSTR path){
    if(!visible(slot)||closing||archive_write_pending(slot)||!archive_absolute_path(path)||!archive_7z_name(path))return 0;
    ArchiveRequest *r=archive_new_job(slot,ARC_OP_OPEN,path);if(!r)return 0;CoTaskMemFree(path);cancel_archive(slot);cancel_nav_request(slot);archive_submit(r);return 1;
}
static BOOL queue_archive_location(int slot,LPCWSTR path){
    if(!archive_absolute_path(path)||archive_write_pending(slot))return 0;
    int split=archive_path_split(path);if(!split)return 0;LPWSTR root=CoTaskMemAlloc((UINT_PTR)(split+1)*sizeof(WCHAR));if(!root)return 0;lstrcpynW(root,path,split+1);
    ArchiveRequest *r=archive_new_job(slot,ARC_OP_OPEN,root);CoTaskMemFree(root);if(!r)return 0;
    r->folder=arc_dup(path+split+1);if(!r->folder||!arc_relative_valid(r->folder)){archive_job_dispose(&r->job);return 0;}
    cancel_archive(slot);cancel_nav_request(slot);archive_submit(r);return 1;
}
static BOOL archive_set_folder(int slot,LPCWSTR folder){
    ArchiveView *v=tabs[slot].archive;if(!v||tabs[slot].pending_archive)return 0;ArcEntry *e=*folder?arc_find_entry(v->entries,folder):NULL;if(*folder&&(!e||!e->directory))return 0;
    LPWSTR s=arc_dup(e?e->path:L"");if(!s)return 0;CoTaskMemFree(v->folder);v->folder=s;archive_restore_sort(slot,v);tabs[slot].search_address_locked=0;search_reset(slot);archive_render(slot);return 1;
}
static BOOL archive_navigate(int slot,UINT flags){
    if(!archive_is_active(slot))return 0;if(archive_write_pending(slot)){set_status(slot,ARC_PENDING_TEXT);return 1;}
    if(*tabs[slot].search_query&&flags!=SBSP_NAVIGATEFORWARD){search_reset(slot);archive_render(slot);return 1;}
    if(flags==SBSP_NAVIGATEFORWARD)return 1;
    cancel_archive(slot);ArchiveView *v=tabs[slot].archive;
    if(*v->folder){LPWSTR p=arc_dup(v->folder);if(p){LPWSTR last=(LPWSTR)arc_basename(p);if(last==p)*p=0;else last[-1]=0;archive_set_folder(slot,p);CoTaskMemFree(p);}return 1;}
    LPWSTR parent=flags==SBSP_PARENT?arc_dup(v->file):NULL;archive_destroy_view(slot);tabs[slot].search_address_locked=0;set_status(slot,ready);refresh_address(slot,1);update_label(slot);request_tree_sync();if(parent){LPWSTR b=(LPWSTR)arc_basename(parent);if(b>parent){if(b-parent==3&&parent[1]==L':')*b=0;else b[-1]=0;queue_nav(slot,parent,NULL,0,0,NULL,0,0);}CoTaskMemFree(parent);}return 1;
}
static BOOL archive_go_address(int slot,LPCWSTR path,BOOL explicit_request){
    if(archive_write_pending(slot)){set_status(slot,ARC_PENDING_TEXT);return 1;}
    ArchiveView *v=archive_is_active(slot)?tabs[slot].archive:NULL;
    if(v&&!lstrcmpiW(path,tabs[slot].path)){if(explicit_request){cancel_archive(slot);archive_destroy_view(slot);tabs[slot].search_address_locked=0;set_status(slot,ready);refresh_address(slot,1);update_label(slot);request_tree_sync();}return 1;}
    if(v){int n=lstrlenW(v->file);if(arc_prefix(path,v->file)&&(!path[n]||path[n]==L'\\')){
        if(explicit_request){if(!archive_set_folder(slot,path[n]?path+n+1:L""))set_status(slot,L"Ordner im Archiv nicht gefunden.");}return 1;}}
    if(archive_7z_name(path)&&archive_absolute_path(path)){
        if(explicit_request){LPWSTR p=arc_dup(path);if(p&&!queue_archive(slot,p))CoTaskMemFree(p);}return 1;
    }
    return 0;
}
static BOOL archive_refresh(int slot){if(!archive_is_active(slot))return 0;if(!tabs[slot].pending_archive){ArchiveView *v=tabs[slot].archive;ArchiveRequest *r=archive_new_job(slot,ARC_OP_REFRESH,v->file);if(r)archive_submit(r);}return 1;}
#include "archive_properties_policy.h"
static BOOL archive_prepare_out(int slot,ArcEntry *single,BOOL drag){
    ArchiveView *v=tabs[slot].archive;if(!v||tabs[slot].pending_archive)return 0;
    if(v->encrypted||v->special){archive_status_error(slot,ARC_PROTECTED);return 0;}
    if(drag&&v->cached&&v->cached_generation==v->generation){return archive_start_drag(slot,v->cached);}
    ArchiveRequest *r=archive_new_job(slot,drag?ARC_OP_DRAG:ARC_OP_ENTRY,v->file);if(!r)return 0;r->stamp=v->stamp;r->generation=v->generation;ArcInput **tail=&r->inputs;BOOL ok=1;
    int count=single?1:(int)SendMessageW(v->list,ARC_LVM_GETSELECTEDCOUNT,0,0);
    if(count<1||count>(int)ARC_MAX_ITEMS){archive_job_dispose(&r->job);return 0;}
    unsigned cap=arc_property_capacity((unsigned)count);ArcEntry **selected=CoTaskMemAlloc((UINT_PTR)cap*sizeof(*selected));
    if(!selected){archive_job_dispose(&r->job);return 0;}for(unsigned i=0;i<cap;i++)selected[i]=NULL;
    if(single)arc_property_add(selected,cap,single);else for(int row=-1;;){row=(int)SendMessageW(v->list,ARC_LVM_GETNEXTITEM,row,ARC_LVNI_SELECTED);if(row<0)break;ArcEntry *e=archive_row(v,row);if(e)arc_property_add(selected,cap,e);}
    int prefix=*v->folder?lstrlenW(v->folder)+1:0;
    for(ArcEntry *a=v->entries;ok&&a;a=a->next){ArcEntry *root=arc_property_selected_ancestor(a->path,v->folder,selected,cap);if(root){int relative=count==1?(int)(arc_basename(root->path)-root->path):prefix;ok=arc_push_input(&tail,a->path,a->path+relative,a->directory,a->size);}}
    CoTaskMemFree(selected);
    if(!ok||!r->inputs){archive_job_dispose(&r->job);return 0;}archive_submit(r);if(drag)set_status(slot,L"Dateien werden entpackt – Maustaste zum Ziehen gedrückt halten ...");return 1;
}
static void archive_open_row(int slot,int row){if(!archive_is_active(slot)||tabs[slot].pending_archive)return;ArchiveView *v=tabs[slot].archive;if(row<0)row=(int)SendMessageW(v->list,ARC_LVM_GETNEXTITEM,-1,ARC_LVNI_SELECTED);ArcEntry *e=archive_row(v,row);if(e){if(e->directory)archive_set_folder(slot,e->path);else archive_prepare_out(slot,e,0);}}
static int archive_selected_count(ArchiveView *v){return (int)SendMessageW(v->list,ARC_LVM_GETSELECTEDCOUNT,0,0);}
static ArcEntry *archive_single_selected(ArchiveView *v){return archive_selected_count(v)==1?archive_row(v,(int)SendMessageW(v->list,ARC_LVM_GETNEXTITEM,-1,ARC_LVNI_SELECTED)):NULL;}
#include "archive_properties.inc"
static BOOL archive_can_edit(int slot){return archive_is_active(slot)&&!tabs[slot].pending_archive&&!tabs[slot].archive->encrypted&&!tabs[slot].archive->special&&!(tabs[slot].archive->stamp.attrs&1u);}
static BOOL archive_can_hash(int slot){if(!archive_is_active(slot)||tabs[slot].pending_archive)return 0;ArchiveView *v=tabs[slot].archive;ArcEntry *e=archive_single_selected(v);return e&&!e->directory&&!v->encrypted&&!v->special;}
static void archive_edit_command(int slot,int op){
    if(!archive_is_active(slot)||tabs[slot].pending_archive)return;ArchiveView *v=tabs[slot].archive;
    if(op==ARC_OP_SHA256?!archive_can_hash(slot):!archive_can_edit(slot))return;
    int count=archive_selected_count(v);ArcEntry *one=archive_single_selected(v);WCHAR name[256]={0};LPWSTR target=NULL;
    if(op==ARC_OP_DELETE){
        if(!count)return;
        BOOL saved=menu_command_running;menu_command_running=1;int answer=MessageBoxW(mainwin,ui_text(L"Ausgewählte Elemente und gegebenenfalls deren Unterordner endgültig aus dem 7z-Archiv löschen?"),ui_text(L"Löschen"),0x4u|0x20u|0x100u);menu_command_running=saved;if(answer!=6)return;
    }else if(op==ARC_OP_MKDIR||op==ARC_OP_RENAME){
        if(op==ARC_OP_RENAME&&!one)return;
        lstrcpynW(name,op==ARC_OP_MKDIR?ui_text(L"Neuer Ordner"):arc_basename(one->path),256);
        if(!archive_prompt_name(op==ARC_OP_MKDIR?ui_text(L"Neuer Ordner"):ui_text(L"Umbenennen"),name))return;
        if(op==ARC_OP_RENAME){LPWSTR parent=arc_dup(one->path);if(parent){LPWSTR base=(LPWSTR)arc_basename(parent);if(base==parent)*parent=0;else base[-1]=0;target=arc_join(parent,name);CoTaskMemFree(parent);}}
        else target=arc_join(v->folder,name);if(!target||!arc_relative_valid(target)){if(target)CoTaskMemFree(target);archive_status_error(slot,ARC_NOT_SUPPORTED);return;}
        if(op==ARC_OP_RENAME&&!lstrcmpW(one->path,target)){CoTaskMemFree(target);return;}
        ArcEntry *existing=arc_find_entry(v->entries,target);if(existing&&(op!=ARC_OP_RENAME||existing!=one)){CoTaskMemFree(target);archive_status_error(slot,ARC_COLLISION);return;}
    }else if(op!=ARC_OP_SHA256)return;
    ArchiveRequest *r=archive_new_job(slot,op,v->file);if(!r){if(target)CoTaskMemFree(target);return;}
    r->stamp=v->stamp;r->target=target;ArcInput **tail=&r->inputs;BOOL ok=1;
    if(op==ARC_OP_DELETE){for(int row=-1;ok;){row=(int)SendMessageW(v->list,ARC_LVM_GETNEXTITEM,row,ARC_LVNI_SELECTED);if(row<0)break;ArcEntry *e=archive_row(v,row);ok=e&&arc_push_input(&tail,e->path,NULL,e->directory,e->size);}ok=ok&&r->inputs;}
    else if(op==ARC_OP_RENAME||op==ARC_OP_SHA256)ok=one&&arc_push_input(&tail,one->path,op==ARC_OP_SHA256?L"content.bin":NULL,one->directory,one->size);
    if(!ok){r->op=ARC_OP_OPEN;archive_job_dispose(&r->job);archive_status_error(slot,ARC_FAIL);return;}archive_submit(r);
}
/* Right-click selects the actual row before the menu is opened; a click on
   empty space must never reuse a stale selection for destructive actions. */
static BOOL archive_context_prepare(ArchiveView *v){
    POINT p;if(!GetCursorPos(&p))return 0;v->context_point=p;ArcHit h={0};h.pt=p;ScreenToClient(v->list,&h.pt);
    int row=(int)SendMessageW(v->list,ARC_LVM_SUBITEMHITTEST,0,(LPARAM)&h);v->context_item=archive_row(v,row)!=NULL;
    ArcLVItem i={0};i.stateMask=ARC_LVIS_SELECTED|ARC_LVIS_FOCUSED;
    if(!v->context_item||!(SendMessageW(v->list,ARC_LVM_GETITEMSTATE,row,ARC_LVIS_SELECTED)&ARC_LVIS_SELECTED))SendMessageW(v->list,ARC_LVM_SETITEMSTATE,(WPARAM)-1,(LPARAM)&i);
    if(v->context_item){i.state=i.stateMask=ARC_LVIS_SELECTED|ARC_LVIS_FOCUSED;SendMessageW(v->list,ARC_LVM_SETITEMSTATE,row,(LPARAM)&i);}
    SetFocus(v->list);UpdateWindow(v->list);v->context_generation=v->generation;return 1;
}
static void archive_context(int slot){
    if(!archive_is_active(slot)||tabs[slot].pending_archive||menu_command_running)return;ArchiveView *v=tabs[slot].archive;if(v->context_generation!=v->generation)return;POINT p=v->context_point;HMENU m=CreatePopupMenu();if(!m)return;
    int n=v->context_item?archive_selected_count(v):0;BOOL edit=archive_can_edit(slot);BOOL hash=n==1&&archive_can_hash(slot);
    AppendMenuW(m,MF_STRING|(n==1?0:ARC_MF_DISABLED),1,ui_text(L"Öffnen"));AppendMenuW(m,MF_SEPARATOR,0,NULL);
    AppendMenuW(m,MF_STRING|(edit&&n?0:ARC_MF_DISABLED),4,ui_text(L"Löschen"));AppendMenuW(m,MF_STRING|(edit?0:ARC_MF_DISABLED),5,ui_text(L"Neuer Ordner"));AppendMenuW(m,MF_STRING|(edit&&n==1?0:ARC_MF_DISABLED),6,ui_text(L"Umbenennen"));
    AppendMenuW(m,MF_STRING|(hash?0:ARC_MF_DISABLED),7,ui_text(L"SHA256 Summe in Zwischenablage kopieren"));AppendMenuW(m,MF_SEPARATOR,0,NULL);
    AppendMenuW(m,MF_STRING,2,ui_text(L"Aktualisieren"));AppendMenuW(m,MF_SEPARATOR,0,NULL);AppendMenuW(m,MF_STRING|(n?0:ARC_MF_DISABLED),8,ui_text(L"Eigenschaften"));
    menu_command_running=1;UINT cmd=TrackPopupMenu(m,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,p.x,p.y,0,mainwin,NULL);DestroyMenu(m);
    if(cmd==1&&n==1)archive_open_row(slot,-1);else if(cmd==2)archive_refresh(slot);else if(cmd==8&&n)archive_properties(slot);
    else if(cmd==4&&edit&&n)archive_edit_command(slot,ARC_OP_DELETE);else if(cmd==5&&edit)archive_edit_command(slot,ARC_OP_MKDIR);else if(cmd==6&&edit&&n==1)archive_edit_command(slot,ARC_OP_RENAME);else if(cmd==7&&hash)archive_edit_command(slot,ARC_OP_SHA256);
    menu_command_running=0;
}
static BOOL archive_list_notify(HWND h,NMHDR *hdr){
    if(!hdr)return 0;int slot=pane_for_window(h);if(!archive_is_active(slot))return 0;ArchiveView *v=tabs[slot].archive;if(hdr->hwndFrom!=v->list)return 0;
    if(hdr->code==ARC_NM_SETFOCUS)activate_pane(slot);
    if(hdr->code==ARC_LVN_ITEMCHANGED&&!v->rendering){ArcNotify *n=(ArcNotify*)hdr;if((n->newState^n->oldState)&ARC_LVIS_SELECTED){v->generation++;v->cached=NULL;}}
    if(hdr->code==ARC_LVN_COLUMNCLICK){ArcNotify *n=(ArcNotify*)hdr;if(n->subitem>=0&&n->subitem<(v->type_visible?3:2)){int column=n->subitem==0?0:n->subitem==1?2:1;if(v->sort_column==column)v->sort_descending=!v->sort_descending;else {v->sort_column=column;v->sort_descending=0;}archive_sort_rows(v);archive_save_sort(slot,v);}return 1;}
    if(hdr->code==ARC_LVN_BEGINDRAG){activate_pane(slot);PostMessageW(mainwin,ARC_WM_APP_DRAG,slot,(LPARAM)v->list);}
    if(hdr->code==ARC_NM_DBLCLK){activate_pane(slot);PostMessageW(mainwin,ARC_WM_APP_OPEN,slot,(LPARAM)v->list);}
    if(hdr->code==ARC_NM_RCLICK){activate_pane(slot);if(archive_context_prepare(v))PostMessageW(mainwin,ARC_WM_APP_CONTEXT,slot,(LPARAM)v->list);}
    return 1;
}
static BOOL archive_select_all(int slot){if(!archive_is_active(slot))return 0;ArcLVItem i={0};i.state=i.stateMask=ARC_LVIS_SELECTED;SendMessageW(tabs[slot].archive->list,ARC_LVM_SETITEMSTATE,(WPARAM)-1,(LPARAM)&i);return 1;}
static BOOL archive_key(int slot,HWND focus,MSG *m){if(!archive_is_active(slot)||focus!=archive_window(slot))return 0;if(m->wParam==VK_RETURN){if(GetKeyState(VK_MENU)<0)archive_properties(slot);else archive_open_row(slot,-1);return 1;}if(m->wParam==0x2eu){archive_edit_command(slot,ARC_OP_DELETE);return 1;}if(m->wParam==0x71u){archive_edit_command(slot,ARC_OP_RENAME);return 1;}if(m->wParam=='A'&&GetKeyState(VK_CONTROL)<0){archive_select_all(slot);return 1;}return 0;}
static BOOL archive_menu_action(int slot,UINT id){
    if(!archive_is_active(slot))return 0;if(id==28723){POINT p;GetCursorPos(&p);archive_type_menu(slot,p);return 1;}if(id==ID_PROPERTIES||id==28691){archive_properties(slot);return 1;}if(id==ID_OPEN){archive_open_row(slot,-1);return 1;}
    if(!is_edit(GetFocus())){if(id==ID_NEW_FOLDER){archive_edit_command(slot,ARC_OP_MKDIR);return 1;}if(id==ID_DELETE||id==28689){archive_edit_command(slot,ARC_OP_DELETE);return 1;}if(id==ID_RENAME||id==28690){archive_edit_command(slot,ARC_OP_RENAME);return 1;}}
    if(id==ID_NEW_FOLDER||id==ID_DELETE||id==ID_RENAME||id==ID_COPY||id==ID_CUT||id==ID_PASTE||id==28688||id==28689||id==28690||id==28696||id==28697||id==28698||id==28706||id==28722||id==28723){if(!is_edit(GetFocus())){set_status(slot,L"Dieser Befehl ist im 7z-Archiv nicht verfügbar. Dateien per Drag & Drop kopieren.");return 1;}}
    return 0;
}
