"""Mock the native property sheet entry point, verify the dialog template and
menu routing. Does not substitute for actual Windows GUI testing."""
from pathlib import Path
import subprocess, tempfile
root=Path(__file__).resolve().parent.parent
read=lambda n:(root/n).read_text()
pane=read('src/archive_pane.inc'); ui=read('src/archive_ui_helpers.inc'); props=read('src/archive_properties.inc'); menu=read('src/menu_impl.inc')
ctx=pane[pane.index('static void archive_context(int slot)'):pane.index('static BOOL archive_list_notify')]
assert 'L"Nach oben"' not in ctx
assert ctx.rindex('AppendMenuW(m,')==ctx.index('AppendMenuW(m,MF_STRING|(n?0:ARC_MF_DISABLED),8,ui_text(L"Eigenschaften"))')
assert 'else if(cmd==8&&n)archive_properties(slot)' in ctx
assert 'if(id==ID_PROPERTIES||id==28691){archive_properties(slot);return 1;}' in pane
assert 'if(GetKeyState(VK_MENU)<0)archive_properties(slot);else archive_open_row' in pane
assert 'menu_state(28691,!tabs[active].pending_archive&&archive_selected_count(tabs[active].archive)>0,0)' in menu
assert 'PropertySheetW' in read('scripts/build.sh') and 'SHObjectProperties' not in props and 'arc_extract' not in props and 'archive_submit' not in props
# Compile the production dialog template, snapshot collection and page callback
# against minimal mocks of the native APIs; inspect controls and text exactly.
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned short WCHAR;typedef const WCHAR *LPCWSTR;typedef WCHAR *LPWSTR;typedef unsigned DWORD,UINT;typedef unsigned long long UINT_PTR,WPARAM;typedef long long LPARAM;typedef int BOOL;typedef void *HANDLE,*HWND,*HINSTANCE,*HICON;
#define DLL
#define WINAPI
#define WS_CHILD 0x40000000u
#define WS_VISIBLE 0x10000000u
#define WS_TABSTOP 0x00010000u
#define WS_BORDER 0x00800000u
#define ES_AUTOHSCROLL 0x80u
#define EM_SETSEL 0xb1u
#define ARC_MAX_ITEMS 200000u
#define ARC_NORMAL 0x80u
#define ARC_DIR 0x10u
#define ARC_SHGFI_USEFILEATTRIBUTES 0x10u
#define ARC_FAIL 0
#define ARC_LVM_GETNEXTITEM 0x100cu
#define ARC_LVNI_SELECTED 2u
#define MB_OK 0
#define MB_ICONWARNING 0x30
static HWND mainwin=(HWND)3;static HINSTANCE instance=(HINSTANCE)4;static HANDLE arc_system_icons=(HANDLE)5;
static const WCHAR app_title[]=L"Explorer2";static BOOL menu_command_running;
static int lstrlenW(LPCWSTR p){int n=0;while(p[n])n++;return n;}
static LPWSTR lstrcpynW(LPWSTR d,LPCWSTR s,int n){LPWSTR p=d;if(n){while(--n&&*s)*d++=*s++;*d=0;}return p;}
static int lstrcmpW(LPCWSTR p,LPCWSTR q){while(*p&&*p==*q){p++;q++;}return (int)*p-*q;}

#include "localization.h"
static int up(int c){return c>='a'&&c<='z'?c-32:c;}
static int lstrcmpiW(LPCWSTR p,LPCWSTR q){while(*p&&up(*p)==up(*q)){p++;q++;}return up(*p)-up(*q);}
static int allocs,fail_alloc,fail_sheet,errors,destroyed,opens,icon_set;
static void *CoTaskMemAlloc(size_t n){if(fail_alloc)return NULL;void *p=malloc(n);if(p)allocs++;return p;}
static void CoTaskMemFree(void *p){if(p){free(p);allocs--;}}
static LPWSTR arc_dup(LPCWSTR p){LPWSTR q=CoTaskMemAlloc((lstrlenW(p)+1)*sizeof(WCHAR));if(q)lstrcpynW(q,p,lstrlenW(p)+1);return q;}
static LPWSTR arc_join(LPCWSTR a,LPCWSTR b){int x=lstrlenW(a),y=lstrlenW(b);LPWSTR p=CoTaskMemAlloc((x+y+2)*sizeof(WCHAR));if(p){lstrcpynW(p,a,x+1);if(y){p[x++]=L'\\';lstrcpynW(p+x,b,y+1);}}return p;}
#include "archive_entry.h"
#include "archive_internal_policy.h"
#include "archive_sort_policy.h"
typedef struct {HWND list;LPWSTR file,folder;ArcEntry *entries;BOOL icons;} ArchiveView;
static struct {ArchiveView *archive;void *pending_archive;} tabs[1];
static ArcEntry *rows[4];static int selected[4],row_count;
static BOOL archive_is_active(int slot){return slot==0&&tabs[slot].archive;}
static int archive_selected_count(ArchiveView *v){(void)v;int n=0;for(int i=0;i<row_count;i++)n+=selected[i];return n;}
static ArcEntry *archive_row(ArchiveView *v,int row){(void)v;return row>=0&&row<row_count?rows[row]:NULL;}
static void archive_status_error(int slot,int outcome){assert(slot==0&&outcome==ARC_FAIL);errors++;}
static int archive_file_icon(const ArcEntry *e){return e->directory?2:8;}
static HICON ImageList_GetIcon(HANDLE h,int i,UINT flags){assert(h==arc_system_icons&&(i==2||i==8)&&flags==1);return (HICON)9;}
static BOOL DestroyIcon(HICON h){assert(h==(HICON)9);destroyed++;return 1;}
typedef struct {WCHAR type[80];} FAV_FILEINFO;
static UINT_PTR SHGetFileInfoW(LPCWSTR p,DWORD attr,FAV_FILEINFO *fi,UINT size,UINT flags){assert(p&&size==sizeof(*fi)&&flags==(0x400|ARC_SHGFI_USEFILEATTRIBUTES));lstrcpynW(fi->type,attr==ARC_DIR?L"Dateiordner":L"PDF-Dokument",80);return 1;}
static int MessageBoxW(HWND h,LPCWSTR text,LPCWSTR caption,UINT flags){(void)text;(void)caption;(void)flags;assert(h==mainwin);errors++;return 1;}
static WCHAR displayed[11][1024];
static HWND GetDlgItem(HWND h,int id){assert(h==(HWND)6);return (HWND)(uintptr_t)id;}
static BOOL SetWindowTextW(HWND h,LPCWSTR text){int id=(int)(uintptr_t)h;assert(id>=201&&id<212);lstrcpynW(displayed[id-201],text,1024);return 1;}
static LPARAM SendMessageW(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==ARC_LVM_GETNEXTITEM){assert(h==(HWND)7&&l==ARC_LVNI_SELECTED);for(int i=(int)w+1;i<row_count;i++)if(selected[i])return i;return -1;}
    if(m==0x170u){assert(h==(HWND)190&&w==9);icon_set++;return 0;}
    assert(m==EM_SETSEL&&w==0&&l==0);return 0;
}
typedef LPARAM (WINAPI *ArcDlgProc)(HWND,UINT,WPARAM,LPARAM);
'''
helpers=ui[ui.index('static __declspec(align(4))'):ui.index('static LPARAM WINAPI arc_name_proc')].replace('__declspec(align(4))','_Alignas(4)').replace('static LPWSTR arc_dialog_name;','')
checks=r'''
static unsigned skipstr(const unsigned short *p,unsigned at){while(p[at])at++;return at+1;}
static void check_template(const unsigned short *p){
    assert(p==arc_dialog_template&&p[4]==23&&p[7]==330&&p[8]==211);
    unsigned at=11;assert(!lstrcmpW(p+at,ui_text(L"Allgemein")));at=skipstr(p,at);assert(p[at++]==9);assert(!lstrcmpW(p+at,L"Segoe UI"));at=skipstr(p,at);
    int edits=0,labels=0,icons=0;
    for(int i=0;i<23;i++){if(at&1)at++;unsigned style=p[at]|((unsigned)p[at+1]<<16);int id=p[at+8];assert(p[at+4]+p[at+6]<=330&&p[at+5]+p[at+7]<=211);at+=9;
        LPCWSTR cls=p+at;at=skipstr(p,at);at=skipstr(p,at);assert(p[at++]==0);
        if(!lstrcmpW(cls,L"Edit")){assert(id==201+edits&&(style&0x800u)&&(style&WS_TABSTOP));edits++;}
        else{assert(!lstrcmpW(cls,L"Static"));if(id==190){assert((style&0x1fu)==3);icons++;}else{assert(id==300+labels);labels++;}}
    }
    assert(at==arc_dialog_words&&at<1024&&edits==11&&labels==11&&icons==1);
}
LPARAM PropertySheetW(const ArcPropHeader *h){assert(menu_command_running&&h->size==96&&h->flags==0x02000089u&&h->parent==mainwin&&h->pages==1&&h->page->size==72&&h->page->flags==9);opens++;
    check_template(h->page->resource);if(fail_sheet)return -1;
    assert(h->page->proc((HWND)6,0x110u,0,(LPARAM)h->page));assert(!lstrcmpW(h->caption,displayed[0]));return 1;
}
int main(void){
    ArcEntry a={0},b={0},c={0};a.path=(LPWSTR)L"docs";a.directory=1;a.next=&b;b.path=(LPWSTR)L"docs\\a.pdf";b.size=1025;b.next=&c;c.path=(LPWSTR)L"c.pdf";c.size=7;
    b.meta.block_known=1;b.meta.block=0;b.meta.packed_known=1;b.meta.packed=34;c.meta.block_known=1;c.meta.block=1;c.meta.packed_known=1;c.meta.packed=9;lstrcpynW(c.meta.modified,L"30.11.2026 12:34:56",20);lstrcpynW(c.meta.attributes,L"RA",64);
    ArchiveView v={(HWND)7,(LPWSTR)L"C:\\test.7z",(LPWSTR)L"",&a,1};tabs[0].archive=&v;rows[0]=&a;rows[1]=&c;row_count=2;
    assert(!archive_properties(0)&&!opens);selected[1]=1;assert(archive_properties(0)&&opens==1&&!allocs&&destroyed==1&&!menu_command_running&&icon_set==1);
    assert(!lstrcmpW(displayed[0],L"c.pdf")&&!lstrcmpW(displayed[1],L"PDF-Dokument")&&!lstrcmpW(displayed[2],L"C:\\test.7z")&&!lstrcmpW(displayed[3],L"1 KB (7 Bytes)")&&!lstrcmpW(displayed[4],L"1 KB (9 Bytes)")&&!lstrcmpW(displayed[6],L"30.11.2026 12:34:56")&&!lstrcmpW(displayed[9],L"RA")&&!lstrcmpW(displayed[10],L"Nein"));
    selected[1]=0;selected[0]=1;menu_command_running=1;assert(archive_properties(0)&&menu_command_running&&!allocs);assert(!lstrcmpW(displayed[3],L"2 KB (1.025 Bytes)")&&!lstrcmpW(displayed[5],L"1 Datei, 0 Ordner"));
    selected[1]=1;assert(archive_properties(0)&&!allocs&&opens==3&&destroyed==2);assert(!lstrcmpW(displayed[0],L"2 Elemente")&&!lstrcmpW(displayed[3],L"2 KB (1.032 Bytes)")&&!lstrcmpW(displayed[5],L"2 Dateien, 1 Ordner"));
    tabs[0].pending_archive=(void*)1;assert(!archive_properties(0)&&opens==3);tabs[0].pending_archive=NULL;
    fail_alloc=1;assert(!archive_properties(0)&&errors==1&&!allocs);fail_alloc=0;
    fail_sheet=1;assert(!archive_properties(0)&&errors==2&&!allocs&&menu_command_running);fail_sheet=0;
    puts("v34 properties UI: 23-control native dialog template, single/folder/multi-selection text, modal guard, no-selection/pending guard, icons and allocation/error cleanup passed (mock Win32).");return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    c=Path(d)/'mock.c'; exe=Path(d)/'mock'; c.write_text(mock+helpers+props+checks)
    subprocess.run(['clang','-std=c11','-O2','-fshort-wchar','-I',str(root/'include'),'-I',str(root/'src'),str(c),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
print('v34 integration: Eigenschaften last, Nach oben removed only from context menu, selection guard, native sheet, main-menu and Alt+Enter routing verified.')
