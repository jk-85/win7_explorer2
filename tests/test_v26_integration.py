"""Check production integration and exercise real periodic refresh guards."""
from pathlib import Path
import subprocess, tempfile
p=Path(__file__).resolve().parent.parent
s=(p/'src/shared_tree.inc').read_text(); main=(p/'src/explorer2.c').read_text(); tree=(p/'src/async_tree.inc').read_text(); reorder=(p/'src/favorite_reorder.inc').read_text()
assert 'save_favorite_order();' in reorder and 'if(restore_saved_favorite_order())favorites_manual_order=1;else retain_favorite_order();' in s
assert s.index('if(restore_saved_favorite_order())') < s.index('fill_favorites(expanded,r->root)')
assert 'tree_pending_direct=n->portable_branch;' in s and 'queue_nav(slot,NULL,pidl,!direct,0,fav,0,0)' in s
assert 'async_poll();archive_progress_tick();poll_view_wheel();poll_folder_views();poll_computer_tree();sync_tree_scroll();update_item_counts();' in main
assert 'r->job.lane=ASYNC_TREE;' in tree and 'n->load_job)return 0;' in tree
fn=s[s.index('static void poll_computer_tree(void)'):s.index('static void expand_node(HANDLE node)')]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef void *HANDLE;typedef uint32_t DWORD;typedef int BOOL;
typedef struct {BOOL loaded;void *load_job;} NavNode;
static NavNode node={1,0};static HANDLE tree_host=(HANDLE)1,computer_node=&node;
static int closing,mutating,navigation_depth,tree_syncing,menu_loop,menu_preparing,menu_command_running,visible=1,expanded=1,queued;
static DWORD computer_poll_tick,now;
static NavNode *tree_node(HANDLE h){return h;}
static BOOL IsWindowVisible(HANDLE h){assert(h==tree_host);return visible;}
static BOOL tree_expanded(HANDLE h){assert(h==computer_node);return expanded;}
static DWORD GetTickCount(void){return now;}
static BOOL queue_tree_request(HANDLE h,BOOL expand,BOOL refresh){assert(h==computer_node&&!expand&&refresh);queued++;node.load_job=(void*)2;return 1;}
'''
test=r'''
int main(void){
    unsigned n=0;
    for(int mask=0;mask<4096;mask++){
        closing=mask&1;mutating=mask&2;navigation_depth=mask&4;tree_syncing=mask&8;menu_loop=mask&16;menu_preparing=mask&32;menu_command_running=mask&64;visible=!(mask&128);expanded=!(mask&256);node.loaded=!(mask&512);node.load_job=mask&1024?(void*)1:0;computer_node=mask&2048?0:&node;computer_poll_tick=0;now=5000;queued=0;poll_computer_tree();assert(queued==(mask==0));n++;
    }
    closing=mutating=navigation_depth=tree_syncing=menu_loop=menu_preparing=menu_command_running=0;visible=expanded=node.loaded=1;node.load_job=0;computer_node=&node;queued=0;computer_poll_tick=0xfffffff0;now=computer_poll_tick+4999;poll_computer_tree();assert(!queued);now++;poll_computer_tree();assert(queued==1);now+=60000;poll_computer_tree();assert(queued==1);node.load_job=0;computer_poll_tick=now;poll_computer_tree();assert(queued==1);now+=5000;poll_computer_tree();assert(queued==2);
    printf("v26 integration: %u poll guard combinations, wraparound, nonoverlapping refresh, Favorites save/restore and direct device navigation wiring passed.\n",n);return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    c=Path(d)/'poll.c';exe=Path(d)/'poll';c.write_text(mock+fn+test)
    subprocess.run(['clang','-std=c11','-O2',str(c),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
