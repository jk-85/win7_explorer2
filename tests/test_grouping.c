/* Exercise the actual grouping implementation and its menu, including
   Computer's blank-list failure, against mock Windows COM and registry APIs. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uint16_t WCHAR;typedef const WCHAR *LPCWSTR;typedef uint32_t DWORD,UINT,ULONG;typedef uintptr_t UINT_PTR;typedef int BOOL,HRESULT;
typedef struct {DWORD a;uint16_t b,c;unsigned char d[8];} GUID;
#define WINAPI
#define DLL
#define S_OK 0
#define E_FAIL (-1)
#define FAILED(h) ((h)<0)
#define SVGIO_ALLVIEW 2u
#define FAVORITE_HKCU 1
#define MF_STRING 0u
#define MF_POPUP 16u
#define MF_SEPARATOR 2048u
#define MFS_DISABLED 3u
#define MFS_CHECKED 8u
#include "column_manager.h"
#include "folder_view_state.h"
static BOOL type_key_equal(const PropertyKey*a,const PropertyKey*b){return !memcmp(a,b,sizeof(*a));}
static int lstrcmpiW(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b)a++,b++;return *a-*b;}
static int lstrcpynW(WCHAR*d,LPCWSTR s,int n){int i=0;for(;i<n-1&&s[i];i++)d[i]=s[i];d[i]=0;return i;}
static LPCWSTR ui_text(LPCWSTR s){return s;}
static const PropertyKey keys[]={{{0},1},{{0},2},{{0},3},{{0},4},{{0},5}};
static const LPCWSTR names[]={L"Name",L"Typ",L"Größe",L"Nicht gruppierbar",L"A & B"};
static unsigned key_index(const PropertyKey*k){for(unsigned i=0;i<5;i++)if(type_key_equal(k,&keys[i]))return i;assert(0);return 0;}
typedef struct Browser Browser;
typedef struct FolderView2 FolderView2;
typedef FolderView2 FolderView;
typedef struct ShellView ShellView;
typedef struct {ULONG (*Release)(FolderView*);HRESULT(*ItemCount)(FolderView*,UINT,int*);} FolderViewVtbl;
typedef struct {FolderViewVtbl base;HRESULT(*SetGroupBy)(FolderView2*,const PropertyKey*,BOOL);HRESULT(*GetGroupBy)(FolderView2*,PropertyKey*,BOOL*);} FolderView2Vtbl;
struct FolderView2 {const FolderView2Vtbl*v;Browser *b;};
typedef struct {HRESULT(*Refresh)(ShellView*);ULONG(*Release)(ShellView*);} ShellViewVtbl;
struct ShellView {const ShellViewVtbl*v;Browser *b;};
typedef struct {HRESULT(*GetCurrentView)(Browser*,const GUID*,void**);} BrowserVtbl;
struct Browser {const BrowserVtbl*v;FolderView2 f;ShellView s;ColumnManager cm;PropertyKey group;BOOL asc,grouped,reject,blank_on_none,unsupported;int count,real_count,set_calls,refresh_calls,sort_calls,sort_dir;};
static const GUID IID_IFolderView2={.a=1},IID_IShellView={.a=2};
static HRESULT item_count(FolderView*f,UINT flags,int*n){assert(flags==SVGIO_ALLVIEW);*n=f->b->count;return 0;}
static ULONG release_f(FolderView*f){assert(f);return 1;}
static ULONG release_s(ShellView*s){assert(s);return 1;}
static HRESULT set_group(FolderView2*f,const PropertyKey*k,BOOL asc){Browser*b=f->b;assert(k);b->set_calls++;if(b->reject)return E_FAIL;b->group=*k;b->asc=asc;b->grouped=k->pid!=0;b->sort_dir=1;if(!b->grouped&&b->blank_on_none)b->count=0;return 0;}
static HRESULT get_group(FolderView2*f,PropertyKey*k,BOOL*a){Browser*b=f->b;if(b->unsupported)return E_FAIL;if(!b->grouped){*k=keys[4];*a=99;return 1;}*k=b->group;*a=b->asc;return 0;}
static const FolderView2Vtbl fv={{release_f,item_count},set_group,get_group};
static HRESULT refresh(ShellView*s){s->b->refresh_calls++;s->b->count=s->b->real_count;return 0;}
static const ShellViewVtbl sv={refresh,release_s};
static HRESULT get_view(Browser*b,const GUID*g,void**out){if(g==&IID_IFolderView2)*out=&b->f;else{assert(g==&IID_IShellView);*out=&b->s;}return 0;}
static const BrowserVtbl bv={get_view};
static FolderState read_folder_state(Browser*b){return (FolderState){.version=FOLDER_STATE_VERSION,.mode=4,.size=-1,.sort_count=1,.sort={{{{0},1},b->sort_dir}}};}
static void apply_folder_sort(Browser*b,const FolderState*s){assert(folder_sort_valid(s));b->sort_calls++;b->sort_dir=s->sort[0].direction;}
static ULONG release_cm(ColumnManager*c){assert(c);return 1;}
static HRESULT get_column(ColumnManager*c,const PropertyKey*k,ColumnInfo*i){assert(c&&i->dwMask==8&&i->cbSize==sizeof(*i));lstrcpynW(i->wszName,names[key_index(k)],80);return 0;}
static const ColumnManagerVtbl cv={.Release=release_cm,.GetColumnInfo=get_column};
static ColumnManager *pane_column_manager(Browser*b){return &b->cm;}
static PropertyKey*column_keys(ColumnManager*c,UINT flags,UINT*n){assert(c);*n=flags==1?5:2;PropertyKey*result=malloc(*n*sizeof(*result));if(flags==1)memcpy(result,keys,*n*sizeof(*result));else{assert(flags==2);result[0]=keys[0];result[1]=keys[2];}return result;}
static void CoTaskMemFree(void*p){free(p);}
static struct {WCHAR key[68];unsigned char value[24];} records[8];static int records_n,write_error;
static int record_index(LPCWSTR k){for(int i=0;i<records_n;i++)if(!lstrcmpiW(k,records[i].key))return i;return -1;}
static int RegGetValueW(int h,LPCWSTR dir,LPCWSTR k,DWORD flags,void*type,void*data,DWORD*n){assert(h==1&&!lstrcmpiW(dir,L"Software\\Explorer2\\FolderGroups")&&flags==8&&!type&&*n==24);int i=record_index(k);if(i<0)return 2;memcpy(data,records[i].value,24);return 0;}
static int RegSetKeyValueW(int h,LPCWSTR dir,LPCWSTR k,DWORD type,const void*data,DWORD n){assert(h==1&&!lstrcmpiW(dir,L"Software\\Explorer2\\FolderGroups")&&type==3&&n==24);if(write_error)return 5;int i=record_index(k);if(i<0){i=records_n++;assert(i<8);lstrcpynW(records[i].key,k,68);}memcpy(records[i].value,data,n);return 0;}
typedef struct {Browser*browser;WCHAR view_state_key[68],path[32];DWORD type_epoch;BOOL busy;void*archive;FolderState view_snapshot;} Pane;
static Pane tabs[2];static Browser browsers[2];static int active,menu_slot,menu_command_running,status_errors;
static BOOL valid(int s){return s>=0&&s<2;}
static BOOL visible(int s){return valid(s);}
static void remember_ordinary_view(Pane*t){t->view_snapshot=read_folder_state(t->browser);}
static void sync_type_columns(Pane*t){assert(t->browser);}
static BOOL is_computer_path(LPCWSTR path){return !lstrcmpiW(path,L"Computer");}
static void set_status(int s,LPCWSTR text){assert(valid(s)&&text&&*text);status_errors++;}
#include "grouping.inc"
/* Actual menu functions also run against mocks: verify numeric IDs map to
   property keys, not Shell offsets or localized caption guesses. */
typedef struct Menu *HMENU;
typedef struct {UINT flags;UINT_PTR id;WCHAR label[160];} MenuItem;
struct Menu {MenuItem items[32];int n;};
static HMENU CreatePopupMenu(void){return calloc(1,sizeof(struct Menu));}
static BOOL AppendMenuW(HMENU h,UINT flags,UINT_PTR id,LPCWSTR text){assert(h&&h->n<32);MenuItem*i=&h->items[h->n++];i->flags=flags;i->id=id;if(text)lstrcpynW(i->label,text,160);return 1;}
static BOOL DestroyMenu(HMENU h){for(int i=0;i<h->n;i++)if(h->items[i].flags&MF_POPUP)DestroyMenu((HMENU)h->items[i].id);free(h);return 1;}
typedef struct {HMENU fallback,attached;} PopupSlot;
static PopupSlot popup_slots[4];
static BOOL swap_popup(PopupSlot*s,HMENU h,UINT state){assert(s->fallback&&h&&!state);return 1;}
static FolderView2*current_folder_view2(void){return &browsers[active].f;}
#include "group_menu.inc"
static DWORD property_flags;
static HRESULT type_flags(GroupPropertyDescription*p,DWORD mask,DWORD*out){assert(p&&mask==8);*out=property_flags;return 0;}
static ULONG release_desc(GroupPropertyDescription*p){assert(p);return 1;}
static const GroupPropertyDescriptionVtbl pdv={.Release=release_desc,.GetTypeFlags=type_flags};
static GroupPropertyDescription pd={&pdv};
HRESULT PSGetPropertyDescription(const PropertyKey*k,const GUID*g,void**out){assert(g==&IID_GroupPropertyDescription);property_flags=key_index(k)==3?0:8;*out=&pd;return 0;}
static void build_menu(int s){active=menu_slot=s;PopupSlot*p=&popup_slots[3];if(p->attached){DestroyMenu(p->attached);p->attached=NULL;}attach_group_popup(p,1);assert(p->attached||browsers[s].unsupported);}
static UINT find_option(unsigned i){for(UINT j=0;j<group_menu_count;j++)if(type_key_equal(&keys[i],&group_menu_options[j].key))return GROUP_MENU_FIRST+j;return 0;}
static MenuItem*find_menu(HMENU m,UINT id){for(int i=0;i<m->n;i++){MenuItem*item=&m->items[i];if(item->flags&MF_POPUP){MenuItem*x=find_menu((HMENU)item->id,id);if(x)return x;}else if(item->id==id)return item;}return NULL;}
static void choose(UINT id){assert(group_menu_command(id));assert(!menu_command_running);}
int main(void){
    for(int i=0;i<2;i++){Browser*b=&browsers[i];*b=(Browser){.v=&bv,.f={&fv,b},.s={&sv,b},.cm={&cv},.group=keys[1],.grouped=1,.asc=1,.count=6,.real_count=6,.sort_dir=-1};tabs[i].browser=b;tabs[i].type_epoch=1;lstrcpynW(tabs[i].view_state_key,i?L"RF-computer":L"LF-computer",68);lstrcpynW(tabs[i].path,L"Computer",32);}
    popup_slots[3].fallback=CreatePopupMenu();Browser*l=&browsers[0],*r=&browsers[1];
    build_menu(0);assert(find_option(0)&&find_option(1)&&find_option(2)&&!find_option(3)&&find_option(4));
    HMENU m=popup_slots[3].attached;assert(find_menu(m,find_option(1))->flags&MFS_CHECKED);assert(!(find_menu(m,GROUP_MENU_NONE)->flags&MFS_CHECKED));assert(!lstrcmpiW(find_menu(m,find_option(4))->label,L"A && B"));
    l->blank_on_none=1;choose(GROUP_MENU_NONE);assert(!l->grouped&&l->count==6&&l->refresh_calls==1&&l->sort_dir==-1&&l->sort_calls==1);assert(r->grouped&&r->set_calls==0&&r->refresh_calls==0);assert(records_n==1);
    build_menu(0);m=popup_slots[3].attached;assert(find_menu(m,GROUP_MENU_NONE)->flags&MFS_CHECKED);assert(find_menu(m,GROUP_MENU_DESC)->flags&MFS_DISABLED);assert(find_option(1)); /* Type available despite hidden column */
    choose(find_option(2));assert(l->grouped&&l->group.pid==3&&l->asc&&l->sort_dir==-1);build_menu(0);choose(GROUP_MENU_DESC);assert(!l->asc&&l->group.pid==3);
    build_menu(1);choose(GROUP_MENU_NONE);assert(!r->grouped&&r->refresh_calls==1&&r->count==6&&records_n==2); /* refresh even if count never drops */
    r->grouped=1;r->group=keys[1];r->asc=1;restore_folder_grouping(&tabs[1]);assert(!r->grouped);l->grouped=0;restore_folder_grouping(&tabs[0]);assert(l->grouped&&l->group.pid==3&&!l->asc);
    build_menu(0);int calls=l->set_calls;tabs[0].type_epoch++;choose(GROUP_MENU_NONE);assert(l->set_calls==calls);build_menu(0);active=1;choose(GROUP_MENU_NONE);assert(l->set_calls==calls);build_menu(0);tabs[0].busy=1;choose(GROUP_MENU_NONE);assert(l->set_calls==calls);tabs[0].busy=0;
    l->reject=1;choose(GROUP_MENU_NONE);assert(l->grouped&&status_errors==1);GroupPreference g;assert(load_group_preference(tabs[0].view_state_key,&g)&&g.key.pid==3&&!g.ascending);l->reject=0;
    build_menu(0);lstrcpynW(tabs[0].path,L"C:\\Folder",32);choose(GROUP_MENU_NONE);assert(!l->grouped&&l->count==6&&l->refresh_calls==2); /* populated ordinary view lost its rows */
    l->blank_on_none=0;build_menu(0);choose(find_option(0));build_menu(0);choose(GROUP_MENU_NONE);assert(l->refresh_calls==2); /* no unnecessary refresh */
    l->unsupported=1;build_menu(0);assert(!popup_slots[3].attached);choose(GROUP_MENU_NONE);assert(l->refresh_calls==2);assert(!group_menu_command(0x5000u));
    DestroyMenu(popup_slots[3].fallback);puts("Grouping: None, all menu properties, direction, Computer and ordinary-folder recovery, saved left/right grouping, sorting preservation, rejection and stale commands passed.");return 0;
}
