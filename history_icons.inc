/* Native editable combo, owner-drawn history rows. Icon handles are obtained
   from the local Shell only, cached once and freed at application shutdown. */
#include "history_icon_policy.h"
#define CBS_OWNERDRAWFIXED 0x0010u
#define CBS_HASSTRINGS 0x0200u
#define CB_SETITEMDATA 0x0151u
#define HIST_ODT_COMBOBOX 3u
#define HIST_ODS_SELECTED 0x0001u
#define HIST_ODS_FOCUS 0x0010u
#define HIST_ODS_NOFOCUSRECT 0x0200u
#define HIST_ODS_COMBOBOXEDIT 0x1000u
#define HIST_ROW_HEIGHT 20u
/* SHSTOCKICONINFO; MAX_PATH is 260, pointer aligned on Win64. */
typedef struct {DWORD cbSize;HICON hIcon;int iSysImageIndex,iIcon;WCHAR szPath[260];} HistoryStockIcon;
_Static_assert(sizeof(HistoryStockIcon)==544,"SHSTOCKICONINFO ABI");
DLL HRESULT WINAPI SHGetStockIconInfo(int,UINT,HistoryStockIcon*);
DLL DWORD WINAPI GetSysColor(int);
DLL HBRUSH WINAPI GetSysColorBrush(int);
DLL BOOL WINAPI DrawFocusRect(HANDLE,const RECT*);
DLL int WINAPI FillRect(HANDLE,const RECT*,HBRUSH);
DLL BOOL WINAPI DrawIconEx(HANDLE,int,int,HICON,int,int,UINT,HBRUSH,UINT);
DLL HANDLE WINAPI SelectObject(HANDLE,HANDLE);
DLL int WINAPI SetBkMode(HANDLE,int);
DLL DWORD WINAPI SetTextColor(HANDLE,DWORD);
DLL int WINAPI DrawTextW(HANDLE,LPCWSTR,int,RECT*,UINT);
static HICON history_icons[HIST_ICON_COUNT];
static HICON history_stock(int id){HistoryStockIcon s={0};s.cbSize=sizeof(s);return FAILED(SHGetStockIconInfo(id,SHGFI_ICON|SHGFI_SMALLICON,&s))?NULL:s.hIcon;}
static HICON history_file_icon(LPCWSTR dummy){FAV_FILEINFO s={0};SHGetFileInfoW(dummy,0x80u,&s,sizeof(s),SHGFI_ICON|SHGFI_SMALLICON|0x10u);return s.hIcon;}
static void history_icons_load(void){
    history_icons[HIST_FOLDER]=history_stock(3); /* SIID_FOLDER */
    history_icons[HIST_DRIVE]=history_stock(8); /* SIID_DRIVEFIXED */
    history_icons[HIST_MAPPED_DRIVE]=history_stock(9); /* SIID_DRIVENET */
    history_icons[HIST_SERVER]=history_stock(15); /* SIID_SERVER */
    history_icons[HIST_SHARE]=history_stock(9);
    history_icons[HIST_ZIP]=history_file_icon(L"Explorer2.zip");
    history_icons[HIST_7Z]=history_file_icon(L"Explorer2.7z");
    history_icons[HIST_COMPUTER]=history_stock(94); /* SIID_DESKTOPPC */
}
static void history_icons_release(void){for(int i=0;i<HIST_ICON_COUNT;i++){if(history_icons[i])DestroyIcon(history_icons[i]);history_icons[i]=NULL;}}
static int history_path_kind(LPCWSTR path){
    BOOL mapped=0;int drive=history_drive_letter(path);
    if(drive>=0){WCHAR key[]=L"Network\\A";key[8]=(WCHAR)(L'A'+drive);DWORD bytes=0;
        mapped=RegGetValueW(FAVORITE_HKCU,key,L"RemotePath",2u,NULL,NULL,&bytes)==0&&bytes>2;}
    return history_icon_kind(path,mapped);
}
typedef struct {UINT CtlType,CtlID,itemID,itemWidth,itemHeight;UINT_PTR itemData;} HistoryMeasureItem;
typedef struct {UINT CtlType,CtlID,itemID,itemAction,itemState;HWND hwndItem;HANDLE hDC;RECT rcItem;UINT_PTR itemData;} HistoryDrawItem;
_Static_assert(sizeof(HistoryMeasureItem)==32&&sizeof(HistoryDrawItem)==64,"History owner-draw ABI");
static BOOL history_control_id(UINT id){return id>=ID_PANE_BASE&&id<ID_PANE_BASE+MAX_PANES*ID_PANE_STRIDE&&((id-ID_PANE_BASE)%ID_PANE_STRIDE==3||(id-ID_PANE_BASE)%ID_PANE_STRIDE==6);}
static BOOL history_measure(LPARAM param){
    HistoryMeasureItem *m=(HistoryMeasureItem*)param;if(!m||m->CtlType!=HIST_ODT_COMBOBOX||!history_control_id(m->CtlID))return 0;
    m->itemHeight=HIST_ROW_HEIGHT;return 1;
}
static BOOL history_draw(LPARAM param){
    HistoryDrawItem *d=(HistoryDrawItem*)param;if(!d||d->CtlType!=HIST_ODT_COMBOBOX||!history_control_id(d->CtlID))return 0;
    int slot=(int)(d->CtlID-ID_PANE_BASE)/ID_PANE_STRIDE;
    BOOL search=(d->CtlID-ID_PANE_BASE)%ID_PANE_STRIDE==6;
    if(!valid(slot)||d->hwndItem!=(search?tabs[slot].search_box:tabs[slot].address_box))return 0;
    BOOL selected=(d->itemState&HIST_ODS_SELECTED)!=0;RECT r=d->rcItem;
    FillRect(d->hDC,&r,GetSysColorBrush(selected?13:5)); /* HIGHLIGHT/WINDOW */
    if(d->itemID==(UINT)-1||(d->itemState&HIST_ODS_COMBOBOXEDIT))return 1; /* edit HWND paints itself */
    LRESULT len=SendMessageW(d->hwndItem,CB_GETLBTEXTLEN,d->itemID,0);
    if(len>=0&&len<PATH_CAP){
        LPWSTR text=CoTaskMemAlloc((UINT_PTR)(len+1)*sizeof(WCHAR));
        if(text){
            if(SendMessageW(d->hwndItem,CB_GETLBTEXT,d->itemID,(LPARAM)text)>=0){
                unsigned kind=d->itemData<HIST_ICON_COUNT?(unsigned)d->itemData:HIST_FOLDER;
                HICON icon=history_icons[kind]?history_icons[kind]:history_icons[HIST_FOLDER];
                if(!search&&icon)DrawIconEx(d->hDC,r.left+2,r.top+(r.bottom-r.top-16)/2,icon,16,16,0,NULL,3);
                RECT label=r;label.left+=search?3:22;label.right-=2;
                HANDLE old=SelectObject(d->hDC,GetStockObject(17));SetBkMode(d->hDC,1);SetTextColor(d->hDC,GetSysColor(selected?14:8));
                DrawTextW(d->hDC,text,-1,&label,0x20u|4u|0x800u|0x8000u); /* SINGLELINE/VCENTER/NOPREFIX/END_ELLIPSIS */
                if(old)SelectObject(d->hDC,old);
            }CoTaskMemFree(text);
        }
    }
    if((d->itemState&HIST_ODS_FOCUS)&&!(d->itemState&HIST_ODS_NOFOCUSRECT))DrawFocusRect(d->hDC,&r);
    return 1;
}
