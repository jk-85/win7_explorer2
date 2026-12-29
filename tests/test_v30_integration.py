"""Compile the tree context queue, selection and command routing with mocked Win32.
The real visual appearance and modal Shell menus require Windows runtime tests.
"""
from pathlib import Path
import subprocess, tempfile
p=Path(__file__).resolve().parent.parent
shared=(p/'src/shared_tree.inc').read_text(); ctx=(p/'src/tree_context.inc').read_text()
rename=(p/'src/rename.inc').read_text()
actions=rename[rename.index('static BOOL can_rename_tree_node('):rename.index('static DWORD selection_actions(')]
command=ctx[ctx.index('static BOOL tree_item_command('):]
command=command[:command.index('\n}')+2]
queue=shared[shared.index('static void queue_tree_context('):shared.index('static LRESULT tree_notify(')]
select=ctx[ctx.index('static BOOL tree_context_matches('):ctx.index('static void run_tree_context(')]
run=ctx[ctx.index('static void run_tree_context('):ctx.index('static BOOL delete_selected_favorite(')]
assert run.index('if(!select_tree_context_item(') < run.index('SHBindToParent(') < run.index('TrackPopupMenu(')
assert run.index('DestroyMenu(popup)') < run.index('navigation_depth--;') < run.index('run_favorite_context(') < run.index('rename_selection(tree_host,active)')
assert 'if(rename&&select_tree_context_item(h,favorite,&source,pidl))' in run
assert 'CMF_CANRENAME' not in run
assert 'if(tree_context_node==event->itemOld.hItem)tree_context_node=NULL;' in shared
assert 'if(menu_tree_item==event->itemOld.hItem)menu_tree_item=NULL;' in shared
assert 'tree_sync_posted=0;if(tree_viewport_hold||' in shared
assert 'WS_TABSTOP|0x0001u|0x0004u|0x0020u|' in shared
assert 'else if(action!=FAVORITE_MENU_NATIVE)chosen=0;' in run
assert 'removed=remove_favorite(&source);' in run
assert 'cm->v->InvokeCommand(cm,&ci)' in run
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
typedef int BOOL;typedef unsigned UINT;typedef void *HANDLE;typedef intptr_t LPARAM;
typedef unsigned DWORD;typedef unsigned short *PIDL;typedef struct {int x,y;} POINT;
typedef struct {int kind,priority;char filename[64];} FavoriteSource;
typedef struct {int kind;PIDL pidl,favorite_target;FavoriteSource source;DWORD shell_actions;} NavNode;
typedef struct {HANDLE top,caret;int horizontal;BOOL have_horizontal;} FavoriteViewport;
#define NODE_FAVORITES 1
#define NODE_FAVORITE_LINK 2
#define NODE_SHELL 3
#define NODE_ARCHIVE 4
#define FAVORITE_SYNTHETIC 0
#define FAVORITE_SHORTCUT 1
#define SFGAO_CANRENAME 0x10u
#define SFGAO_CANDELETE 0x20u
#define SFGAO_HASPROPSHEET 0x40u
#define ID_DELETE 213
#define ID_PROPERTIES 205
#define WM_APP_TREE_CONTEXT 0x8006
#define TVM_SELECTITEM 0x110b
#define TVGN_DROPHILITE 8
#define TVGN_CARET 9
static unsigned short a=1,b=2,c=3;
static NavNode normal={NODE_SHELL,&a,0,{0},SFGAO_CANRENAME|SFGAO_CANDELETE|SFGAO_HASPROPSHEET},
 other={NODE_SHELL,&b,0,{0},SFGAO_HASPROPSHEET},archive={NODE_ARCHIVE,&c,0,{0},SFGAO_CANRENAME|SFGAO_CANDELETE|SFGAO_HASPROPSHEET},
 favorite={NODE_FAVORITE_LINK,&b,&c,{1,2,"test.lnk"},0},offline={NODE_FAVORITE_LINK,&b,0,{1,3,"offline.lnk"},0},root={NODE_FAVORITES,0,0,{0},0};
static HANDLE mainwin=(HANDLE)1,tree_host=(HANDLE)2,tree_context_node,caret,top,focus,drophilite;
static PIDL tree_context_pidl;static POINT tree_context_point;static FavoriteSource tree_context_favorite;
static BOOL tree_context_is_favorite,tree_viewport_hold,tree_syncing;
static int closing,mutating,navigation_depth,menu_loop,menu_preparing,menu_command_running,active=0;
static int posted,post_ok,clone_ok,cancels,held,queued,freed,painted,invalidated,scrolls,selected_ok,removed,nav_calls;
static int horizontal=23;
static HANDLE menu_focus,menu_tree_item,tree_edit_item;
static int menu_slot=-1,deletes,properties,shortcuts;
static HANDLE GetFocus(void){return focus;}
static BOOL favorite_can_hide(const FavoriteSource *s){return s->kind==FAVORITE_SYNTHETIC;}
static BOOL favorite_safe_filename(const char *name){return *name!=0;}
static BOOL delete_selected_favorite(void){assert(caret==&favorite||caret==&offline);shortcuts++;return 1;}
static void invoke_tree_item(HANDLE h,NavNode *n,BOOL remove){
 assert(h==caret&&n==h);if(remove){assert(n->kind!=NODE_FAVORITE_LINK);deletes++;}else properties++;
}
static NavNode *tree_node(HANDLE h){return h&&!((h==&normal)&&removed)?h:NULL;}
static BOOL valid(int x){return x>=0;}
static PIDL ILClone(PIDL p){if(!clone_ok)return NULL;PIDL q=malloc(sizeof(*q));assert(q);*q=*p;return q;}
static BOOL ILIsEqual(PIDL p,PIDL q){return *p==*q;}
static int lstrcmpiW(const char *p,const char *q){return strcasecmp(p,q);}
static void CoTaskMemFree(PIDL p){assert(p);free(p);freed++;}
static void queue_favorite_target(HANDLE h,NavNode *n){assert(h==n&&!n->favorite_target);queued++;}
static BOOL PostMessageW(HANDLE h,UINT m,int w,int l){assert(h==mainwin&&m==WM_APP_TREE_CONTEXT&&!w&&!l);posted++;return post_ok;}
static void cancel_tree_navigation(void){cancels++;}
static void keep_pending_favorite_refresh(void){held++;}
static FavoriteViewport capture_favorite_viewport(void){return (FavoriteViewport){top,caret,horizontal,1};}
static void SetFocus(HANDLE h){assert(h==tree_host&&tree_syncing);focus=h;}
static void SendMessageW(HANDLE h,UINT m,UINT w,LPARAM l){assert(h==tree_host&&m==TVM_SELECTITEM&&w==TVGN_DROPHILITE&&!l&&tree_syncing);drophilite=NULL;}
static void restore_favorite_viewport(FavoriteViewport v){assert(tree_syncing&&tree_viewport_hold&&v.top==top&&v.horizontal==horizontal);if(selected_ok)caret=v.caret;}
static HANDLE tree_next(HANDLE h,UINT d){assert(!h&&d==TVGN_CARET);return caret;}
static void InvalidateRect(HANDLE h,void *r,BOOL erase){assert(h==tree_host&&!r&&!erase&&tree_syncing);invalidated++;}
static void UpdateWindow(HANDLE h){assert(h==tree_host&&invalidated&&focus==h&&tree_syncing&&!drophilite);painted++;}
static void sync_tree_scroll(void){scrolls++;}
static void reset(void){
 if(tree_context_pidl)CoTaskMemFree(tree_context_pidl);tree_context_pidl=NULL;tree_context_node=NULL;tree_context_is_favorite=0;
 closing=mutating=navigation_depth=menu_loop=menu_preparing=menu_command_running=0;active=0;
 posted=cancels=held=queued=freed=painted=invalidated=scrolls=removed=nav_calls=0;
 tree_syncing=tree_viewport_hold=0;post_ok=clone_ok=selected_ok=1;caret=top=&other;focus=mainwin;drophilite=&normal;horizontal=23;
}
'''
test=r'''
int main(void){
 NavNode *nodes[]={&normal,&favorite,&offline};unsigned cases=0;
 for(int row=0;row<3;row++)for(int same=0;same<2;same++)for(int oldsync=0;oldsync<2;oldsync++){
  reset();NavNode *n=nodes[row];if(same)caret=n;tree_syncing=oldsync;
  queue_tree_context(n,(POINT){30,40});assert(posted==1&&cancels==1&&held==1&&tree_viewport_hold&&tree_context_node==n);
  assert(tree_context_point.x==30&&tree_context_point.y==40&&tree_context_is_favorite==(row!=0));
  assert(queued==(row==2));assert((tree_context_pidl!=NULL)==(row!=2));assert(!painted&&!nav_calls);
  assert(select_tree_context_item(tree_context_node,tree_context_is_favorite,&tree_context_favorite,tree_context_pidl));
  assert(tree_context_matches(n,tree_context_is_favorite,&tree_context_favorite,tree_context_pidl));
  assert(!tree_context_matches(&other,tree_context_is_favorite,&tree_context_favorite,tree_context_pidl));
  assert(caret==n&&top==&other&&horizontal==23&&focus==tree_host&&painted==1&&invalidated==1&&scrolls==1&&!nav_calls);
  assert(tree_syncing==oldsync&&tree_viewport_hold&&cancels==2&&held==2);cases++;
 }
 for(int row=0;row<3;row++)for(int post=0;post<2;post++)for(int clone=0;clone<2;clone++){
  reset();post_ok=post;clone_ok=clone;queue_tree_context(nodes[row],(POINT){0,0});
  int accepted=post&&(row||clone);assert((tree_context_node!=NULL)==accepted&&tree_viewport_hold==accepted&&cancels==accepted&&held==accepted);cases++;
 }
 for(int guard=0;guard<7;guard++){
  reset();int *guards[]={&closing,&mutating,&navigation_depth,&menu_loop,&menu_preparing,&menu_command_running,&active};*guards[guard]=guard==6?-1:1;
  queue_tree_context(&normal,(POINT){0,0});assert(!posted&&!tree_context_node&&!tree_viewport_hold);cases++;
 }
 reset();queue_tree_context(&root,(POINT){0,0});assert(!posted&&!tree_context_node);
 reset();queue_tree_context(&normal,(POINT){0,0});removed=1;assert(!select_tree_context_item(&normal,0,&tree_context_favorite,tree_context_pidl)&&!painted);
 reset();queue_tree_context(&normal,(POINT){0,0});assert(!select_tree_context_item(&other,0,&tree_context_favorite,tree_context_pidl)&&!painted);
 reset();queue_tree_context(&favorite,(POINT){0,0});assert(!select_tree_context_item(&offline,1,&tree_context_favorite,tree_context_pidl)&&!painted);
 reset();queue_tree_context(&offline,(POINT){0,0});assert(!select_tree_context_item(&normal,1,&tree_context_favorite,NULL)&&!painted);
 reset();queue_tree_context(&normal,(POINT){0,0});selected_ok=0;assert(!select_tree_context_item(&normal,0,&tree_context_favorite,tree_context_pidl));assert(caret==&other);
 reset();queue_tree_context(&archive,(POINT){0,0});assert(posted&&tree_context_matches(&archive,0,NULL,tree_context_pidl));
 reset();menu_slot=active;menu_focus=tree_host;menu_tree_item=caret=&normal;
 assert(tree_item_command(28689)&&tree_item_command(28691)&&deletes==1&&properties==1);
 assert(!tree_item_command(ID_DELETE)); /* Keyboard uses live pane focus. */
 caret=&archive;assert(tree_item_command(28689)); /* Changed selection. */
 caret=&normal;removed=1;assert(tree_item_command(28691));removed=0;
 menu_slot=active+1;assert(tree_item_command(28689));menu_slot=active;
 menu_tree_item=NULL;assert(tree_item_command(28689)); /* Deleted and recycled handle. */
 focus=tree_host;menu_focus=mainwin;assert(!tree_item_command(28689)); /* Pane menu stays in pane. */
 caret=&other;assert(tree_item_command(ID_DELETE)); /* Properties only. */
 caret=&root;assert(tree_item_command(ID_PROPERTIES));
 caret=tree_edit_item=&normal;assert(tree_item_command(ID_DELETE));tree_edit_item=NULL;
 assert(deletes==1&&properties==1&&!shortcuts);
 caret=&favorite;assert(tree_item_command(ID_DELETE)&&tree_item_command(ID_PROPERTIES));
 menu_focus=tree_host;menu_tree_item=caret=&offline;
 assert(tree_item_command(28689)&&tree_item_command(28691)&&shortcuts==2&&deletes==1&&properties==2);
 caret=&archive;assert(can_rename_tree_node(&archive));assert(tree_item_command(ID_DELETE)&&tree_item_command(ID_PROPERTIES)&&deletes==2&&properties==3);
 printf("v30: %u selection, queue/failure, and guard combinations plus tree command routing passed.\n",cases);return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    c=Path(d)/'context.c'; exe=Path(d)/'context'; c.write_text(mock+queue+select+actions+command+test)
    subprocess.run(['clang','-std=c11','-O2','-Wall','-Wextra','-Werror',str(c),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
