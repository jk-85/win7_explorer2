"""Verify native-only view integration and exercise the real layout/focus functions on a host."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parent.parent
source = (root / 'src/explorer2.c').read_text()
production = '\n'.join(p.read_text() for p in list((root/'src').iterdir()) + list((root/'include').iterdir())
                       if p.suffix in ('.c', '.inc', '.h') and not p.name.startswith('test_'))
for forbidden in ('parent_row', 'parent_presentation', 'WM_APP_PARENT_', 'parent_layout_pending',
                  'clone_count_selected', 'clone_folder_view', 'Windows-Ordneransicht verwenden'):
    assert forbidden not in production, forbidden
assert 'CoCreateInstance(&CLSID_ExplorerBrowser' in source
assert 'initial_path' not in source
assert 'create_browser(root,&FOLDERID_Computer)' in source
assert 'create_browser(root+1,&FOLDERID_Computer)' in source
assert 'GetCurrentView(tabs[active].browser,&IID_IShellView' in source
assert 'if(!altkey&&!ctrlkey&&msg->wParam==VK_F6)' in source
assert 'focus_file_pane(other_file_pane(active))' in source
assert not (root / 'src/parent_row.inc').exists()

def function(start, after):
    return source[source.index(start):source.index(after,source.index(start))]

layout = function('static void layout_pane(', 'static void stop_split_drag(void);')
focus = function('static BOOL focus_next_control(', 'static BOOL handle_keys(')
mock = r'''
#include <assert.h>
#include <stdio.h>
#include <stddef.h>
#include "splitter_layout.h"
#include "address_layout.h"
#include "focus_policy.h"
typedef int HWND, BOOL;
typedef struct {int left,top,right,bottom;} RECT;
typedef struct Browser Browser;
typedef struct {int (*SetRect)(Browser*,void*,RECT);} Vtable;
struct Browser {Vtable *v; int slot;};
typedef struct {HWND host,address,back,forward,up,new_folder_button,view_button,address_box,search_box;int initialized;Browser *browser;} Pane;
static RECT boxes[32], browser_boxes[2];
static int set_rect_calls[2];
static int set_rect(Browser *b,void *defer,RECT r){assert(!defer);browser_boxes[b->slot]=r;set_rect_calls[b->slot]++;return 0;}
static Vtable v={set_rect};static Browser browsers[]={{&v,0},{&v,1}};
static Pane tabs[]={{22,7,4,5,6,9,10,7,8,1,&browsers[0]}, {23,15,12,13,14,17,18,15,16,1,&browsers[1]}};
static HWND tabbar=1,tree_top_scroll=2,tree_host=3,focused;
static int status_visible,tabbar_visible=1,active,disabled,hidden,last_pane=-1;
static void archive_resize(int slot){(void)slot;}
static int valid(int slot){return slot>=0&&slot<2;}
static int root_of(int slot){return slot&~1;}
static void MoveWindow(HWND h,int x,int y,int w,int height,int redraw){assert(h>0&&h<32&&redraw);boxes[h]=(RECT){x,y,x+w,y+height};}
static void GetClientRect(HWND h,RECT *r){RECT a=boxes[h];*r=(RECT){0,0,a.right-a.left,a.bottom-a.top};}
static int IsWindowVisible(HWND h){return h&&h!=hidden;}
static int IsWindowEnabled(HWND h){return h&&h!=disabled;}
static HWND pane_view_window(int slot){return slot?19:11;}
static HWND GetFocus(void){return focused;}
static int IsChild(HWND h,HWND c){return (h==11&&c==25)||(h==19&&c==26);}
static void SetFocus(HWND h){focused=h;last_pane=-1;}
static void sync_pane(HWND h){(void)h;}
static void focus_file_pane(int slot){focused=pane_view_window(slot);last_pane=slot;active=slot;}
'''
main = r'''
int main(void){
    _Static_assert(STATUS_HEIGHT==24,"single-line status height");
    unsigned layouts=0,steps=0;
    for(int shown=0;shown<2;shown++)for(int s=0;s<2;s++)for(int slot=0;slot<2;slot++)for(int w=SPLITTER_MIN_PANE;w<=7680;w+=25)for(int h=80;h<=2160;h+=40){
        tabbar_visible=shown;status_visible=s;int prior=set_rect_calls[slot];layout_pane(slot,31,w,h);
        int height=h-CONTENT_TOP_FOR(shown)-CONTENT_BOTTOM(s);if(height<1)height=1;
        RECT r=browser_boxes[slot];assert(set_rect_calls[slot]==prior+1);
        assert(r.left==0&&r.top==0&&r.right==w&&r.bottom==height);
        assert(boxes[tabs[slot].host].top==CONTENT_TOP_FOR(shown)&&boxes[tabs[slot].host].bottom==CONTENT_TOP_FOR(shown)+height);
        Pane *t=&tabs[slot];
        assert(boxes[t->address_box].top==boxes[t->search_box].top&&boxes[t->address_box].bottom==boxes[t->search_box].bottom);
        assert(boxes[t->back].left==31&&boxes[t->forward].left==boxes[t->back].right+ADDRESS_BUTTON_GAP);
        assert(boxes[t->up].left==boxes[t->forward].right+ADDRESS_BUTTON_GAP);
        assert(boxes[t->new_folder_button].left==boxes[t->up].right+ADDRESS_BUTTON_GAP);
        assert(boxes[t->view_button].left==boxes[t->new_folder_button].right+ADDRESS_BUTTON_GAP);
        assert(boxes[t->address_box].left==boxes[t->view_button].right+ADDRESS_BUTTON_GAP);
        assert(boxes[t->search_box].left==boxes[t->address_box].right+ADDRESS_BUTTON_GAP&&boxes[t->search_box].right==31+w);layouts++;
    }
    tabs[0].initialized=0;int prior=set_rect_calls[0];layout_pane(0,0,SPLITTER_MIN_PANE,200);assert(set_rect_calls[0]==prior);tabs[0].initialized=1;
    for(int shown=0;shown<2;shown++)for(int d=0;d<20;d++)for(int h=0;h<20;h++)for(int rev=0;rev<2;rev++){
        tabbar_visible=shown;disabled=d;hidden=h;int expected[19],n=0;if(shown&&d!=1&&h!=1)expected[n++]=1;
        if(h!=3){if(d!=2&&h!=2)expected[n++]=2;expected[n++]=3;}
        const int order[]={4,5,6,9,10,7,8,11,12,13,14,17,18,15,16,19};
        for(int i=0;i<16;i++)if(order[i]!=d&&order[i]!=h)expected[n++]=order[i];
        for(int at=-1;at<n;at++){
            focused=at<0?0:expected[at];active=0;last_pane=-1;
            int next=focus_next_index(n,at,rev);assert(focus_next_control(rev));assert(focused==expected[next]);
            assert(last_pane==(focused==11?0:focused==19?1:-1));steps++;
        }
    }
    tabbar_visible=1;disabled=hidden=0;focused=25;assert(focus_next_control(0)&&focused==12);
    focused=26;assert(focus_next_control(1)&&focused==16);
    assert(other_file_pane(0)==1&&other_file_pane(1)==0);
    printf("Native view rollback: %u full-client layout cases and %u TAB/Shift+TAB focus cases passed; no synthetic row or custom view.\n",layouts,steps);
}
'''
with tempfile.TemporaryDirectory() as tmp:
    c=Path(tmp)/'native.c';exe=Path(tmp)/'native'
    c.write_text(mock+layout+focus+main)
    subprocess.run(['clang','-std=c11','-O2','-I',str(root/'include'),'-I',str(root/'src'),str(c),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
