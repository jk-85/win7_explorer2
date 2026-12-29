/* Explorer2 - Windows 7 SP1 x64 native Win32 shell-browser host.
 * No CRT or third-party runtime. Uses public Win32/COM interfaces only.
 * Minimal ABI declarations below are for the x64 Windows target.
 */
#if !defined(_WIN64)
#error Build this source for 64-bit Windows.
#endif
#define DLL __declspec(dllimport)
#define WINAPI __stdcall
#define NULL ((void*)0)
typedef unsigned short WCHAR;
typedef const WCHAR *LPCWSTR;
typedef WCHAR *LPWSTR;
typedef int BOOL;
typedef unsigned int UINT;
typedef unsigned long DWORD, ULONG;
typedef long LONG, HRESULT;
typedef unsigned long long UINT_PTR, WPARAM;
typedef long long LPARAM, LRESULT;
typedef void *HANDLE, *HWND, *HINSTANCE, *HICON, *HCURSOR, *HBRUSH, *HMENU, *HFONT, *HDWP;
typedef struct { LONG x,y; } POINT;
typedef struct { LONG left,top,right,bottom; } RECT;
typedef struct { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time; POINT pt; DWORD lPrivate; } MSG;
typedef LRESULT (WINAPI *WNDPROC)(HWND,UINT,WPARAM,LPARAM);
typedef struct { UINT cbSize,style; WNDPROC lpfnWndProc; int cbClsExtra,cbWndExtra; HINSTANCE hInstance; HICON hIcon; HCURSOR hCursor; HBRUSH hbrBackground; LPCWSTR lpszMenuName,lpszClassName; HICON hIconSm; } WNDCLASSEXW;
typedef struct { HWND hwndFrom; UINT_PTR idFrom; UINT code; } NMHDR;
typedef struct { UINT mask; DWORD dwState,dwStateMask; LPWSTR pszText; int cchTextMax,iImage; LPARAM lParam; } TCITEMW;
typedef struct { DWORD dwSize,dwICC; } INITCOMMONCONTROLSEX;
typedef struct { POINT ptReserved,ptMaxSize,ptMaxPosition,ptMinTrackSize,ptMaxTrackSize; } MINMAXINFO;
typedef struct { DWORD Data1; unsigned short Data2,Data3; unsigned char Data4[8]; } GUID;
typedef struct { UINT ViewMode,fFlags; } FOLDERSETTINGS;
typedef void *PIDL;
_Static_assert(sizeof(WNDCLASSEXW)==80 && sizeof(MSG)==48 && sizeof(TCITEMW)==40 && sizeof(RECT)==16 && sizeof(GUID)==16, "Win64 ABI");
#include "win10_policy.h"
/* RtlGetVersion reports the actual OS version even without a supportedOS
   manifest. This import exists on Windows 7; no new OS API dependency. */
typedef struct {DWORD size,major,minor,build,platform;WCHAR service_pack[128];unsigned short sp_major,sp_minor,suite;unsigned char product_type,reserved;} ExplorerVersion;
_Static_assert(sizeof(ExplorerVersion)==284,"OSVERSIONINFOEXW ABI");
DLL LONG WINAPI RtlGetVersion(ExplorerVersion*);
static BOOL win10_compat;
static void detect_windows_version(void){ExplorerVersion v={0};v.size=sizeof(v);if(RtlGetVersion(&v)==0)win10_compat=win10_client_version(v.major,v.minor,v.build,v.product_type);}
#define S_OK ((HRESULT)0)
#define E_NOINTERFACE ((HRESULT)0x80004002)
#define E_POINTER ((HRESULT)0x80004003)
#define E_FAIL ((HRESULT)0x80004005)
#define FAILED(hr) ((HRESULT)(hr)<0)
#define WS_OVERLAPPEDWINDOW 0x00CF0000u
#define WS_CHILD 0x40000000u
#define WS_VISIBLE 0x10000000u
#define WS_CLIPCHILDREN 0x02000000u
#define WS_CLIPSIBLINGS 0x04000000u
#define WS_TABSTOP 0x00010000u
#define WS_BORDER 0x00800000u
#define ES_AUTOHSCROLL 0x0080u
#define CW_USEDEFAULT ((int)0x80000000u)
#define WM_CREATE 1
#define WM_DESTROY 2
#define WM_SIZE 5
#define WM_CLOSE 0x10
#define WM_GETMINMAXINFO 0x24
#define WM_SETFONT 0x30
#define WM_NOTIFY 0x4e
#define WM_KEYDOWN 0x100
#define WM_KEYUP 0x101
#define WM_SYSKEYDOWN 0x104
#define WM_COMMAND 0x111
#define EM_SETSEL 0xB1
#define EM_SETLIMITTEXT 0xC5
#define VK_TAB 9
#define VK_RETURN 13
#define VK_CONTROL 17
#define VK_MENU 18
#define VK_LEFT 37
#define VK_UP 38
#define VK_RIGHT 39
#define TCM_GETCURSEL 0x130b
#define TCM_SETCURSEL 0x130c
#define TCM_SETITEMW 0x133d
#define TCM_INSERTITEMW 0x133e
#define TCIF_TEXT 1
#define TCN_SELCHANGE ((UINT)-551)
#define SW_HIDE 0
#define SW_SHOW 5
#define MB_OK 0
#define MB_ICONERROR 0x10
#define MB_ICONWARNING 0x30
#define SBSP_PARENT 0x2000
#define SBSP_NAVIGATEBACK 0x4000
#define SBSP_NAVIGATEFORWARD 0x8000
#define EBO_ALWAYSNAVIGATE 0x04
#define EBO_NOPERSISTVIEWSTATE 0x80
#define SIGDN_NORMALDISPLAY 0
#define SIGDN_DESKTOPABSOLUTEPARSING 0x80028000u
#define FVM_DETAILS 4u
#include "view_policy.h"
#define PATH_CAP 32768
#define MAX_TABS 64
#define MAX_PANES (MAX_TABS*2)
#define WM_TIMER 0x113
#define WM_HSCROLL 0x114
#define WM_VSCROLL 0x115u
#define WM_APP_ADDRESS 0x8001
#define EM_GETSEL 0xB0
#define WM_CUT 0x300
#define WM_COPY 0x301
#define WM_PASTE 0x302
#define WM_CLEAR 0x303
#define WM_UNDO 0x304
#define EN_CHANGE 0x0300
#define EN_SETFOCUS 0x0100
#define EN_KILLFOCUS 0x0200
#define VK_BACK 8
#define VK_ESCAPE 27
#define VK_SHIFT 16
#define VK_F5 0x74
#define VK_F6 0x75
#define VK_F1 0x70
#define VK_F2 0x71
#define TCM_DELETEITEM 0x1308
#define NM_CLICK ((UINT)-2)
#define MF_STRING 0
#define MF_POPUP 0x10
#define MF_SEPARATOR 0x800
#define SFGAO_FOLDER 0x20000000u
#define SVGIO_BACKGROUND 0
#define SVGIO_SELECTION 1
#define SVGIO_ALLVIEW 2
#define SVSI_SELECT 1
#define TIMER_ADDRESS 1000
#define ADDRESS_DELAY 450
#define ID_NEW_TAB 201
#define ID_CLOSE_TAB 202
#define ID_NEW_FOLDER 203
#define ID_OPEN 204
#define ID_PROPERTIES 205
#define ID_EXIT 206
#define ID_CUT 210
#define ID_COPY 211
#define ID_PASTE 212
#define ID_DELETE 213
#define ID_RENAME 214
#define ID_SELECT_ALL 215
#define ID_REFRESH 220
#define ID_VIEW_FIRST 230
#define ID_FOLDER_OPTIONS 240
#define ID_SCROLL_CURSOR 243
#define ID_SHOW_TABBAR 244
#define ID_MAP_DRIVE 241
#define ID_DISCONNECT_DRIVE 242
#define ID_HELP 250
#define ID_ABOUT 251
#define ID_AQS_HELP 253
#define ID_LANGUAGE_DE 254
#define ID_LANGUAGE_EN 255
#define ID_LANGUAGE_MENU 256
#define ID_BACK 101
#define ID_FORWARD 102
#define ID_UP 103
#define ID_ADDRESS 104
#define ID_PLUS 105
#define ID_NEW_DUAL 252
#define ID_PANE_BASE 1000
#define ID_PANE_STRIDE 7
#define TIMER_SEARCH 2000
#define WM_APP_ADDRESS_HISTORY 0x8050
#define WM_APP_SEARCH 0x8051
#define SEARCH_DELAY 650
#define CB_GETCURSEL 0x147
#define CB_GETLBTEXT 0x148
#define CB_GETLBTEXTLEN 0x149
#define CB_ADDSTRING 0x143
#define CB_RESETCONTENT 0x14b
#define CB_SETITEMHEIGHT 0x153
#define CB_SETDROPPEDWIDTH 0x160
#define CB_GETDROPPEDSTATE 0x157
#define CB_SHOWDROPDOWN 0x14f
#define CBN_SETFOCUS 3
#define CBN_KILLFOCUS 4
#define CBN_EDITCHANGE 5
#define CBN_DROPDOWN 7
#define CBN_SELENDOK 9
#define CBN_CLOSEUP 8
#define CBS_DROPDOWN 2u
#define WS_VSCROLL_COMBO 0x00200000u
#define CB_LIMITTEXT 0x141
#define EM_SETCUEBANNER 0x1501u
#define BS_ICON 0x40u
#define BS_OWNERDRAW 0x0000000bu
#define BS_SPLITBUTTON 0x0000000cu
#define BCN_DROPDOWN ((UINT)-1248)
#define BM_SETIMAGE 0x00f7
#define IMAGE_ICON 1
#define SVSI_EDIT 3u
#define SVSI_DESELECTOTHERS 4u
#define SVSI_ENSUREVISIBLE 8u
#define SVSI_FOCUSED 0x10u
#define WM_APP_NEW_TAB 0x8002
#define WM_APP_VIEW_POPUP 0x8007
#define WM_CONTEXTMENU 0x007b
#define WM_MOUSEMOVE 0x0200
#define WM_SETCURSOR 0x0020
#define WM_NCMOUSEMOVE 0x00a0
#define WM_NCLBUTTONDOWN 0x00a1
#define WM_NCLBUTTONDBLCLK 0x00a3
#define WM_NCRBUTTONDOWN 0x00a4
#define WM_NCRBUTTONDBLCLK 0x00a6
#define WM_NCMBUTTONDOWN 0x00a7
#define WM_NCMBUTTONDBLCLK 0x00a9
#define WM_NCXBUTTONDOWN 0x00ab
#define WM_NCXBUTTONDBLCLK 0x00ad
#define WM_MBUTTONDOWN 0x0207
#define WM_MBUTTONDBLCLK 0x0209
#define WM_XBUTTONDOWN 0x020b
#define WM_XBUTTONDBLCLK 0x020d
#define SM_CXDOUBLECLK 36
#define SM_CYDOUBLECLK 37
#define WM_CANCELMODE 0x001f
#define WM_CAPTURECHANGED 0x0215
#define WM_LBUTTONDOWN 0x0201
#define WM_LBUTTONUP 0x0202
#define WM_LBUTTONDBLCLK 0x0203
#define WM_RBUTTONDOWN 0x0204
#define WM_RBUTTONDBLCLK 0x0206
#define WM_RBUTTONUP 0x0205
#define WM_NCDESTROY 0x0082
#define TCM_HITTEST 0x130d
#define TCM_GETITEMRECT 0x130a
#define TTM_ADDTOOLW 0x432
#define TTM_DELTOOLW 0x433
#define TTM_UPDATETIPTEXTW 0x439
#define TTF_IDISHWND 1
#define TTF_SUBCLASS 0x10
#define WS_POPUP 0x80000000u
#define WS_EX_TOPMOST 8
#define TCS_SINGLELINE 0
#define TCS_FOCUSNEVER 0x8000
#define TPM_RETURNCMD 0x100
#define TPM_NONOTIFY 0x80
#define TPM_RIGHTBUTTON 2
#define ID_TABS 106
DLL HINSTANCE WINAPI GetModuleHandleW(LPCWSTR);
DLL void WINAPI ExitProcess(UINT);
DLL LPWSTR WINAPI GetCommandLineW(void);
DLL HANDLE WINAPI LocalFree(HANDLE);
DLL int WINAPI lstrlenW(LPCWSTR);
DLL LPWSTR WINAPI lstrcpynW(LPWSTR,LPCWSTR,int);
DLL unsigned short WINAPI RegisterClassExW(const WNDCLASSEXW*);
DLL HWND WINAPI CreateWindowExW(DWORD,LPCWSTR,LPCWSTR,DWORD,int,int,int,int,HWND,HMENU,HINSTANCE,void*);
DLL LRESULT WINAPI DefWindowProcW(HWND,UINT,WPARAM,LPARAM);
DLL BOOL WINAPI DestroyWindow(HWND);
DLL BOOL WINAPI ShowWindow(HWND,int);
DLL BOOL WINAPI UpdateWindow(HWND);
DLL BOOL WINAPI InvalidateRect(HWND,const RECT*,BOOL);
DLL BOOL WINAPI GetClientRect(HWND,RECT*);
DLL BOOL WINAPI MoveWindow(HWND,int,int,int,int,BOOL);
DLL HICON WINAPI LoadIconW(HINSTANCE,LPCWSTR);
DLL HANDLE WINAPI LoadImageW(HINSTANCE,LPCWSTR,UINT,int,int,UINT);
DLL int WINAPI GetSystemMetrics(int);
DLL HCURSOR WINAPI LoadCursorW(HINSTANCE,LPCWSTR);
DLL HCURSOR WINAPI SetCursor(HCURSOR);
DLL UINT WINAPI GetDoubleClickTime(void);
DLL LONG WINAPI GetMessageTime(void);
DLL HWND WINAPI GetFocus(void);
DLL HWND WINAPI SetFocus(HWND);
DLL HWND WINAPI SetCapture(HWND);
DLL HWND WINAPI GetCapture(void);
DLL BOOL WINAPI ReleaseCapture(void);
DLL BOOL WINAPI IsChild(HWND,HWND);
DLL short WINAPI GetKeyState(int);
DLL BOOL WINAPI SetWindowTextW(HWND,LPCWSTR);
DLL int WINAPI GetWindowTextW(HWND,LPWSTR,int);
DLL LRESULT WINAPI SendMessageW(HWND,UINT,WPARAM,LPARAM);
DLL int WINAPI MessageBoxW(HWND,LPCWSTR,LPCWSTR,UINT);
DLL BOOL WINAPI GetMessageW(MSG*,HWND,UINT,UINT);
DLL BOOL WINAPI TranslateMessage(const MSG*);
DLL LRESULT WINAPI DispatchMessageW(const MSG*);
DLL void WINAPI PostQuitMessage(int);
DLL HANDLE WINAPI GetStockObject(int);
DLL BOOL WINAPI InitCommonControlsEx(const INITCOMMONCONTROLSEX*);
DLL HRESULT WINAPI OleInitialize(void*);
DLL void WINAPI OleUninitialize(void);
DLL HRESULT WINAPI CoCreateInstance(const GUID*,void*,DWORD,const GUID*,void**);
DLL void WINAPI CoTaskMemFree(void*);
DLL HRESULT WINAPI SHParseDisplayName(LPCWSTR,void*,PIDL*,DWORD,DWORD*);
DLL HRESULT WINAPI SHGetNameFromIDList(PIDL,UINT,LPWSTR*);
DLL HRESULT WINAPI SHGetKnownFolderIDList(const GUID*,DWORD,HANDLE,PIDL*);
DLL HRESULT WINAPI SHGetKnownFolderPath(const GUID*,DWORD,HANDLE,LPWSTR*);
DLL LPWSTR* WINAPI CommandLineToArgvW(LPCWSTR,int*);
DLL int WINAPI lstrcmpW(LPCWSTR,LPCWSTR);
DLL int WINAPI lstrcmpiW(LPCWSTR,LPCWSTR);
DLL DWORD WINAPI GetFileAttributesW(LPCWSTR);
DLL BOOL WINAPI CreateDirectoryW(LPCWSTR,void*);
DLL DWORD WINAPI GetLastError(void);
DLL DWORD WINAPI ExpandEnvironmentStringsW(LPCWSTR,LPWSTR,DWORD);
DLL UINT_PTR WINAPI SetTimer(HWND,UINT_PTR,UINT,void*);
DLL BOOL WINAPI KillTimer(HWND,UINT_PTR);
DLL BOOL WINAPI PostMessageW(HWND,UINT,WPARAM,LPARAM);
DLL int WINAPI GetClassNameW(HWND,LPWSTR,int);
DLL HMENU WINAPI CreateMenu(void);
DLL HMENU WINAPI CreatePopupMenu(void);
DLL BOOL WINAPI AppendMenuW(HMENU,UINT,UINT_PTR,LPCWSTR);
DLL BOOL WINAPI SetMenu(HWND,HMENU);
DLL BOOL WINAPI DestroyMenu(HMENU);
DLL HANDLE WINAPI ShellExecuteW(HWND,LPCWSTR,LPCWSTR,LPCWSTR,LPCWSTR,int);
#define SHACF_FILESYS_DIRS 0x00000020u
#define SHACF_AUTOSUGGEST_FORCE_ON 0x10000000u
#define SHACF_AUTOAPPEND_FORCE_ON 0x40000000u
DLL HRESULT WINAPI SHAutoComplete(HWND,DWORD);
DLL DWORD WINAPI WNetConnectionDialog(HWND,DWORD);
DLL DWORD WINAPI WNetDisconnectDialog(HWND,DWORD);
DLL BOOL WINAPI IsWindow(HWND);
DLL BOOL WINAPI IsWindowVisible(HWND);
DLL BOOL WINAPI IsWindowEnabled(HWND);
DLL BOOL WINAPI EnableWindow(HWND,BOOL);
DLL BOOL WINAPI ILIsEqual(PIDL,PIDL);
DLL BOOL WINAPI ClientToScreen(HWND,POINT*);
DLL BOOL WINAPI ScreenToClient(HWND,POINT*);
DLL UINT WINAPI TrackPopupMenu(HMENU,UINT,int,int,int,HWND,const RECT*);
typedef LRESULT (WINAPI *SUBCLASSPROC)(HWND,UINT,WPARAM,LPARAM,UINT_PTR,UINT_PTR);
DLL BOOL WINAPI SetWindowSubclass(HWND,SUBCLASSPROC,UINT_PTR,UINT_PTR);
DLL BOOL WINAPI RemoveWindowSubclass(HWND,SUBCLASSPROC,UINT_PTR);
DLL LRESULT WINAPI DefSubclassProc(HWND,UINT,WPARAM,LPARAM);
typedef struct { POINT pt; UINT flags; } TCHITTESTINFO;
typedef struct { UINT cbSize,uFlags; HWND hwnd; UINT_PTR uId; RECT rect; HINSTANCE hinst; LPWSTR lpszText; LPARAM lParam; void *lpReserved; } TOOLINFOW;
_Static_assert(sizeof(TOOLINFOW)==72 && sizeof(TCHITTESTINFO)==12,"Win64 control ABI");


typedef struct Browser Browser;
typedef struct Events Events;
typedef struct ShellView ShellView;
/* IExplorerBrowser vtable, in published IDL order. */
typedef struct {
    HRESULT (WINAPI *QueryInterface)(Browser*,const GUID*,void**);
    ULONG (WINAPI *AddRef)(Browser*);
    ULONG (WINAPI *Release)(Browser*);
    HRESULT (WINAPI *Initialize)(Browser*,HWND,const RECT*,const FOLDERSETTINGS*);
    HRESULT (WINAPI *Destroy)(Browser*);
    HRESULT (WINAPI *SetRect)(Browser*,HDWP*,RECT);
    HRESULT (WINAPI *SetPropertyBag)(Browser*,LPCWSTR);
    HRESULT (WINAPI *SetEmptyText)(Browser*,LPCWSTR);
    HRESULT (WINAPI *SetFolderSettings)(Browser*,const FOLDERSETTINGS*);
    HRESULT (WINAPI *Advise)(Browser*,Events*,DWORD*);
    HRESULT (WINAPI *Unadvise)(Browser*,DWORD);
    HRESULT (WINAPI *SetOptions)(Browser*,DWORD);
    HRESULT (WINAPI *GetOptions)(Browser*,DWORD*);
    HRESULT (WINAPI *BrowseToIDList)(Browser*,PIDL,UINT);
    HRESULT (WINAPI *BrowseToObject)(Browser*,void*,UINT);
    HRESULT (WINAPI *FillFromObject)(Browser*,void*,DWORD);
    HRESULT (WINAPI *RemoveAll)(Browser*);
    HRESULT (WINAPI *GetCurrentView)(Browser*,const GUID*,void**);
} BrowserVtbl;
struct Browser { const BrowserVtbl *v; };
/* IShellView vtable in IDL order. */
typedef struct {
    HRESULT (WINAPI *QueryInterface)(ShellView*,const GUID*,void**);
    ULONG (WINAPI *AddRef)(ShellView*);
    ULONG (WINAPI *Release)(ShellView*);
    HRESULT (WINAPI *GetWindow)(ShellView*,HWND*);
    HRESULT (WINAPI *ContextSensitiveHelp)(ShellView*,BOOL);
    HRESULT (WINAPI *TranslateAccelerator)(ShellView*,MSG*);
    HRESULT (WINAPI *EnableModeless)(ShellView*,BOOL);
    HRESULT (WINAPI *UIActivate)(ShellView*,UINT);
    HRESULT (WINAPI *Refresh)(ShellView*);
    HRESULT (WINAPI *CreateViewWindow)(ShellView*,ShellView*,const FOLDERSETTINGS*,void*,RECT*,HWND*);
    HRESULT (WINAPI *DestroyViewWindow)(ShellView*);
    HRESULT (WINAPI *GetCurrentInfo)(ShellView*,FOLDERSETTINGS*);
    HRESULT (WINAPI *AddPropertySheetPages)(ShellView*,DWORD,void*,LPARAM);
    HRESULT (WINAPI *SaveViewState)(ShellView*);
    HRESULT (WINAPI *SelectItem)(ShellView*,PIDL,UINT);
    HRESULT (WINAPI *GetItemObject)(ShellView*,UINT,const GUID*,void**);
} ShellViewVtbl;
struct ShellView { const ShellViewVtbl *v; };
typedef struct {
    HRESULT (WINAPI *QueryInterface)(Events*,const GUID*,void**);
    ULONG (WINAPI *AddRef)(Events*);
    ULONG (WINAPI *Release)(Events*);
    HRESULT (WINAPI *OnNavigationPending)(Events*,PIDL);
    HRESULT (WINAPI *OnViewCreated)(Events*,ShellView*);
    HRESULT (WINAPI *OnNavigationComplete)(Events*,PIDL);
    HRESULT (WINAPI *OnNavigationFailed)(Events*,PIDL);
} EventsVtbl;
struct Events { const EventsVtbl *v; ULONG refs; int index; };
static const GUID CLSID_ExplorerBrowser={0x71f96385,0xddd6,0x48d3,{0xa0,0xc1,0xae,0x06,0xe8,0xb0,0x55,0xfb}};
static const GUID IID_IExplorerBrowser={0xdfd3b6b5,0xc10c,0x4be9,{0x85,0xf6,0xa6,0x69,0x69,0xf4,0x02,0xf6}};
static const GUID IID_IExplorerBrowserEvents={0x361bbdc7,0xe6ee,0x4e13,{0xbe,0x58,0x58,0xe2,0x24,0x0c,0x81,0x0f}};
static const GUID IID_IUnknown={0,0,0,{0xc0,0,0,0,0,0,0,0x46}};
static const GUID IID_IShellView={0x000214e3,0,0,{0xc0,0,0,0,0,0,0,0x46}};
static const GUID FOLDERID_Computer={0x0ac0837c,0xbbf8,0x452a,{0x85,0x0d,0x79,0xd0,0x8e,0x66,0x7c,0xa7}};
static const GUID FOLDERID_ControlPanelFolder={0x82a74aeb,0xaeb4,0x465c,{0xa0,0x14,0xd0,0x97,0xee,0x34,0x6d,0x63}};
static const GUID FOLDERID_Desktop={0xb4bfcc3a,0xdb2c,0x424c,{0xb0,0x29,0x7f,0xe9,0x9a,0x87,0xc6,0x41}};
static const GUID FOLDERID_Downloads={0x374de290,0x123f,0x4565,{0x91,0x64,0x39,0xc4,0x92,0x5e,0x46,0x7b}};
#include "known_folder_names.h"
#define KNOWN_ALTERNATES 8

/* IFolderView and IContextMenu, documented Win7 interfaces. */
typedef struct FolderView FolderView;
typedef struct {
    HRESULT (WINAPI *QueryInterface)(FolderView*,const GUID*,void**);
    ULONG (WINAPI *AddRef)(FolderView*);
    ULONG (WINAPI *Release)(FolderView*);
    HRESULT (WINAPI *GetCurrentViewMode)(FolderView*,UINT*);
    HRESULT (WINAPI *SetCurrentViewMode)(FolderView*,UINT);
    HRESULT (WINAPI *GetFolder)(FolderView*,const GUID*,void**);
    HRESULT (WINAPI *Item)(FolderView*,int,PIDL*);
    HRESULT (WINAPI *ItemCount)(FolderView*,UINT,int*);
    HRESULT (WINAPI *Items)(FolderView*,UINT,const GUID*,void**);
    HRESULT (WINAPI *GetSelectionMarkedItem)(FolderView*,int*);
    HRESULT (WINAPI *GetFocusedItem)(FolderView*,int*);
    HRESULT (WINAPI *GetItemPosition)(FolderView*,PIDL,POINT*);
    HRESULT (WINAPI *GetSpacing)(FolderView*,POINT*);
    HRESULT (WINAPI *GetDefaultSpacing)(FolderView*,POINT*);
    HRESULT (WINAPI *GetAutoArrange)(FolderView*);
    HRESULT (WINAPI *SelectItem)(FolderView*,int,DWORD);
    HRESULT (WINAPI *SelectAndPositionItems)(FolderView*,UINT,const PIDL*,const POINT*,DWORD);
} FolderViewVtbl;
struct FolderView {const FolderViewVtbl *v;};
static const GUID IID_IFolderView={0xcde725b0,0xccc9,0x4519,{0x91,0x7e,0x32,0x5d,0x72,0xfa,0xb4,0xce}};
/* IFolderView2 extends the complete IFolderView interface. Named slots
   for the documented folder flags and view-mode methods. */
#include "column_manager.h"
#include "folder_view_state.h"
typedef struct FolderView2 FolderView2;
typedef struct { FolderViewVtbl base; HRESULT (WINAPI *SetGroupBy)(FolderView2*,const PropertyKey*,BOOL); HRESULT (WINAPI *GetGroupBy)(FolderView2*,PropertyKey*,BOOL*); void *reserved_before_flags[5]; HRESULT (WINAPI *SetCurrentFolderFlags)(FolderView2*,DWORD,DWORD); HRESULT (WINAPI *GetCurrentFolderFlags)(FolderView2*,DWORD*); HRESULT (WINAPI *GetSortColumnCount)(FolderView2*,int*); HRESULT (WINAPI *SetSortColumns)(FolderView2*,const SortColumn*,int); HRESULT (WINAPI *GetSortColumns)(FolderView2*,SortColumn*,int); void *reserved_after_sort[4]; HRESULT (WINAPI *GetSelectionState)(FolderView2*,PIDL,DWORD*); HRESULT (WINAPI *InvokeVerbOnSelection)(FolderView2*,const char*); HRESULT (WINAPI *SetViewModeAndIconSize)(FolderView2*,UINT,int); HRESULT (WINAPI *GetViewModeAndIconSize)(FolderView2*,UINT*,int*);
    void *reserved_before_rename[4];
    HRESULT (WINAPI *DoRename)(FolderView2*);
} FolderView2Vtbl;
_Static_assert(__builtin_offsetof(FolderView2Vtbl,DoRename)==41*8,"IFolderView2::DoRename ABI");
struct FolderView2 { const FolderView2Vtbl *v; };
_Static_assert(sizeof(FolderViewVtbl)==17*8 && __builtin_offsetof(FolderView2Vtbl,SetGroupBy)==17*8 && __builtin_offsetof(FolderView2Vtbl,GetGroupBy)==18*8 && __builtin_offsetof(FolderView2Vtbl,SetCurrentFolderFlags)==24*8 && __builtin_offsetof(FolderView2Vtbl,GetSortColumnCount)==26*8 && __builtin_offsetof(FolderView2Vtbl,GetSortColumns)==28*8 && __builtin_offsetof(FolderView2Vtbl,SetViewModeAndIconSize)==35*8,"IFolderView2 ABI");
static const GUID IID_IFolderView2={0x1af3a467,0x214f,0x4298,{0x90,0x8e,0x06,0xb0,0x3e,0x0b,0x39,0xf9}};

static const GUID IID_IContextMenu={0x000214e4,0,0,{0xc0,0,0,0,0,0,0,0x46}};
typedef struct {DWORD cbSize,fMask; HWND hwnd; const char *lpVerb,*lpParameters,*lpDirectory; int nShow; DWORD dwHotKey; HANDLE hIcon;} CMINVOKECOMMANDINFO;
_Static_assert(sizeof(CMINVOKECOMMANDINFO)==56,"Win64 context menu ABI");
typedef struct ContextMenu ContextMenu;
typedef struct {
    HRESULT (WINAPI *QueryInterface)(ContextMenu*,const GUID*,void**);
    ULONG (WINAPI *AddRef)(ContextMenu*);
    ULONG (WINAPI *Release)(ContextMenu*);
    HRESULT (WINAPI *QueryContextMenu)(ContextMenu*,HMENU,UINT,UINT,UINT,UINT);
    HRESULT (WINAPI *InvokeCommand)(ContextMenu*,CMINVOKECOMMANDINFO*);
    HRESULT (WINAPI *GetCommandString)(ContextMenu*,UINT_PTR,UINT,UINT*,char*,UINT);
} ContextMenuVtbl;
struct ContextMenu {const ContextMenuVtbl *v;};

typedef struct ShellItem ShellItem;
typedef struct {
    HRESULT (WINAPI *QueryInterface)(ShellItem*,const GUID*,void**);
    ULONG (WINAPI *AddRef)(ShellItem*);
    ULONG (WINAPI *Release)(ShellItem*);
    HRESULT (WINAPI *BindToHandler)(ShellItem*,void*,const GUID*,const GUID*,void**);
    HRESULT (WINAPI *GetParent)(ShellItem*,ShellItem**);
    HRESULT (WINAPI *GetDisplayName)(ShellItem*,UINT,LPWSTR*);
    HRESULT (WINAPI *GetAttributes)(ShellItem*,DWORD,DWORD*);
    HRESULT (WINAPI *Compare)(ShellItem*,ShellItem*,DWORD,int*);
} ShellItemVtbl;
struct ShellItem {const ShellItemVtbl *v;};
static const GUID IID_IShellItem={0x43826d1e,0xe718,0x42ee,{0xbc,0x55,0xa1,0xe2,0x61,0xc3,0x7b,0xfe}};
DLL HRESULT WINAPI SHCreateItemFromIDList(PIDL,const GUID*,void**);
#include "navigation_history.h"
#include "localization.h"
#include "friendly_address.h"
#include "search_policy.h"
#include "search_filters.h"
static const GUID FOLDERID_Links={0xbfb9d5e0,0xc6a9,0x404c,{0xb2,0xb2,0xae,0x6d,0xb6,0xaf,0x49,0x68}};
static const GUID FOLDERID_Recent={0xae50c081,0xebd2,0x438a,{0x86,0x55,0x8a,0x09,0x2e,0x34,0x98,0x7a}};
typedef struct NavRequest NavRequest;
typedef struct ArchiveRequest ArchiveRequest;
typedef struct ArchiveSite ArchiveSite;
typedef struct ArchiveView ArchiveView;
typedef struct TravelTarget TravelTarget;
typedef struct {
    HWND host,address,back,forward,up,new_folder_button,view_button;
    HWND address_box,search_box,search;
    PIDL search_scope;LPWSTR search_scope_path;
    BOOL search_result,search_timer,search_updating,search_address_locked,search_scope_generated;
    BOOL search_forced_options,search_reopen;DWORD search_saved_options;
    int approved_search,search_history_count,search_filter_pending;
    WCHAR search_dropdown_text[SEARCH_CAP],search_scope_label[128];
    WCHAR search_query[SEARCH_CAP],search_shown[SEARCH_CAP];
    NavRequest *pending_nav;
    ArchiveRequest *pending_archive;
    ArchiveSite *archive_site;
    ArchiveView *archive;
    PIDL location,parent_location,approved_pidl,rejected_pidl,approved_parent;
    PIDL approved_alternates[KNOWN_ALTERNATES];
    LPWSTR approved_path,approved_label;
    TravelTarget *back_targets,*forward_targets;
    UINT travel_flags;
    BOOL first_navigation,approved_accepted,approved_can_up;
    Browser *browser;
    Events events;
    DWORD cookie;
    NavigationHistory history;
    BOOL can_up,is_recent,favorite_view,pending_favorite,applying_favorite_options;
    unsigned view_icon_index;
    WCHAR view_state_key[68];
    FolderState view_snapshot;
    DWORD type_epoch,type_columns;BOOL type_dirty;
    BOOL used,initialized,advised,busy,label_generated;
    BOOL updating,editing,timer_pending,in_address_browse,address_explicit_pending;
    WCHAR path[PATH_CAP],last_attempt[PATH_CAP],expanded[PATH_CAP];
    WCHAR label[128];
    LPCWSTR status;
} Pane;
/* Each logical tab owns two stable slots: left (even) and right (odd).
   Browser event sinks never move; order[] contains only even slot indices. */
static Pane tabs[MAX_PANES];
static int order[MAX_TABS],count,active=-1,closing,mutating,navigation_depth;
static BOOL action_mouse_down;
static int tab_drag_root=-1;
static POINT tab_drag_start;
static BOOL tab_dragging;
static BOOL status_visible=1;
static BOOL tabbar_visible=1;
static void clear_native_menus(void);
static void details_status_release(void);
static void reset_selection_metadata(int slot);
static BOOL menu_loop,menu_preparing,menu_command_running;
static int last_pane[MAX_TABS];
static HWND mainwin,tabbar,statusbar,tooltip,splitter,tree_splitter;
#include "splitter_layout.h"
#include "splitter_hit_policy.h"
#include "address_layout.h"
#include "tab_order.h"
#include "focus_policy.h"
static int split_ratio=SPLITTER_CENTER,split_drag_offset,tree_width=TREE_DEFAULT_WIDTH;
static HWND dragged_splitter;
static BOOL split_dragging,split_resizing;
static HCURSOR split_resize_cursor;
static HWND split_last_click;
static POINT split_press_pt,split_last_pt;
static DWORD split_press_time,split_last_time;
static BOOL split_click_candidate,split_double_pending;
static HINSTANCE instance;
static WCHAR inputpath[PATH_CAP],new_path[PATH_CAP],address_display_check[PATH_CAP];
static PIDL recent_fallback_pidl,favorites_namespace_pidl,links_folder_pidl;
static const WCHAR main_class[]=L"Explorer2.Native.Main";
static const WCHAR host_class[]=L"Explorer2.Native.Host";
static const WCHAR splitter_class[]=L"Explorer2.Native.Splitter";
static const WCHAR app_title[]=L"Explorer2";
static const WCHAR ready[]=L"Bereit";
static const WCHAR blank_status[]=L"Bereit";
static const WCHAR tip_back[]=L"Zurück (Rücktaste / Alt+Links)";
static const WCHAR tip_forward[]=L"Vorwärts (Alt+Rechts)";
static const WCHAR tip_up[]=L"Nach oben (Alt+Oben)";
static const WCHAR tip_new_folder[]=L"Neuer Ordner";
static const WCHAR tip_view[]=L"Ansicht ändern";
static const WCHAR tip_splitter[]=L"Trennleiste ziehen; Doppelklick: gleiche Breite";
static const WCHAR tip_tree_splitter[]=L"Navigationsbereich in der Breite ändern";

static BOOL guid_equal(const GUID *a,const GUID *b) {
    if (!a || !b || a->Data1!=b->Data1 || a->Data2!=b->Data2 || a->Data3!=b->Data3) return 0;
    for(int i=0;i<8;i++) if(a->Data4[i]!=b->Data4[i]) return 0;
    return 1;
}
static void report_hr(LPCWSTR msg,HRESULT hr) {
    WCHAR buf[256]; const WCHAR hex[]=L"0123456789ABCDEF";
    lstrcpynW(buf,ui_text(msg),220);
    int n=lstrlenW(buf);
    lstrcpynW(buf+n,ui_text(L"\r\n\r\nFehlercode: 0x"),32); n=lstrlenW(buf);
    for(int i=7;i>=0;i--) buf[n++]=hex[((DWORD)hr>>(i*4))&15];
    buf[n]=0;
    MessageBoxW(mainwin,buf,app_title,MB_OK|MB_ICONERROR);
}
static int root_of(int slot){return slot<0?-1:slot&~1;}
static int position(int slot) {int root=root_of(slot);for(int i=0;i<count;i++)if(order[i]==root)return i;return -1;}
static BOOL valid(int slot){return slot>=0&&slot<MAX_PANES&&tabs[slot].used;}
static BOOL visible(int slot){return valid(slot)&&active>=0&&root_of(slot)==root_of(active);}
static void cancel_timer(int slot){if(!valid(slot))return;Pane *t=&tabs[slot];if(t->timer_pending)KillTimer(mainwin,TIMER_ADDRESS+slot);t->timer_pending=0;t->address_explicit_pending=0;}
/* Keep canonical parsing names for navigation and filesystem operations. */
static BOOL archive_ole_drag;
static HANDLE tree_edit_item;
#include "async_jobs.inc"
static BOOL queue_nav(int,LPCWSTR,PIDL,BOOL,BOOL,HANDLE,UINT,BOOL);
static BOOL queue_address_nav(int,LPCWSTR,BOOL);
static void recent_record_address(int,LPCWSTR);
static void search_reset(int);
static void search_cancel_timer(int);
static void search_execute(int);
static void search_changed(int);
static BOOL search_leave(int);
static void search_nav_complete(int,BOOL,int);
static void search_nav_failed(int);
static BOOL queue_archive(int,LPWSTR);
static BOOL queue_archive_location(int,LPCWSTR);
static BOOL archive_tree_navigate(int,LPCWSTR,LPCWSTR);
static HANDLE archive_tree_selection(int);
static void archive_tree_refresh(int);
static BOOL archive_is_active(int);
static LPCWSTR archive_address(int);
static LPCWSTR archive_tab_label(int);
static BOOL archive_write_pending(int);
static BOOL archive_updates_pending(void);
static BOOL archive_navigate(int,UINT);
static BOOL archive_go_address(int,LPCWSTR,BOOL);
static void archive_destroy_view(int);
static int archive_count(int);
static BOOL is_edit(HWND);
#include "archive_open_policy.h"
static void cancel_nav_request(int);
static void cancel_archive(int);
static void cancel_address_request(int);
static void clear_nav_approval(Pane*);
static BOOL approved_destination(Pane*,PIDL);
static HRESULT known_folder_target(int,PIDL*);
static HRESULT win10_known_folder_target(int,PIDL*);
DLL PIDL WINAPI ILClone(PIDL);
DLL BOOL WINAPI ILRemoveLastID(PIDL);
#include "travel_targets.inc"
static BOOL is_computer_path(LPCWSTR path){return !lstrcmpiW(address_namespace_key(path),computer_path);}
#include "status_counts.inc"
#include "favorite_shell_view.inc"
#include "view_header.inc"
static LPCWSTR localized_friendly_address(LPCWSTR path,LPCWSTR label){
    LPCWSTR special=friendly_special_name(path);if(special)return ui_text(special);
    if((namespace_address(path)||!*path)&&(!label||!*label||namespace_address(label)))return ui_text(L"Ordner");
    return friendly_address(path,label);
}
static LPCWSTR display_address(const Pane *t){
    LPCWSTR archive=archive_address((int)(t-tabs));if(archive)return archive;
    if(t->search_result&&t->search_scope_path)return localized_friendly_address(t->search_scope_path,t->search_scope_generated?ui_text(t->search_scope_label):t->search_scope_label);
    if(!t->path[0]&&!t->location)return t->path;
    return t->is_recent?ui_text(recent_places_name):localized_friendly_address(t->path,t->label_generated?ui_text(t->label):t->label);
}
static BOOL address_is_current_parsing_name(const Pane *t,LPCWSTR input){
    return !lstrcmpiW(address_namespace_key(input),address_namespace_key(t->path));
}
static void update_navigation_buttons(Pane *t){
    HWND buttons[]={t->back,t->forward,t->up};BOOL enabled[]={t->archive||t->history.back!=0,!t->archive&&t->history.forward!=0,t->archive||t->can_up};
    for(int i=0;i<3;i++)if(buttons[i]&&!!IsWindowEnabled(buttons[i])!=enabled[i]){
        EnableWindow(buttons[i],enabled[i]);InvalidateRect(buttons[i],NULL,0);
    }
}
static void update_view_button(int slot);
static void close_view_popup(void);
static void cancel_view_wheel_steps(int slot);
static void poll_view_wheel(void);
static BOOL set_pane_view(int slot,UINT mode,int size,BOOL report);
static void refresh_address(int slot,BOOL force){
    if(closing||!valid(slot))return;
    Pane *t=&tabs[slot];
    LPCWSTR name=display_address(t);
    /* Preserve ongoing edits, but replace a successfully entered raw namespace
       name with its friendly label. Do not overwrite a newer partial path. */
    BOOL normalize=!t->search_address_locked&&t->address&&t->editing&&lstrcmpiW(name,t->path)!=0&&
        GetWindowTextW(t->address,address_display_check,PATH_CAP)&&address_is_current_parsing_name(t,address_display_check);
    if(t->address&&!t->search_address_locked&&(force||!t->editing||normalize)){
        t->updating=1;SetWindowTextW(t->address,name);t->updating=0;t->last_attempt[0]=0;
    }
    update_navigation_buttons(t);update_view_button(slot);
    if(slot==active)status_message(t->status?t->status:ready);
}
static void set_status(int slot,LPCWSTR status){
    if(valid(slot))tabs[slot].status=status;
    if(!closing&&statusbar){if(slot==active||active<0)status_message(status);else if(visible(slot))InvalidateRect(statusbar,NULL,0);}
}
static void update_label(int slot){
    int pos=position(slot),root=root_of(slot);if(pos<0||closing)return;
    WCHAR text[96];
    if(valid(root+1)&&lstrcmpiW(display_address(&tabs[root]),display_address(&tabs[root+1]))!=0){
        lstrcpynW(text,archive_tab_label(root),42);int n=lstrlenW(text);
        lstrcpynW(text+n,L" | ",4);n+=3;lstrcpynW(text+n,archive_tab_label(root+1),42);
    }else lstrcpynW(text,archive_tab_label(root),80);
    TCITEMW item={0};item.mask=TCIF_TEXT;item.pszText=text;
    SendMessageW(tabbar,TCM_SETITEMW,(WPARAM)pos,(LPARAM)&item);
    if(statusbar&&visible(slot))InvalidateRect(statusbar,NULL,0);
}
static void request_tree_sync(void);
static void release_tree_viewport(void);
static void cancel_tree_navigation(void);
static void activate_pane(int slot){
    if(!visible(slot)||closing||mutating||slot==active)return;
    release_tree_viewport();cancel_tree_navigation();active=slot;last_pane[root_of(slot)/2]=slot;request_tree_sync();
    status_message(tabs[slot].status?tabs[slot].status:ready);
}
static int pane_for_window(HWND f){
    if(!f||active<0)return -1;
    int root=root_of(active);
    for(int i=root;i<=root+1;i++)if(valid(i)){
        Pane *t=&tabs[i];if(f==t->address||f==t->address_box||f==t->search||f==t->search_box||f==t->back||f==t->forward||f==t->up||f==t->new_folder_button||f==t->view_button||f==t->host||(t->host&&IsChild(t->host,f)))return i;
    }
    return -1;
}
static void sync_pane(HWND f){int slot=pane_for_window(f);if(slot>=0)activate_pane(slot);}
static HRESULT WINAPI ev_query(Events* self,const GUID* id,void** out) {
    if(!out) return E_POINTER;
    *out=NULL;
    if(guid_equal(id,&IID_IUnknown)||guid_equal(id,&IID_IExplorerBrowserEvents)) {
        *out=self;self->refs++;return S_OK;
    }
    return E_NOINTERFACE;
}
static ULONG WINAPI ev_add(Events* self){return ++self->refs;}
static ULONG WINAPI ev_release(Events* self){if(self->refs) --self->refs;return self->refs;}
/* Implemented after the registry and CryptoAPI declarations. */
static void remember_ordinary_view(Pane *t);
static void apply_navigation_view(Pane *t);
static void restore_folder_grouping(Pane *t);
static void poll_folder_views(void);
static HRESULT WINAPI ev_pending(Events* self,PIDL pidl){
    if(closing||!tabs[self->index].used)return E_FAIL;
    Pane *t=&tabs[self->index];
    if(archive_write_pending(self->index))return E_FAIL;
    if(t->first_navigation)t->first_navigation=0;
    else if(approved_destination(t,pidl)){
        t->approved_accepted=1;
        if(t->rejected_pidl)CoTaskMemFree(t->rejected_pidl);t->rejected_pidl=NULL;
    }
    else {
        /* Reject a native drive activation before the Shell opens its view;
           replay the same destination only after background readiness. */
        /* A replay that resolves to a different target must not endlessly
           retry or silently change the travel-log destination. */
        if(t->approved_pidl){
            clear_nav_approval(t);t->busy=0;t->travel_flags=0;nav_history_failed(&t->history);
            set_status(self->index,L"Ordnerziel hat sich geändert. Bitte erneut öffnen.");return E_FAIL;
        }
        t->busy=0;
        if(t->pending_nav){t->travel_flags=0;nav_history_failed(&t->history);}
        if(t->rejected_pidl)CoTaskMemFree(t->rejected_pidl);
        t->rejected_pidl=ILClone(pidl);
        if(queue_nav(self->index,NULL,pidl,0,0,NULL,t->travel_flags,0))return (HRESULT)0x80004004;
        if(t->rejected_pidl)CoTaskMemFree(t->rejected_pidl);t->rejected_pidl=NULL;
        return E_FAIL;
    }
    if(!menu_loop&&!menu_preparing&&!menu_command_running)clear_native_menus();
    reset_selection_metadata(self->index);cancel_archive(self->index);
    cancel_view_wheel_steps(self->index);close_view_popup();if(!t->busy)remember_ordinary_view(t);t->pending_favorite=is_favorite_pidl(pidl);t->busy=1;
    if(visible(self->index))set_count_part(self->index&1,COUNT_LOADING);
    set_status(self->index,L"Ordner wird geöffnet ...");return S_OK;
}
static HRESULT WINAPI ev_view(Events* self,ShellView* view){
    Pane *t=&tabs[self->index];
    if(!closing&&t->used&&view)apply_shell_header_policy(view);
    if(!closing&&t->used&&t->pending_favorite&&view&&!t->applying_favorite_options){
        t->applying_favorite_options=1;enable_favorite_positioning(view);t->applying_favorite_options=0;
    }
    return S_OK;
}
static HRESULT WINAPI ev_complete(Events* self,PIDL pidl){
    Pane *t=&tabs[self->index];if(closing||!t->used)return S_OK;
    archive_destroy_view(self->index);
    BOOL had_previous=t->location!=NULL||t->path[0]!=0,same=t->location&&ILIsEqual(t->location,pidl);
    BOOL prepared=t->approved_accepted&&approved_destination(t,pidl);
    int search_kind=prepared?t->approved_search:0;
    if(search_kind)t->search_address_locked=1;else if(!same)t->search_address_locked=0;
    LPWSTR text=NULL;
    if(search_kind==1)t->path[0]=0;
    else if(prepared&&t->approved_path)lstrcpynW(t->path,t->approved_path,PATH_CAP);
    else if(!FAILED(SHGetNameFromIDList(pidl,SIGDN_DESKTOPABSOLUTEPARSING,&text))&&text)lstrcpynW(t->path,text,PATH_CAP);
    else t->path[0]=0;
    if(text)CoTaskMemFree(text);text=NULL;
    t->label_generated=0;
    if(search_kind==1){t->label_generated=t->search_scope_generated||!*t->search_scope_label;lstrcpynW(t->label,*t->search_scope_label?t->search_scope_label:L"Suchergebnisse",128);}
    else if(search_parsing_name(t->path)){t->label_generated=1;lstrcpynW(t->label,L"Suchergebnisse",128);}
    else if(prepared&&t->approved_label)lstrcpynW(t->label,t->approved_label,128);
    else if(!FAILED(SHGetNameFromIDList(pidl,SIGDN_NORMALDISPLAY,&text))&&text)lstrcpynW(t->label,text,128);
    else {t->label_generated=1;lstrcpynW(t->label,L"Ordner",128);}
    if(text)CoTaskMemFree(text);
    remember_travel_target(t,pidl,same);
    if(t->location)CoTaskMemFree(t->location);t->location=ILClone(pidl);t->travel_flags=0;
    t->is_recent=!lstrcmpiW(address_namespace_key(t->path),recent_places_path)||
        (recent_fallback_pidl&&ILIsEqual(recent_fallback_pidl,pidl));
    LPCWSTR special=t->is_recent?recent_places_name:friendly_special_name(t->path);
    if(special){t->label_generated=1;lstrcpynW(t->label,special,128);}
    else if(!t->label[0]||namespace_address(t->label)){t->label_generated=1;lstrcpynW(t->label,L"Ordner",128);}
    if(t->parent_location)CoTaskMemFree(t->parent_location);t->parent_location=NULL;
    if(prepared){t->parent_location=t->approved_parent;t->approved_parent=NULL;t->can_up=t->approved_can_up;}
    else { /* first local navigation or an unexpected Shell redirect */
        t->parent_location=ILClone(pidl);
        if(t->parent_location&&!ILRemoveLastID(t->parent_location)){CoTaskMemFree(t->parent_location);t->parent_location=NULL;}
        t->can_up=t->parent_location!=NULL;
    }
    clear_nav_approval(t);
    search_nav_complete(self->index,same,search_kind);
    nav_history_complete(&t->history,had_previous,same);
    /* Restore Explorer2-owned preferences for this folder and pane side. */
    apply_navigation_view(t);restore_folder_grouping(t);
    t->favorite_view=is_favorite_pidl(pidl)||!lstrcmpiW(address_namespace_key(t->path),favorites_path);
    t->pending_favorite=t->favorite_view;t->busy=0;
    apply_favorite_positioning(self->index);
    set_status(self->index,ready);update_label(self->index);
    /* Never overwrite text/caret during an automatic navigation while typing. */
    refresh_address(self->index,0);if(self->index==active){if(!same)release_tree_viewport();request_tree_sync();}
    return S_OK;
}
static HRESULT WINAPI ev_failed(Events* self,PIDL pidl){
    Pane *t=&tabs[self->index];if(closing||!t->used)return S_OK;
    if(t->rejected_pidl&&((pidl&&ILIsEqual(t->rejected_pidl,pidl))||(!pidl&&t->pending_nav&&!t->busy))){
        CoTaskMemFree(t->rejected_pidl);t->rejected_pidl=NULL;return S_OK;
    }
    clear_nav_approval(t);t->travel_flags=0;
    t->busy=0;t->pending_favorite=t->favorite_view;search_nav_failed(self->index);nav_history_failed(&t->history);set_status(self->index,L"Ordner konnte nicht geöffnet werden.");
    refresh_address(self->index,0);if(self->index==active)request_tree_sync();return S_OK;
}
static const EventsVtbl events_vtbl={ev_query,ev_add,ev_release,ev_pending,ev_view,ev_complete,ev_failed};

static HRESULT parse_folder_path(LPCWSTR path,PIDL *result){
    PIDL pidl=NULL;DWORD attr=0;*result=NULL;
    int known=known_folder_name(path);
    if(win10_compat&&!known)known=win10_known_folder_alias(path);
    if(known&& !FAILED(win10_compat?win10_known_folder_target(known,result):known_folder_target(known,result))&&*result)return S_OK;
    path=resolve_address_alias(path);
    HRESULT hr=SHParseDisplayName(path,NULL,&pidl,SFGAO_FOLDER,&attr);
    if((FAILED(hr)||!(attr&SFGAO_FOLDER))&&!lstrcmpiW(address_namespace_key(path),recent_places_path)){
        if(pidl)CoTaskMemFree(pidl);pidl=NULL;attr=0;
        hr=SHGetKnownFolderIDList(&FOLDERID_Recent,0,NULL,&pidl);
        if(!FAILED(hr)&&pidl)attr=SFGAO_FOLDER;
    }
    if(!FAILED(hr)&&pidl&&(attr&SFGAO_FOLDER)){*result=pidl;return S_OK;}
    if(pidl)CoTaskMemFree(pidl);return FAILED(hr)?hr:E_FAIL;
}
static HRESULT browse_known(int slot,const GUID *id){
    PIDL pidl=NULL;HRESULT hr=SHGetKnownFolderIDList(id,0,NULL,&pidl);
    if(!FAILED(hr))hr=tabs[slot].browser->v->BrowseToIDList(tabs[slot].browser,pidl,0);
    if(pidl)CoTaskMemFree(pidl);return hr;
}
static void navigate_pane(int slot,UINT flags){
    if(!visible(slot)||navigation_depth||mutating)return;
    Pane *t=&tabs[slot];cancel_timer(slot);t->editing=0;t->last_attempt[0]=0;
    if(flags==SBSP_PARENT&&t->search_result&&search_leave(slot))return;
    if(archive_navigate(slot,flags))return;
    if(!t->browser||t->busy)return;
    cancel_nav_request(slot);clear_nav_approval(t);t->travel_flags=flags;
    nav_history_begin(&t->history,flags==SBSP_NAVIGATEBACK?NAV_TRAVEL_BACK:flags==SBSP_NAVIGATEFORWARD?NAV_TRAVEL_FORWARD:NAV_TRAVEL_NORMAL);
    PIDL target=flags==SBSP_PARENT?t->parent_location:
        flags==SBSP_NAVIGATEBACK?(t->back_targets?t->back_targets->pidl:NULL):
        flags==SBSP_NAVIGATEFORWARD?(t->forward_targets?t->forward_targets->pidl:NULL):NULL;
    if(target){
        /* Parent is a normal new location; travel-log commands retain their
           original SBSP flags after the worker validates the cached target. */
        if(queue_nav(slot,NULL,target,0,0,NULL,flags==SBSP_PARENT?0:flags,0))return;
        t->travel_flags=0;nav_history_failed(&t->history);set_status(slot,L"Ordnerprüfung konnte nicht gestartet werden.");return;
    }
    /* If the native travel log diverged from our cache, its Pending event
       still defers the actual destination to the worker before opening. */
    navigation_depth++;
    HRESULT hr=t->browser->v->BrowseToIDList(t->browser,NULL,flags);
    navigation_depth--;
    if(FAILED(hr)&&!t->pending_nav){t->travel_flags=0;nav_history_failed(&t->history);set_status(slot,L"Kein Ordner in dieser Richtung vorhanden.");refresh_address(slot,1);}
}
static void navigate(UINT flags){navigate_pane(active,flags);}
static void schedule_address(int slot){
    if(!valid(slot))return;cancel_timer(slot);
    tabs[slot].timer_pending=SetTimer(mainwin,TIMER_ADDRESS+slot,ADDRESS_DELAY,NULL)!=0;
}
static void go_address(int slot,BOOL explicit_request){
    if(!valid(slot))return;explicit_request=explicit_request||tabs[slot].address_explicit_pending;cancel_timer(slot);
    Pane *t=&tabs[slot];if(!visible(slot)||!t->browser||closing||mutating||t->in_address_browse)return;
    if(!GetWindowTextW(t->address,inputpath,PATH_CAP))return;
    if(explicit_request&&t->search_result&&!lstrcmpiW(inputpath,display_address(t))){search_leave(slot);return;}
    if(t->busy||navigation_depth||SendMessageW(t->address_box,CB_GETDROPPEDSTATE,0,0)){schedule_address(slot);t->address_explicit_pending=explicit_request;return;}
    /* The Shell selects the suggested suffix. Do not browse to an
       unaccepted completion when the address timer fires. */
    if(!explicit_request&&GetFocus()==t->address){
        DWORD start=0,end=0;
        SendMessageW(t->address,EM_GETSEL,(WPARAM)&start,(LPARAM)&end);
        if(start<end&&end==(DWORD)lstrlenW(inputpath))return;
    }
    if(!explicit_request&&!lstrcmpW(inputpath,t->last_attempt))return;
    lstrcpynW(t->last_attempt,inputpath,PATH_CAP);
    DWORD n=ExpandEnvironmentStringsW(inputpath,t->expanded,PATH_CAP);
    if(!n||n>PATH_CAP){set_status(slot,L"Ungültiger Ordnerpfad.");return;}
    if(!lstrcmpW(t->expanded,L"..")){if(explicit_request&&(t->can_up||t->archive))navigate_pane(slot,SBSP_PARENT);else if(explicit_request)refresh_address(slot,1);return;}
    if(archive_go_address(slot,t->expanded,explicit_request))return;
    if(address_is_current_parsing_name(t,t->expanded)||!lstrcmpiW(t->expanded,display_address(t))){set_status(slot,ready);refresh_address(slot,explicit_request);return;}
    nav_history_failed(&t->history);t->travel_flags=0;
    if(!queue_address_nav(slot,t->expanded,explicit_request))set_status(slot,L"Ordnerprüfung konnte nicht gestartet werden.");
}
#include "shared_tree.inc"
#include "async_navigation.inc"
#include "tree_drop.inc"
#include "archive_engine.inc"
#include "folder_view_state.inc"
#include "grouping.inc"
#include "archive_pane.inc"
#include "archive_tree.inc"
#include "archive_open.inc"
#include "recent_strings.inc"
#include "history_icons.inc"
#include "search_ui.inc"
#include "address_icons.inc"
static HWND ctrl(DWORD ex,LPCWSTR cls,LPCWSTR title,DWORD style,int id){
    HWND h=CreateWindowExW(ex,cls,title,WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS|style,0,0,1,1,mainwin,(HMENU)(UINT_PTR)id,instance,NULL);
    if(h)SendMessageW(h,WM_SETFONT,(WPARAM)GetStockObject(17),1);return h;
}
static void add_tip(HWND control,LPCWSTR text){
    if(!tooltip||!control)return;
    TOOLINFOW ti={0};ti.cbSize=sizeof(ti);ti.uFlags=TTF_IDISHWND|TTF_SUBCLASS;ti.hwnd=mainwin;ti.uId=(UINT_PTR)control;ti.lpszText=(LPWSTR)ui_text(text);
    SendMessageW(tooltip,TTM_ADDTOOLW,0,(LPARAM)&ti);
}
static void remove_tip(HWND control){
    if(!tooltip||!control)return;
    TOOLINFOW ti={0};ti.cbSize=sizeof(ti);ti.uFlags=TTF_IDISHWND;ti.hwnd=mainwin;ti.uId=(UINT_PTR)control;
    SendMessageW(tooltip,TTM_DELTOOLW,0,(LPARAM)&ti);
}
#include "scroll_preferences.inc"
#include "tab_preferences.inc"
#include "language_preferences.inc"
static void show_pane(int slot,BOOL show){
    if(!valid(slot))return;Pane *t=&tabs[slot];int mode=show?SW_SHOW:SW_HIDE;
    if(!show){search_cancel_timer(slot);if(!t->search_reopen)search_set_text(t,t->search_query);t->search_filter_pending=0;cancel_timer(slot);cancel_address_request(slot);t->editing=0;refresh_address(slot,1);}
    if(t->host)ShowWindow(t->host,mode);
    if(t->address_box)ShowWindow(t->address_box,mode);
    if(t->search_box)ShowWindow(t->search_box,mode);
    if(t->back)ShowWindow(t->back,mode);
    if(t->forward)ShowWindow(t->forward,mode);
    if(t->up)ShowWindow(t->up,mode);
    if(t->new_folder_button)ShowWindow(t->new_folder_button,mode);
    if(t->view_button)ShowWindow(t->view_button,mode);
    if(show&&t->search_reopen&&t->search_address_locked&&!t->busy&&!t->pending_nav)search_schedule(slot);
}
static void layout_pane(int slot,int x,int w,int h){
    if(!valid(slot))return;Pane *t=&tabs[slot];
    if(w<1)w=1;int bh=h-CONTENT_TOP_FOR(tabbar_visible)-CONTENT_BOTTOM(status_visible);if(bh<1)bh=1;
    if(t->back)MoveWindow(t->back,x,ADDRESS_TOP_FOR(tabbar_visible),NAV_BUTTON_WIDTH,ADDRESS_HEIGHT,1);
    if(t->forward)MoveWindow(t->forward,x+NAV_BUTTON_WIDTH+ADDRESS_BUTTON_GAP,ADDRESS_TOP_FOR(tabbar_visible),NAV_BUTTON_WIDTH,ADDRESS_HEIGHT,1);
    if(t->up)MoveWindow(t->up,x+2*(NAV_BUTTON_WIDTH+ADDRESS_BUTTON_GAP),ADDRESS_TOP_FOR(tabbar_visible),NAV_BUTTON_WIDTH,ADDRESS_HEIGHT,1);
    AddressGeometry ag=address_geometry(w);
    if(t->address_box)MoveWindow(t->address_box,x+ag.edit_x,ADDRESS_TOP_FOR(tabbar_visible),ag.edit_width,320,1);
    if(t->search_box)MoveWindow(t->search_box,x+ag.search_x,ADDRESS_TOP_FOR(tabbar_visible),ag.search_width,320,1);
    if(t->new_folder_button)MoveWindow(t->new_folder_button,x+ag.new_x,ADDRESS_TOP_FOR(tabbar_visible),ag.button_width,ADDRESS_HEIGHT,1);
    if(t->view_button)MoveWindow(t->view_button,x+ag.view_x,ADDRESS_TOP_FOR(tabbar_visible),ag.view_width,ADDRESS_HEIGHT,1);
    if(t->host)MoveWindow(t->host,x,CONTENT_TOP_FOR(tabbar_visible),w,bh,1);
    /* The native Shell view occupies the entire file-pane client area. */
    if(t->initialized){RECT br={0};GetClientRect(t->host,&br);t->browser->v->SetRect(t->browser,NULL,br);}
    archive_resize(slot);
}
static void stop_split_drag(void);
static void layout_folder_views(SplitGeometry g,int h,BOOL all_tabs){
    layout_status_parts(g);
    /* The same ratio is used for every tab. During a drag, resize only
       the visible pair to avoid relaying live resize to hidden Shell views. */
    if(tree_splitter){
        BOOL show=valid(active);
        if(show){int bh=h-ADDRESS_TOP_FOR(tabbar_visible)-CONTENT_BOTTOM(status_visible);if(bh<1)bh=1;MoveWindow(tree_splitter,g.tree_split_x,ADDRESS_TOP_FOR(tabbar_visible),SPLITTER_WIDTH,bh,1);}
        ShowWindow(tree_splitter,show?SW_SHOW:SW_HIDE);
    }
    if(splitter){
        BOOL show=valid(active);
        if(!show){stop_split_drag();ShowWindow(splitter,SW_HIDE);}
        else{
            int height=h-ADDRESS_TOP_FOR(tabbar_visible)-CONTENT_BOTTOM(status_visible);if(height<1)height=1;
            MoveWindow(splitter,g.split_x,ADDRESS_TOP_FOR(tabbar_visible),SPLITTER_WIDTH,height,1);
            if(!IsWindowVisible(splitter))ShowWindow(splitter,SW_SHOW);
        }
    }
    for(int root=0;root<MAX_PANES;root+=2)if(valid(root)&&(all_tabs||root==root_of(active))){
        layout_pane(root,g.pane_x,g.left,h);
        layout_pane(root+1,g.right_x,g.right,h);
    }
}
static void layout(void){
    if(!tabbar||!mainwin||closing)return;
    RECT r;if(!GetClientRect(mainwin,&r))return;
    int w=r.right,h=r.bottom,bw=w-2*INNER_MARGIN;if(bw<1)bw=1;
    /* Only one action tab, immediately after real dual-pane tabs. */
    if(tabbar_visible)MoveWindow(tabbar,INNER_MARGIN,INNER_MARGIN,bw,TAB_HEIGHT,1);
    MoveWindow(statusbar,INNER_MARGIN,h>STATUS_HEIGHT+INNER_MARGIN?h-STATUS_HEIGHT-INNER_MARGIN:0,bw,STATUS_HEIGHT,1);
    SplitGeometry g=split_geometry(w,split_ratio,tree_width);
    layout_shared_tree(INNER_MARGIN,g.tree_width,h,valid(active));
    layout_folder_views(g,h,1);
}
static void resize_splitter(int ratio){
    if(split_resizing||closing||!valid(active)||ratio==split_ratio)return;
    RECT r;if(!GetClientRect(mainwin,&r))return;
    split_ratio=ratio;split_resizing=1;
    layout_folder_views(split_geometry(r.right,split_ratio,tree_width),r.bottom,0);
    split_resizing=0;
}
static void resize_tree_splitter(int width){
    if(split_resizing||closing||!valid(active))return;
    RECT r;if(!GetClientRect(mainwin,&r))return;
    width=clamp_tree_width(r.right,width);if(width==tree_width)return;
    tree_width=width;split_resizing=1;
    SplitGeometry g=split_geometry(r.right,split_ratio,tree_width);
    layout_shared_tree(INNER_MARGIN,g.tree_width,r.bottom,1);
    layout_folder_views(g,r.bottom,0);split_resizing=0;
}
static BOOL splitter_available(void){
    return valid(active)&&!closing&&!mutating&&!navigation_depth&&!split_resizing&&!menu_loop&&!menu_preparing&&!menu_command_running;
}
static HWND pane_view_window(int slot);
static void focus_file_pane(int slot);
static void focus_tab_or_pane(void){
    if(tabbar_visible){SetFocus(tabbar);return;}
    if(valid(active)){
        if(pane_view_window(active))focus_file_pane(active);
        else if(tabs[active].address)SetFocus(tabs[active].address);
        else SetFocus(mainwin);
    }else SetFocus(mainwin);
}
static void switch_tab(int pos){
    if(pos<0||pos>=count||closing||navigation_depth||menu_preparing||menu_command_running)return;
    if(!menu_loop)clear_native_menus();
    int root=order[pos],old=root_of(active);if(root==old){SendMessageW(tabbar,TCM_SETCURSEL,pos,0);return;}
    close_view_popup();stop_split_drag();
    cancel_tree_navigation();if(old>=0){cancel_view_wheel_steps(old);cancel_view_wheel_steps(old+1);remember_ordinary_view(&tabs[old]);remember_ordinary_view(&tabs[old+1]);reset_selection_metadata(old);reset_selection_metadata(old+1);show_pane(old,0);show_pane(old+1,0);}
    int preferred=last_pane[root/2];active=valid(preferred)&&root_of(preferred)==root?preferred:root;
    SendMessageW(tabbar,TCM_SETCURSEL,pos,0);
    show_pane(root,1);show_pane(root+1,1);layout();invalidate_item_counts();update_item_counts();
    refresh_address(root,1);refresh_address(root+1,1);focus_tab_or_pane();release_tree_viewport();request_tree_sync();
}
static HRESULT create_browser(int slot,const GUID *known){
    Pane *t=&tabs[slot];HRESULT hr;
    t->events.v=&events_vtbl;t->events.refs=1;t->events.index=slot;
    t->status=ready;
    hr=CoCreateInstance(&CLSID_ExplorerBrowser,NULL,1,&IID_IExplorerBrowser,(void**)&t->browser);
    if(FAILED(hr))return hr;
    install_archive_site(slot);
    RECT rc;GetClientRect(t->host,&rc);FOLDERSETTINGS fs={FVM_DETAILS,FWF_NOHEADERINALLVIEWS};
    hr=t->browser->v->Initialize(t->browser,t->host,&rc,&fs);if(FAILED(hr))return hr;
    t->initialized=1;
    /* Do not reuse the Explorer.exe property bag or persist to it. */
    t->browser->v->SetPropertyBag(t->browser,(slot&1)?L"Explorer2.Right":L"Explorer2.Left");
    hr=t->browser->v->SetOptions(t->browser,EBO_NOPERSISTVIEWSTATE);if(FAILED(hr))return hr;
    t->browser->v->SetEmptyText(t->browser,ui_text(L"Dieser Ordner ist leer."));
    hr=t->browser->v->Advise(t->browser,&t->events,&t->cookie);if(FAILED(hr))return hr;
    t->advised=1;
    t->first_navigation=1;
    hr=browse_known(slot,known);if(FAILED(hr)){t->first_navigation=1;hr=browse_known(slot,&FOLDERID_Desktop);}
    return hr;
}
static void release_pane(int slot){
    if(!valid(slot))return;Pane *t=&tabs[slot];
    cancel_view_wheel_steps(slot);
    remember_ordinary_view(t);t->view_state_key[0]=0;t->view_snapshot=(FolderState){0};
    reset_selection_metadata(slot);
    search_reset(slot);cancel_timer(slot);cancel_nav_request(slot);cancel_archive(slot);archive_destroy_view(slot);clear_nav_approval(t);
    if(t->rejected_pidl)CoTaskMemFree(t->rejected_pidl);t->rejected_pidl=NULL;
    if(t->location)CoTaskMemFree(t->location);t->location=NULL;
    if(t->parent_location)CoTaskMemFree(t->parent_location);t->parent_location=NULL;
    free_travel_targets(&t->back_targets);free_travel_targets(&t->forward_targets);
    t->travel_flags=0;t->first_navigation=0;
    t->used=0;
    if(t->browser){
        if(t->advised)t->browser->v->Unadvise(t->browser,t->cookie);
        if(t->initialized)t->browser->v->Destroy(t->browser);
        remove_archive_site(t);
        t->browser->v->Release(t->browser);
    }
    remove_tip(t->back);remove_tip(t->forward);remove_tip(t->up);
    remove_tip(t->new_folder_button);remove_tip(t->view_button);
    if(t->host)DestroyWindow(t->host);
    if(t->address_box)DestroyWindow(t->address_box);
    if(t->search_box)DestroyWindow(t->search_box);
    if(t->back)DestroyWindow(t->back);
    if(t->forward)DestroyWindow(t->forward);
    if(t->up)DestroyWindow(t->up);
    if(t->new_folder_button)DestroyWindow(t->new_folder_button);
    if(t->view_button)DestroyWindow(t->view_button);
    t->browser=NULL;t->host=NULL;t->address=NULL;t->address_box=t->search_box=t->search=NULL;t->back=NULL;t->forward=NULL;t->up=NULL;t->new_folder_button=NULL;t->view_button=NULL;
    t->initialized=0;t->advised=0;t->busy=0;t->editing=0;t->updating=0;t->in_address_browse=0;
    t->path[0]=0;t->label[0]=0;t->last_attempt[0]=0;t->status=NULL;nav_history_reset(&t->history);t->can_up=t->is_recent=t->favorite_view=t->pending_favorite=t->applying_favorite_options=0;
}
static LRESULT WINAPI nav_button_proc(HWND,UINT,WPARAM,LPARAM,UINT_PTR,UINT_PTR);
#include "address_select.inc"
static BOOL init_pane(int slot){
    Pane *t=&tabs[slot];t->used=1;t->search_address_locked=0;t->status=ready;t->path[0]=0;t->last_attempt[0]=0;nav_history_reset(&t->history);t->can_up=t->is_recent=t->favorite_view=t->pending_favorite=t->applying_favorite_options=0;
    t->view_state_key[0]=0;t->view_snapshot=(FolderState){0};t->view_icon_index=5;
    t->label_generated=1;lstrcpynW(t->label,L"Ordner",128);
    int id=ID_PANE_BASE+slot*ID_PANE_STRIDE;
    t->host=CreateWindowExW(0,host_class,L"",WS_CHILD|WS_CLIPSIBLINGS|WS_CLIPCHILDREN,0,0,1,1,mainwin,NULL,instance,NULL);
    t->back=ctrl(0,L"BUTTON",ui_text(tip_back),WS_TABSTOP|BS_OWNERDRAW,id);
    t->forward=ctrl(0,L"BUTTON",ui_text(tip_forward),WS_TABSTOP|BS_OWNERDRAW,id+1);
    t->up=ctrl(0,L"BUTTON",ui_text(tip_up),WS_TABSTOP|BS_OWNERDRAW,id+2);
    t->new_folder_button=ctrl(0,L"BUTTON",ui_text(tip_new_folder),WS_TABSTOP|(folder_button_icon?BS_ICON:0),id+4);
    t->view_button=ctrl(0,L"BUTTON",ui_text(tip_view),WS_TABSTOP|BS_SPLITBUTTON|BS_ICON,id+5);
    t->address_box=ctrl(0,L"COMBOBOX",L"",WS_TABSTOP|WS_VSCROLL_COMBO|CBS_DROPDOWN|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS|0x40u,id+3);
    t->search_box=ctrl(0,L"COMBOBOX",L"",WS_TABSTOP|WS_VSCROLL_COMBO|CBS_DROPDOWN|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS|0x40u,id+6);
    t->address=combo_edit(t->address_box,PATH_CAP-1);t->search=combo_edit(t->search_box,SEARCH_CAP-1);
    if(t->search){SendMessageW(t->search,EM_SETCUEBANNER,0,(LPARAM)ui_text(L"Suchen"));SendMessageW(t->search_box,0x1703u,0,(LPARAM)ui_text(L"Suchen"));}
    if(!t->host||!t->address||!t->search||!t->back||!t->forward||!t->up||!t->new_folder_button||!t->view_button){release_pane(slot);return 0;}
    show_pane(slot,0);
    if(!SetWindowSubclass(t->address,address_select_proc,1,0)){release_pane(slot);return 0;}
    SetWindowSubclass(t->back,nav_button_proc,1,0);SetWindowSubclass(t->forward,nav_button_proc,1,0);SetWindowSubclass(t->up,nav_button_proc,1,0);
    update_navigation_buttons(t);
    if(folder_button_icon)SendMessageW(t->new_folder_button,BM_SETIMAGE,IMAGE_ICON,(LPARAM)folder_button_icon);
    if(view_button_icons[5])SendMessageW(t->view_button,BM_SETIMAGE,IMAGE_ICON,(LPARAM)view_button_icons[5]);
    SendMessageW(t->address,EM_SETLIMITTEXT,PATH_CAP-1,0);
    /* Attach once to each pane's edit child. Keep manual input if the Shell
       cannot provide completion, and leave Tab for pane focus traversal. */
    SHAutoComplete(t->address,SHACF_FILESYS_DIRS|SHACF_AUTOSUGGEST_FORCE_ON|SHACF_AUTOAPPEND_FORCE_ON);
    add_tip(t->back,tip_back);add_tip(t->forward,tip_forward);add_tip(t->up,tip_up);
    add_tip(t->new_folder_button,tip_new_folder);add_tip(t->view_button,tip_view);
    return 1;
}
static BOOL add_tab(void){
    if(menu_preparing||menu_command_running)return 0;
    if(!menu_loop)clear_native_menus();
    if(closing||mutating||navigation_depth)return 0;
    if(count>=MAX_TABS){set_status(active,L"Maximal 64 Tabs möglich.");return 0;}
    mutating=1;
    int root=0;while(root<MAX_PANES&&valid(root))root+=2;
    if(root>=MAX_PANES){mutating=0;return 0;}
    if(!init_pane(root)||!init_pane(root+1)){release_pane(root);release_pane(root+1);mutating=0;report_hr(L"Tab konnte nicht erstellt werden.",E_FAIL);return 0;}
    TCITEMW item={0};item.mask=TCIF_TEXT;item.pszText=(LPWSTR)L"Computer";
    if(SendMessageW(tabbar,TCM_INSERTITEMW,count,(LPARAM)&item)==-1){release_pane(root);release_pane(root+1);mutating=0;return 0;}
    order[count++]=root;last_pane[root/2]=root;layout();
    HRESULT hr=create_browser(root,&FOLDERID_Computer);
    if(!FAILED(hr))hr=create_browser(root+1,&FOLDERID_Computer);
    if(FAILED(hr)){
        SendMessageW(tabbar,TCM_DELETEITEM,--count,0);release_pane(root);release_pane(root+1);
        SendMessageW(tabbar,TCM_SETCURSEL,(WPARAM)position(active),0);mutating=0;
        report_hr(L"Explorer-Ansicht konnte nicht erstellt werden.",hr);return 0;
    }
    update_label(root);mutating=0;switch_tab(count-1);return 1;
}
static void new_tab(void){add_tab();}
static void close_tab_at(int pos){
    if(archive_ole_drag||(pos>=0&&pos<count&&(archive_write_pending(order[pos])||archive_write_pending(order[pos]+1)))){set_status(active,L"Bitte laufenden Archivvorgang abschließen.");return;}
    if(pos<0||pos>=count||closing||mutating||navigation_depth||menu_preparing||menu_command_running)return;
    if(!menu_loop)clear_native_menus();
    close_view_popup();stop_split_drag();mutating=1;int root=order[pos];BOOL was_active=root==root_of(active);
    if(was_active){cancel_tree_navigation();show_pane(root,0);show_pane(root+1,0);active=-1;}
    SendMessageW(tabbar,TCM_DELETEITEM,pos,0);
    for(int i=pos;i<count-1;i++)order[i]=order[i+1];count--;
    release_pane(root+1);release_pane(root);
    mutating=0;
    if(was_active&&count)switch_tab(pos<count?pos:count-1);
    else if(count)SendMessageW(tabbar,TCM_SETCURSEL,position(active),0);
    else {active=-1;SendMessageW(tabbar,TCM_SETCURSEL,(WPARAM)-1,0);status_message(blank_status);}
    focus_tab_or_pane();layout();
}
static void close_tab(void){close_tab_at(position(active));}
static void cleanup(void){
    if(closing)return;closing=1;KillTimer(mainwin,TIMER_UI_SYNC);close_view_popup();stop_split_drag();clear_native_menus();release_shared_tree();
    for(int i=0;i<MAX_PANES;i++)if(valid(i))release_pane(i);
    if(tooltip){DestroyWindow(tooltip);tooltip=NULL;}
    recent_shutdown();async_shutdown();arc_cleanup_temps();history_icons_release();release_address_icons();details_status_release();
    if(recent_fallback_pidl){CoTaskMemFree(recent_fallback_pidl);recent_fallback_pidl=NULL;}
    if(favorites_namespace_pidl){CoTaskMemFree(favorites_namespace_pidl);favorites_namespace_pidl=NULL;}
    if(links_folder_pidl){CoTaskMemFree(links_folder_pidl);links_folder_pidl=NULL;}
}
static int tab_hit(HWND h,POINT point){TCHITTESTINFO hit={0};hit.pt=point;return (int)SendMessageW(h,TCM_HITTEST,0,(LPARAM)&hit);}
static POINT point_from_lparam(LPARAM l){POINT p={(short)(l&0xffff),(short)((l>>16)&0xffff)};return p;}
static void tab_context(int pos,POINT screen){
    if(pos<0||pos>=count||closing||mutating||navigation_depth)return;
    HMENU m=CreatePopupMenu();if(!m)return;
    AppendMenuW(m,MF_STRING,ID_CLOSE_TAB,ui_text(L"Schließen"));
    UINT cmd=TrackPopupMenu(m,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,screen.x,screen.y,0,mainwin,NULL);
    DestroyMenu(m);if(cmd==ID_CLOSE_TAB)close_tab_at(pos);
}
#define TAB_DRAG_TIMER 0xe214u
DLL HWND WINAPI GetWindow(HWND,UINT);
DLL BOOL WINAPI GetWindowRect(HWND,RECT*);
static void stop_tab_drag(HWND h){
    KillTimer(h,TAB_DRAG_TIMER);tab_drag_root=-1;tab_dragging=0;
    if(GetCapture()==h)ReleaseCapture();
}
static HWND tab_scroll_control(HWND h){
    for(HWND c=GetWindow(h,5);c;c=GetWindow(c,2)){
        WCHAR cls[64];if(IsWindowVisible(c)&&GetClassNameW(c,cls,64)&&!lstrcmpiW(cls,L"msctls_updown32"))return c;
    }
    return NULL;
}
static int tab_visible_right(HWND h,HWND scroll){
    RECT r={0};GetClientRect(h,&r);int right=r.right;
    if(scroll&&GetWindowRect(scroll,&r)){POINT pt={r.left,r.top};if(ScreenToClient(h,&pt)&&pt.x<right)right=pt.x;}
    return right;
}
static int tab_gap_at(HWND h,POINT pt){
    /* Real tabs only: choose the gap by the horizontal midpoint of each item.
       Dropping over Neu... or the empty area appends the tab before Neu.... */
    int right=tab_visible_right(h,tab_scroll_control(h));if(pt.x>=right)pt.x=right-1;
    for(int i=0;i<count;i++){
        RECT r;if(!SendMessageW(h,TCM_GETITEMRECT,i,(LPARAM)&r))continue;
        if(pt.x<(r.left+r.right)/2)return i;
    }
    return count;
}
static void reorder_tab(int from,int to){
    if(closing||mutating||navigation_depth||menu_loop||menu_preparing||menu_command_running)return;
    if(!move_tab_order(order,count,from,to))return;
    mutating=1;
    for(int i=0;i<count;i++)update_label(order[i]);
    SendMessageW(tabbar,TCM_SETCURSEL,position(active),0);
    mutating=0;InvalidateRect(tabbar,NULL,1);
}
static void drag_tab_at(HWND h,POINT pt,BOOL autoscroll){
    RECT r={0};GetClientRect(h,&r);if(pt.y<r.top||pt.y>=r.bottom)return;
    HWND scroll=tab_scroll_control(h);int right=tab_visible_right(h,scroll);
    if(autoscroll&&scroll){
        int dir=pt.x<16?-1:pt.x>=right-16?1:0;
        if(dir){int lo=0,hi=0;BOOL error=0;
            SendMessageW(scroll,0x470,(WPARAM)&lo,(LPARAM)&hi); /* UDM_GETRANGE32 */
            int pos=(int)SendMessageW(scroll,0x472,0,(LPARAM)&error),next=pos+dir;
            if(!error&&next>=lo&&next<=hi){
                SendMessageW(scroll,0x471,0,next); /* UDM_SETPOS32 */
                SendMessageW(h,0x114,((WPARAM)next<<16)|4,(LPARAM)scroll); /* WM_HSCROLL / SB_THUMBPOSITION */
            }
        }
    }
    int from=position(tab_drag_root),to=tab_drop_position(count,from,tab_gap_at(h,pt));
    reorder_tab(from,to);
}
static LRESULT WINAPI tab_proc(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR id,UINT_PTR ref){
    (void)ref;
    if(m==WM_LBUTTONDOWN||m==WM_LBUTTONDBLCLK){
        action_mouse_down=0;stop_tab_drag(h);POINT pt=point_from_lparam(l);int pos=tab_hit(h,pt);
        if(pos==count){action_mouse_down=1;if(!mutating&&!navigation_depth)PostMessageW(mainwin,WM_APP_NEW_TAB,0,0);return 0;}
        if(m==WM_LBUTTONDOWN&&pos>=0&&pos<count&&!mutating&&!navigation_depth&&!menu_loop&&!menu_preparing&&!menu_command_running){
            int root=order[pos];LRESULT result=DefSubclassProc(h,m,w,l);
            if(valid(root)&&position(root)>=0){tab_drag_root=root;tab_drag_start=pt;SetCapture(h);if(GetCapture()!=h)stop_tab_drag(h);}
            return result;
        }
    }
    if(m==WM_MOUSEMOVE&&tab_drag_root>=0&&GetCapture()==h){
        POINT pt=point_from_lparam(l);int dx=pt.x-tab_drag_start.x,dy=pt.y-tab_drag_start.y;
        if(dx<0)dx=-dx;if(dy<0)dy=-dy;
        if(!tab_dragging&&(dx>=GetSystemMetrics(68)||dy>=GetSystemMetrics(69))){tab_dragging=1;SetTimer(h,TAB_DRAG_TIMER,250,NULL);}
        if(tab_dragging){drag_tab_at(h,pt,0);return 0;}
    }
    if(m==WM_TIMER&&w==TAB_DRAG_TIMER){
        if(tab_dragging&&tab_drag_root>=0&&GetCapture()==h){POINT pt;if(GetCursorPos(&pt)&&ScreenToClient(h,&pt))drag_tab_at(h,pt,1);}
        else KillTimer(h,TAB_DRAG_TIMER);
        return 0;
    }
    if(m==WM_LBUTTONUP){
        if(action_mouse_down){action_mouse_down=0;return 0;}
        if(tab_drag_root>=0){
            if(tab_dragging){drag_tab_at(h,point_from_lparam(l),0);stop_tab_drag(h);return 0;}
            /* Let a normal click complete in the native tab control first. */
            tab_drag_root=-1;tab_dragging=0;KillTimer(h,TAB_DRAG_TIMER);
            LRESULT result=DefSubclassProc(h,m,w,l);if(GetCapture()==h)ReleaseCapture();return result;
        }
    }
    if(m==WM_CANCELMODE||m==WM_NCDESTROY)stop_tab_drag(h);
    if(m==WM_CAPTURECHANGED){KillTimer(h,TAB_DRAG_TIMER);tab_drag_root=-1;tab_dragging=0;}
    if(m==WM_RBUTTONUP){POINT pt=point_from_lparam(l);int pos=tab_hit(h,pt);ClientToScreen(h,&pt);tab_context(pos,pt);return 0;}
    if(m==WM_CONTEXTMENU){
        POINT pt=point_from_lparam(l);int pos;
        if(pt.x==-1&&pt.y==-1){pos=position(active);RECT r;if(pos<0||!SendMessageW(h,TCM_GETITEMRECT,pos,(LPARAM)&r))return 0;pt.x=r.left;pt.y=r.bottom;ClientToScreen(h,&pt);}
        else {POINT client=pt;ScreenToClient(h,&client);pos=tab_hit(h,client);}
        tab_context(pos,pt);return 0;
    }
    if(m==WM_NCDESTROY)RemoveWindowSubclass(h,tab_proc,id);
    return DefSubclassProc(h,m,w,l);
}
static ShellView *current_view(void){
    ShellView *v=NULL;
    if(active>=0&&!archive_is_active(active)&&tabs[active].browser)tabs[active].browser->v->GetCurrentView(tabs[active].browser,&IID_IShellView,(void**)&v);
    return v;
}
static FolderView *current_folder_view(void){
    FolderView *v=NULL;
    if(active>=0&&!archive_is_active(active)&&tabs[active].browser)tabs[active].browser->v->GetCurrentView(tabs[active].browser,&IID_IFolderView,(void**)&v);
    return v;
}
static ShellView *pane_view(int slot){
    ShellView *v=NULL;if(valid(slot)&&!archive_is_active(slot)&&tabs[slot].browser)tabs[slot].browser->v->GetCurrentView(tabs[slot].browser,&IID_IShellView,(void**)&v);return v;
}
static void refresh_pane(int slot){
    if(!visible(slot)||tabs[slot].busy||closing)return;
    if(archive_refresh(slot))return;
    request_favorite_refresh();ShellView *v=pane_view(slot);
    if(v){v->v->Refresh(v);v->v->Release(v);sync_type_columns(&tabs[slot]);}
}
static void refresh_view(void){release_tree_viewport();refresh_pane(active);}
/* New Folder must never operate on a different, uncommitted path. */
static WCHAR action_text[PATH_CAP],action_expanded[PATH_CAP];
static BOOL uncommitted_address(int slot){
    Pane *t=&tabs[slot];if(!GetWindowTextW(t->address,action_text,PATH_CAP))return 1;
    if(!lstrcmpiW(action_text,display_address(t))||!lstrcmpiW(action_text,t->path))return 0;
    DWORD n=ExpandEnvironmentStringsW(action_text,action_expanded,PATH_CAP);
    return !n||n>PATH_CAP||(lstrcmpiW(action_expanded,t->path)&&lstrcmpiW(action_expanded,display_address(t)));
}
static BOOL is_edit(HWND f){
    if(!f)return 0;if(valid(active)&&(f==tabs[active].address||f==tabs[active].address_box||f==tabs[active].search||f==tabs[active].search_box))return 1;
    WCHAR cls[64];if(!GetClassNameW(f,cls,64))return 0;
    return !lstrcmpiW(cls,L"Edit")||!lstrcmpiW(cls,L"RichEdit20W")||!lstrcmpiW(cls,L"RICHEDIT50W");
}
static HRESULT invoke_shell_verb(ContextMenu *cm,const char *verb){
    HMENU temp=CreatePopupMenu();if(!temp)return E_FAIL;
    HRESULT hr=cm->v->QueryContextMenu(cm,temp,0,1,0x7fff,0x10);
    if(!FAILED(hr)){
        CMINVOKECOMMANDINFO ci={0};ci.cbSize=sizeof(ci);ci.hwnd=mainwin;ci.lpVerb=verb;ci.nShow=SW_SHOW;
        hr=cm->v->InvokeCommand(cm,&ci);
    }
    DestroyMenu(temp);return hr;
}
static void shell_verb(UINT scope,const char *verb){
    ShellView *v=current_view();if(!v)return;
    if(scope==SVGIO_SELECTION&&verb[0]=='o'&&verb[1]=='p'&&verb[2]=='e'&&verb[3]=='n'&&!verb[4]&&valid(active)&&tabs[active].archive_site&&archive_default_command_impl(&tabs[active].archive_site->dialog,v,0)==S_OK){v->v->Release(v);return;}
    ContextMenu *cm=NULL;HRESULT hr=v->v->GetItemObject(v,scope,&IID_IContextMenu,(void**)&cm);
    if(!FAILED(hr)&&cm){hr=invoke_shell_verb(cm,verb);cm->v->Release(cm);}else hr=E_FAIL;
    v->v->Release(v);
    if(FAILED(hr)&&active>=0)set_status(active,L"Befehl ist für die aktuelle Auswahl nicht verfügbar.");
}
static void select_all(void){
    HWND f=GetFocus();if(is_edit(f)){SendMessageW(f,EM_SETSEL,0,-1);return;}
    if(archive_select_all(active))return;
    FolderView *v=current_folder_view();if(!v)return;
    int n=0;if(!FAILED(v->v->ItemCount(v,SVGIO_ALLVIEW,&n)))for(int i=0;i<n;i++)v->v->SelectItem(v,i,SVSI_SELECT);
    v->v->Release(v);
}
static void view_mode(UINT mode){
    cancel_view_wheel_steps(active);
    FolderView *v=current_folder_view();if(!v)return;
    HRESULT hr=v->v->SetCurrentViewMode(v,mode);v->v->Release(v);
    if(FAILED(hr))set_status(active,L"Diese Ansicht ist hier nicht verfügbar.");
    else apply_favorite_positioning(active);
    if(!FAILED(hr)&&valid(active)){remember_ordinary_view(&tabs[active]);sync_type_columns(&tabs[active]);}
    update_view_button(active);
}
static void create_folder_in_pane(int slot){
    if(archive_is_active(slot)){set_status(slot,L"Neuer Ordner im 7z-Archiv: Ordner per Drag & Drop hinzufügen.");return;}
    LPCWSTR path=tabs[slot].path;
    DWORD attr=GetFileAttributesW(path);int n=lstrlenW(path);
    if(attr==0xffffffffu||!(attr&0x10)||n>PATH_CAP-64){set_status(slot,L"Hier kann kein neuer Dateisystemordner erstellt werden.");return;}
    lstrcpynW(new_path,path,PATH_CAP);if(n&&new_path[n-1]!=L'\\')new_path[n++]=L'\\';
    for(int i=1;i<=999;i++){
        lstrcpynW(new_path+n,ui_text(L"Neuer Ordner"),32);int p=lstrlenW(new_path);
        if(i>1){new_path[p++]=L' ';new_path[p++]=L'(';WCHAR num[4];int z=0,k=i;do{num[z++]=(WCHAR)(L'0'+k%10);k/=10;}while(k);while(z)new_path[p++]=num[--z];new_path[p++]=L')';new_path[p]=0;}
        if(CreateDirectoryW(new_path,NULL)){
            /* Parse the new item before refreshing; use its relative PIDL to
               enter the Shell's inline rename mode if the view supports it. */
            PIDL absolute=NULL,child=NULL;NavFolder *parent=NULL;
            HRESULT hr=SHParseDisplayName(new_path,NULL,&absolute,0,NULL);
            if(!FAILED(hr)&&absolute)hr=SHBindToParent(absolute,&IID_NavFolder,(void**)&parent,&child);
            refresh_pane(slot);
            if(!FAILED(hr)&&child&&visible(slot)&&!tabs[slot].busy){
                ShellView *v=pane_view(slot);if(v){
                    HWND viewwnd=NULL;if(!FAILED(v->v->GetWindow(v,&viewwnd))&&viewwnd)SetFocus(viewwnd);
                    v->v->SelectItem(v,child,SVSI_EDIT|SVSI_DESELECTOTHERS|SVSI_ENSUREVISIBLE|SVSI_FOCUSED);v->v->Release(v);
                }
            }
            if(parent)parent->v->Release(parent);if(absolute)CoTaskMemFree(absolute);
            set_status(slot,L"Neuer Ordner erstellt.");return;
        }
        DWORD e=GetLastError();if(e!=183&&e!=80){set_status(slot,L"Neuer Ordner konnte nicht erstellt werden.");return;}
    }
    set_status(slot,L"Kein freier Ordnername verfügbar.");
}
static void new_folder_pane(int slot){
    if(!visible(slot)||closing||tabs[slot].busy||navigation_depth)return;
    navigation_depth++;create_folder_in_pane(slot);navigation_depth--;
}
static void new_folder(void){new_folder_pane(active);}
static void new_folder_button_click(int slot){
    if(!visible(slot)||closing||tabs[slot].busy)return;
    /* Never create in a stale directory while a different address is typed. */
    if(uncommitted_address(slot)){set_status(slot,L"Bitte zuerst den eingegebenen Ordner öffnen.");return;}
    cancel_timer(slot);new_folder_pane(slot);
}
static void open_control(LPCWSTR args){if((UINT_PTR)ShellExecuteW(mainwin,L"open",L"control.exe",args,NULL,SW_SHOW)<=32)set_status(active,L"Systemsteuerung konnte nicht geöffnet werden.");}
static void help(void){MessageBoxW(mainwin,UI(L"Explorer2 – Bedienung\r\n\r\nNeu... oder Strg+T: Neuer Doppel-Tab\r\nDer Navigationsbaum folgt dem zuletzt aktiven Ordnerbereich.\r\nTrennleisten ziehen: Breite ändern; Doppelklick: Standardbreite.\r\nTabs mit der Maus verschieben.\r\nTab / Umschalt+Tab: Bedienelemente wechseln\r\nF6 / Umschalt+F6: Ordnerbereiche wechseln\r\nRechtsklick auf Tab / Strg+W: Schließen\r\nStrg+Tab: Tab wechseln\r\nStrg+L: Adressfeld auswählen\r\nRücktaste (Backspace) oder Alt+Links: Zurück\r\nAlt+Rechts: Vorwärts\r\nAlt+Oben: Übergeordneter Ordner\r\nExtras: Fenster unter Cursor scrollen\r\nF5: aktuellen Bereich aktualisieren\r\nAnsicht ändern: Symbol anklicken zum Wechseln; Pfeil für alle Ansichten.\r\nNeuer Ordner: Ordner im jeweiligen Bereich erstellen\r\n\r\nGültige Ordnerpfade werden beim Eingeben automatisch geöffnet. In Eingabefeldern löscht die Rücktaste weiterhin Zeichen.",L"Explorer2 – Controls\r\n\r\nNew... or Ctrl+T: New dual-pane tab\r\nThe navigation tree follows the last active file pane.\r\nDrag dividers to resize; double-click for default widths.\r\nDrag tabs to reorder them.\r\nTab / Shift+Tab: Switch controls\r\nF6 / Shift+F6: Switch file panes\r\nRight-click a tab / Ctrl+W: Close\r\nCtrl+Tab: Switch tabs\r\nCtrl+L: Select address field\r\nBackspace or Alt+Left: Back\r\nAlt+Right: Forward\r\nAlt+Up: Parent folder\r\nTools: Scroll window under cursor\r\nF5: Refresh current pane\r\nChange view: Click the icon to cycle; click the arrow for all views.\r\nNew folder: Create a folder in the corresponding pane\r\n\r\nValid folder paths are opened automatically while typing. Backspace still deletes characters in input fields."),ui_text(L"Hilfe zu Explorer2"),0x40);}
#include "search_help.inc"
#include "menu_impl.inc"
#include "view_popup.inc"
#include "details_status.inc"
#include "navigation_buttons.inc"
#include "tree_context.inc"
#include "language_ui.inc"
static void command(UINT id){
    if(id==ID_LANGUAGE_DE||id==ID_LANGUAGE_EN){change_language(id==ID_LANGUAGE_EN);return;}
    if(id==28690||id==ID_RENAME){
        BOOL from_menu=id==28690&&menu_slot>=0;
        rename_selection(from_menu?menu_focus:GetFocus(),from_menu?menu_slot:active);
        return;
    }
    if(tree_item_command(id))return;
    if(archive_menu_action(active,id))return;
    if(id==ID_OPEN){shell_verb(SVGIO_SELECTION,"open");return;}
    if(original_menu_command(id))return;
    HWND focus=GetFocus();
    switch(id){
    case ID_BACK:navigate(SBSP_NAVIGATEBACK);break;
    case ID_FORWARD:navigate(SBSP_NAVIGATEFORWARD);break;
    case ID_UP:navigate(SBSP_PARENT);break;
    case ID_NEW_TAB:new_tab();break;
    case ID_NEW_DUAL:new_tab();break;
    case ID_CLOSE_TAB:close_tab();break;
    case ID_NEW_FOLDER:new_folder();break;
    case ID_OPEN:shell_verb(SVGIO_SELECTION,"open");break;
    case ID_PROPERTIES:shell_verb(SVGIO_SELECTION,"properties");break;
    case ID_DELETE:if(is_edit(focus))SendMessageW(focus,WM_CLEAR,0,0);else shell_verb(SVGIO_SELECTION,"delete");break;
    case ID_CUT:if(is_edit(focus))SendMessageW(focus,WM_CUT,0,0);else shell_verb(SVGIO_SELECTION,"cut");break;
    case ID_COPY:if(is_edit(focus))SendMessageW(focus,WM_COPY,0,0);else shell_verb(SVGIO_SELECTION,"copy");break;
    case ID_PASTE:if(is_edit(focus))SendMessageW(focus,WM_PASTE,0,0);else shell_verb(SVGIO_BACKGROUND,"paste");break;
    case ID_SELECT_ALL:select_all();break;
    case ID_REFRESH:refresh_view();break;
    case ID_SCROLL_CURSOR:
        if(!save_scroll_preference(!scroll_under_cursor))MessageBoxW(mainwin,ui_text(L"Die Einstellung konnte nicht gespeichert werden. Sie gilt nur bis zum Beenden."),app_title,MB_OK|MB_ICONWARNING);
        menu_state(ID_SCROLL_CURSOR,1,scroll_under_cursor);break;
    case ID_SHOW_TABBAR:{
        HWND old_focus=GetFocus();BOOL tab_focus=old_focus==tabbar||(old_focus&&IsChild(tabbar,old_focus));
        close_view_popup();stop_split_drag();
        BOOL saved=save_tabbar_preference(!tabbar_visible);
        ShowWindow(tabbar,tabbar_visible?SW_SHOW:SW_HIDE);
        layout();menu_state(ID_SHOW_TABBAR,1,tabbar_visible);DrawMenuBar(mainwin);
        if(!tabbar_visible&&tab_focus)focus_tab_or_pane();
        if(!saved)MessageBoxW(mainwin,ui_text(L"Die Einstellung konnte nicht gespeichert werden. Sie gilt nur bis zum Beenden."),app_title,MB_OK|MB_ICONWARNING);
        break;}
    case ID_FOLDER_OPTIONS:open_control(L"/name Microsoft.FolderOptions");break;
    case ID_MAP_DRIVE:WNetConnectionDialog(mainwin,1);break;
    case ID_DISCONNECT_DRIVE:WNetDisconnectDialog(mainwin,1);break;
    case ID_HELP:help();break;
    case ID_AQS_HELP:show_search_help();break;
    case ID_ABOUT:MessageBoxW(mainwin,ui_text(L"Explorer2\r\nNativer Datei-Explorer mit Tabs\r\nFür Windows 7 SP1 (64-Bit)"),ui_text(L"Info zu Explorer2"),0x40);break;
    case ID_EXIT:SendMessageW(mainwin,WM_CLOSE,0,0);break;
    default:if(id>ID_VIEW_FIRST&&id<=ID_VIEW_FIRST+8)view_mode(id-ID_VIEW_FIRST);break;
    }
}
#include "splitter_input.inc"
static void focus_file_pane(int slot);
static LRESULT WINAPI host_proc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_NOTIFY&&archive_list_notify(h,(NMHDR*)l))return 0;
    return DefWindowProcW(h,m,w,l);
}
static RECT last_bounds;
static BOOL bounds_valid;
static void capture_bounds(HWND h){
    RECT r;
    if(!(GetWindowLongW(h,-16)&0x21000000u)&&GetWindowRect(h,&r)&&r.right>r.left&&r.bottom>r.top){last_bounds=r;bounds_valid=1;}
}
static void restore_bounds(int *x,int *y,int *w,int *h){
    RECT r;DWORD size=sizeof(r);
    if(RegGetValueW(FAVORITE_HKCU,scroll_settings_key,L"WindowBounds",8u,NULL,&r,&size)==0&&size==sizeof(r)&&r.left>=-100000&&r.top>=-100000&&r.right<=100000&&r.bottom<=100000&&r.right>r.left&&r.bottom>r.top&&MonitorFromRect(&r,0)){
        *x=r.left;*y=r.top;*w=r.right-r.left;*h=r.bottom-r.top;
    }
}
static LRESULT WINAPI main_proc(HWND h,UINT m,WPARAM w,LPARAM l){
    switch(m){
    case WM_ACTIVATE:{
        /* Return to the tree or file list after a Shell dialog or viewer.
           A click on a different control takes precedence. */
        static HWND file_focus;
        if((w&0xffffu)==0){ /* WA_INACTIVE */
            HWND f=GetFocus();
            file_focus=valid(active)&&f&&(f==tree_host||IsChild(tabs[active].host,f))&&!is_edit(f)?f:NULL;
            break;
        }
        HWND f=file_focus;file_focus=NULL;
        if(w!=1u||!f||closing||mutating)break; /* Only WA_ACTIVE, not minimized. */
        LRESULT result=DefWindowProcW(h,m,w,l);
        if(GetFocus()==h&&IsWindowEnabled(h)){
            if(f==tree_host&&IsWindowVisible(f)&&IsWindowEnabled(f)){SetFocus(f);return result;}
            HWND view=pane_view_window(active);
            if(view&&f==view)focus_file_pane(active);
            else if(view&&IsChild(view,f)&&IsWindowVisible(f)&&IsWindowEnabled(f))SetFocus(f);
        }
        return result;}
    case WM_SETCURSOR:{
        /* Default child controls consult their parent before setting the
           cursor. The queue filter handles controls with custom cursors. */
        if(splitter_set_cursor((HWND)w))return 1;
        break;}
    case WM_CREATE:{
        mainwin=h;if(!install_menu(h))return -1;
        tabbar=ctrl(0,L"SysTabControl32",L"",WS_TABSTOP|TCS_SINGLELINE,ID_TABS);
        statusbar=ctrl(0,details_status_class,ready,0,107);
        tooltip=CreateWindowExW(WS_EX_TOPMOST,L"tooltips_class32",NULL,WS_POPUP|3,0,0,0,0,h,NULL,instance,NULL);
        if(!tabbar||!statusbar||!SetWindowSubclass(tabbar,tab_proc,1,0))return -1;
        if(!tabbar_visible)ShowWindow(tabbar,SW_HIDE);
        TCITEMW plus={0};plus.mask=TCIF_TEXT;plus.pszText=(LPWSTR)ui_text(L"Neu...");
        if(SendMessageW(tabbar,TCM_INSERTITEMW,0,(LPARAM)&plus)==-1)return -1;
        splitter=CreateWindowExW(0,splitter_class,L"",WS_CHILD|WS_CLIPSIBLINGS,0,0,1,1,h,NULL,instance,NULL);
        tree_splitter=CreateWindowExW(0,splitter_class,L"",WS_CHILD|WS_CLIPSIBLINGS,0,0,1,1,h,NULL,instance,NULL);
        if(!tree_splitter||!splitter)return -1;
        add_tip(splitter,tip_splitter);add_tip(tree_splitter,tip_tree_splitter);
        SendMessageW(tabbar,TCM_SETCURSEL,(WPARAM)-1,0);
        layout();status_message(ready);return 0;
    }
    case WM_GETMINMAXINFO:{MINMAXINFO *p=(MINMAXINFO*)l;p->ptMinTrackSize.x=740;p->ptMinTrackSize.y=360;return 0;}
    case 3: capture_bounds(h);return 0; /* WM_MOVE */
    case WM_SIZE:if(w==0)capture_bounds(h);close_view_popup();if(w!=1)layout();return 0;
    case WM_ENTERMENULOOP:menu_loop=1;return 0;
    case WM_EXITMENULOOP:menu_loop=0;request_tree_sync();return 0;
    case WM_INITMENU:if((HMENU)w==menu_root)prepare_menu();break;
    case WM_INITMENUPOPUP:case WM_UNINITMENUPOPUP:case WM_MENUCHAR:case WM_MEASUREITEM:case WM_DRAWITEM:{if(m==WM_MEASUREITEM&&history_measure(l))return 1;if(m==WM_DRAWITEM&&(history_draw(l)||draw_navigation_button(w,l)))return 1;LRESULT result=0;if(forward_tree_menu_message(m,w,l,&result)||forward_menu_message(m,w,l,&result))return result;break;}
    case WM_HSCROLL:if(tree_top_scroll&&(HWND)l==tree_top_scroll){top_tree_scroll(w);return 0;}break;
    case WM_MOUSEMOVE:if(favorite_drag_source){update_favorite_drag(0);return 0;}break;
    case WM_LBUTTONUP:if(favorite_drag_source){finish_favorite_drag();return 0;}break;
    case WM_CAPTURECHANGED:if(favorite_drag_source)cancel_favorite_drag();break;
    case WM_CANCELMODE:if(favorite_drag_source)cancel_favorite_drag();break;
    case WM_TIMER:
        if(w==TIMER_UI_SYNC){update_details_selection();if(tree_viewport_hold&&tree_host){FavoriteViewport viewport=capture_favorite_viewport();async_poll();if(tree_viewport_hold)restore_favorite_viewport(viewport);}else async_poll();archive_progress_tick();poll_view_wheel();poll_folder_views();poll_computer_tree();sync_tree_scroll();update_item_counts();return 0;}
        if(w==TIMER_FAVORITE_DRAG){if(favorite_drag_source)update_favorite_drag(1);return 0;}
        if(w>=TIMER_SEARCH&&w<TIMER_SEARCH+MAX_PANES){int slot=(int)(w-TIMER_SEARCH);if(visible(slot)&&tabs[slot].search_timer&&!menu_loop&&!menu_preparing&&!menu_command_running)search_execute(slot);return 0;}
        if(w>=TIMER_ADDRESS&&w<TIMER_ADDRESS+MAX_PANES){int slot=(int)(w-TIMER_ADDRESS);if(!menu_loop&&!menu_preparing&&!menu_command_running&&valid(slot)&&tabs[slot].timer_pending)go_address(slot,0);return 0;}break;
    case ARC_WM_APP_DRAG:{int slot=(int)w;if(visible(slot)&&archive_window(slot)==(HWND)l&&!archive_ole_drag)archive_prepare_out(slot,NULL,1);return 0;}
    case ARC_WM_APP_OPEN:{int slot=(int)w;if(visible(slot)&&archive_window(slot)==(HWND)l)archive_open_row(slot,-1);return 0;}
    case ARC_WM_APP_CONTEXT:{int slot=(int)w;if(visible(slot)&&archive_window(slot)==(HWND)l)archive_context(slot);return 0;}
    case WM_APP_ADDRESS_HISTORY:{int slot=(int)w;if(visible(slot)&&tabs[slot].address_box==(HWND)l){cancel_timer(slot);go_address(slot,1);}return 0;}
    case WM_APP_SEARCH:{int slot=(int)w;if(visible(slot)&&tabs[slot].search_box==(HWND)l)search_execute(slot);return 0;}
    case WM_APP_ADDRESS:{int slot=(int)w;if(visible(slot)&&tabs[slot].address==(HWND)l&&GetFocus()==tabs[slot].address)go_address(slot,1);return 0;}
    case WM_APP_NEW_TAB:if(!mutating&&!closing&&!menu_preparing&&!menu_command_running)add_tab();return 0;
    case WM_APP_VIEW_POPUP:{int slot=(int)w;if(visible(slot)&&tabs[slot].view_button==(HWND)l&&!mutating&&!closing&&!navigation_depth&&!menu_preparing&&!menu_command_running){activate_pane(slot);show_view_popup(slot);}return 0;}
    case WM_APP_TREE_SYNC:sync_tree_now();return 0;
    case WM_APP_TREE_NAV:run_tree_navigation();return 0;
    case WM_APP_TREE_CONTEXT:run_tree_context();return 0;
    case WM_APP_TREE_RENAME:finish_tree_rename();return 0;
    case WM_APP_FAVORITES_REFRESH:favorite_refresh();return 0;
    case WM_NOTIFY:{
        NMHDR *hdr=(NMHDR*)l;
        if(hdr&&hdr->code==BCN_DROPDOWN&&hdr->idFrom>=ID_PANE_BASE&&hdr->idFrom<ID_PANE_BASE+MAX_PANES*ID_PANE_STRIDE){
            int slot=(int)(hdr->idFrom-ID_PANE_BASE)/ID_PANE_STRIDE;
            if(visible(slot)&&hdr->hwndFrom==tabs[slot].view_button&&!mutating&&!closing&&!navigation_depth&&!menu_preparing&&!menu_command_running){PostMessageW(mainwin,WM_APP_VIEW_POPUP,slot,(LPARAM)hdr->hwndFrom);return 0;}
        }
        if(hdr&&hdr->hwndFrom==tree_host)return tree_notify(hdr);
        if(hdr&&hdr->hwndFrom==tabbar&&hdr->code==TCN_SELCHANGE&&!mutating){
            int pos=(int)SendMessageW(tabbar,TCM_GETCURSEL,0,0);
            if(navigation_depth){SendMessageW(tabbar,TCM_SETCURSEL,(WPARAM)position(active),0);return 0;}
            if(pos>=0&&pos<count)switch_tab(pos);
            else if(pos==count){SendMessageW(tabbar,TCM_SETCURSEL,(WPARAM)position(active),0);PostMessageW(mainwin,WM_APP_NEW_TAB,0,0);}
            return 0;
        }
        break;
    }
    case WM_COMMAND:{
        UINT id=(UINT)(w&0xffff),code=(UINT)((w>>16)&0xffff);
        if(id>=ID_PANE_BASE&&id<ID_PANE_BASE+MAX_PANES*ID_PANE_STRIDE){
            int slot=(id-ID_PANE_BASE)/ID_PANE_STRIDE,kind=(id-ID_PANE_BASE)%ID_PANE_STRIDE;
            if(!valid(slot))return 0;
            if(kind==3||kind==6){
                if(!visible(slot)||mutating||closing)return 0;
                combo_command(slot,kind==6,code);
            }else if(code==0&&visible(slot)&&!mutating&&!closing&&!navigation_depth&&!menu_preparing&&!menu_command_running){
                activate_pane(slot);
                if(kind==4)new_folder_button_click(slot);
                else if(kind==5)cycle_view_button(slot);
                else navigate_pane(slot,kind==0?SBSP_NAVIGATEBACK:kind==1?SBSP_NAVIGATEFORWARD:SBSP_PARENT);
            }
            return 0;
        }
        if(code==0&&!mutating&&!menu_preparing&&!menu_command_running){sync_pane(GetFocus());command(id);return 0;}break;
    }
    case WM_CLOSE:if(archive_updates_pending()||archive_ole_drag){set_status(active,L"Bitte laufenden Archivvorgang abschließen.");return 0;}if(!mutating&&!navigation_depth&&!menu_preparing&&!menu_command_running){capture_bounds(h);if(bounds_valid)RegSetKeyValueW(FAVORITE_HKCU,scroll_settings_key,L"WindowBounds",3u,&last_bounds,sizeof(last_bounds));cleanup();DestroyWindow(h);}return 0;
    case WM_DESTROY:cleanup();PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(h,m,w,l);
}
static HWND pane_view_window(int slot){
    if(!visible(slot)||!tabs[slot].browser)return NULL;
    if(archive_is_active(slot))return archive_window(slot);
    ShellView *v=NULL;HWND hwnd=NULL;
    if(!FAILED(tabs[slot].browser->v->GetCurrentView(tabs[slot].browser,&IID_IShellView,(void**)&v))&&v){v->v->GetWindow(v,&hwnd);v->v->Release(v);}
    return hwnd&&IsWindowVisible(hwnd)?hwnd:NULL;
}
static void focus_file_pane(int slot){
    HWND view=pane_view_window(slot);if(!view)return;
    activate_pane(slot);if(archive_is_active(slot)){SetFocus(view);return;}ShellView *v=NULL;
    if(!FAILED(tabs[slot].browser->v->GetCurrentView(tabs[slot].browser,&IID_IShellView,(void**)&v))&&v){
        v->v->UIActivate(v,2); /* SVUIA_ACTIVATE_FOCUS */
        v->v->Release(v);
    }
    if(!GetFocus()||(GetFocus()!=view&&!IsChild(view,GetFocus())))SetFocus(view);
}
static BOOL focus_next_control(BOOL reverse){
    HWND list[19];int pane[19];int n=0;
    if(tabbar_visible&&IsWindowVisible(tabbar)&&IsWindowEnabled(tabbar)){list[n]=tabbar;pane[n++]=-1;}
    if(valid(active)&&IsWindowVisible(tree_host)){
        if(tree_top_scroll&&IsWindowVisible(tree_top_scroll)&&IsWindowEnabled(tree_top_scroll)){list[n]=tree_top_scroll;pane[n++]=-1;}
        list[n]=tree_host;pane[n++]=-1;
    }
    if(valid(active))for(int slot=root_of(active);slot<=root_of(active)+1;slot++){
        Pane *t=&tabs[slot];HWND controls[]={t->back,t->forward,t->up,t->new_folder_button,t->view_button,t->address_box,t->search_box,pane_view_window(slot)};
        for(int i=0;i<8;i++)if(controls[i]&&IsWindowVisible(controls[i])&&IsWindowEnabled(controls[i])){list[n]=controls[i];pane[n++]=i==7?slot:-1;}
    }
    HWND f=GetFocus();int at=-1;
    for(int i=0;i<n;i++)if(f==list[i]||(f&&IsChild(list[i],f))){at=i;break;}
    if(n==0)return 0;
    int next=focus_next_index(n,at,reverse);
    if(pane[next]>=0)focus_file_pane(pane[next]);else {SetFocus(list[next]);sync_pane(list[next]);}
    return 1;
}
static BOOL handle_keys(MSG *msg){
    if(msg->message!=WM_KEYDOWN&&msg->message!=WM_SYSKEYDOWN)return 0;
    if(favorite_drag_source){if(msg->wParam==VK_ESCAPE)cancel_favorite_drag();return 1;}
    HWND f=GetFocus();if(!f||(f!=mainwin&&!IsChild(mainwin,f)))return 0;
    sync_pane(f);if(mutating||menu_preparing||menu_command_running||menu_loop)return 0;
    BOOL ctrlkey=GetKeyState(VK_CONTROL)<0,altkey=GetKeyState(VK_MENU)<0,shift=GetKeyState(VK_SHIFT)<0;
    if(!altkey&&!ctrlkey&&!shift&&msg->wParam==VK_F2&&f==tree_host){
        rename_selection(f,active);return 1;
    }
    if(f==tree_host&&!ctrlkey){
        if(!altkey&&msg->wParam==0x2eu)return tree_item_command(ID_DELETE);
        if(altkey&&msg->wParam==VK_RETURN)return tree_item_command(ID_PROPERTIES);
    }
    if(ctrlkey&&!altkey){
        if(!shift&&msg->wParam=='V'&&valid(active)&&!archive_is_active(active)&&!is_edit(f)){
            Pane *t=&tabs[active];
            /* After going up, the child may be selected or the navigation button may still have focus. */
            if(f==t->host||IsChild(t->host,f)||f==t->up||f==t->back||f==t->forward){
                if(!t->pending_nav&&!t->busy)shell_verb(SVGIO_BACKGROUND,"paste");
                return 1;
            }
        }
        if(!shift&&!is_edit(f)&&!archive_is_active(active)&&(msg->wParam=='Z'||msg->wParam=='Y'))return invoke_history(msg->wParam=='Y');
        if(msg->wParam==VK_TAB&&count){int p=position(active);switch_tab((p+count+(shift?-1:1))%count);return 1;}
        if(msg->wParam=='T'){add_tab();return 1;}
        if(msg->wParam=='W'){close_tab();return 1;}
        if(msg->wParam=='F'&&valid(active)){HWND a=tabs[active].search;SetFocus(a);SendMessageW(a,EM_SETSEL,0,-1);return 1;}
        if(msg->wParam=='L'&&valid(active)){HWND a=tabs[active].address;SetFocus(a);SendMessageW(a,EM_SETSEL,0,-1);return 1;}
    }
    if(valid(active)&&(f==tabs[active].address||f==tabs[active].search||f==tabs[active].address_box||f==tabs[active].search_box)){
        HWND combo=(f==tabs[active].search||f==tabs[active].search_box)?tabs[active].search_box:tabs[active].address_box;
        if(SendMessageW(combo,CB_GETDROPPEDSTATE,0,0))return 0;
        if(!ctrlkey&&altkey&&msg->wParam==0x28u){SendMessageW(combo,CB_SHOWDROPDOWN,1,0);return 1;}
        if(f==tabs[active].search||f==tabs[active].search_box){
            if(msg->wParam==VK_RETURN){search_lock_address(active);PostMessageW(mainwin,WM_APP_SEARCH,active,(LPARAM)combo);return 1;}
            if(msg->wParam==VK_ESCAPE){search_leave(active);return 1;}
        }
    }
    if(!altkey&&!ctrlkey&&msg->wParam==VK_TAB)return focus_next_control(shift);
    if(!altkey&&!ctrlkey&&msg->wParam==VK_F6){if(valid(active))focus_file_pane(other_file_pane(active));return 1;}
    if(altkey&&msg->wParam==VK_LEFT){navigate(SBSP_NAVIGATEBACK);return 1;}
    if(altkey&&msg->wParam==VK_RIGHT){navigate(SBSP_NAVIGATEFORWARD);return 1;}
    if(altkey&&msg->wParam==VK_UP){navigate(SBSP_PARENT);return 1;}
    if(!altkey&&!ctrlkey&&msg->wParam==VK_BACK&&!is_edit(f)){navigate(SBSP_NAVIGATEBACK);return 1;}
    if(msg->wParam==VK_F5){refresh_view();return 1;}
    if(msg->wParam==0x72u&&valid(active)){SetFocus(tabs[active].search);SendMessageW(tabs[active].search,EM_SETSEL,0,-1);return 1;}
    if(msg->wParam==VK_F1){help();return 1;}
    if(valid(active)&&(f==tabs[active].address||f==tabs[active].address_box)){
        if(msg->wParam==VK_RETURN){PostMessageW(mainwin,WM_APP_ADDRESS_HISTORY,active,(LPARAM)tabs[active].address_box);return 1;}
        if(msg->wParam==VK_ESCAPE){cancel_timer(active);cancel_pending_for_edit(active);tabs[active].editing=0;tabs[active].search_address_locked=0;refresh_address(active,1);return 1;}
        return 0;
    }
    if(archive_key(active,f,msg))return 1;
    if(valid(active)&&!archive_is_active(active)&&tabs[active].browser&&(f==tabs[active].host||IsChild(tabs[active].host,f))){
        ShellView *v=current_view();if(v){HWND viewwnd=NULL;HRESULT hr=E_FAIL;
            if(!FAILED(v->v->GetWindow(v,&viewwnd))&&viewwnd&&(f==viewwnd||IsChild(viewwnd,f)))hr=v->v->TranslateAccelerator(v,msg);
            v->v->Release(v);if(hr==S_OK)return 1;
        }
    }
    return 0;
}
#include "hover_wheel.inc"
#include "view_wheel.inc"
static int run(void){
    detect_windows_version();
    load_language_preference();
    HRESULT hr=OleInitialize(NULL);if(FAILED(hr)){report_hr(L"OLE konnte nicht initialisiert werden.",hr);return 1;}
    load_scroll_preference();load_tabbar_preference();recent_init();
    instance=GetModuleHandleW(NULL);INITCOMMONCONTROLSEX icc={sizeof(icc),0xff};
    if(!InitCommonControlsEx(&icc)){report_hr(L"Tab-Steuerelemente konnten nicht initialisiert werden.",E_FAIL);OleUninitialize();return 1;}
    WNDCLASSEXW wc={0};wc.cbSize=sizeof(wc);wc.hInstance=instance;
    wc.hCursor=LoadCursorW(NULL,(LPCWSTR)(UINT_PTR)32512);wc.hIcon=LoadIconW(instance,(LPCWSTR)(UINT_PTR)1);
    if(!wc.hIcon)wc.hIcon=LoadIconW(NULL,(LPCWSTR)(UINT_PTR)32512);
    /* LR_SHARED; IMAGE_ICON; use the actual system small-icon dimensions. */
    wc.hIconSm=(HICON)LoadImageW(instance,(LPCWSTR)(UINT_PTR)1,1,GetSystemMetrics(49),GetSystemMetrics(50),0x8000);
    if(!wc.hIconSm)wc.hIconSm=wc.hIcon;
    wc.hbrBackground=(HBRUSH)(UINT_PTR)16;wc.lpfnWndProc=host_proc;wc.lpszClassName=host_class;
    if(!RegisterClassExW(&wc)){report_hr(L"Explorer-Fensterklasse konnte nicht registriert werden.",E_FAIL);OleUninitialize();return 1;}
    wc.lpfnWndProc=main_proc;wc.lpszClassName=main_class;
    if(!RegisterClassExW(&wc)){report_hr(L"Hauptfensterklasse konnte nicht registriert werden.",E_FAIL);OleUninitialize();return 1;}
    /* Dedicated child window with a horizontal-resize cursor and a
       system-color divider; CS_DBLCLKS enables resetting on double click. */
    wc.style=8;wc.lpfnWndProc=splitter_proc;wc.lpszClassName=splitter_class;
    split_resize_cursor=LoadCursorW(NULL,(LPCWSTR)(UINT_PTR)32644); /* IDC_SIZEWE */
    wc.hCursor=split_resize_cursor;
    wc.hbrBackground=(HBRUSH)(UINT_PTR)17; /* COLOR_3DSHADOW + 1: single-pixel divider */
    wc.hIcon=NULL;wc.hIconSm=NULL;
    if(!RegisterClassExW(&wc)){report_hr(L"Trennleiste konnte nicht registriert werden.",E_FAIL);OleUninitialize();return 1;}
    wc.style=0;wc.lpfnWndProc=details_status_proc;wc.lpszClassName=details_status_class;
    wc.hCursor=LoadCursorW(NULL,(LPCWSTR)(UINT_PTR)32512);wc.hbrBackground=NULL;
    if(!RegisterClassExW(&wc)){report_hr(L"Detailbereich konnte nicht registriert werden.",E_FAIL);OleUninitialize();return 1;}
    details_status_init();
    if(!register_view_popup()){details_status_release();report_hr(L"Ansichtsauswahl konnte nicht registriert werden.",E_FAIL);OleUninitialize();return 1;}
    int x=CW_USEDEFAULT,y=CW_USEDEFAULT,width=1000,height=700;
    restore_bounds(&x,&y,&width,&height);
    HWND h=CreateWindowExW(0,main_class,app_title,WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,x,y,width,height,NULL,NULL,instance,NULL);
    if(!h){mainwin=NULL;report_hr(L"Hauptfenster konnte nicht erstellt werden.",E_FAIL);OleUninitialize();return 1;}
    load_address_icons();history_icons_load();
    /* One initial dual tab, both views at the virtual Computer folder. */
    hr=init_shared_tree();if(FAILED(hr)){report_hr(L"Navigationsbaum konnte nicht erstellt werden.",hr);cleanup();DestroyWindow(h);OleUninitialize();return 1;}
    if(!add_tab()){cleanup();DestroyWindow(h);OleUninitialize();return 1;}
    layout();ShowWindow(h,SW_SHOW);UpdateWindow(h);focus_tab_or_pane();request_tree_sync();
    sync_tree_scroll();update_item_counts();SetTimer(h,TIMER_UI_SYNC,100,NULL);
    MSG msg;BOOL result;
    while((result=GetMessageW(&msg,NULL,0,0))>0){
        if(pending_type_edit.valid&&IsWindowEnabled(mainwin)&&
           ((msg.hwnd==mainwin&&msg.message==WM_TIMER&&msg.wParam==TIMER_UI_SYNC)||
            msg.message==WM_LBUTTONDOWN||msg.message==WM_RBUTTONDOWN||msg.message==WM_KEYDOWN||
            msg.message==WM_SYSKEYDOWN||msg.message==HOVER_WM_MOUSEWHEEL||msg.message==WM_CLOSE))
            finish_pending_type_edit();
        if(handle_view_wheel(&msg))continue;
        retarget_hover_wheel(&msg);
        if(route_splitter_mouse(&msg))continue;
        if(msg.message==WM_LBUTTONDOWN||msg.message==WM_RBUTTONDOWN||msg.message==WM_LBUTTONDBLCLK||msg.message==WM_RBUTTONDBLCLK)sync_pane(msg.hwnd);
        if(view_popup_key(&msg))continue;
        if(msg.message==WM_RBUTTONUP){int slot=pane_for_window(msg.hwnd);
            if(archive_is_active(slot)&&msg.hwnd==(HWND)SendMessageW(tabs[slot].archive->list,ARC_LVM_GETHEADER,0,0)){
                archive_type_menu(slot,msg.pt);continue;
            }}
        /* Native header context menus can change visible columns synchronously
           or via a posted WM_COMMAND. Capture only those explicit interactions;
           never infer a preference from automatic navigation/refresh. */
        TypeEdit type_edit={0};
        if(msg.message==WM_RBUTTONDOWN||msg.message==WM_RBUTTONUP||msg.message==WM_CONTEXTMENU||msg.message==WM_COMMAND||
           (msg.message==WM_KEYUP&&msg.wParam==0x5du)||
           (msg.message==WM_KEYDOWN&&(msg.wParam==0x5du||(msg.wParam==0x79u&&GetKeyState(VK_SHIFT)<0)))){
            int slot=pane_for_window(msg.hwnd);
            if(valid(slot)&&(msg.hwnd==tabs[slot].host||IsChild(tabs[slot].host,msg.hwnd)))type_edit=begin_type_edit(&tabs[slot]);
        }
        if(!handle_keys(&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}
        end_type_edit(type_edit,1);
        if(!closing){sync_pane(GetFocus());if(msg.message==WM_KEYDOWN||msg.message==WM_COMMAND||msg.message==0x020au||msg.message==WM_RBUTTONUP)update_view_button(active);}
    }
    if(!closing){cleanup();DestroyWindow(h);}OleUninitialize();return result<0?1:(int)msg.wParam;
}
/* Freestanding implementation: LLVM may emit memory operations. */
void *memset(void *p,int v,unsigned long long n){volatile unsigned char *d=p;while(n--)*d++=(unsigned char)v;return p;}
void *memcpy(void *p,const void *s,unsigned long long n){volatile unsigned char *d=p;const volatile unsigned char *b=s;while(n--)*d++=*b++;return p;}
void WinMainCRTStartup(void){ExitProcess((UINT)run());}
