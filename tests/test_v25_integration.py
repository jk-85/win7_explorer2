"""Verify v25 changes are scoped and the explicit archive-address gate works."""
from pathlib import Path
import subprocess, tempfile
p = Path(__file__).resolve().parent.parent
s = (p / 'src/explorer2.c').read_text()
menu = (p / 'src/menu_impl.inc').read_text()
nav = (p / 'src/async_navigation.inc').read_text()
prod = '\n'.join(f.read_text() for f in list((p/'src').iterdir()) + list((p/'include').iterdir()) if f.suffix in {'.c','.h','.inc'} and not f.name.startswith('test_'))
assert 'Dunkles Design' not in prod and 'dark_design' not in prod
assert 'ID_SCROLL_CURSOR_YES' not in prod and 'ID_SCROLL_CURSOR_NO' not in prod
assert 'AppendMenuW(tools_info.hSubMenu,MF_STRING,ID_SCROLL_CURSOR,L"Fenster unter Cursor scrollen")' in menu
assert 'save_scroll_preference(!scroll_under_cursor)' in s
assert 'queue_address_nav(slot,t->expanded,explicit_request)' in s
assert 'r->open_archive=0;' in nav
assert 'if(FAILED(base->result)||!r->target)' in nav
assert nav.index('if(FAILED(base->result)||!r->target)', nav.index('static void nav_finish')) < nav.index('if(r->open_archive&&visible(slot)') < nav.index('if(t->busy)', nav.index('static void nav_finish'))
assert 'cancel_archive(self->index)' in s and 'cancel_nav_request(slot);cancel_archive(slot)' in s
assert 'install_archive_site(slot);' in s and 'remove_archive_site(t);' in s
start = nav.index('static BOOL queue_address_nav(')
fn = nav[start:]
mock = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef int BOOL;typedef uint16_t WCHAR;typedef const WCHAR *LPCWSTR;typedef WCHAR *LPWSTR;
static int lstrlenW(LPCWSTR s){int i=0;while(s[i])i++;return i;}
static int lstrcmpW(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b){a++;b++;}return *a-*b;}
#define lstrcmpiW lstrcmpW
#include "archive_open_policy.h"
#include "search_policy.h"
typedef struct {BOOL open_archive,open_archive_folder;} NavRequest;
static NavRequest requests[2];static struct {NavRequest *pending_nav;} tabs[2];
static BOOL fail;
static BOOL queue_nav(int slot,LPCWSTR path,void *pidl,int resolve,int address,void *favorite,int flags,int initial){assert(slot>=0&&slot<2&&path&&!pidl&&!resolve&&address&&!favorite&&!flags&&!initial);if(fail)return 0;tabs[slot].pending_nav=&requests[slot];requests[slot].open_archive=0;return 1;}
'''
main = r'''
int main(void){
    static const LPCWSTR paths[]={L"C:\\folder\\file.7z",L"\\\\Server\\Share\\file.7Z",L"C:\\folder\\file.zip",L"C:\\folder\\file.7z.exe",L"relative.7z",L"C:\\folder\\file.7z\\",L"C:\\folder",L"C:\\folder with spaces\\file.7z",L"C:\\folder\\file.7z\\sub",L"\\\\server\\share\\file.7Z\\sub\\nested",L"C:\\folder\\file.zip\\sub"};
    unsigned n=0;for(int slot=0;slot<2;slot++)for(int k=0;k<11;k++)for(int explicit_request=0;explicit_request<2;explicit_request++)for(fail=0;fail<2;fail++){
        requests[slot].open_archive=0;requests[slot].open_archive_folder=0;assert(queue_address_nav(slot,paths[k],explicit_request)==!fail);assert(requests[slot].open_archive==(!fail&&explicit_request&&(k==0||k==1||k==7)));assert(requests[slot].open_archive_folder==(!fail&&explicit_request&&(k==8||k==9)));n++;
    }printf("v25 integration: dark removal, direct scroll checkbox, site lifetime wiring, and %u explicit-address gating cases passed.\n",n);return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    c=Path(d)/'gate.c'; exe=Path(d)/'gate'; c.write_text(mock+fn+main)
    subprocess.run(['clang','-std=c11','-O2','-fshort-wchar','-I',str(p/'include'),'-I',str(p/'src'),str(c),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
