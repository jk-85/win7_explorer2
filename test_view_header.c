/* Test the actual header-policy implementation with mock Shell interfaces. */
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
typedef int HRESULT;
typedef unsigned DWORD;
#define FAILED(hr) ((hr)<0)
static const int IID_IFolderView2=2;
typedef struct FolderView FolderView;
typedef struct FolderView2 FolderView2;
typedef struct ShellView ShellView;
typedef struct Browser Browser;
typedef struct {int (*Release)(FolderView*);} FolderViewVtbl;
typedef struct {FolderViewVtbl base; HRESULT (*GetCurrentFolderFlags)(FolderView2*,DWORD*); HRESULT (*SetCurrentFolderFlags)(FolderView2*,DWORD,DWORD);} FolderView2Vtbl;
struct FolderView {const FolderViewVtbl *v;};
struct FolderView2 {const FolderView2Vtbl *v;DWORD flags;int sets,releases,get_fail,set_fail;};
typedef struct {HRESULT (*QueryInterface)(ShellView*,const int*,void**);} ShellViewVtbl;
struct ShellView {const ShellViewVtbl *v;FolderView2 *f;};
typedef struct {HRESULT (*GetCurrentView)(Browser*,const int*,void**);} BrowserVtbl;
struct Browser {const BrowserVtbl *v;FolderView2 *f;};
#include "view_header.inc"
static int release(FolderView *f){return ++((FolderView2*)f)->releases;}
static HRESULT get(FolderView2 *f,DWORD *flags){if(f->get_fail)return -1;*flags=f->flags;return 0;}
static HRESULT set(FolderView2 *f,DWORD mask,DWORD value){
    assert(mask==0x01800000u&&value==0x01000000u);f->sets++;
    if(f->set_fail)return -1;f->flags=(f->flags&~mask)|(value&mask);return 0;
}
static HRESULT query(ShellView *v,const int *iid,void **out){assert(iid==&IID_IFolderView2);*out=v->f;return v->f?0:-1;}
static HRESULT current(Browser *b,const int *iid,void **out){assert(iid==&IID_IFolderView2);*out=b->f;return b->f?0:-1;}
int main(void){
    static const FolderView2Vtbl fv={{release},get,set};
    static const ShellViewVtbl sv={query};static const BrowserVtbl bv={current};
    for(unsigned i=0;i<4;i++){
        DWORD other=0x20200001u;
        FolderView2 f={.v=&fv,.flags=other|(i<<23)};ShellView v={&sv,&f};Browser b={&bv,&f};
        apply_shell_header_policy(&v);
        assert(f.flags==(other|FWF_NOHEADERINALLVIEWS));assert(f.releases==1&&f.sets==(i!=2));
        apply_browser_header_policy(&b);assert(f.releases==2&&f.sets==(i!=2));
        f.flags=other|FWF_NOCOLUMNHEADER;apply_browser_header_policy(&b);
        assert(f.flags==(other|FWF_NOHEADERINALLVIEWS)&&f.releases==3);
        f.get_fail=1;apply_browser_header_policy(&b);assert(f.releases==4&&f.sets==(i!=2)+2);
        f.set_fail=1;apply_browser_header_policy(&b);assert(f.releases==5);
    }
    ShellView unsupported={&sv,NULL};Browser absent={&bv,NULL};
    apply_shell_header_policy(&unsupported);apply_browser_header_policy(&absent);
    puts("Header policy: all flag combinations, unrelated flags preserved, no redundant writes, unsupported interfaces and failed calls passed.");
}
