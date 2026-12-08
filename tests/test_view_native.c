/* Exercise the actual native preset setter, not an idealized index-only
   mock. Some Shell implementations reject FVM_SMALLICON or the sized API
   for non-icon modes; the equivalent alternate must still be attempted. */
#include <assert.h>
#include <stdio.h>
#include <stddef.h>
#include "view_policy.h"
typedef int HRESULT,BOOL;
typedef unsigned UINT;
#define E_FAIL (-1)
#define FAILED(h) ((h)<0)
static const int IID_IFolderView2=2,IID_IFolderView=1;
typedef struct FolderView FolderView;
typedef struct FolderView2 FolderView2;
typedef struct Browser Browser;
typedef struct {int (*Release)(FolderView*); HRESULT (*SetCurrentViewMode)(FolderView*,UINT);} FolderViewVtbl;
typedef struct {FolderViewVtbl base;HRESULT (*SetViewModeAndIconSize)(FolderView2*,UINT,int);} FolderView2Vtbl;
struct FolderView {const FolderViewVtbl *v;};
struct FolderView2 {const FolderView2Vtbl *v;};
typedef struct {HRESULT (*GetCurrentView)(Browser*,const int*,void**);} BrowserVtbl;
struct Browser {const BrowserVtbl *v;FolderView2 f;};
static int mode_only_fail,sized_fail,small_fail,no_extended;
static int modes,sizes,releases,actual_size;
static UINT actual_mode;
static int release(FolderView *f){assert(f);return ++releases;}
static HRESULT mode_only(FolderView *f,UINT mode){assert(f);modes++;if(mode_only_fail)return E_FAIL;actual_mode=mode;actual_size=-1;return 0;}
static HRESULT sized(FolderView2 *f,UINT mode,int size){assert(f);sizes++;if(sized_fail||(small_fail&&mode==2))return E_FAIL;actual_mode=mode;actual_size=size;return 0;}
static HRESULT current(Browser *b,const int *iid,void **o){if(no_extended&&iid==&IID_IFolderView2){*o=NULL;return E_FAIL;}assert(iid==&IID_IFolderView2||iid==&IID_IFolderView);*o=&b->f;return 0;}
#include "view_native.inc"
int main(void){
    static const FolderView2Vtbl fv={{release,mode_only},sized};static const BrowserVtbl bv={current};Browser b={&bv,{&fv}};
    for(unsigned i=0;i<VIEW_COUNT;i++){
        int m=modes,s=sizes,r=releases;
        assert(request_native_view(&b,view_modes[i],view_sizes[i],0)==0);
        assert(view_index(actual_mode,actual_size)==i&&releases==r+1);
        assert(modes==m+(i>=4)&&sizes==s+(i<4));
    }
    small_fail=1;int s=sizes;
    assert(request_native_view(&b,2,16,0)==0&&actual_mode==1&&actual_size==16&&sizes==s+2);
    assert(view_index(actual_mode,actual_size)==3);
    s=sizes;assert(request_native_view(&b,2,16,1)==0&&actual_mode==1&&sizes==s+1);small_fail=0;
    mode_only_fail=1;for(unsigned i=4;i<VIEW_COUNT;i++)assert(request_native_view(&b,view_modes[i],-1,0)==0&&view_index(actual_mode,actual_size)==i);
    mode_only_fail=0;sized_fail=1;
    for(unsigned i=4;i<VIEW_COUNT;i++)assert(request_native_view(&b,view_modes[i],-1,1)==0&&view_index(actual_mode,actual_size)==i);
    assert(FAILED(request_native_view(&b,1,256,0)));
    sized_fail=0;no_extended=1;assert(request_native_view(&b,4,-1,0)==0&&actual_mode==4);
    puts("Native view API: all eight presets, mode-only calls, alternate size calls, small-icon alias and IFolderView fallback passed.");
}
