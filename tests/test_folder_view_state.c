/* Exercise the exact persistence code using mocked Shell and registry APIs. */
#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define WINAPI
#define DLL
#define E_FAIL (-1)
#define FAILED(h) ((h)<0)
#define FVM_DETAILS 4u
#define FAVORITE_HKCU ((void*)1)
typedef uint16_t WCHAR;typedef const WCHAR *LPCWSTR;typedef uint32_t DWORD,UINT,ULONG;typedef int BOOL,HRESULT;typedef uintptr_t UINT_PTR;typedef void *PIDL;
typedef struct {DWORD a;uint16_t b,c;uint8_t d[8];} GUID;
#include "column_manager.h"
#include "folder_view_state.h"
static int lstrlenW(LPCWSTR s){int i=0;while(s[i])i++;return i;}
static int eq(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b)a++,b++;return *a==*b;}
/* Deterministic mock digest for checking identity partitioning, not SHA-256. */
static uint64_t digest;
static BOOL CryptAcquireContextW(UINT_PTR *p,void*a,void*b,DWORD c,DWORD d){(void)a;(void)b;assert(c==24&&d==0xf0000000u);*p=1;return 1;}
static BOOL CryptCreateHash(UINT_PTR p,DWORD a,UINT_PTR k,DWORD f,UINT_PTR*h){assert(p==1&&a==0x800c&&!k&&!f);*h=2;digest=14695981039346656037ull;return 1;}
static BOOL CryptHashData(UINT_PTR h,const unsigned char*p,DWORD n,DWORD f){assert(h==2&&!f);for(DWORD i=0;i<n;i++){digest^=p[i];digest*=1099511628211ull;}return 1;}
static BOOL CryptGetHashParam(UINT_PTR h,DWORD p,unsigned char*b,DWORD*n,DWORD f){assert(h==2&&p==2&&*n==32&&!f);for(int i=0;i<32;i++)b[i]=(unsigned char)(digest>>((i%8)*8));return 1;}
static BOOL CryptDestroyHash(UINT_PTR h){assert(h==2);return 1;}
static BOOL CryptReleaseContext(UINT_PTR h,DWORD f){assert(h==1&&!f);return 1;}
static void arc_sha_hex(const unsigned char*b,WCHAR*out){for(int i=0;i<32;i++){out[i*2]=L"0123456789abcdef"[b[i]>>4];out[i*2+1]=L"0123456789abcdef"[b[i]&15];}out[64]=0;}
UINT ILGetSize(PIDL p){assert(p);return 4;}
HRESULT PSGetPropertyKeyFromName(LPCWSTR s,PropertyKey*k){*k=(PropertyKey){0};if(eq(s,L"System.ItemNameDisplay"))k->pid=1;else if(eq(s,L"System.ItemTypeText"))k->pid=2;else if(eq(s,L"System.ItemType"))k->pid=3;else return E_FAIL;return 0;}
static struct {WCHAR key[68];FolderState state;} records[20];
static struct {WCHAR key[68];DWORD mask;} type_records[20];static int type_entries,type_writes;
static void *CoTaskMemAlloc(UINT_PTR n){return malloc(n);}
static void CoTaskMemFree(void *p){free(p);}
static int find_type(LPCWSTR k){for(int i=0;i<type_entries;i++)if(eq(k,type_records[i].key))return i;return -1;}static int entries,writes,reads,fail_save;
static int find(LPCWSTR k){for(int i=0;i<entries;i++)if(eq(k,records[i].key))return i;return -1;}
static int RegGetValueW(void*h,LPCWSTR dir,LPCWSTR k,DWORD f,void*t,void*b,DWORD*n){if(eq(dir,L"Software\\Explorer2\\FolderTypeColumns")){assert(h==FAVORITE_HKCU&&f==16&&!t&&*n==4);int i=find_type(k);if(i<0)return 2;memcpy(b,&type_records[i].mask,4);return 0;}assert(h==FAVORITE_HKCU&&eq(dir,L"Software\\Explorer2\\FolderViews")&&f==8&&!t&&*n==sizeof(FolderState));reads++;int i=find(k);if(i<0)return 2;memcpy(b,&records[i].state,*n);return 0;}
static int RegSetKeyValueW(void*h,LPCWSTR dir,LPCWSTR k,DWORD type,const void*b,DWORD n){if(eq(dir,L"Software\\Explorer2\\FolderTypeColumns")){assert(h==FAVORITE_HKCU&&type==4&&n==4);if(fail_save)return 5;int i=find_type(k);if(i<0){i=type_entries++;assert(type_entries<=20);memcpy(type_records[i].key,k,(lstrlenW(k)+1)*2);}memcpy(&type_records[i].mask,b,4);type_writes++;return 0;}assert(h==FAVORITE_HKCU&&eq(dir,L"Software\\Explorer2\\FolderViews")&&type==3&&n==sizeof(FolderState));if(fail_save)return 5;int i=find(k);if(i<0){i=entries++;assert(entries<=20);memcpy(records[i].key,k,(lstrlenW(k)+1)*2);}memcpy(&records[i].state,b,n);writes++;return 0;}
typedef struct FolderView FolderView;typedef struct FolderView2 FolderView2;typedef struct ShellView ShellView;typedef struct Browser Browser;
typedef struct {ULONG(*Release)(FolderView*);HRESULT(*GetCurrentViewMode)(FolderView*,UINT*);HRESULT(*SetCurrentViewMode)(FolderView*,UINT);} FolderViewVtbl;
struct FolderView {const FolderViewVtbl*v;};
typedef struct {FolderViewVtbl base;HRESULT(*GetViewModeAndIconSize)(FolderView2*,UINT*,int*);HRESULT(*SetViewModeAndIconSize)(FolderView2*,UINT,int);HRESULT(*GetSortColumnCount)(FolderView2*,int*);HRESULT(*GetSortColumns)(FolderView2*,SortColumn*,int);HRESULT(*SetSortColumns)(FolderView2*,const SortColumn*,int);} FolderView2Vtbl;
struct FolderView2 {const FolderView2Vtbl*v;FolderState current;BOOL reject_mode;};
typedef struct {HRESULT(*QueryInterface)(ShellView*,const GUID*,void**);ULONG(*Release)(ShellView*);} ShellViewVtbl;
struct ShellView {const ShellViewVtbl*v;ColumnManager*cm;};
typedef struct {HRESULT(*GetCurrentView)(Browser*,const GUID*,void**);} BrowserVtbl;
struct Browser {const BrowserVtbl*v;FolderView2 f;ShellView shell;};
static const GUID IID_IFolderView={1},IID_IFolderView2={2},IID_IShellView={3};
static ULONG release_f(FolderView*f){assert(f);return 1;}
static HRESULT get_mode(FolderView*f,UINT*m){*m=((FolderView2*)f)->current.mode;return 0;}
static HRESULT set_mode(FolderView*f,UINT m){FolderView2*x=(FolderView2*)f;if(x->reject_mode)return E_FAIL;x->current.mode=m;x->current.size=-1;return 0;}
static HRESULT get_mode_size(FolderView2*f,UINT*m,int*s){*m=f->current.mode;*s=f->current.size;return 0;}
static HRESULT set_mode_size(FolderView2*f,UINT m,int s){if(f->reject_mode)return E_FAIL;f->current.mode=m;f->current.size=s;return 0;}
static HRESULT sort_count(FolderView2*f,int*n){*n=f->current.sort_count;return 0;}
static HRESULT get_sort(FolderView2*f,SortColumn*s,int n){assert(n==f->current.sort_count);memcpy(s,f->current.sort,n*sizeof(*s));return 0;}
static HRESULT set_sort(FolderView2*f,const SortColumn*s,int n){assert(n>0&&n<=FOLDER_SORT_LIMIT);f->current.sort_count=n;memcpy(f->current.sort,s,n*sizeof(*s));return 0;}
static const FolderView2Vtbl fv={{release_f,get_mode,set_mode},get_mode_size,set_mode_size,sort_count,get_sort,set_sort};
/* The displayed list is authoritative: SetColumnInfo alone cannot remove
   a key from the header. SetColumns clears state and widths as Windows does. */
static const PropertyKey mock_keys[]={{{0},1},{{0},2},{{0xb725f130,0x47ef,0x101a,{0xa5,0xf1,0x02,0x60,0x8c,0x9e,0xeb,0xac}},4},{{0x28636aa6,0x953d,0x11d2,{0xb5,0xd6,0x00,0xc0,0x4f,0xd9,0x18,0xd0}},11}};
typedef struct {ColumnManager cm;DWORD states[4];UINT widths[4],order[4],count,available;int set_calls,fail_set;} MockColumns;
static unsigned key_index(const PropertyKey*k){for(unsigned i=0;i<4;i++)if(!memcmp(k,&mock_keys[i],sizeof(*k)))return i;assert(0);return 0;}
static ULONG release_cm(ColumnManager*c){assert(c);return 1;}
static HRESULT get_column(ColumnManager*c,const PropertyKey*k,ColumnInfo*i){assert(i->cbSize==sizeof(*i)&&i->dwMask==17);unsigned index=key_index(k);i->dwState=((MockColumns*)c)->states[index];i->uWidth=((MockColumns*)c)->widths[index];return 0;}
static HRESULT set_column(ColumnManager*c,const PropertyKey*k,const ColumnInfo*i){assert(i->dwMask==16||i->dwMask==17);unsigned index=key_index(k);((MockColumns*)c)->states[index]=i->dwState;if(i->dwMask&1)((MockColumns*)c)->widths[index]=i->uWidth;return 0;}
static HRESULT get_count(ColumnManager*c,UINT flags,UINT*n){MockColumns*m=(MockColumns*)c;assert(flags==1||flags==2);*n=flags==1?m->available:m->count;return 0;}
static HRESULT get_keys(ColumnManager*c,UINT flags,PropertyKey*keys,UINT n){MockColumns*m=(MockColumns*)c;assert(n==(flags==1?m->available:m->count));for(UINT i=0;i<n;i++)keys[i]=mock_keys[flags==1?i:m->order[i]];return 0;}
static HRESULT set_keys(ColumnManager*c,const PropertyKey*keys,UINT n){MockColumns*m=(MockColumns*)c;assert(n>0&&n<=4);m->set_calls++;if(m->fail_set)return E_FAIL;m->count=n;memset(m->states,0,sizeof(m->states));memset(m->widths,0,sizeof(m->widths));for(UINT i=0;i<n;i++){m->order[i]=key_index(&keys[i]);m->states[m->order[i]]=1;}return 0;}
static const ColumnManagerVtbl cv={.Release=release_cm,.SetColumnInfo=set_column,.GetColumnInfo=get_column,.GetColumnCount=get_count,.GetColumns=get_keys,.SetColumns=set_keys};
static HRESULT shell_query(ShellView*s,const GUID*g,void**o){assert(!memcmp(g,&IID_IColumnManager,sizeof(*g)));*o=s->cm;return 0;}
static ULONG release_shell(ShellView*s){assert(s);return 1;}
static const ShellViewVtbl sv={shell_query,release_shell};
static HRESULT current_view(Browser*b,const GUID*g,void**o){if(g==&IID_IShellView)*o=&b->shell;else{assert(g==&IID_IFolderView||g==&IID_IFolderView2);*o=&b->f;}return 0;}
static const BrowserVtbl bv={current_view};
typedef struct {Browser*browser;BOOL used,busy,search_result;void*archive;LPCWSTR path,search_scope_path;PIDL location,search_scope;WCHAR view_state_key[68];FolderState view_snapshot;DWORD type_epoch,type_columns;BOOL type_dirty;} Pane;
static Pane tabs[4];static int active,closing,mutating,navigation_depth,menu_loop,menu_preparing,menu_command_running;static DWORD tick=500;
static BOOL valid(int s){return s>=0&&s<4&&tabs[s].used;}
static int root_of(int s){return s&~1;}
static DWORD GetTickCount(void){return tick;}
#include "folder_view_state.inc"
static Browser browsers[4];static MockColumns columns[4];
static void default_columns(int slot){MockColumns*m=&columns[slot];m->available=4;m->count=4;for(UINT i=0;i<4;i++){m->order[i]=i;m->states[i]=1;m->widths[i]=100+i;}m->states[2]=3;}
static void visit(int slot,LPCWSTR path){Pane*t=&tabs[slot];t->path=path;t->search_result=0;t->browser->f.current=(FolderState){.mode=6,.size=96,.sort_count=1,.sort={{{{0},8},-1}}};default_columns(slot);apply_navigation_view(t);DWORD mask=0;assert(read_type_columns(t->browser,&mask)&&mask==load_type_columns(t->view_state_key));assert(columns[slot].order[0]==0&&columns[slot].order[1]==1&&columns[slot].widths[0]==100&&columns[slot].widths[1]==101);}
static void expect(int slot,UINT mode,int size,DWORD property,int direction){FolderState*s=&browsers[slot].f.current;assert(s->mode==mode&&s->size==size&&s->sort_count>=1&&s->sort[0].key.pid==property&&s->sort[0].direction==direction);}
static void change(int slot,UINT mode,int size,DWORD property,int direction){FolderState*s=&browsers[slot].f.current;s->mode=mode;s->size=size;s->sort_count=1;s->sort[0]=(SortColumn){.key={.pid=property},.direction=direction};}
int main(void){
    for(int i=0;i<4;i++){columns[i].cm.v=&cv;browsers[i]=(Browser){.v=&bv,.f={.v=&fv},.shell={.v=&sv,.cm=&columns[i].cm}};tabs[i]=(Pane){.browser=&browsers[i],.used=1};}
    visit(0,L"C:\\A");visit(1,L"C:\\A");expect(0,4,-1,1,1);expect(1,4,-1,1,1);assert(!eq(tabs[0].view_state_key,tabs[1].view_state_key));
    change(0,1,96,7,-1);change(1,3,-1,9,1);poll_folder_views();assert(writes==2);
    visit(0,L"C:\\B");expect(0,4,-1,1,1);visit(0,L"C:\\A");expect(0,1,96,7,-1);visit(1,L"C:\\A");expect(1,3,-1,9,1);
    visit(2,L"C:\\A");expect(2,1,96,7,-1);assert(eq(tabs[0].view_state_key,tabs[2].view_state_key));
    change(0,4,-1,7,-1);remember_ordinary_view(&tabs[0]);int w=writes;remember_ordinary_view(&tabs[2]);assert(writes==w);change(2,1,96,10,1);remember_ordinary_view(&tabs[2]);visit(0,L"C:\\A");expect(0,4,-1,10,1);
    change(0,1,48,11,-1);fail_save=1;remember_ordinary_view(&tabs[0]);w=writes;fail_save=0;remember_ordinary_view(&tabs[0]);assert(writes==w+1);
    tabs[0].search_result=1;tabs[0].search_scope_path=L"C:\\A";apply_navigation_view(&tabs[0]);expect(0,4,-1,1,1);change(0,6,-1,5,-1);remember_ordinary_view(&tabs[0]);apply_navigation_view(&tabs[0]);expect(0,6,-1,5,-1);visit(0,L"C:\\A");expect(0,1,48,11,-1);
    FolderState*s=&browsers[0].f.current;s->sort_count=2;s->sort[1]=(SortColumn){.key={.pid=15},.direction=1};remember_ordinary_view(&tabs[0]);visit(0,L"C:\\A");assert(browsers[0].f.current.sort_count==2&&browsers[0].f.current.sort[1].key.pid==15);
    w=writes;int r=reads;remember_ordinary_view(&tabs[0]);assert(w==writes&&r==reads);
    browsers[0].f.reject_mode=1;visit(0,L"C:\\A");expect(0,6,96,11,-1);remember_ordinary_view(&tabs[0]);assert(w==writes);browsers[0].f.reject_mode=0;visit(0,L"C:\\A");expect(0,1,48,11,-1);
    records[find(tabs[0].view_state_key)].state.version=999;visit(0,L"C:\\A");expect(0,4,-1,1,1);
    WCHAR a[68],b[68];assert(folder_state_key(a,0,L'A',L"C:\\file.7z",L"ab",NULL)&&folder_state_key(b,0,L'A',L"C:\\file.7z",L"a",NULL)&&!eq(a,b));assert(folder_state_key(b,1,L'A',L"C:\\file.7z",L"ab",NULL)&&!eq(a,b));
    change(0,3,-1,5,-1);tabs[0].busy=1;w=writes;tick+=500;poll_folder_views();assert(writes==w);tabs[0].busy=0;tick+=500;poll_folder_views();assert(writes==w+1);
    /* Explicit user opt-in is remembered for that folder and pane only. */
    visit(0,L"C:\\Type");visit(1,L"C:\\Type");
    DWORD mask=0;assert(read_type_columns(&browsers[0],&mask)&&mask==0);
    TypeEdit edit=begin_type_edit(&tabs[0]);assert(edit.valid&&edit.before==0);
    assert(apply_type_columns(&browsers[0],1));end_type_edit(edit,1);
    assert(type_writes==1&&load_type_columns(tabs[0].view_state_key)==1);
    tick+=500;poll_folder_views();assert(read_type_columns(&browsers[0],&mask)&&mask==1);
    visit(0,L"C:\\Other");assert(read_type_columns(&browsers[0],&mask)&&mask==0);
    visit(0,L"C:\\Type");assert(read_type_columns(&browsers[0],&mask)&&mask==1);
    visit(1,L"C:\\Type");assert(read_type_columns(&browsers[1],&mask)&&mask==0);
    /* Late shell defaults are not treated as user opt-in. */
    default_columns(1);int tw=type_writes;tick+=500;poll_folder_views();assert(read_type_columns(&browsers[1],&mask)&&mask==0&&type_writes==tw);
    default_columns(0);tick+=500;poll_folder_views();assert(read_type_columns(&browsers[0],&mask)&&mask==1&&type_writes==tw);
    /* Canceled dialog and navigation while a context interaction is open. */
    edit=begin_type_edit(&tabs[0]);apply_type_columns(&browsers[0],0);end_type_edit(edit,0);sync_type_columns(&tabs[0]);assert(read_type_columns(&browsers[0],&mask)&&mask==1&&type_writes==tw);
    edit=begin_type_edit(&tabs[0]);visit(0,L"C:\\Other");end_type_edit(edit,1);assert(type_writes==tw);
    visit(0,L"C:\\Type");edit=begin_type_edit(&tabs[0]);apply_type_columns(&browsers[0],0);end_type_edit(edit,1);visit(0,L"C:\\Type");assert(read_type_columns(&browsers[0],&mask)&&mask==0&&type_writes==tw+1);
    /* Retry when the Shell refuses an early change. */
    default_columns(0);columns[0].fail_set=1;sync_type_columns(&tabs[0]);assert(read_type_columns(&browsers[0],&mask)&&mask==3);columns[0].fail_set=0;sync_type_columns(&tabs[0]);assert(read_type_columns(&browsers[0],&mask)&&mask==0);
    /* No redundant SetColumns call and no overwrite of a preference when
       a particular namespace doesn't support the requested property. */
    int calls=columns[0].set_calls;sync_type_columns(&tabs[0]);assert(columns[0].set_calls==calls);
    assert(save_type_columns(tabs[0].view_state_key,1));columns[0].available=2;sync_type_columns(&tabs[0]);assert(read_type_columns(&browsers[0],&mask)&&mask==0&&load_type_columns(tabs[0].view_state_key)==1);
    columns[0].available=4;sync_type_columns(&tabs[0]);assert(read_type_columns(&browsers[0],&mask)&&mask==1);
    /* A native menu may return before its posted column command runs. */
    for(int slot=0;slot<2;slot++){
        visit(slot,L"C:\\Deferred");
        for(int show=1;show>=0;show--){
            DWORD desired=(DWORD)show;
            edit=begin_type_edit(&tabs[slot]);end_type_edit(edit,1);
            assert(pending_type_edit.valid);
            assert(apply_type_columns(&browsers[slot],desired));
            tick+=500;poll_folder_views(); /* timer inside a Shell message loop */
            finish_pending_type_edit();   /* back in the application message loop */
            tick+=500;poll_folder_views();
            assert(load_type_columns(tabs[slot].view_state_key)==desired);
            assert(read_type_columns(&browsers[slot],&mask)&&mask==desired);
            visit(slot,L"C:\\Deferred");
        }
    }
    puts("Type visibility: authoritative header list, retained widths, independent opt-in, late defaults, cancel, retry and unsupported properties passed.");
    puts("Folder-view persistence: independent panes and folders, default Details, Type hiding, sort direction and multiple keys, same-folder tabs, scoped searches, write retry, rejected view, invalid record and archive keys passed.");
    return 0;
}
