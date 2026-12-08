/* Win32 TreeView ABI and read-only Favorites collection, used by the unified Shell tree. */
#include "favorites_order.h"
#include "favorite_visibility.inc"
#define TVM_INSERTITEMW 0x1132
#define TVM_DELETEITEM 0x1101
#define TVM_EXPAND 0x1102
#define TVM_SETIMAGELIST 0x1109
#define TVM_GETNEXTITEM 0x110a
#define TVM_SELECTITEM 0x110b
#define TVM_HITTEST 0x1111
#define TVM_GETITEMW 0x113e
#define TVIF_TEXT 0x0001u
#define TVIF_IMAGE 0x0002u
#define TVIF_PARAM 0x0004u
#define TVIF_STATE 0x0008u
#define TVIF_SELECTEDIMAGE 0x0020u
#define TVGN_CARET 9u
#define TVIS_EXPANDED 0x0020u
#define TVE_EXPAND 2u
#define TVN_SELCHANGEDW ((UINT)-451)
#define TVN_ITEMEXPANDEDW ((UINT)-455)
#define NM_RETURN ((UINT)-4)
#define SIGDN_FILESYSPATH 0x80058000u
#define WM_APP_FAVORITES_REFRESH 0x8005
#define SHGFI_PIDL 8u
#define SHGFI_SYSICONINDEX 0x4000u
#define SHGFI_SMALLICON 1u
#define INVALID_HANDLE_VALUE ((HANDLE)(UINT_PTR)-1)
typedef struct {UINT mask;HANDLE hItem;UINT state,stateMask;LPWSTR pszText;int cchTextMax,iImage,iSelectedImage,cChildren;LPARAM lParam;} FAV_TVITEMW;
typedef struct {HANDLE hParent,hInsertAfter;FAV_TVITEMW item;int iIntegral;UINT uStateEx;HWND hwnd;int iExpandedImage,iReserved;} FAV_TVINSERTSTRUCTW;
typedef struct {NMHDR hdr;UINT action;FAV_TVITEMW itemOld,itemNew;POINT ptDrag;} FAV_NMTREEVIEWW;
typedef struct {POINT pt;UINT flags;HANDLE hItem;} FAV_TVHITTESTINFO;
typedef struct {DWORD lo,hi;} FAV_FILETIME;
typedef struct {DWORD attrs;FAV_FILETIME creation,access,write;DWORD sizehi,sizelo,res0,res1;WCHAR name[260],alt[14];} FAV_FIND_DATA;
typedef struct {HICON hIcon;int iIcon;DWORD attrs;WCHAR display[260],type[80];} FAV_FILEINFO;
_Static_assert(sizeof(FAV_TVITEMW)==56 && sizeof(FAV_TVINSERTSTRUCTW)==96 && sizeof(FAV_NMTREEVIEWW)==152 && sizeof(FAV_TVHITTESTINFO)==24 && sizeof(FAV_FIND_DATA)==592 && sizeof(FAV_FILEINFO)==696,"Favorites Win64 ABI");
DLL HANDLE WINAPI FindFirstFileW(LPCWSTR,FAV_FIND_DATA*);
DLL BOOL WINAPI FindNextFileW(HANDLE,FAV_FIND_DATA*);
DLL BOOL WINAPI FindClose(HANDLE);
DLL void* WINAPI CoTaskMemAlloc(UINT_PTR);
DLL UINT_PTR WINAPI SHGetFileInfoW(LPCWSTR,DWORD,FAV_FILEINFO*,UINT,UINT);
DLL BOOL WINAPI GetCursorPos(POINT*);
DLL HRESULT WINAPI SetWindowTheme(HWND,LPCWSTR,LPCWSTR);
typedef struct FavoriteEntry {struct FavoriteEntry *next;PIDL pidl;WCHAR label[260];int priority;FavoriteSource source;} FavoriteEntry;
static FavoriteEntry *favorite_entries;
static void free_favorite_entry(FavoriteEntry *e){if(e){if(e->pidl)CoTaskMemFree(e->pidl);CoTaskMemFree(e);}}
static FavoriteEntry *favorite_entry(PIDL pidl,LPCWSTR name,int priority){
    FavoriteEntry *e=CoTaskMemAlloc(sizeof(*e));if(!e){if(pidl)CoTaskMemFree(pidl);return NULL;}
    e->pidl=pidl;e->priority=priority;e->next=NULL;e->source=(FavoriteSource){0};e->source.priority=priority;lstrcpynW(e->label,name,260);return e;
}
static void favorite_append(FavoriteEntry **entries,FavoriteEntry *e){
    if(!e)return;FavoriteEntry **at=entries;
    while(*at&&favorite_before_or_equal((*at)->priority,(*at)->label,e->priority,e->label))at=&(*at)->next;
    e->next=*at;*at=e;
}
/* Caller owns the root and the linked list of favorites after collection. */
static FavoriteEntry *collect_favorites(FavoriteEntry **entries,BOOL hidden_recent,BOOL hidden_desktop){
    *entries=NULL;
    WCHAR *favorites_file_path=CoTaskMemAlloc((UINT_PTR)PATH_CAP*sizeof(WCHAR));
    PIDL links=NULL,common=NULL;
    SHGetKnownFolderIDList(&FOLDERID_Links,0,NULL,&links);
    SHParseDisplayName(favorites_path,NULL,&common,0,NULL);
    /* Keep a navigable Favorites root with the original Shell icon. */
    FavoriteEntry *root_entry=favorite_entry(common?common:links,L"Favoriten",-1);
    if(!common)links=NULL; /* ownership moved to root */
    FavoriteEntry *recent=NULL,*desktop=NULL;
    LPWSTR directory=NULL;
    PIDL directory_pidl=links;
    if(!directory_pidl)SHGetKnownFolderIDList(&FOLDERID_Links,0,NULL,&directory_pidl);
    if(favorites_file_path&&directory_pidl&&!FAILED(SHGetNameFromIDList(directory_pidl,SIGDN_FILESYSPATH,&directory))&&directory){
        int prefix=lstrlenW(directory);
        if(prefix>0&&prefix<PATH_CAP-262){
            lstrcpynW(favorites_file_path,directory,PATH_CAP);
            if(favorites_file_path[prefix-1]!=L'\\')favorites_file_path[prefix++]=L'\\';
            favorites_file_path[prefix]=L'*';favorites_file_path[prefix+1]=0;
            FAV_FIND_DATA fd={0};HANDLE find=FindFirstFileW(favorites_file_path,&fd);
            if(find!=INVALID_HANDLE_VALUE){
                do{
                    if(!favorite_visible_file(fd.name,fd.attrs)||!favorite_safe_filename(fd.name))continue;
                    int source_kind=favorite_source_kind(fd.name,fd.attrs);
                    if(source_kind==FAVORITE_HIDE_ONLY&&favorite_read_hidden(favorite_hidden_files_key,fd.name))continue;
                    lstrcpynW(favorites_file_path+prefix,fd.name,PATH_CAP-prefix);
                    WCHAR basename[260];lstrcpynW(basename,fd.name,260);int n=lstrlenW(basename);
                    if(n>4&&!lstrcmpiW(basename+n-4,L".lnk"))basename[n-4]=0;
                    PIDL pidl=NULL;
                    /* Win10 legacy standard Links entries may have a stale
                       Shell target. Keep the original .lnk source for removal
                       and ordering; use the registered folder for browsing. */
                    int known=win10_compat&&source_kind==FAVORITE_SHORTCUT?known_folder_name(basename):KNOWN_NONE;
                    if(known)win10_known_folder_target(known,&pidl);
                    if(!pidl&&(FAILED(SHParseDisplayName(favorites_file_path,NULL,&pidl,0,NULL))||!pidl)){if(pidl)CoTaskMemFree(pidl);continue;}
                    LPWSTR title=NULL;SHGetNameFromIDList(pidl,SIGDN_NORMALDISPLAY,&title);
                    LPCWSTR label=title&&*title?title:basename;
                    int rank=favorite_name_priority(label),rawrank=favorite_name_priority(basename);if(rawrank<rank)rank=rawrank;
                    FavoriteEntry *e=favorite_entry(pidl,rank<=1?L"Kürzlich":rank==2?L"Desktop":label,rank);
                    if(title)CoTaskMemFree(title);
                    if(!e)continue;
                    e->source.kind=source_kind;lstrcpynW(e->source.filename,fd.name,260);
                    if(rank<=1){if(!recent||e->priority<recent->priority){free_favorite_entry(recent);recent=e;}else free_favorite_entry(e);}
                    else if(rank==2){if(!desktop)desktop=e;else free_favorite_entry(e);}
                    else favorite_append(entries,e);
                }while(FindNextFileW(find,&fd));FindClose(find);
            }
        }
    }
    if(directory)CoTaskMemFree(directory);if(directory_pidl)CoTaskMemFree(directory_pidl);
    /* Missing shortcuts are display-only entries: use Recent Places (Win7)
       or Recent Items, and the virtual Desktop. Never create/modify links. */
    if(!recent&&!hidden_recent){PIDL p=NULL;HRESULT hr=SHParseDisplayName(recent_places_path,NULL,&p,0,NULL);if(FAILED(hr)||!p){if(p)CoTaskMemFree(p);p=NULL;SHGetKnownFolderIDList(&FOLDERID_Recent,0,NULL,&p);}recent=favorite_entry(p,L"Kürzlich",0);}
    if(!desktop&&!hidden_desktop){PIDL p=NULL;SHGetSpecialFolderLocation(NULL,0,&p);desktop=favorite_entry(p,L"Desktop",2);}
    if(recent)recent->priority=0;favorite_append(entries,recent);favorite_append(entries,desktop);
    if(favorites_file_path)CoTaskMemFree(favorites_file_path);
    return root_entry;
}
