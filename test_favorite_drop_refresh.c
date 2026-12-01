/* Exact incremental refresh implementation with a mocked tree whose native
   insertion deliberately changes the viewport. No real files are touched. */
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
typedef uint16_t WCHAR;typedef const WCHAR *LPCWSTR;typedef WCHAR *LPWSTR;
typedef int BOOL;typedef uint32_t DWORD,UINT;typedef uintptr_t WPARAM;typedef intptr_t LPARAM,LRESULT;typedef void *HANDLE,*HWND,*PIDL;
#define TVGN_CHILD 4u
#define TVGN_NEXT 1u
#define TVI_FIRST ((HANDLE)-1)
#define TVI_LAST ((HANDLE)-2)
#define TVGN_CARET 9u
#define TVM_SETITEMW 0x113f
#define TVM_EXPAND 0x1102
#define TVM_SELECTITEM 0x110b
#define TVIF_TEXT 1u
#define TVIF_CHILDREN 0x40u
#define TVE_EXPAND 2u
#define NODE_FAVORITES 1
#define NODE_FAVORITE_LINK 2
#define NAV_SB_HORZ 0
#define NAV_SIF_CURRENT 7u
typedef struct {int x,y;} POINT;typedef struct {int left,top,right,bottom;} RECT;
typedef struct {UINT cbSize,fMask;int nMin,nMax;UINT nPage;int nPos,nTrackPos;} NAV_SCROLLINFO;
typedef struct {UINT mask;HANDLE hItem;LPWSTR pszText;int cChildren;} FAV_TVITEMW;
static int lstrlenW(LPCWSTR s){int i=0;while(s[i])i++;return i;}
static WCHAR fold(WCHAR c){return c>=L'A'&&c<=L'Z'?c+32:c;}
static int lstrcmpiW(LPCWSTR a,LPCWSTR b){while(*a&&fold(*a)==fold(*b)){a++;b++;}return (int)fold(*a)-(int)fold(*b);}
static LPWSTR lstrcpynW(LPWSTR d,LPCWSTR s,int n){int i=0;while(i<n-1&&s[i]){d[i]=s[i];i++;}d[i]=0;return d;}
#include "favorite_remove_policy.h"
#include "favorites_order.h"
typedef struct {int kind;PIDL pidl,favorite_target;void *icon_job,*target_job;FavoriteSource source;WCHAR label[260];} NavNode;
typedef struct FavoriteEntry {struct FavoriteEntry *next;PIDL pidl;WCHAR label[260];int priority;FavoriteSource source;} FavoriteEntry;
static FavoriteEntry *favorite_entries;
static NavNode root_node,nodes[128],desktop,camera;
static HANDLE favorites_root=&root_node,tree_host=(HWND)1,rows[128],top,caret;
static int count,manual_expanded,scroll_pos,scroll_available,force_jump,restore_top_calls,restore_scroll_calls,saves,cancelled,icon_updates,expand_calls,children_flag;
static BOOL favorites_manual_order,tree_viewport_hold,tree_syncing;
static void CoTaskMemFree(void *p){free(p);}
static void free_favorite_entry(FavoriteEntry *e){if(e){free(e->pidl);free(e);}}
static LPCWSTR favorite_order_identity(const FavoriteSource *source){if(source->priority>=0&&source->priority<=1)return L":Recent";if(source->priority==2)return L":Desktop";return source->filename[0]?source->filename:NULL;}
static void save_favorite_order(void){saves++;}
static void async_cancel(void *job){if(job)cancelled++;}
static void queue_favorite_target(HANDLE h,NavNode *n){assert(h==n);}
static void queue_tree_icon(HANDLE h,NavNode *n,BOOL no_overlay){assert(h==n&&no_overlay);icon_updates++;}
static NavNode *tree_node(HANDLE h){return h;}
static HANDLE tree_next(HANDLE h,UINT dir){if(dir==5){assert(!h);return top;}if(dir==TVGN_CARET){assert(!h);return caret;}if(dir==TVGN_CHILD){assert(h==favorites_root);return count?rows[0]:NULL;}assert(dir==TVGN_NEXT);for(int i=0;i<count;i++)if(rows[i]==h)return i+1<count?rows[i+1]:NULL;return NULL;}
static BOOL GetScrollInfo(HWND h,int bar,NAV_SCROLLINFO *s){assert(h==tree_host&&bar==NAV_SB_HORZ&&s->fMask==NAV_SIF_CURRENT);if(!scroll_available)return 0;s->nPos=scroll_pos;return 1;}
static void scroll_tree_to(int pos){restore_scroll_calls++;scroll_pos=pos;}
static HANDLE insert_node(HANDLE parent,HANDLE after,PIDL pidl,PIDL relative,LPCWSTR label,int kind,BOOL expand){
    assert(parent==favorites_root&&!relative&&kind==NODE_FAVORITE_LINK&&!expand&&count<128);
    int i=0;if(after==TVI_LAST)i=count;else if(after!=TVI_FIRST){while(i<count&&rows[i]!=after)i++;assert(i<count);i++;}
    NavNode *n=&nodes[count];*n=(NavNode){0};n->kind=kind;n->pidl=pidl;lstrcpynW(n->label,label,260);
    memmove(rows+i+1,rows+i,(count-i)*sizeof(*rows));rows[i]=n;count++;
    if(force_jump){top=&camera;scroll_pos=97;}return n;
}
static LRESULT SendMessageW(HWND h,UINT m,WPARAM w,LPARAM l){
    assert(h==tree_host);
    if(m==0x000b)return 1;
    if(m==TVM_SELECTITEM){if(w==TVGN_CARET)caret=(HANDLE)l;else{assert(w==5);top=(HANDLE)l;restore_top_calls++;}return 1;}
    if(m==TVM_EXPAND){assert(w==TVE_EXPAND&&(HANDLE)l==favorites_root);manual_expanded=1;expand_calls++;return 1;}
    if(m==TVM_SETITEMW){FAV_TVITEMW *item=(FAV_TVITEMW*)l;assert(!w);if(item->mask==TVIF_CHILDREN){assert(item->hItem==favorites_root);children_flag=item->cChildren;}else assert(item->mask==TVIF_TEXT&&item->pszText);return 1;}
    assert(0);return 0;
}
static int lstrcmpW(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b)a++,b++;return *a-*b;}
#include "localization.h"
#include "favorite_text.inc"
#include "favorite_drop_refresh.inc"
static BOOL tree_expanded(HANDLE h){assert(h==favorites_root);return manual_expanded;}
static BOOL favorite_row_rect(HANDLE h,RECT *r){if(h==favorites_root){*r=(RECT){0,0,180,20};return 1;}for(int i=0;i<count;i++)if(h==rows[i]){*r=(RECT){0,20+i*20,180,40+i*20};return 1;}return 0;}
static void sync_tree_scroll(void){}
static void InvalidateRect(HWND h,const RECT *r,BOOL erase){assert(h==tree_host&&!r&&erase);}
#include "favorite_hit.inc"
#include "favorite_insert.inc"
static PIDL pidl(void){void *p=malloc(1);assert(p);return p;}
static FavoriteEntry *entry(LPCWSTR label,LPCWSTR filename,int priority,int kind){FavoriteEntry *e=calloc(1,sizeof(*e));assert(e);e->pidl=pidl();e->priority=e->source.priority=priority;e->source.kind=kind;lstrcpynW(e->label,label,260);lstrcpynW(e->source.filename,filename,260);return e;}
static void add_entry(FavoriteEntry *e){FavoriteEntry **tail=&favorite_entries;while(*tail)tail=&(*tail)->next;*tail=e;}
static FavoriteEntry *root_entry(void){return entry(L"Favoriten",L"",-1,0);}
static HANDLE existing(LPCWSTR label,LPCWSTR file,int rank,int kind){FavoriteEntry *e=entry(label,file,rank,kind);HANDLE h=insert_node(favorites_root,count?rows[count-1]:TVI_FIRST,e->pidl,NULL,e->label,NODE_FAVORITE_LINK,0);((NavNode*)h)->source=e->source;e->pidl=NULL;free_favorite_entry(e);return h;}
static void clear(void){for(int i=0;i<count;i++)free(((NavNode*)rows[i])->pidl);free(root_node.pidl);root_node=(NavNode){0};count=0;favorite_entries=NULL;force_jump=0;restore_top_calls=restore_scroll_calls=saves=cancelled=icon_updates=expand_calls=children_flag=0;}
static void label(int index,LPCWSTR expected){assert(index<count&&!lstrcmpiW(((NavNode*)rows[index])->label,expected));}
int main(void){
    unsigned cases=0;
    /* Simulate scroll jumps on insertion, both expanded/collapsed branches,
       different selected rows, and viewport changes while the worker runs. */
    for(int manual=0;manual<=1;manual++)for(int expanded=0;expanded<=1;expanded++)for(int jump=0;jump<=1;jump++)for(int which_top=0;which_top<5;which_top++)for(int which_caret=0;which_caret<4;which_caret++)for(int pos=0;pos<=30;pos+=3){
        clear();root_node.pidl=pidl();favorites_manual_order=manual;manual_expanded=expanded;scroll_available=1;
        HANDLE a=existing(manual?L"Zulu":L"Alpha",manual?L"Zulu.lnk":L"Alpha.lnk",3,1),b=existing(manual?L"Alpha":L"Zulu",manual?L"Alpha.lnk":L"Zulu.lnk",3,1);
        HANDLE tops[]={favorites_root,a,b,&desktop,&camera},carets[]={a,b,&desktop,&camera};top=tops[which_top];caret=carets[which_caret];HANDLE expected_top=top;scroll_pos=pos;force_jump=jump;
        add_entry(entry(L"Alpha",L"ALPHA.LNK",3,1));add_entry(entry(L"Middle",L"Middle.lnk",3,1));add_entry(entry(L"Omega",L"Omega.lnk",3,1));add_entry(entry(L"Zulu",L"Zulu.lnk",3,1));
        merge_added_favorites(root_entry());assert(!favorite_entries&&count==4&&top==expected_top&&caret==carets[which_caret]&&scroll_pos==pos&&manual_expanded==expanded&&children_flag==1);
        assert(rows[0]==a&&rows[manual?1:3]==b);label(manual?2:1,L"Middle");label(manual?3:2,L"Omega");assert(restore_top_calls==(jump&&expected_top!=&camera));assert(restore_scroll_calls==jump);assert(saves==manual);assert(!expand_calls);cases++;
    }
    /* Synthetic-to-real transition does not change handles or selection. */
    clear();root_node.pidl=pidl();favorites_manual_order=1;manual_expanded=1;scroll_available=1;HANDLE old=existing(L"Desktop",L"",2,0);((NavNode*)old)->icon_job=(void*)2;caret=top=old;scroll_pos=12;
    add_entry(entry(L"Desktop",L"Desktop.lnk",2,1));merge_added_favorites(root_entry());assert(count==1&&rows[0]==old&&top==old&&caret==old&&((NavNode*)old)->source.kind==1&&cancelled==1&&icon_updates==1&&!saves);
    /* A transient incomplete scan must not delete existing favorites. */
    add_entry(entry(L"Desktop",L"",2,0));merge_added_favorites(root_entry());assert(count==1&&((NavNode*)old)->source.kind==1&&!saves);
    /* Initial placeholder and empty branch; no full-tree recreation. */
    clear();favorites_manual_order=1;manual_expanded=0;top=&desktop;caret=&camera;scroll_available=0;add_entry(entry(L"A",L"A.lnk",3,1));force_jump=1;merge_added_favorites(root_entry());assert(root_node.pidl&&count==1&&top==&desktop&&caret==&camera&&manual_expanded&&expand_calls==1&&!saves&&!restore_scroll_calls);
    /* New drop: exact gap, all original row handles/selection/viewport, and
       multi-folder source order survive native control scroll jumps. */
    unsigned exact=0;
    for(int count0=0;count0<9;count0++)for(int gap=0;gap<=count0;gap++)for(int after=0;after<2;after++)for(int jump=0;jump<2;jump++)for(int expanded=0;expanded<2;expanded++){
        clear();root_node.pidl=pidl();favorites_manual_order=0;manual_expanded=expanded;scroll_available=1;
        HANDLE old[9];for(int i=0;i<count0;i++)old[i]=existing(L"Old",L"Old.lnk",3,1);
        HANDLE target=gap==0?favorites_root:after?old[gap-1]:gap<count0?old[gap]:old[count0-1];BOOL actual_after=gap==count0&&gap>0?1:after;
        top=count0?old[count0-1]:&desktop;caret=&camera;HANDLE keep=top;scroll_pos=19;force_jump=jump;
        FavoriteEntry *a=entry(L"New 1",L"New 1.lnk",3,1),*b=entry(L"New 2",L"New 2.lnk",3,1);a->next=b;
        assert(insert_dropped_favorites(a,target,actual_after)==2&&count==count0+2&&top==keep&&caret==&camera&&scroll_pos==19&&manual_expanded==expanded&&favorites_manual_order&&saves==1);
        for(int i=0;i<count0;i++)assert(rows[i+(i>=gap?2:0)]==old[i]);label(gap,L"New 1");label(gap+1,L"New 2");
        BOOL below;assert(favorite_hover_row((POINT){10,10},&below)==favorites_root&&!below);
        if(expanded){assert(favorite_hover_row((POINT){175,20+gap*20+2},&below)==rows[gap]&&!below);assert(favorite_hover_row((POINT){175,20+gap*20+18},&below)==rows[gap]&&below);}
        else assert(!favorite_hover_row((POINT){175,22},&below));exact++;
    }
    printf("Favorites exact-gap insertion: %u cases; stable viewport, order, expansion, handles, and whole-row hit testing passed.\n",exact);
    clear();printf("Favorites drop refresh: %u viewport/order/selection combinations; stable handles, append/default order, duplicate identities, startup and incomplete-scan safeguards passed.\n",cases);return 0;
}
