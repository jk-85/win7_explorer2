/* Exercise the exact v23 implementations with mock Windows APIs. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define DLL
#define WINAPI
#define S_OK 0
#define E_FAIL (-1)
#define FAILED(h) ((h)<0)
typedef uint16_t WCHAR;
typedef WCHAR *LPWSTR;
typedef const WCHAR *LPCWSTR;
typedef int BOOL,HRESULT;
typedef uint32_t DWORD,ULONG,UINT;
typedef uintptr_t UINT_PTR,WPARAM;
typedef intptr_t LPARAM,LRESULT;
typedef void *HANDLE,*HWND,*PIDL;
typedef struct {DWORD a;uint16_t b,c;uint8_t d[8];} GUID;
static int lstrlenW(LPCWSTR p){int n=0;while(*p++)n++;return n;}
static WCHAR lower(WCHAR w){return w>=L'A'&&w<=L'Z'?w+32:w;}
static int lstrcmpiW(LPCWSTR a,LPCWSTR b){while(*a&&lower(*a)==lower(*b)){a++;b++;}return (int)lower(*a)-(int)lower(*b);}
static LPWSTR lstrcpynW(LPWSTR d,LPCWSTR s,int cap){int i=0;while(i<cap-1&&s[i]){d[i]=s[i];i++;}d[i]=0;return d;}
static LPWSTR dupw(LPCWSTR s){int n=lstrlenW(s)+1;LPWSTR p=malloc((size_t)n*2);assert(p);return lstrcpynW(p,s,n);}
static void eq(LPCWSTR a,LPCWSTR b){assert(!lstrcmpiW(a,b));}
static int allocations;
static void *CoTaskMemAlloc(UINT_PTR n){void *p=calloc(1,n);assert(p);allocations++;return p;}
static void CoTaskMemFree(void *p){if(p){free(p);allocations--;}}
static LPWSTR taskstr(LPCWSTR s){LPWSTR p=CoTaskMemAlloc((lstrlenW(s)+1)*2);return lstrcpynW(p,s,lstrlenW(s)+1);}
typedef struct {uint16_t cb,id;} MockPIDL;
static PIDL pidl(int id){MockPIDL *p=CoTaskMemAlloc(sizeof(*p));p->cb=id?4:0;p->id=id;return p;}
static int pid(PIDL p){return p?((MockPIDL*)p)->id:-1;}
static PIDL ILClone(PIDL p){return p?pidl(pid(p)):NULL;}
static BOOL ILIsEqual(PIDL a,PIDL b){return a&&b&&pid(a)==pid(b);}
static PIDL ILCombine(PIDL a,PIDL b){assert(a&&b);return pidl(pid(a)*100+pid(b));}
#include "known_folder_names.h"
#define KNOWN_ALTERNATES 8
#include "win10_policy.h"
#define SIGDN_FILESYSPATH_NAV 0x80058000u
#define SIGDN_DESKTOPABSOLUTEPARSING 0x80028000u
#define SFGAO_FOLDER 0x20000000u
static const GUID FOLDERID_Desktop={1,0,0,{0}},FOLDERID_Downloads={2,0,0,{0}};
typedef struct {PIDL approved_pidl,approved_alternates[KNOWN_ALTERNATES],location;} Pane;
typedef struct {PIDL target,alternates[KNOWN_ALTERNATES];} NavRequest;
static int fail_path,fail_parse,fail_no_alias,fail_default;
static LPCWSTR known_path(const GUID *id){return id==&FOLDERID_Desktop?L"D:\\Redirected Desktop":L"E:\\My Downloads";}
static HRESULT SHGetKnownFolderPath(const GUID *id,DWORD flags,HANDLE token,LPWSTR *out){assert(flags==0x4000u&&!token);*out=fail_path?NULL:taskstr(known_path(id));return fail_path?E_FAIL:S_OK;}
static HRESULT SHParseDisplayName(LPCWSTR path,void *bind,PIDL *out,DWORD mask,DWORD *attrs){
    assert(!bind);*out=NULL;if(attrs)*attrs=0;if(fail_parse)return E_FAIL;
    int id=!lstrcmpiW(path,known_path(&FOLDERID_Desktop))?10:!lstrcmpiW(path,known_path(&FOLDERID_Downloads))?20:!lstrcmpiW(path,L"shell:Desktop")?12:!lstrcmpiW(path,L"shell:Downloads")?22:-1;
    if(id<0){if(!lstrcmpiW(path,win10_known_this_pc(KNOWN_DESKTOP)))id=13;else if(!lstrcmpiW(path,win10_known_this_pc(KNOWN_DOWNLOADS)))id=24;else if(!lstrcmpiW(path,L"::{088E3905-0323-4B02-9826-5D99428E115F}"))id=25;}
    if(id<0)return E_FAIL;*out=pidl(id);if(attrs)*attrs=mask&SFGAO_FOLDER;return S_OK;
}
static HRESULT SHGetKnownFolderIDList(const GUID *id,DWORD flags,HANDLE token,PIDL *out){
    assert(!token&&(flags==0||flags==0x1000u));*out=NULL;if(flags?fail_no_alias:fail_default)return E_FAIL;
    *out=pidl(id==&FOLDERID_Desktop?(flags?11:0):(flags?21:23));return S_OK;
}
static HRESULT SHGetNameFromIDList(PIDL p,UINT kind,LPWSTR *out){
    int id=pid(p);*out=NULL;
    if(kind==SIGDN_FILESYSPATH_NAV){if(id==10||id==11||id==12)*out=taskstr(known_path(&FOLDERID_Desktop));else if(id>=20&&id<=23)*out=taskstr(known_path(&FOLDERID_Downloads));else if(id==99)*out=taskstr(L"C:\\Unrelated");}
    else if(kind==SIGDN_DESKTOPABSOLUTEPARSING){if(id==0)*out=taskstr(L"Desktop");else if(id==23)*out=taskstr(L"shell:Downloads");else if(id==13)*out=taskstr(win10_known_this_pc(KNOWN_DESKTOP));else if(id==24)*out=taskstr(win10_known_this_pc(KNOWN_DOWNLOADS));else if(id==25)*out=taskstr(L"::{088E3905-0323-4B02-9826-5D99428E115F}");else *out=taskstr(L"C:\\Other");}
    return *out?S_OK:E_FAIL;
}
#include "known_folder_navigation.inc"
static void test_known(void){
    assert(known_folder_name(L"dEsKtOp")==KNOWN_DESKTOP);assert(known_folder_name(L"shell:Downloads")==KNOWN_DOWNLOADS);
    assert(known_folder_name(L"shell:::{374de290-123f-4565-9164-39c4925e467b}")==KNOWN_DOWNLOADS);
    assert(!known_folder_name(L"C:\\Downloads")&&!known_folder_name(L"Documents")&&!known_folder_name(NULL));
    for(int k=1;k<=2;k++)for(int mask=0;mask<16;mask++){
        fail_path=mask&1;fail_parse=mask&2;fail_no_alias=mask&4;fail_default=mask&8;PIDL p=NULL;
        HRESULT hr=known_folder_target(k,&p);int expect=!(fail_path||fail_parse)?k*10:!fail_no_alias?k*10+1:!fail_default?(k==1?0:23):-1;
        assert(pid(p)==expect&&FAILED(hr)==(expect<0));CoTaskMemFree(p);
    }
    fail_path=fail_parse=fail_no_alias=fail_default=0;
    for(int id=0;id<=99;id++){
        NavRequest r={.target=pidl(id)};prepare_known_alternates(&r,0);Pane t={.approved_pidl=r.target};
        for(int i=0;i<KNOWN_ALTERNATES;i++)t.approved_alternates[i]=r.alternates[i];
        for(int d=0;d<=99;d++){PIDL p=pidl(d);BOOL same=approved_destination(&t,p);BOOL desktop=(id==0||(id>=10&&id<=12))&&(d==0||(d>=10&&d<=12));BOOL download=id>=20&&id<=23&&d>=20&&d<=23;assert(same==(id==d||desktop||download));CoTaskMemFree(p);}
        for(int i=0;i<KNOWN_ALTERNATES;i++)CoTaskMemFree(r.alternates[i]);CoTaskMemFree(r.target);
    }
    assert(!win10_client_version(6,1,7601,1)&&!win10_client_version(10,0,22000,1)&&!win10_client_version(10,0,17763,3));
    assert(win10_client_version(10,0,10240,1)&&win10_client_version(10,0,19045,1));
    assert(!win10_known_folder_alias(L"C:\\Downloads")&&!win10_known_folder_alias(L"Desktop"));
    for(int k=1;k<=2;k++)for(int mask=0;mask<16;mask++){
        fail_path=mask&1;fail_parse=mask&2;fail_no_alias=mask&4;fail_default=mask&8;PIDL p=NULL;
        HRESULT hr=win10_known_folder_target(k,&p);int expect=!fail_no_alias?k*10+1:!(fail_path||fail_parse)?k*10:!fail_default?(k==1?0:23):-1;
        assert(pid(p)==expect&&FAILED(hr)==(expect<0));CoTaskMemFree(p);
    }
    fail_path=fail_parse=fail_no_alias=fail_default=0;
    for(int id=0;id<=99;id++){
        NavRequest r={.target=pidl(id)};prepare_known_alternates(&r,1);Pane t={.approved_pidl=r.target};
        for(int i=0;i<KNOWN_ALTERNATES;i++)t.approved_alternates[i]=r.alternates[i];
        for(int d=0;d<=99;d++){PIDL p=pidl(d);BOOL same=approved_destination(&t,p);BOOL desktop=(id==0||(id>=10&&id<=13))&&(d==0||(d>=10&&d<=13));BOOL download=id>=20&&id<=25&&d>=20&&d<=25;assert(same==(id==d||desktop||download));CoTaskMemFree(p);}
        for(int i=0;i<KNOWN_ALTERNATES;i++)CoTaskMemFree(r.alternates[i]);CoTaskMemFree(r.target);
    }
    assert(allocations==0);puts("Win10 gate and additional exact This PC aliases passed.");
    assert(allocations==0);puts("Known folders: registered redirected paths, fallback failures, and 10000 exact/scoped alias approval combinations passed.");
}
/* Address subclass contract, including native font metrics and scrolling. */
#define WM_NCDESTROY 0x82u
#define WM_LBUTTONDOWN 0x201u
#define WM_LBUTTONUP 0x202u
#define WM_LBUTTONDBLCLK 0x203u
#define WM_CANCELMODE 0x1fu
#define EM_SETSEL 0xb1u
#define PATH_CAP 32768
typedef int32_t LONG;
static LPCWSTR address_text[2]={L"C:\\Users\\Sam\\Downloads",L"\\\\Server\\Share\\Folder Name\\file.txt"};
typedef LRESULT (*SUBCLASSPROC)(HWND,UINT,WPARAM,LPARAM,UINT_PTR,UINT_PTR);
static int selects,defaults,removed,at[2],selection_a[2],selection_b[2],glyph_start[2],glyph_width=8,metric_fail,dc_count,font_count;static UINT_PTR refdata[2];static HWND focus;
static int idx(HWND h){int i=(int)(UINT_PTR)h-1;assert(i>=0&&i<2);return i;}
static BOOL RemoveWindowSubclass(HWND h,SUBCLASSPROC proc,UINT_PTR id){assert(h&&proc&&id==1);removed++;refdata[idx(h)]=0;return 1;}
static BOOL SetWindowSubclass(HWND h,SUBCLASSPROC proc,UINT_PTR id,UINT_PTR ref){assert(h&&proc&&id==1);refdata[idx(h)]=ref;return 1;}
static LRESULT DefSubclassProc(HWND h,UINT m,WPARAM w,LPARAM l){int i=idx(h);(void)w;(void)l;defaults++;if(m==WM_LBUTTONDOWN||m==WM_LBUTTONDBLCLK){focus=h;selection_a[i]=selection_b[i]=at[i];}if(m==WM_LBUTTONUP)selection_a[i]=selection_b[i]=at[i];return 42;}
static int GetWindowTextW(HWND h,LPWSTR s,int n){lstrcpynW(s,address_text[idx(h)],n);return lstrlenW(s);}
static HWND GetFocus(void){return focus;}
static LRESULT SendMessageW(HWND h,UINT m,WPARAM w,LPARAM l){int i=idx(h);if(m==0xd7u){assert(w==0);return at[i];}if(m==0xd6u){assert((int)w>=0&&(int)w<lstrlenW(address_text[i]));return glyph_start[i]==-1?-1:(LRESULT)(uint16_t)glyph_start[i];}if(m==0x31u)return 10;assert(m==EM_SETSEL);selection_a[i]=(int)w;selection_b[i]=(int)l;selects++;return 0;}
#include "address_select.inc"
HANDLE GetDC(HWND h){assert(h);dc_count++;return (HANDLE)9;}
int ReleaseDC(HWND h,HANDLE dc){assert(h&&dc==(HANDLE)9&&dc_count>0);dc_count--;return 1;}
HANDLE SelectObject(HANDLE dc,HANDLE font){assert(dc==(HANDLE)9);if(font==(HANDLE)10){font_count++;return (HANDLE)11;}assert(font==(HANDLE)11&&font_count>0);font_count--;return (HANDLE)10;}
BOOL GetTextExtentPoint32W(HANDLE dc,LPCWSTR text,int n,AddressSize *size){assert(dc==(HANDLE)9&&text&&n>0&&n<=2);size->cx=glyph_width;size->cy=14;return !metric_fail;}
static void address_message(int pane,UINT m,int x){assert(address_select_proc((HWND)(UINT_PTR)(pane+1),m,0,(LPARAM)(uint16_t)x,1,refdata[pane])==42);assert(!dc_count&&!font_count);}
static void address_click(int pane,int x){address_message(pane,WM_LBUTTONDOWN,x);address_message(pane,WM_LBUTTONUP,x);}
static void address_double(int pane,int x){address_message(pane,WM_LBUTTONDBLCLK,x);address_message(pane,WM_LBUTTONUP,x);}
static void test_address(void){
    unsigned cases=0;glyph_start[0]=glyph_start[1]=160;
    for(int pane=0;pane<2;pane++)for(UINT m=0;m<1024;m++){int before=selects,d=defaults,r=removed;refdata[pane]=0;address_message(pane,m,20);assert(defaults==d+1);assert(selects-before==(m==WM_LBUTTONDOWN||m==WM_LBUTTONDBLCLK));assert(removed-r==(m==WM_NCDESTROY));cases++;}
    address_text[0]=L"C:\\Users\\Sam\\Downloads";address_text[1]=L"\\\\Server\\Share\\Folder Name\\file.txt";
    at[0]=5;at[1]=18;
    focus=NULL;address_click(0,200);assert(selection_a[0]==0&&selection_b[0]==-1);
    address_click(0,200);assert(selection_a[0]==lstrlenW(address_text[0])&&selection_b[0]==selection_a[0]);
    address_click(0,20);assert(selection_a[0]==0&&selection_b[0]==-1);
    address_message(0,WM_LBUTTONDBLCLK,20);assert(selection_a[0]==3&&selection_b[0]==8);
    address_click(1,20);assert(selection_a[1]==0&&selection_b[1]==-1&&refdata[0]);
    address_message(1,WM_LBUTTONDBLCLK,20);assert(selection_a[1]==15&&selection_b[1]==26);
    address_message(0,WM_LBUTTONUP,20);assert(selection_a[0]==3&&selection_b[0]==8&&!refdata[0]);
    address_message(1,WM_LBUTTONUP,20);assert(selection_a[1]==15&&selection_b[1]==26&&!refdata[1]);
    for(int pane=0;pane<2;pane++)for(int x=0;x<240;x++){
        focus=(HWND)(UINT_PTR)(pane+1);address_click(pane,x);int end=lstrlenW(address_text[pane]);
        if(x>=168)assert(selection_a[pane]==end&&selection_b[pane]==end);
        else assert(selection_a[pane]==0&&selection_b[pane]==-1);cases++;
    }
    /* Visible, scrolled, clipped, partially visible last glyph, and failed font query. */
    focus=(HWND)1;for(int g=-32;g<=400;g++)for(int x=0;x<=420;x+=7){glyph_start[0]=g;address_click(0,x);int end=lstrlenW(address_text[0]);if(g!=-1&&x>=g+glyph_width)assert(selection_a[0]==end&&selection_b[0]==end);else assert(selection_a[0]==0&&selection_b[0]==-1);cases++;}
    glyph_start[0]=160;metric_fail=1;address_click(0,250);assert(selection_a[0]==0&&selection_b[0]==-1);metric_fail=0;
    address_double(0,200);assert(selection_a[0]==lstrlenW(address_text[0])&&selection_b[0]==selection_a[0]);
    static const LPCWSTR paths[]={L"",L"\\",L"\\\\",L"C:",L"C:\\",L"C:\\Users\\Sam\\Downloads\\",L"\\\\Server\\Share\\Folder Name\\file.txt",L"C:\\a\\\\b\\\\\\c",L"Kürzlich",L"C:\\Ordner mit Leerzeichen\\ÄÖÜ-123",L"\\\\?\\UNC\\Server\\Share\\"};
    for(unsigned p=0;p<sizeof(paths)/sizeof(paths[0]);p++){LPCWSTR text=paths[p];int n=lstrlenW(text);address_text[0]=text;
        for(int pos=0;pos<=n;pos++){int i=pos;while(i<n&&text[i]==L'\\')i++;if(i==n){i=pos-1;while(i>=0&&text[i]==L'\\')i--;}
            at[0]=pos;address_click(0,20);address_double(0,20);
            int a=selection_a[0],b=selection_b[0];assert(a>=0&&a<=b&&b<=n);
            if(i<0){assert(a==b);}else{assert(a<=i&&i<b);assert(a==0||text[a-1]==L'\\');assert(b==n||text[b]==L'\\');for(int x=a;x<b;x++)assert(text[x]!=L'\\');}cases++;
        }
    }
    static WCHAR maxpath[PATH_CAP];for(int i=0;i<PATH_CAP-1;i++)maxpath[i]=L'x';maxpath[123]=L'\\';maxpath[PATH_CAP-1]=0;address_text[0]=maxpath;at[0]=PATH_CAP-1;address_double(0,20);assert(selection_a[0]==124&&selection_b[0]==PATH_CAP-1);
    printf("Address subclass: %u dispatch, path-component and rendered-whitespace cases passed; first focus, repeat blank click, font metrics, scrolled text, independent panes and long paths.\n",cases);
}
/* Metadata property store and two-pane request ownership mocks. */
typedef struct {GUID fmtid;DWORD pid;} PropertyKey;
typedef struct AsyncJob AsyncJob;
struct AsyncJob {void (*work)(AsyncJob*);void (*finish)(AsyncJob*);void (*dispose)(AsyncJob*);HRESULT result;unsigned lane;BOOL cancelled;};
#define ASYNC_METADATA 3
static int closing,active_root,details_selected[2],invalidates,submitted,cancelled;
static HWND statusbar=(HWND)1;
static BOOL visible(int slot){return (slot&~1)==active_root;}
static BOOL InvalidateRect(HWND h,void *r,BOOL erase){assert(h==statusbar&&!r&&!erase);invalidates++;return 1;}
static void async_submit(AsyncJob *j){assert(j->lane==ASYNC_METADATA);submitted++;}
static void async_cancel(AsyncJob *j){assert(!j->cancelled);j->cancelled=1;cancelled++;}
#define SVGIO_SELECTION 1
/* Selection extraction uses published interfaces. No metadata is fetched here. */
typedef struct ShellItem ShellItem;
typedef struct {ULONG (*Release)(ShellItem*);} ShellItemVtbl;
struct ShellItem {const ShellItemVtbl *v;};
typedef struct DropItemArray DropItemArray;
typedef struct {HRESULT (*GetCount)(DropItemArray*,DWORD*);HRESULT (*GetItemAt)(DropItemArray*,DWORD,ShellItem**);ULONG (*Release)(DropItemArray*);} DropItemArrayVtbl;
struct DropItemArray {const DropItemArrayVtbl *v;};
typedef struct NavEnum NavEnum;
typedef struct {HRESULT (*Next)(NavEnum*,ULONG,PIDL*,ULONG*);ULONG (*Release)(NavEnum*);} NavEnumVtbl;
struct NavEnum {const NavEnumVtbl *v;};
typedef struct FolderView FolderView;
typedef struct {HRESULT (*Items)(FolderView*,UINT,const GUID*,void**);} FolderViewVtbl;
struct FolderView {const FolderViewVtbl *v;};
static const GUID IID_DropItemArray={3,0,0,{0}};
static int selection_provider;
static ULONG release_shell(ShellItem *p){assert(p);return 0;}
static const ShellItemVtbl shellv={release_shell};static ShellItem shell={&shellv};
static HRESULT SHGetIDListFromObject(ShellItem *p,PIDL *out){assert(p==&shell);*out=pidl(42);return S_OK;}
static HRESULT array_count(DropItemArray *a,DWORD *n){assert(a);*n=1;return S_OK;}
static HRESULT array_item(DropItemArray *a,DWORD n,ShellItem **p){assert(a&&!n);*p=&shell;return S_OK;}
static ULONG array_release(DropItemArray *a){assert(a);return 0;}
static const DropItemArrayVtbl arrayv={array_count,array_item,array_release};static DropItemArray array={&arrayv};
static HRESULT enum_next(NavEnum *e,ULONG count,PIDL *p,ULONG *n){assert(e&&count==1);*p=pidl(7);*n=1;return S_OK;}
static ULONG enum_release(NavEnum *e){assert(e);return 0;}
static const NavEnumVtbl enumv={enum_next,enum_release};static NavEnum enumeration={&enumv};
static HRESULT items(FolderView *v,UINT flags,const GUID *iid,void **out){assert(v&&flags==SVGIO_SELECTION);*out=NULL;if(iid==&IID_DropItemArray&&selection_provider==0)*out=&array;else if(iid!=&IID_DropItemArray&&selection_provider==1)*out=&enumeration;return *out?S_OK:E_FAIL;}
static const FolderViewVtbl viewv={items};static FolderView folderview={&viewv};
static BOOL ui_english;
#include "selection_metadata.inc"
static int property_mode,properties,clears,releases,store_failure;
static const LPCWSTR property_names[]={L"System.Image.HorizontalSize",L"System.Image.VerticalSize",L"System.Video.FrameWidth",L"System.Video.FrameHeight",L"System.Media.Duration",L"System.Video.TotalBitrate",L"System.Video.EncodingBitrate",L"System.Audio.EncodingBitrate",L"System.Size",L"System.ItemTypeText"};
HRESULT PSGetPropertyKeyFromName(LPCWSTR name,PropertyKey *key){for(unsigned i=0;i<sizeof(property_names)/sizeof(*property_names);i++)if(!lstrcmpiW(name,property_names[i])){key->pid=i;return S_OK;}return E_FAIL;}
HRESULT PropVariantClear(MetaVariant *p){clears++;if(p->vt==31)free(p->value.text);p->vt=0;return S_OK;}
static HRESULT value(MetaStore *store,const PropertyKey *k,MetaVariant *v){assert(store);properties++;unsigned id=k->pid;
    if(id==9){v->vt=31;v->value.text=dupw(property_mode==0?L"JPEG-Bild":property_mode==1?L"MP3-Datei":property_mode==2?L"Videodatei":L"Textdatei");return S_OK;}
    if(id==8){v->vt=21;v->value.u64=2048;return S_OK;}
    unsigned long long num=0;
    if(property_mode==0){if(id==0)num=1920;if(id==1)num=1080;}
    if(property_mode==1){if(id==4)num=2220000000ULL;if(id==7)num=320000;}
    if(property_mode==2){if(id==2)num=3840;if(id==3)num=2160;if(id==4)num=36710000000ULL;if(id==5)num=8500000;}
    if(num){v->vt=id==4?21:19;if(v->vt==21)v->value.u64=num;else v->value.u32=(unsigned long)num;}
    return S_OK;
}
static ULONG release_store(MetaStore *s){assert(s);releases++;return 0;}
static const MetaStoreVtbl sv={.Release=release_store,.GetValue=value};static MetaStore store={&sv};
HRESULT SHGetPropertyStoreFromIDList(PIDL item,DWORD flags,const GUID *iid,void **out){assert(item&&flags==0x50u&&iid==&IID_MetaStore);*out=store_failure?NULL:&store;return store_failure?E_FAIL:S_OK;}
static void test_metadata(void){
    WCHAR out[256]=L"";meta_dimensions(out,256,1920,1080);eq(out,L"1920 × 1080 px");out[0]=0;meta_dimensions(out,256,0,720);eq(out,L"Höhe: 720 px");out[0]=0;meta_dimensions(out,256,640,0);eq(out,L"Breite: 640 px");out[0]=0;meta_size(out,256,UINT64_MAX);eq(out,L"15,9 EiB");
    out[0]=0;meta_duration(out,256,36710000000ULL);eq(out,L"Länge: 1:01:11");out[0]=0;meta_bitrate(out,256,319500);eq(out,L"320 kbit/s");
    for(int m=0;m<4;m++){
        property_mode=m;MetaRequest r={.item=pidl(1)};metadata_work(&r.job);assert(r.job.result==S_OK);CoTaskMemFree(r.item);
        eq(r.text,m==0?L"1920 × 1080 px | 2,0 KiB | JPEG-Bild":m==1?L"320 kbit/s | Länge: 03:42 | 2,0 KiB | MP3-Datei":m==2?L"3840 × 2160 px | 8500 kbit/s | Länge: 1:01:11 | 2,0 KiB | Videodatei":L"2,0 KiB | Textdatei");
    }
    assert(properties==clears&&releases==4);
    store_failure=1;MetaRequest err={.item=pidl(1)};metadata_work(&err.job);assert(FAILED(err.job.result)&&!*err.text);CoTaskMemFree(err.item);store_failure=0;
    Pane t={.location=pidl(5)};for(selection_provider=0;selection_provider<3;selection_provider++){PIDL p=metadata_selected_item(&folderview,&t);assert(pid(p)==(selection_provider==0?42:selection_provider==1?507:-1));CoTaskMemFree(p);}CoTaskMemFree(t.location);
    assert(metadata_observe(0,pidl(11)));MetaRequest *old=meta_selection[0].pending;
    assert(!metadata_observe(0,pidl(11))&&meta_selection[0].pending==old&&submitted==1);
    assert(metadata_observe(1,pidl(12)));MetaRequest *right=meta_selection[1].pending;assert(submitted==2);
    assert(metadata_observe(0,pidl(13))&&old->job.cancelled&&cancelled==1);MetaRequest *fresh=meta_selection[0].pending;
    property_mode=1;metadata_work(&old->job);metadata_finish(&old->job);assert(!meta_selection[0].text[0]&&meta_selection[0].pending==fresh);metadata_dispose(&old->job);
    property_mode=0;metadata_work(&fresh->job);metadata_finish(&fresh->job);eq(meta_selection[0].text,L"1920 × 1080 px | 2,0 KiB | JPEG-Bild");metadata_dispose(&fresh->job);
    property_mode=1;metadata_work(&right->job);metadata_finish(&right->job);eq(meta_selection[1].text,L"320 kbit/s | Länge: 03:42 | 2,0 KiB | MP3-Datei");metadata_dispose(&right->job);
    assert(metadata_observe(0,NULL)&&!*meta_selection[0].text&&*meta_selection[1].text);
    reset_selection_metadata(1);assert(!meta_selection[1].text[0]&&meta_selection[1].slot==-1);
    assert(metadata_observe(0,pidl(14)));MetaRequest *tab=meta_selection[0].pending;reset_selection_metadata(0);assert(tab->job.cancelled);active_root=2;
    assert(metadata_observe(2,pidl(15)));MetaRequest *newtab=meta_selection[0].pending;metadata_finish(&tab->job);assert(meta_selection[0].pending==newtab&&!*meta_selection[0].text);metadata_dispose(&tab->job);
    reset_selection_metadata(2);metadata_dispose(&newtab->job);assert(allocations==0);
    puts("Metadata: exact image/audio/video/size formatting, property failures, selection identities, two-pane independence, cancellation, stale results and tab switches passed.");
}
int main(void){test_known();test_address();test_metadata();return 0;}
