"""Exercise the production language catalog, native-menu matching, menu labels
and exclusive check marks, and per-user settings with mock Win32 APIs."""
from pathlib import Path
import re, subprocess, tempfile
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts'))
from read_resources import menu
p=Path(__file__).resolve().parent.parent
read=lambda n:(p/n).read_text()
s=read('src/menu_impl.inc'); main=read('src/explorer2.c')
assert 'case 28817:' not in s
assert 'if(id==ID_LANGUAGE_DE||id==ID_LANGUAGE_EN){change_language(id==ID_LANGUAGE_EN);return;}' in main
assert main.index('load_language_preference();')<main.index('OleInitialize(NULL)',main.index('load_language_preference();'))
assert 'AppendMenuW(language,MF_STRING,ID_LANGUAGE_DE,L"Deutsch")' in s
assert 'AppendMenuW(language,MF_STRING,ID_LANGUAGE_EN,L"Englisch")' in s
assert 'lang.hSubMenu=language' in s and 'InsertMenuItemW(tools_info.hSubMenu,GetMenuItemCount(tools_info.hSubMenu),1,&lang)' in s
b=bytes(int(x,16) for x in re.findall(r'0x([0-9a-f]{2})\b',read('include/original_menu.h').split('original_menu_template[] = {')[1]))
def ids(items):
    for i in items:
        if i['id'] and not (i['type']&0x800): yield i['id']
        yield from ids(i.get('children') or [])
labels={int(x) for x in re.findall(r'\{(\d+),L"',read('include/localization.h'))}
assert set(ids(menu(b)))<=labels, set(ids(menu(b)))-labels
assert {243,244,253,254,255,256}<=labels
assert 28817 not in labels
matching=s[s.index('static void clean_label('):s.index('static BOOL find_menu_label(')]
menu_ui=s[s.index('static void update_language_menu_checks(void){'):s.index('static BOOL install_menu(')]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint16_t WCHAR;typedef const WCHAR *LPCWSTR;typedef WCHAR *LPWSTR;typedef int BOOL,LONG,HMENU;typedef unsigned DWORD,UINT;
#define FAVORITE_HKCU 1
#define ID_LANGUAGE_DE 254
#define ID_LANGUAGE_EN 255
#define MIIM_STRING 64u
static int lstrcmpW(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b)a++,b++;return *a-*b;}
static int fold(WCHAR c){return c>=L'A'&&c<=L'Z'?c+32:c;}
static int lstrcmpiW(LPCWSTR a,LPCWSTR b){while(*a&&fold(*a)==fold(*b))a++,b++;return fold(*a)-fold(*b);}
#include "localization.h"
static const WCHAR scroll_settings_key[]=L"Software\\Explorer2";
static DWORD stored;static int missing=1,write_error,bad_size;
static unsigned short windows_ui=0x0407;
static unsigned short GetUserDefaultUILanguage(void){return windows_ui;}
static LONG RegGetValueW(int h,LPCWSTR key,LPCWSTR name,DWORD flags,void *type,void *data,DWORD *size){assert(h==1&&!lstrcmpW(key,L"Software\\Explorer2")&&!lstrcmpW(name,L"LanguageEnglish")&&flags==0x10&&!type&&*size==4);if(missing)return 2;*(DWORD*)data=stored;*size=bad_size?2:4;return 0;}
static LONG RegSetKeyValueW(int h,LPCWSTR key,LPCWSTR name,DWORD type,const void *data,DWORD size){assert(h==1&&!lstrcmpW(key,L"Software\\Explorer2")&&!lstrcmpW(name,L"LanguageEnglish")&&type==4&&size==4);if(write_error)return 5;missing=0;stored=*(const DWORD*)data;return 0;}
#include "language_preferences.inc"
typedef struct {UINT fMask;LPWSTR dwTypeData;} MENUITEMINFOW;
static HMENU menu_root=1;static LPCWSTR visible[65536];static BOOL checks[256];static unsigned edits;
static BOOL find_menu_id(HMENU menu,UINT id,HMENU *parent,UINT *position,MENUITEMINFOW *info){assert(menu==1&&id<65536);*parent=1;*position=id;*info=(MENUITEMINFOW){0};return 1;}
static BOOL SetMenuItemInfoW(HMENU parent,UINT position,BOOL bypos,MENUITEMINFOW *info){assert(parent==1&&bypos&&info->fMask==MIIM_STRING);visible[position]=info->dwTypeData;edits++;return 1;}
static void menu_state(UINT id,BOOL enabled,BOOL checked){assert(enabled&&(id==254||id==255));checks[id]=checked;}
'''
checks=r'''
int main(void){
    const unsigned short locales[]={0x0407,0x0807,0x0c07,0x1007,0x1407,0x0409,0x0809,0x040c,0x0411};
    for(unsigned i=0;i<sizeof(locales)/sizeof(*locales);i++){windows_ui=locales[i];load_language_preference();assert(ui_english==(i>=5));}
    windows_ui=0x0409;load_language_preference();assert(ui_english);
    for(int i=0;i<6;i++){
        ui_english=i%2;edits=0;localize_frame_menu();assert(checks[254]==!ui_english&&checks[255]==ui_english);
        assert(edits==sizeof(ui_menu_labels)/sizeof(ui_menu_labels[0]));
        for(unsigned j=0;j<edits;j++){const UiMenuLabel *l=&ui_menu_labels[j];assert(!lstrcmpW(visible[l->id],ui_english?l->en:l->de));assert(frame_label_eq(l->de,l->en));assert(frame_label_eq(l->en,l->de));}
        assert(!frame_label_eq(L"Copy",L"Paste"));assert(frame_label_eq(L"&Open",L"Öffnen"));
        assert(!lstrcmpW(ui_text(L"Bereit"),ui_english?L"Ready":L"Bereit"));
        assert(!lstrcmpW(ui_text(L"C:\\User\\Datei"),L"C:\\User\\Datei"));
        assert(save_language_preference());BOOL selected=ui_english;ui_english=!selected;load_language_preference();assert(ui_english==selected);
    }
    windows_ui=0x0409;stored=0;load_language_preference();assert(!ui_english);
    windows_ui=0x0407;stored=1;load_language_preference();assert(ui_english);
    for(int i=0;i<2;i++){windows_ui=i?0x0409:0x0407;stored=2;load_language_preference();assert(ui_english==i);stored=1;bad_size=1;load_language_preference();assert(ui_english==i);bad_size=0;}
    write_error=1;ui_english=0;assert(!save_language_preference()&&stored==1);
    puts("Bilingual menus, mutually exclusive check marks, native caption matching, language round trips, Windows display-language default and registry error handling passed (mock Win32).");
    return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    c=Path(d)/'language.c'; exe=Path(d)/'language'; c.write_text(mock+matching+menu_ui+checks)
    subprocess.run(['clang','-std=c11','-O1','-fshort-wchar','-fsanitize=address,undefined','-I',str(p/'include'),'-I',str(p/'src'),str(c),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
