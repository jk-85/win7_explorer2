"""Check both pane editors and exercise the address timer with a mock selection."""
from pathlib import Path
import subprocess
import tempfile

source = (Path(__file__).resolve().parents[1] / "src/explorer2.c").read_text()
assert "init_pane(root)||!init_pane(root+1)" in source
init = source.split("static BOOL init_pane(int slot){", 1)[1].split("\n}", 1)[0]
assert init.index("t->address=combo_edit(") < init.index("SHAutoComplete(t->address,")
assert init.count("SHAutoComplete(") == 1
assert "SHACF_FILESYS_DIRS|SHACF_AUTOSUGGEST_FORCE_ON|SHACF_AUTOAPPEND_FORCE_ON" in init

go = source.split("static void go_address(int slot,BOOL explicit_request){", 1)[1]
guard = go[go.index("    if(!explicit_request&&GetFocus()"):go.index("    if(!explicit_request&&!lstrcmpW")]
mock = r"""
#include <assert.h>
#include <stdint.h>
typedef unsigned DWORD;
typedef uintptr_t WPARAM, LPARAM;
typedef struct { int address; } Pane;
enum { EM_GETSEL = 0xb0 };
static int focus, navigated;
static DWORD first, last;
static int GetFocus(void){return focus;}
static void SendMessageW(int h,int msg,WPARAM start,LPARAM end){
    assert(h==focus && msg==EM_GETSEL);
    *(DWORD*)start=first;
    *(DWORD*)end=last;
}
static void browse(Pane *t,int explicit_request){
    const char *inputpath="C:/Windows";
    #define lstrlenW(s) __builtin_strlen(s)
""" + guard + r"""
    navigated++;
}
int main(void){
    Pane panes[]={{1},{2}};
    for(int i=0;i<2;i++){
        focus=panes[i].address;
        navigated=0;
        first=4; last=10;
        browse(&panes[i],0); assert(navigated==0); /* pending suffix */
        browse(&panes[i],1); assert(navigated==1); /* Enter */
        first=last;
        browse(&panes[i],0); assert(navigated==2); /* accepted */
        first=3; last=6;
        browse(&panes[i],0); assert(navigated==3); /* interior selection */
    }
}
"""
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "completion"
    subprocess.run(["clang", "-std=c11", "-x", "c", "-", "-o", exe],
                   input=mock, text=True, check=True)
    subprocess.run([exe], check=True)
