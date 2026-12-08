"""Verify native help menu insertion, the dialog template and example queries.
Windows calls are mocked; this does not verify actual GUI rendering."""
from pathlib import Path
import subprocess, tempfile, re
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts'))
from read_resources import menu
root=Path(__file__).resolve().parent.parent
read=lambda n:(root/n).read_text()
main,menus,help_src,helpers=map(read,['src/explorer2.c','src/menu_impl.inc','src/search_help.inc','src/archive_ui_helpers.inc'])
id=int(re.search(r'#define ID_AQS_HELP (\d+)',main)[1]);assert id==253
assert '#include "search_help.inc"\n#include "menu_impl.inc"' in main
assert 'case ID_AQS_HELP:show_search_help();break;' in main
assert 'find_menu_id(menu_root,33024,NULL,NULL,&help_info)' in menus
assert 'InsertMenuItemW(help_info.hSubMenu,0,1,&help_item)' in menus
assert 'help_item.wID=ID_AQS_HELP' in menus
assert 'case 28817:' not in menus and 'if(msg->wParam==VK_F1){help();return 1;}' in main
b=bytes(int(x,16) for x in re.findall(r'0x([0-9a-f]{2})\b',read('include/original_menu.h').split('original_menu_template[] = {')[1]))
base=menu(b)
assert next(x for x in base if x['id']==33024)['children'][0]['id']==41218
assert all(x['id']!=id for n in base for x in n['children'])
assert not any(x in help_src for x in ['search_execute(', 'search_set_text(', 'tabs[', 'ShellExecuteW(', 'go_address('])
helpers=helpers[helpers.index('static __declspec(align(4))'):helpers.index('static LPARAM WINAPI arc_name_proc')].replace('__declspec(align(4))','_Alignas(4)').replace('static LPWSTR arc_dialog_name;','')
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint16_t WCHAR;typedef const WCHAR *LPCWSTR;typedef WCHAR *LPWSTR;
typedef int BOOL;typedef unsigned DWORD,UINT;typedef uintptr_t WPARAM;typedef intptr_t LPARAM;typedef int HWND,HINSTANCE;
#define WINAPI
#define WS_CHILD 0x40000000u
#define WS_VISIBLE 0x10000000u
#define WS_TABSTOP 0x00010000u
#define WS_BORDER 0x00800000u
#define WM_CLOSE 0x10u
#define WM_COMMAND 0x111u
#define EM_SETSEL 0xb1u
#define SEARCH_CAP 1024
static HWND mainwin=1;static HINSTANCE instance=2;static BOOL menu_command_running;
static int missing,fail_text,fail_dialog,close_msg,initial_focus,ends,ended,shown,fallback;
static LPCWSTR displayed;
static int lstrlenW(LPCWSTR s){int n=0;while(s[n])n++;return n;}
static int eq(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b)a++,b++;return *a==*b;}
static int contains(LPCWSTR text,LPCWSTR token){for(;*text;text++){int i=0;while(token[i]&&text[i]==token[i])i++;if(!token[i])return 1;}return 0;}
static HWND GetDlgItem(HWND h,int id){assert(h==3);return missing==id?0:id;}
static BOOL SetWindowTextW(HWND h,LPCWSTR text){assert(h==101);displayed=text;return !fail_text;}
static LPARAM SendMessageW(HWND h,UINT m,WPARAM w,LPARAM l){assert(h==101&&m==EM_SETSEL&&w==0&&l==0);return 0;}
static HWND SetFocus(HWND h){initial_focus=h;return 0;}
static BOOL EndDialog(HWND h,LPARAM result){assert(h==3);ends++;ended=(int)result;return 1;}
static int MessageBoxW(HWND h,LPCWSTR text,LPCWSTR title,UINT flags){assert(h==1&&text&&title&&flags==0x40&&menu_command_running);fallback++;return 1;}
typedef LPARAM (*Proc)(HWND,UINT,WPARAM,LPARAM);
static LPARAM DialogBoxIndirectParamW(HINSTANCE,const void*,HWND,Proc,LPARAM);
static int lstrcmpW(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b)a++,b++;return *a-*b;}
#include "localization.h"
#include "search_filters.h"
'''
checks=r'''
static unsigned skip(const WCHAR *p,unsigned at){while(p[at])at++;return at+1;}
static LPARAM DialogBoxIndirectParamW(HINSTANCE inst,const void *data,HWND owner,Proc proc,LPARAM l){
    assert(inst==2&&owner==1&&menu_command_running&&l==0);shown++;
    const WCHAR *p=data;assert(p==arc_dialog_template&&p[4]==2&&p[7]==340&&p[8]==246);
    unsigned at=11;assert(eq(p+at,ui_text(L"Explorer2 – Hilfe zu AQS-Suchfiltern")));at=skip(p,at);assert(p[at++]==9&&eq(p+at,L"Segoe UI"));at=skip(p,at);
    for(int i=0;i<2;i++){
        if(at&1)at++;
        DWORD style=p[at]|((DWORD)p[at+1]<<16);int id=p[at+8];assert(p[at+4]+p[at+6]<=340&&p[at+5]+p[at+7]<=246);at+=9;
        if(i==0){assert(id==101&&eq(p+at,L"Edit"));assert((style&0x00200844u)==0x00200844u&&(style&WS_TABSTOP));assert(!(style&0x80));at=skip(p,at);assert(!p[at++]);}
        else{assert(id==1&&eq(p+at,L"Button")&&(style&1u));at=skip(p,at);assert(eq(p+at,ui_text(L"Schließen")));at=skip(p,at);}
        assert(!p[at++]);
    }assert(at==arc_dialog_words&&at<1024);
    if(fail_dialog)return -1;
    LPARAM r=proc(3,0x110,0,0);
    if(missing||fail_text){assert(r==1&&ended==-1&&ends==1);return -1;}
    assert(!r&&initial_focus==1&&displayed==UI(search_help_text,search_help_text_en));
    assert(!proc(3,WM_COMMAND,999,0));
    assert(proc(3,close_msg==0?WM_CLOSE:WM_COMMAND,close_msg,0));assert(ends==1&&ended==1);return 1;
}
int main(void){
    for(int lang=0;lang<2;lang++){ui_english=lang;missing=fail_dialog=fail_text=shown=fallback=0;
    for(int i=0;i<3;i++){close_msg=i;ends=0;menu_command_running=i%2;show_search_help();assert(menu_command_running==i%2&&ends==1&&fallback==0);}
    for(int i=0;i<4;i++){missing=i==0?101:i==1?1:0;fail_text=i==2;fail_dialog=i==3;ends=0;show_search_help();assert(!menu_command_running);}
    assert(shown==7&&fallback==4);}
    ui_english=0;
    const LPCWSTR date[]={L"DateModified:20.05.2023",L"DateModified:01.05.2023..31.05.2023",L"DateModified:>=20.05.2023",L"DateModified:<20.05.2023",L"DateModified:>20.05.2023",L"DateModified:<=20.05.2023",L"*.pdf DateModified:20.05.2023",L"*.pdf DateModified:01.05.2023..31.05.2023 Size:>1MB"};
    WCHAR rest[SEARCH_CAP];SearchDateBounds bounds;
    for(int i=0;i<8;i++){assert(contains(search_help_text,date[i]));assert(sf_date_plan(date[i],rest,SEARCH_CAP,&bounds)==1);}
    const LPCWSTR sizes[]={L"Size:>100MB",L"Size:<1MB",L"Size:10KB..20KB",L"Size:>=5GB",L"*.mp4 Size:>100MB"};
    WCHAR native[SEARCH_NATIVE_CAP];for(int i=0;i<5;i++){assert(contains(search_help_text,sizes[i]));assert(sf_normalize(sizes[i],native,SEARCH_NATIVE_CAP,1)&&contains(native,L"System.Size:"));}
    assert(contains(search_help_text,L"7z-Archivs")&&contains(search_help_text,L"650 ms"));
    puts("v39 help: menu anchor, native read-only scrolling dialog, 3 close paths, 4 fallback paths, 8 date examples and 5 size query aliases verified (mock Win32).");
}
'''
with tempfile.TemporaryDirectory() as t:
    p=Path(t)/'test.c'; p.write_text(mock+helpers+help_src+checks); exe=Path(t)/'test'
    subprocess.run(['clang','-std=c11','-fshort-wchar','-fsanitize=address,undefined','-I',str(root/'include'),'-I',str(root/'src'),str(p),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
