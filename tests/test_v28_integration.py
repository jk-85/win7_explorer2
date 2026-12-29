"""Compile actual drag-hover and cleanup code against nonblocking mock targets."""
from pathlib import Path
import subprocess, tempfile
p=Path(__file__).resolve().parent.parent
s=(p/'src/tree_drop.inc').read_text(); tree=(p/'src/shared_tree.inc').read_text(); ctx=(p/'src/tree_context.inc').read_text()
fn=s[s.index('static void clear_drop_marks'):s.index('static HRESULT WINAPI drop_qi')]
assert 'n->favorite_target?ILClone(n->favorite_target):NULL' in s
assert 'r->job.lane=ASYNC_FAVORITE' in (p/'src/favorite_target.inc').read_text()
assert 'action==FAVORITE_MENU_REMOVE' in ctx and 'removed=remove_favorite(&source);' in ctx
assert 'else if(action!=FAVORITE_MENU_NATIVE)chosen=0;' in ctx
assert 'delete_selected_favorite()' in ctx and 'tree_item_command(ID_DELETE)' in (p/'src/explorer2.c').read_text()
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef int BOOL;typedef uint32_t DWORD,UINT;typedef void *HANDLE;typedef intptr_t LPARAM;
typedef struct {int x,y;} POINT;typedef struct {int left,top,right,bottom;} RECT;
typedef struct {HANDLE hItem;UINT mask;int cChildren;} FAV_TVITEMW;
#define DROP_NONE 0
#define DROP_COPY 1
#define DROP_MOVE 2
#define DROP_LINK 4
#define TVM_SETINSERTMARK 1
#define TVM_SELECTITEM 2
#define TVM_GETITEMW 3
#define TVGN_DROPHILITE 8
#define TVGN_CHILD 4
#define TVIF_CHILDREN 0x40
#define WM_VSCROLL 4
#define NODE_FAVORITES 1
#define NODE_FAVORITE_LINK 2
#define NODE_SHELL 3
#define FAILED(h) ((h)<0)
typedef struct DragData DragData;
typedef struct {void (*Release)(DragData*);} DataVtbl;
struct DragData{DataVtbl *v;};
typedef struct TreeDrop TreeDrop;
typedef struct {int (*DragEnter)(TreeDrop*,DragData*,DWORD,POINT,DWORD*);int (*DragOver)(TreeDrop*,DWORD,POINT,DWORD*);} TargetVtbl;
struct TreeDrop{TargetVtbl *v;};
typedef struct {int kind;HANDLE favorite_target;} NavNode;
static NavNode root={NODE_FAVORITES,0},broken={NODE_FAVORITE_LINK,0},good={NODE_FAVORITE_LINK,(HANDLE)1},normal={NODE_SHELL,0};
static HANDLE favorites_root=&root,tree_host=(HANDLE)1,drop_node,hover_row,hit;
static BOOL drop_session,drop_folder_candidate,drop_favorite_added,drop_refresh_pending,drop_touched_favorites,drop_insert_after,tree_viewport_hold;
static DWORD drop_since,drop_scroll_tick,drop_allowed,now;
static int navigation_depth,shell_calls,native_enter,native_over,released,leaves,marks,highlights,scrolls,expanded_calls,held,restored,syncs,refreshes,tree_syncs;
static HANDLE last_mark,last_highlight;static BOOL last_after;
static int drop_viewport=23;
static void release(DragData *d){assert(d);released++;}static DataVtbl dv={release};static DragData data={&dv};static DragData *drop_data;
static int enter(TreeDrop *t,DragData *d,DWORD k,POINT p,DWORD *e){(void)t;(void)d;(void)k;(void)p;*e=DROP_COPY;native_enter++;return 0;}
static int over(TreeDrop *t,DWORD k,POINT p,DWORD *e){(void)t;(void)k;(void)p;*e=DROP_COPY;native_over++;return 0;}
static TargetVtbl vt={enter,over};static TreeDrop target={&vt},*drop_delegate;
static void leave_delegate(void){if(drop_delegate)leaves++;drop_delegate=NULL;}
static DWORD GetTickCount(void){return now;}
static BOOL ScreenToClient(HANDLE h,POINT *pt){assert(h==tree_host&&pt);return 1;}
static BOOL GetClientRect(HANDLE h,RECT *r){assert(h==tree_host);*r=(RECT){0,0,500,500};return 1;}
static HANDLE favorite_hover_row(POINT pt,BOOL *after){*after=pt.y>=250;return hover_row;}
static HANDLE hit_drop_node(POINT pt){(void)pt;return hit;}
static NavNode *tree_node(HANDLE h){return h;}
static HANDLE tree_next(HANDLE h,UINT d){assert(h==favorites_root&&d==TVGN_CHILD);return &broken;}
static BOOL tree_expanded(HANDLE h){return h==favorites_root;}
static void expand_node(HANDLE h){assert(h==&normal);expanded_calls++;}
static TreeDrop *shell_drop_target(HANDLE h){assert(h==&normal);shell_calls++;return &target;}
static DWORD favorite_effect(DWORD effect,BOOL folders){return !folders?0:effect&DROP_LINK?DROP_LINK:effect&DROP_COPY;}
static int SendMessageW(HANDLE h,UINT m,UINT w,LPARAM l){assert(h==tree_host);if(m==TVM_SETINSERTMARK){marks++;last_mark=(HANDLE)l;last_after=w;}else if(m==TVM_SELECTITEM){assert(w==TVGN_DROPHILITE);highlights++;last_highlight=(HANDLE)l;}else if(m==WM_VSCROLL)scrolls++;else if(m==TVM_GETITEMW){((FAV_TVITEMW*)l)->cChildren=1;}else assert(0);return 1;}
static void keep_pending_favorite_refresh(void){held++;}
static void restore_favorite_viewport(int v){assert(v==23);restored++;}
static void sync_tree_scroll(void){syncs++;}
static void release_tree_viewport(void){tree_viewport_hold=0;}
static void request_favorite_refresh(void){refreshes++;}
static void request_tree_sync(void){tree_syncs++;}
'''
test=r'''
int main(void){
    unsigned cases=0;
    for(int folder=0;folder<2;folder++)for(int row=0;row<3;row++)for(int after=0;after<2;after++)for(int allowed=0;allowed<8;allowed++){
        NavNode *rows[]={&root,&broken,&good};hover_row=rows[row];hit=hover_row;
        drop_session=1;drop_data=&data;drop_node=NULL;drop_allowed=7;drop_folder_candidate=folder;drop_since=drop_scroll_tick=now=5000;
        drop_delegate=NULL;shell_calls=native_enter=native_over=expanded_calls=0;drop_touched_favorites=0;
        POINT pt={250,after?280:200};DWORD result=update_drop_target(0,pt,allowed,0);
        assert(!shell_calls&&!native_enter&&!native_over&&!expanded_calls&&drop_touched_favorites);
        if(folder){assert(result==favorite_effect(allowed,1));assert(last_mark==(result&&row!=0?rows[row]:NULL));assert(last_highlight==(result&&row==0?&root:NULL));assert(drop_insert_after==(row!=0&&after));}
        else if(row<2){assert(!result&&!last_highlight&&!last_mark);}
        else assert(result==favorite_file_effect(allowed,0));
        now+=800;update_drop_target(0,pt,allowed,1);assert(!shell_calls&&!native_enter&&!native_over&&!expanded_calls);cases++;
    }
    hover_row=NULL;hit=&normal;drop_node=NULL;drop_folder_candidate=1;drop_data=&data;drop_session=1;drop_allowed=7;
    assert(update_drop_target(0,(POINT){250,200},7,0)==DROP_COPY&&shell_calls==1&&native_enter==1);
    assert(update_drop_target(0,(POINT){250,200},7,1)==DROP_COPY&&native_over==1);
    hover_row=&broken;assert(update_drop_target(0,(POINT){250,200},7,1)==DROP_LINK&&shell_calls==1&&leaves==1);
    for(int mask=0;mask<16;mask++){
        int had=!!(mask&1),added=!!(mask&2),touched=!!(mask&4),pending=!!(mask&8);
        drop_session=had;drop_favorite_added=added;drop_touched_favorites=touched;drop_refresh_pending=pending;drop_data=had?&data:NULL;
        navigation_depth=2+had;drop_folder_candidate=1;drop_allowed=7;drop_node=&broken;tree_viewport_hold=0;
        held=restored=syncs=refreshes=tree_syncs=released=0;
        end_tree_drop();assert(navigation_depth==2&&!drop_node&&!drop_session&&!drop_data&&!drop_allowed&&!drop_folder_candidate&&!drop_refresh_pending);
        assert(released==had&&held==added&&restored==added&&syncs==added&&refreshes==(!added&&pending));
        assert(tree_viewport_hold==(added||(!pending&&had&&touched)));
        assert(tree_syncs==(!added&&had&&(pending||!touched)));
        assert(!last_highlight&&!last_mark);
    }
    printf("v28 integration: %u favorite hover cases (no Shell target calls), ordinary drop delegation and 16 cleanup/viewport cases passed.\n",cases);return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    c=Path(d)/'drop.c';exe=Path(d)/'drop';c.write_text(mock+fn+test)
    subprocess.run(['clang','-std=c11','-O2',str(c),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
