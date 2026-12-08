/* Exercise the exact persistence code against a simulated HKCU registry. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uint16_t WCHAR;typedef const WCHAR *LPCWSTR;typedef WCHAR *LPWSTR;typedef uint32_t DWORD;typedef int BOOL;typedef uintptr_t UINT_PTR;typedef void *HANDLE;
#define FAVORITE_HKCU ((HANDLE)1)
#define TVGN_CHILD 4
#define TVGN_NEXT 1
static const WCHAR favorite_settings_key[]=L"Software\\Explorer2\\Favorites";
static int lstrlenW(LPCWSTR s){int i=0;while(s[i])i++;return i;}
static WCHAR fold(WCHAR c){return c>=L'A'&&c<=L'Z'?c+32:c;}
static int lstrcmpiW(LPCWSTR a,LPCWSTR b){while(*a&&fold(*a)==fold(*b)){a++;b++;}return (int)fold(*a)-(int)fold(*b);}
static LPWSTR lstrcpynW(LPWSTR d,LPCWSTR s,int n){int i=0;while(i<n-1&&s[i]){d[i]=s[i];i++;}d[i]=0;return d;}
#include "favorite_remove_policy.h"
typedef struct {FavoriteSource source;} NavNode;
typedef struct FavoriteEntry {struct FavoriteEntry *next;FavoriteSource source;} FavoriteEntry;
static FavoriteEntry *favorite_entries;
static NavNode nodes[8];static HANDLE rows[8],favorites_root=(HANDLE)2;
static int count,active,failed_write,fail_read,alloc_fail,status_count;
static unsigned char registry[8192];static DWORD registry_bytes;
static void *CoTaskMemAlloc(UINT_PTR n){return alloc_fail?NULL:malloc(n);}
static void CoTaskMemFree(void *p){free(p);}
static void set_status(int slot,LPCWSTR s){assert(slot==active&&s&&*s);status_count++;}
static int RegSetKeyValueW(HANDLE h,LPCWSTR path,LPCWSTR key,DWORD type,const void *data,DWORD size){assert(h==FAVORITE_HKCU&&!lstrcmpiW(path,favorite_settings_key)&&!lstrcmpiW(key,L"OrderV1")&&type==7&&size<=sizeof(registry));if(failed_write)return 5;memcpy(registry,data,size);registry_bytes=size;return 0;}
static int RegGetValueW(HANDLE h,LPCWSTR path,LPCWSTR key,DWORD flags,DWORD *type,void *data,DWORD *bytes){assert(h==FAVORITE_HKCU&&!lstrcmpiW(path,favorite_settings_key)&&!lstrcmpiW(key,L"OrderV1")&&flags==0x20&&!type);if(!registry_bytes||fail_read)return 2;if(data){if(*bytes<registry_bytes)return 234;memcpy(data,registry,registry_bytes);}*bytes=registry_bytes;return 0;}
static HANDLE tree_next(HANDLE h,int dir){if(dir==TVGN_CHILD){assert(h==favorites_root);return count?rows[0]:NULL;}assert(dir==TVGN_NEXT);for(int i=0;i<count;i++)if(rows[i]==h)return i+1<count?rows[i+1]:NULL;return NULL;}
static NavNode *tree_node(HANDLE h){return h;}
#include "favorite_order_store.inc"
static FavoriteSource source(int pr,LPCWSTR name){FavoriteSource s={0};s.priority=pr;lstrcpynW(s.filename,name,260);return s;}
static void reset_entries(FavoriteEntry *e,int n){favorite_entries=n?e:NULL;for(int i=0;i<n;i++)e[i].next=i+1<n?e+i+1:NULL;}
static void check(FavoriteEntry *e,const int *order,int n){FavoriteEntry *p=favorite_entries;for(int i=0;i<n;i++){assert(p==e+order[i]);p=p->next;}assert(!p);}
static unsigned permutations;
static void permute(int at,int *order){
    if(at==6){
        count=6;for(int i=0;i<6;i++)rows[i]=&nodes[order[i]];
        save_favorite_order();assert(!favorite_order_unsaved&&registry_bytes>2*sizeof(WCHAR));
        /* Simulated restart: new list and changed representation of defaults. */
        favorite_order_unsaved=0;FavoriteEntry e[6];for(int i=0;i<6;i++)e[i].source=nodes[i].source;
        e[0].source=source(1,L"Recent Places.lnk");e[1].source=source(2,L"");e[2].source=source(3,L"ALPHA.LNK");
        reset_entries(e,6);assert(restore_saved_favorite_order());check(e,order,6);permutations++;return;
    }
    for(int i=at;i<6;i++){int v=order[i];order[i]=order[at];order[at]=v;permute(at+1,order);v=order[i];order[i]=order[at];order[at]=v;}
}
int main(void){
    nodes[0].source=source(0,L"");nodes[1].source=source(2,L"Desktop.lnk");nodes[2].source=source(3,L"alpha.lnk");nodes[3].source=source(3,L"Übung.lnk");nodes[4].source=source(3,L"alpha");nodes[5].source=source(3,L"zeta.lnk");
    int order[]={0,1,2,3,4,5};assert(!restore_saved_favorite_order());permute(0,order);assert(permutations==720);
    /* Removed entries do not reappear, unknown or duplicate keys ignored,
       newly added entries append. Old saved order is not rewritten on refresh. */
    WCHAR data[]=L"zeta.lnk\0:Desktop\0deleted.lnk\0ALPHA.LNK\0zeta.lnk\0";memcpy(registry,data,sizeof(data));registry_bytes=sizeof(data);
    FavoriteEntry e[6];for(int i=0;i<5;i++)e[i].source=nodes[i].source;e[5].source=source(3,L"zeta.lnk");reset_entries(e,6);
    assert(restore_saved_favorite_order());int expected[]={5,1,2,0,3,4};check(e,expected,6);
    WCHAR malformed[]={L'x',0,L'y',0};reset_entries(e,6);assert(!apply_saved_favorite_order(malformed,4));check(e,order,6);
    WCHAR interior[]={L'x',0,0,L'y',0,0};assert(!apply_saved_favorite_order(interior,6));check(e,order,6);
    WCHAR longname[262];for(int i=0;i<260;i++)longname[i]=L'x';longname[260]=longname[261]=0;assert(!apply_saved_favorite_order(longname,262));
    failed_write=1;save_favorite_order();assert(favorite_order_unsaved&&status_count==1&&!restore_saved_favorite_order());failed_write=0;
    save_favorite_order();assert(!favorite_order_unsaved);fail_read=1;assert(!restore_saved_favorite_order());fail_read=0;
    alloc_fail=1;assert(!restore_saved_favorite_order());save_favorite_order();assert(favorite_order_unsaved&&status_count==2);alloc_fail=0;
    count=0;save_favorite_order();assert(registry_bytes==4&&!favorite_order_unsaved);reset_entries(e,6);assert(restore_saved_favorite_order());check(e,order,6);
    registry_bytes=3;assert(!restore_saved_favorite_order());registry_bytes=FAVORITE_ORDER_MAX_BYTES+2;assert(!restore_saved_favorite_order());
    printf("Favorites persistence: %u exact restart permutations; defaults, Unicode, case-insensitive filenames, missing/new entries, invalid registry, read/write/alloc errors passed.\n",permutations);return 0;
}
