"""Exercise the production system-image-list and clipboard helpers with mock
Win32 APIs. Verify the archive transaction and native menu wiring separately.
This does not replace Windows or live 7-Zip integration testing."""
from pathlib import Path
import subprocess, tempfile
p=Path(__file__).resolve().parent.parent
ui=(p/'src/archive_ui_helpers.inc').read_text(); pane=(p/'src/archive_pane.inc').read_text(); edit=(p/'src/archive_edit_engine.inc').read_text()
icons=ui[ui.index('#define ARC_SHGFI_USEFILEATTRIBUTES'):ui.index('DLL HANDLE WINAPI GlobalAlloc')]
clip=ui[ui.index('static BOOL archive_copy_sha('):ui.index('/* Native, owner-modal')]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned short WCHAR;typedef const WCHAR *LPCWSTR;typedef WCHAR *LPWSTR;typedef int BOOL;typedef unsigned long long UINT_PTR;typedef unsigned UINT,DWORD;typedef intptr_t LPARAM;typedef void *HANDLE;
static int lstrlenW(LPCWSTR p){int n=0;while(p[n])n++;return n;}
static LPWSTR lstrcpynW(LPWSTR d,LPCWSTR s,int n){LPWSTR p=d;if(n){while(--n&&*s)*d++=*s++;*d=0;}return p;}
static int lstrcmpW(LPCWSTR p,LPCWSTR q){while(*p&&*p==*q){p++;q++;}return (int)*p-*q;}
static int up(int c){return c>='a'&&c<='z'?c-32:c;}
static int lstrcmpiW(LPCWSTR p,LPCWSTR q){while(*p&&up(*p)==up(*q)){p++;q++;}return up(*p)-up(*q);}
#include "archive_internal_policy.h"
#define ARC_NORMAL 0x80u
#define ARC_DIR 0x10u
#define SHGFI_SYSICONINDEX 0x4000u
#define SHGFI_SMALLICON 1u
#define ARC_LVM_FIRST 0x1000u
typedef struct {int iIcon;} FAV_FILEINFO;
typedef struct {BOOL directory;LPWSTR path;} ArcEntry;
typedef struct {HANDLE list;BOOL icons;} ArchiveView;
static int calls,attached,free_count,close_count,empty_count,set_count;
static int icon_failure,lock_failure,open_failure,empty_failure,set_failure;
static HANDLE mainwin=(HANDLE)3,system_icons=(HANDLE)4,clipboard;
static UINT_PTR SHGetFileInfoW(LPCWSTR path,DWORD attrs,FAV_FILEINFO *info,UINT size,UINT flags){assert(size==sizeof(*info));assert(flags==(0x4000u|1u|0x10u));calls++;
    if(icon_failure)return 0;assert(arc_prefix(path,L"Explorer2File")||!lstrcmpW(path,L"Ordner"));
    info->iIcon=attrs==ARC_DIR?9:!lstrcmpiW(path,L"Explorer2File.pdf")?17:!lstrcmpiW(path,L"Explorer2File.txt")?18:1;return (UINT_PTR)system_icons;}
static LPARAM SendMessageW(HANDLE list,UINT m,UINT w,LPARAM l){assert(list==(HANDLE)2&&m==0x1003u&&w==1&&l==(LPARAM)system_icons);attached++;return 0;}
static HANDLE GlobalAlloc(UINT flags,UINT_PTR n){assert(flags==2&&n==130);return malloc((size_t)n);}
static void *GlobalLock(HANDLE h){return lock_failure?NULL:h;}
static BOOL GlobalUnlock(HANDLE h){assert(h);return 1;}
static HANDLE GlobalFree(HANDLE h){free_count++;free(h);return NULL;}
static BOOL OpenClipboard(HANDLE h){assert(h==mainwin);return !open_failure;}
static BOOL CloseClipboard(void){close_count++;return 1;}
static BOOL EmptyClipboard(void){empty_count++;if(empty_failure)return 0;if(clipboard){free(clipboard);clipboard=NULL;}return 1;}
static HANDLE SetClipboardData(UINT fmt,HANDLE h){assert(fmt==13&&lstrlenW(h)==64);set_count++;if(set_failure)return NULL;clipboard=h;return h;}
'''
checks=r'''
int main(void){ArchiveView v={(HANDLE)2,0};archive_init_icons(&v);assert(v.icons&&attached==1&&calls==2);
    ArcEntry folder={1,(LPWSTR)L"docs"},pdf={0,(LPWSTR)L"docs\\a.PDF"},pdf2={0,(LPWSTR)L"docs\\b.pdf"},txt={0,(LPWSTR)L"readme.txt"},unknown={0,(LPWSTR)L"README"};
    assert(archive_file_icon(&folder)==9&&calls==2);assert(archive_file_icon(&pdf)==17&&calls==3);assert(archive_file_icon(&pdf2)==17&&calls==3);assert(archive_file_icon(&txt)==18&&calls==4);assert(archive_file_icon(&unknown)==1&&calls==4);
    system_icons=(HANDLE)5;archive_init_icons(&v);assert(attached==2&&calls==6);assert(archive_file_icon(&pdf)==17&&calls==7);
    icon_failure=1;assert(archive_file_icon(&(ArcEntry){0,(LPWSTR)L"sample.xyz"})==1&&calls==8);
    WCHAR sha[65];for(int i=0;i<64;i++)sha[i]='a';sha[64]=0;
    for(int mask=0;mask<16;mask++){lock_failure=!!(mask&1);open_failure=!!(mask&2);empty_failure=!!(mask&4);set_failure=!!(mask&8);int f=free_count,c=close_count,e=empty_count,s=set_count;
        BOOL ok=archive_copy_sha(sha);assert(ok==(mask==0));assert(free_count-f==!ok);assert(close_count-c==(!lock_failure&&!open_failure));assert(empty_count-e==(!lock_failure&&!open_failure));assert(set_count-s==(!lock_failure&&!open_failure&&!empty_failure));if(ok)assert(!lstrcmpW(clipboard,sha));}
    if(clipboard)free(clipboard);puts("v33 icons and clipboard: system list sharing, extension cache, fallback, CF_UNICODETEXT transfer and 16 failure/ownership combinations passed (mock Win32).");return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    c=Path(d)/'mock.c'; exe=Path(d)/'mock'; c.write_text(mock+icons+clip+checks)
    subprocess.run(['clang','-std=c11','-O2','-fshort-wchar','-I',str(p/'include'),'-I',str(p/'src'),str(c),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
# Source assertions cover the integration boundaries, not runtime semantics.
for label in ['Löschen','Neuer Ordner','Umbenennen','SHA256 Summe in Zwischenablage kopieren']:
    assert f'L"{label}"' in pane
assert 'archive_context_prepare(v))PostMessageW' in pane and 'UpdateWindow(v->list);v->context_generation=v->generation' in pane
assert 'ARC_LVS_SHAREIMAGELISTS|0x0001u' in pane and 'archive_init_icons(v);' in pane and 'i.image=archive_file_icon(e)' in pane
assert 'arc_edit_archive(exe,r->path,&r->stamp' in pane and 'arc_write_operation(tabs[slot].pending_archive->op)' in pane
assert 'arc_extract_inputs(exe,r->path,r->temp,r->inputs)' in pane and 'arc_hash_file(p,r->digest,&r->progress)&&arc_current_stamp' in pane
assert 'if(archive_copy_sha(r->digest))' in pane and 'CryptCreateHash(provider,0x800cu' in edit
assert 'arc_copy_file(archive,copy,0,progress,ARC_STAGE_COPY)' in edit
assert edit.index('arc_expected_edit(op,before')<edit.index('L"rn"')<edit.index('LPCWSTR test[]')<edit.index('arc_manifest_matches(expected,*result)')<edit.index('MoveFileExW(copy,archive')
assert 'if(created_copy)DeleteFileW(copy)' in edit and 'if(!arc_current_stamp(archive,stamp))goto done;' in edit
assert 'L"--",copy,inputs->path,target' in edit and 'L"-i@"' in edit and 'L"-spd"' in edit and 'L"-r-"' in edit
print('v33 integration: context command routing, selection paint, system icons, read-only checksum path, clone/test/manifest/commit guards passed (source checks).')
