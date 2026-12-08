"""Compile the actual native history resolver with mocked menu/COM state.
Verify production integration and the staged-write invariant separately."""
from pathlib import Path
import subprocess, tempfile
p=Path(__file__).resolve().parent.parent
menu=(p/'src/menu_impl.inc').read_text(); main=(p/'src/explorer2.c').read_text(); pane=(p/'src/archive_pane.inc').read_text(); engine=(p/'src/archive_engine.inc').read_text()
resolver=menu[menu.index('static UINT native_history_command('):menu.index('static void prepare_menu(')]
clean=menu[menu.index('static void clean_label('):menu.index('static BOOL label_eq(')]
mock=r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef unsigned short WCHAR;typedef const WCHAR *LPCWSTR;typedef int BOOL;typedef unsigned UINT;typedef long HRESULT;
#define S_OK 0
#define MF_SEPARATOR 0x800
#define MFS_DISABLED 3
static WCHAR upper(WCHAR c){if(c>='a'&&c<='z')return c-32;if(c==0xfc)return 0xdc;if(c==0xe4)return 0xc4;return c;}
static int lstrcmpiW(LPCWSTR a,LPCWSTR b){while(*a&&upper(*a)==upper(*b)){a++;b++;}return (int)upper(*a)-upper(*b);}
#include "menu_history_policy.h"
typedef struct {UINT wID,fType,fState;void *hSubMenu;} MENUITEMINFOW;
typedef struct {MENUITEMINFOW info;LPCWSTR caption,verb;const char *ansi;} Item;
static Item items[12];static int count;
typedef struct ContextMenu ContextMenu;
typedef struct {HRESULT (*GetCommandString)(ContextMenu*,UINT,UINT,void*,char*,UINT);} Vtbl;
struct ContextMenu{Vtbl *v;};
typedef struct {ContextMenu *cm;void *root;UINT first,limit;} NativeMenu;
static HRESULT getverb(ContextMenu *cm,UINT offset,UINT flags,void *reserved,char *out,UINT cap){(void)cm;(void)reserved;for(int i=0;i<count;i++)if(items[i].info.wID==100+offset){if(flags==4&&items[i].verb){WCHAR *s=(WCHAR*)out;LPCWSTR p=items[i].verb;while(cap--&&(*s++=*p++)){}return 0;}if(!flags&&items[i].ansi){strncpy(out,items[i].ansi,cap);return 0;}}return -1;}
static Vtbl vt={getverb};static ContextMenu cm={&vt};
static int GetMenuItemCount(void *root){(void)root;return count;}
static BOOL read_menu_item(void *root,UINT pos,MENUITEMINFOW *info,WCHAR *label,UINT cap){(void)root;*info=items[pos].info;LPCWSTR s=items[pos].caption;while(cap--&&(*label++=*s++)){}return 1;}
static BOOL native_valid(NativeMenu *m,UINT id){return m->cm&&id>=m->first&&id<m->limit;}
'''
checks=r'''
int main(void){NativeMenu m={&cm,items,100,112};
items[0]=(Item){{100,0,0,0},L"Rü&ckgängig: Verschieben\tStrg+Z",0,0};
items[1]=(Item){{101,0,0,0},L"&Wiederholen: Löschen",0,0};
items[2]=(Item){{102,0,0,0},L"Other caption",L"undo",0};
items[3]=(Item){{103,0,0,0},L"Other caption",0,"redo"};
items[4]=(Item){{104,0,0,0},L"Undoable",0,0};
items[5]=(Item){{99,0,0,0},L"Undo invalid",L"undo",0};
items[6]=(Item){{106,0,0,(void*)1},L"Undo submenu",L"undo",0};
items[7]=(Item){{107,MF_SEPARATOR,0,0},L"Undo separator",L"undo",0};count=8;
assert(native_history_command(&m,0)==102&&native_history_command(&m,1)==103);
for(int mask=0;mask<16;mask++){for(int i=0;i<4;i++)items[i].info.fState=(mask&(1<<i))?3:0;
UINT undo=!(mask&4)?102:!(mask&1)?100:0,redo=!(mask&8)?103:!(mask&2)?101:0;
assert(native_history_command(&m,0)==undo&&native_history_command(&m,1)==redo);}
m.root=0;assert(!native_history_command(&m,0)&&!native_history_command(&m,1));
puts("native history resolver: 32 live-state combinations, canonical precedence, localized captions, disabled/invalid/submenu rejection passed (mock COM).");return 0;}
'''
with tempfile.TemporaryDirectory() as d:
    src=Path(d)/'mock.c'; exe=Path(d)/'mock'; src.write_text(mock+clean+resolver+checks)
    subprocess.run(['clang','-std=c11','-fshort-wchar','-I',str(p/'include'),'-I',str(p/'src'),str(src),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
cmd=menu[menu.index('static BOOL original_menu_command('):]
assert cmd.index('if(id==28699||id==28704)')<cmd.index('if(is_edit(focus))')
assert 'if(id==28699||id==28704)return invoke_history(id==28704);' in cmd
assert 'if(desktop_history_dispatch(redo))return 1;' in menu
assert 'id==28699?WM_UNDO' not in cmd
assert 'native_history_command(&bg_menu,b->id==28704)' in menu
assert 'invoke_history(msg->wParam==\'Y\')' in main
assert 'ARC_LVN_COLUMNCLICK' in pane and 'ARC_LVM_SORTITEMS' in pane and 'arc_display_kb(e->size)' in pane
assert pane.index('archive_sort_rows(v);SendMessageW(v->list,ARC_WM_REDRAW,1')>pane.index('ARC_LVM_SETITEMTEXTW,inserted')
assert 'archive_progress_tick();' in main and 'archive_progress_show(slot);' in pane and 'msctls_progress32' in pane
assert 'CopyFileExW(src,dst,arc_copy_callback' in engine and 'CreatePipe(&rd,&wr' in engine and 'SetHandleInformation(rd,1u,0)' in engine
assert '__atomic_store_n' in engine and '__atomic_load_n' in engine and 'arc_progress_byte(&parser' in engine
update=engine[engine.index('static BOOL arc_update('):]
assert update.index('ARC_STAGE_COPY')<update.index('ARC_STAGE_COMPRESS')<update.index('ARC_STAGE_VERIFY')<update.index('ARC_STAGE_COMMIT')<update.index('MoveFileExW(copy,archive')
assert 'if(!arc_current_stamp(archive,stamp))goto done;' in update and 'if(created_copy)DeleteFileW(copy)' in update
print('v31 integration: real native command routing, keyboard edit isolation, column notification and refresh sort, progress worker/GUI lifecycle, copy-test-commit order passed.')
