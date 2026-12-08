"""Mock the archive list's real Type visibility/restore logic."""
from pathlib import Path
import subprocess, tempfile
root=Path(__file__).resolve().parent.parent
s=(root/'src/archive_pane.inc').read_text()
fn=s[s.index('static BOOL archive_set_type_column('):s.index('static void archive_save_sort(')]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef int BOOL;typedef uint32_t DWORD,UINT;typedef uint16_t WCHAR;typedef const WCHAR *LPCWSTR;typedef WCHAR *LPWSTR;typedef intptr_t LPARAM;
typedef struct {int unused;} GUID;
typedef struct {struct {DWORD pid;} key;int direction;} SortColumn;
typedef struct {int sort_count;SortColumn sort[1];} FolderState;
typedef struct {UINT mask;int fmt,width;LPWSTR text;int textMax,subitem,image,order,cxMin,cxDefault,cxIdeal;} ArcLVColumn;
typedef struct {int list;LPCWSTR file,folder;BOOL type_visible,sort_descending;int sort_column;} ArchiveView;
#define ARC_LVM_FIRST 0x1000
#define ARC_LVM_INSERTCOLUMNW (ARC_LVM_FIRST+97)
static int column_count=2,fail_insert,fail_delete,insertions,deletions,lookup_slot;static DWORD prefs[2][2];static int sort_pid=2;
static LPCWSTR ui_text(LPCWSTR s){return s;}
static LPARAM SendMessageW(int list,UINT m,UINT w,LPARAM l){assert(list==1&&w==2);if(m==ARC_LVM_INSERTCOLUMNW){ArcLVColumn *c=(ArcLVColumn*)l;assert(c->subitem==2&&c->mask==15&&c->width==145&&column_count==2);if(fail_insert)return -1;column_count++;insertions++;return 2;}assert(m==ARC_LVM_FIRST+28&&column_count==3&&!l);if(fail_delete)return 0;column_count--;deletions++;return 1;}
static BOOL folder_state_key(WCHAR key[68],int slot,WCHAR kind,LPCWSTR file,LPCWSTR sub,void *fallback){assert(kind=='A'&&file&&!fallback);key[0]=(WCHAR)(slot+1);key[1]=(WCHAR)(*sub!=0);lookup_slot=slot;return 1;}
static DWORD load_type_columns(LPCWSTR k){return prefs[k[0]-1][k[1]];}
static BOOL folder_state_load(LPCWSTR k,FolderState*s){assert(k[0]==lookup_slot+1);s->sort_count=1;s->sort[0].key.pid=sort_pid;s->sort[0].direction=-1;return 1;}
'''
main=r'''
int main(void){
    ArchiveView v={.list=1,.file=L"archive.7z",.folder=L""};
    archive_restore_sort(0,&v);assert(!v.type_visible&&column_count==2&&v.sort_column==2&&v.sort_descending);
    prefs[0][0]=1;archive_restore_sort(0,&v);assert(v.type_visible&&column_count==3&&insertions==1);
    archive_restore_sort(0,&v);assert(insertions==1);
    v.folder=L"child";archive_restore_sort(0,&v);assert(!v.type_visible&&column_count==2&&deletions==1);
    v.folder=L"";archive_restore_sort(1,&v);assert(!v.type_visible&&column_count==2);
    sort_pid=1;archive_restore_sort(0,&v);assert(v.type_visible&&v.sort_column==1&&v.sort_descending);
    fail_delete=1;assert(!archive_set_type_column(&v,0)&&v.type_visible&&column_count==3);fail_delete=0;
    assert(archive_set_type_column(&v,0)&&!v.type_visible);fail_insert=1;assert(!archive_set_type_column(&v,1)&&!v.type_visible&&column_count==2);
    puts("Archive Type column: hidden default, per-folder and per-pane restore, idempotency, hidden Type sort, list failures passed.");
    return 0;
}
'''
assert 'save_type_columns(key,v->type_visible?1u:0u)' in s
assert 'archive_type_cell(v,inserted,e)' in s
assert 'archive_restore_sort(slot,v);tabs[slot].search_address_locked' in s
assert 'archive_type_menu(slot,msg.pt)' in (root/'src/explorer2.c').read_text()
with tempfile.TemporaryDirectory() as d:
    c=Path(d)/'archive_type.c'; exe=Path(d)/'archive_type'; c.write_text(mock+fn+main)
    subprocess.run(['clang','-std=c11','-fshort-wchar','-fsanitize=address,undefined',str(c),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
