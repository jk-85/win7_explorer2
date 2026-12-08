/* Exercise the exact reorder implementation, without opening/moving files. */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
typedef void *HANDLE,*HWND,*PIDL,*HCURSOR;
typedef unsigned short WCHAR;
typedef const WCHAR *LPCWSTR;
typedef int BOOL;
typedef unsigned int UINT;
typedef uintptr_t UINT_PTR,WPARAM;
typedef intptr_t LPARAM,LRESULT;
typedef struct {int x,y;} POINT;
typedef struct {int left,top,right,bottom;} RECT;
#define WINAPI
#define TVGN_CHILD 4u
#define TVGN_NEXT 1u
#define TVM_SELECTITEM 0x110b
#define TVGN_DROPHILITE 8
#define TVM_SORTCHILDRENCB 0x1115
#define WM_VSCROLL 0x115
#define NODE_FAVORITE_LINK 2
#define NODE_FAVORITES 1
#define NODE_SHELL 3
typedef struct NavNode {PIDL pidl,relative;int kind;BOOL loaded;int favorite_rank;WCHAR label[260];} NavNode;
typedef struct FavoriteEntry {struct FavoriteEntry *next;PIDL pidl;WCHAR label[260];int priority;} FavoriteEntry;
typedef struct {HANDLE parent;int (*compare)(LPARAM,LPARAM,LPARAM);LPARAM param;} NAV_SORT;
static NavNode nodes[64],root_node,desktop_node;
static HANDLE row_order[64],favorites_root=&root_node;
static FavoriteEntry *favorite_entries;
static int node_count,closing,mutating,navigation_depth,tree_syncing,menu_loop,menu_command_running,menu_preparing;
static HWND tree_host=(HWND)1,mainwin=(HWND)2,captured;
static HANDLE mark,highlight;
static BOOL mark_after;
static int timer_active,refresh_requests,sync_requests,nav_cancelled,sort_calls,vscroll;
static POINT cursor;
static HWND GetCapture(void){return captured;}
static void SetCapture(HWND h){captured=h;}
static void ReleaseCapture(void){captured=NULL;}
static BOOL GetCursorPos(POINT *p){*p=cursor;return 1;}
static BOOL ScreenToClient(HWND h,POINT *p){assert(h==tree_host);(void)p;return 1;}
static BOOL GetClientRect(HWND h,RECT *r){assert(h==tree_host);*r=(RECT){0,0,180,1400};return 1;}
static HCURSOR LoadCursorW(HANDLE h,LPCWSTR c){(void)h;return (HCURSOR)c;}
static void SetCursor(HCURSOR c){assert(c);}
static void SetTimer(HWND h,UINT_PTR id,UINT ms,void *cb){(void)id;assert(h==mainwin&&ms==100&&!cb);timer_active=1;}
static void KillTimer(HWND h,UINT_PTR id){assert(h==mainwin);(void)id;timer_active=0;}
static BOOL ILIsEqual(PIDL a,PIDL b){return a==b;}
static int lstrcmpiW(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b){a++;b++;}return (int)*a-(int)*b;}
static void cancel_tree_navigation(void){nav_cancelled++;}
static void request_tree_sync(void){sync_requests++;}
static void request_favorite_refresh(void){refresh_requests++;}
static void sync_tree_scroll(void){}
static HANDLE tree_next(HANDLE item,UINT direction){
    if(direction==TVGN_CHILD){assert(item==favorites_root);return node_count?row_order[0]:NULL;}
    assert(direction==TVGN_NEXT);for(int i=0;i<node_count;i++)if(row_order[i]==item)return i+1<node_count?row_order[i+1]:NULL;
    return NULL;
}
static NavNode *tree_node(HANDLE h){return (NavNode*)h;}
static LRESULT SendMessageW(HWND,UINT,WPARAM,LPARAM);
static int save_calls;
static void save_favorite_order(void){save_calls++;}
static BOOL tree_expanded(HANDLE h){assert(h==favorites_root);return 1;}
static BOOL add_tree_folder_favorite(HANDLE s,HANDLE t,BOOL a){(void)s;(void)t;(void)a;return 1;}
#include "favorite_reorder.inc"
static LRESULT SendMessageW(HWND h,UINT m,WPARAM w,LPARAM l){
    assert(h==tree_host);
    if(m==TVM_GETITEMRECT){
        HANDLE item=*(HANDLE*)l;int row=-1;
        if(item==favorites_root)row=0;
        for(int i=0;i<node_count;i++)if(item==row_order[i])row=i+1;
        if(row<0)return 0;
        RECT r={0,row*20,180,row*20+20};memcpy((void*)l,&r,sizeof(r));return 1;
    }
    if(m==TVM_SELECTITEM){assert(w==TVGN_DROPHILITE);highlight=(HANDLE)l;return 1;}
    if(m==TVM_SETINSERTMARK){mark=(HANDLE)l;mark_after=(BOOL)w;return 1;}
    if(m==WM_VSCROLL){vscroll+=(w==0?-1:1);return 1;}
    if(m==TVM_SORTCHILDRENCB){NAV_SORT *s=(NAV_SORT*)l;assert(s->parent==favorites_root);sort_calls++;
        for(int i=1;i<node_count;i++){HANDLE value=row_order[i];int j=i;while(j>0&&s->compare((LPARAM)row_order[j-1],(LPARAM)value,s->param)>0){row_order[j]=row_order[j-1];j--;}row_order[j]=value;}return 1;}
    assert(0);return 0;
}
static void reset(int n){
    node_count=n;root_node.kind=NODE_FAVORITES;desktop_node.kind=NODE_SHELL;
    for(int i=0;i<n;i++){nodes[i].kind=NODE_FAVORITE_LINK;nodes[i].pidl=(PIDL)(uintptr_t)(i+1000);nodes[i].favorite_rank=i;nodes[i].label[0]=(WCHAR)(L'A'+i);nodes[i].label[1]=0;row_order[i]=&nodes[i];}
    favorites_manual_order=0;favorite_entries=NULL;
}
int main(void){
    unsigned moves=0;
    for(int n=1;n<=64;n++)for(int from=0;from<n;from++)for(int gap=0;gap<=n;gap++){
        reset(n);int target=gap==n?n-1:gap;BOOL after=gap==n;int to=favorite_drop_rank(n,from,gap);int oldsort=sort_calls,oldsave=save_calls;
        commit_favorite_move(&nodes[from],&nodes[target],after);
        assert(row_order[to]==&nodes[from]);
        int next=0;for(int i=0;i<n;i++)if(i!=to){if(next==from)next++;assert(row_order[i]==&nodes[next++]);}
        assert((sort_calls!=oldsort)==(to!=from));assert((save_calls!=oldsave)==(to!=from));assert(!!favorites_manual_order==(to!=from));moves++;
    }
    reset(4);cursor=(POINT){50,20+3*20+17};begin_favorite_drag(&nodes[0]);assert(captured==mainwin&&navigation_depth==1&&timer_active&&mark==&nodes[3]&&mark_after);
    finish_favorite_drag();assert(row_order[3]==&nodes[0]&&captured==NULL&&navigation_depth==0&&!timer_active&&!mark&&favorites_manual_order);
    cursor=(POINT){30,21};begin_favorite_drag(&nodes[0]);finish_favorite_drag();assert(row_order[0]==&nodes[0]);
    cursor=(POINT){-10,40};begin_favorite_drag(&nodes[1]);assert(!mark);finish_favorite_drag();assert(row_order[1]==&nodes[1]);
    cursor=(POINT){35,95};begin_favorite_drag(&nodes[1]);assert(mark);favorite_refresh_deferred=1;cancel_favorite_drag();assert(row_order[1]==&nodes[1]&&!mark&&refresh_requests==1&&navigation_depth==0);
    begin_favorite_drag(&desktop_node);assert(!favorite_drag_source);begin_favorite_drag(favorites_root);assert(!favorite_drag_source);
    cursor=(POINT){40,5};begin_favorite_drag(&nodes[2]);assert(!mark&&highlight==favorites_root&&!mark_after);int prev=vscroll;update_favorite_drag(1);assert(vscroll==prev);finish_favorite_drag();assert(row_order[0]==&nodes[2]);
    /* Simulate a fresh enumeration: old favorites retain their custom order,
       one removed link disappears, and an added favorite appends. */
    reset(4);commit_favorite_move(&nodes[3],&nodes[0],0);commit_favorite_move(&nodes[1],&nodes[0],0);
    assert(row_order[0]==&nodes[3]&&row_order[1]==&nodes[1]&&row_order[2]==&nodes[0]&&row_order[3]==&nodes[2]);
    FavoriteEntry entries[4]={0};int identity[]={0,2,3,4};
    for(int i=0;i<4;i++){entries[i].pidl=(PIDL)(uintptr_t)(identity[i]+1000);entries[i].priority=3;if(i<3)entries[i].next=&entries[i+1];}
    favorite_entries=entries;retain_favorite_order();int expected[]={3,0,2,4};int i=0;
    for(FavoriteEntry *e=favorite_entries;e;e=e->next){assert(i<4&&e->pidl==(PIDL)(uintptr_t)(expected[i]+1000));i++;}assert(i==4);
    /* Synthetic Recent -> real shortcut keeps the logical label position. */
    reset(2);nodes[1].label[0]=L'R';commit_favorite_move(&nodes[1],&nodes[0],0);
    FavoriteEntry replacement[2]={0};replacement[0].pidl=nodes[0].pidl;replacement[0].priority=3;replacement[0].next=&replacement[1];replacement[1].pidl=(PIDL)9999;replacement[1].label[0]=L'R';replacement[1].priority=0;
    favorite_entries=replacement;retain_favorite_order();assert(favorite_entries==&replacement[1]&&favorite_entries->next==&replacement[0]);
    printf("Favorites reorder: %u move/gap cases, stable handles, mouse insert mark, capture/cancel, auto-scroll, outside drop and refresh retention passed.\n",moves);return 0;
}
