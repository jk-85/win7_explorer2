/* Native date comparison path: mock the Win32 timezone conversion and COM
   factory to check exact local-day boundaries, operator codes and ownership. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define DLL
#define WINAPI
#define S_OK 0
#define E_FAIL (-1)
#define FAILED(h) ((HRESULT)(h)<0)
#define SEARCH_CAP 1024
typedef uint16_t WCHAR;typedef const WCHAR *LPCWSTR;typedef WCHAR *LPWSTR;
typedef int32_t BOOL,HRESULT;typedef uint32_t ULONG,UINT;typedef void *PIDL;
typedef struct {uint32_t a;uint16_t b,c;uint8_t d[8];} GUID;
static int lstrlenW(LPCWSTR s){int n=0;while(s[n])n++;return n;}
static int lstrcmpW(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b)a++,b++;return *a-*b;}
static int allocs;static void *CoTaskMemAlloc(size_t n){void *p=malloc(n);if(p)allocs++;return p;}static void CoTaskMemFree(void *p){if(p){free(p);allocs--;}}
static HRESULT CoCreateInstance(const GUID*,void*,uint32_t,const GUID*,void**);
#include "search_filters.h"
#include "search_folder.inc"
static SearchCOM condition_factory,leaf1,leaf2,compound,other,array,folder_factory;
static int refs,leaf_calls,tz_calls,compound_calls,fail_at,stage,expect_leaves,expect_compound;
static SearchDate expected[2];static int expected_ops[2];static int expect_other;static PIDL scope=(void*)1;
static HRESULT call(void){return ++stage==fail_at?E_FAIL:S_OK;}
static ULONG release(SearchCOM *p){assert(p&&refs>0);return --refs;}
static HRESULT create_leaf(SearchCOM *p,LPCWSTR property,int op,LPCWSTR semantic,const SearchDateVariant *v,void *a,void *b,void *c,BOOL expand,SearchCOM **out){
    assert(p==&condition_factory&&!lstrcmpW(property,L"System.DateModified")&&!lstrcmpW(semantic,L"System.StructuredQueryType.DateTime")&&v->vt==64&&!a&&!b&&!c&&!expand);
    int i=leaf_calls++;assert(i<expect_leaves&&op==expected_ops[i]);assert(v->value.ft.lo==(unsigned)(expected[i].year*10000+expected[i].month*100+expected[i].day)&&v->value.ft.hi==22);
    if(FAILED(call()))return E_FAIL;*out=i?&leaf2:&leaf1;refs++;return S_OK;
}
static HRESULT create_compound(SearchCOM *p,int type,SearchCOM **items,ULONG n,int flags,const GUID *iid,void **out){
    assert(p==&condition_factory&&type==0&&n==(unsigned)(expect_leaves+expect_other)&&!flags&&!memcmp(iid,&IID_SearchCondition,sizeof(*iid))&&items[0]==&leaf1);if(expect_leaves==2)assert(items[1]==&leaf2);if(expect_other)assert(items[n-1]==&other);compound_calls++;
    if(FAILED(call()))return E_FAIL;*out=&compound;refs++;return S_OK;
}
BOOL TzSpecificLocalTimeToSystemTime(const void *z,const SearchSystemTime *local,SearchSystemTime *utc){assert(!z&&tz_calls<expect_leaves&&local->hour==0&&local->minute==0&&local->second==0);SearchDate d=expected[tz_calls++];assert(local->year==d.year&&local->month==d.month&&local->day==d.day);if(FAILED(call()))return 0;*utc=*local;utc->hour=22;return 1;}
BOOL SystemTimeToFileTime(const SearchSystemTime *s,SearchFileTime *f){assert(s->hour==22);if(FAILED(call()))return 0;f->lo=s->year*10000+s->month*100+s->day;f->hi=s->hour;return 1;}
void GetLocalTime(SearchSystemTime *s){(void)s;assert(0);}
unsigned short GetUserDefaultUILanguage(void){assert(0);return 1031;}
HRESULT SHCreateShellItemArrayFromIDLists(UINT n,const PIDL *p,void **out){assert(n==1&&*p==scope);if(FAILED(call()))return E_FAIL;*out=&array;refs++;return S_OK;}
static HRESULT display(SearchCOM *p,LPCWSTR q){assert(p==&folder_factory&&!lstrcmpW(q,L"Suchergebnisse"));return call();}
static HRESULT set_scope(SearchCOM *p,SearchCOM *a){assert(p==&folder_factory&&a==&array);return call();}
static HRESULT set_condition(SearchCOM *p,SearchCOM *c){assert(p==&folder_factory&&c==&compound);return call();}
static HRESULT get_id(SearchCOM *p,PIDL *out){assert(p==&folder_factory);if(FAILED(call()))return E_FAIL;*out=CoTaskMemAlloc(1);return S_OK;}
static const SearchUnknownVtbl unknown={NULL,NULL,release};
static const SearchDateFactoryVtbl date_v={{NULL,NULL,release},NULL,NULL,create_leaf,NULL,NULL,NULL,NULL,create_compound};
static const SearchFactoryVtbl factory_v={{NULL,NULL,release},display,{0},set_scope,set_condition,NULL,get_id};
static HRESULT CoCreateInstance(const GUID *cls,void *outer,uint32_t ctx,const GUID *iid,void **out){assert(!outer&&ctx==1);if(FAILED(call()))return E_FAIL;if(!memcmp(cls,&CLSID_SearchConditionFactory,sizeof(*cls))){assert(!memcmp(iid,&IID_SearchConditionFactory2,sizeof(*iid)));*out=&condition_factory;}else{assert(!memcmp(cls,&CLSID_SearchFolderFactory,sizeof(*cls))&&!memcmp(iid,&IID_SearchFolderFactory,sizeof(*iid)));*out=&folder_factory;}refs++;return S_OK;}
static void reset(void){assert(!refs&&!allocs);stage=leaf_calls=tz_calls=compound_calls=0;}
int main(void){
    condition_factory.v=&date_v.base;folder_factory.v=&factory_v.base;leaf1.v=leaf2.v=compound.v=other.v=array.v=&unknown;
    expected[0]=(SearchDate){2023,5,20};expected[1]=(SearchDate){2023,5,21};expected_ops[0]=6;expected_ops[1]=3;expect_leaves=2;expect_other=0;expect_compound=1;
    unsigned tests=0;for(fail_at=0;fail_at<=14;fail_at++){
        reset();PIDL result=NULL;HRESULT hr=make_search_folder(L"DateModified:20.05.2023",scope,&result,0,0);
        if(!fail_at){assert(hr==S_OK&&result&&leaf_calls==2&&tz_calls==2&&compound_calls==1&&stage==14);CoTaskMemFree(result);}else assert(FAILED(hr)&&!result&&stage==fail_at);assert(!refs&&!allocs);tests++;
    }
    SearchDateBounds bounds={.from={2023,5,20},.to={2023,5,21},.lower=1,.upper=1};
    for(int both=0;both<=1;both++)for(expect_other=0;expect_other<=1;expect_other++){
        bounds.upper=both;expect_leaves=both?2:1;expect_compound=expect_leaves+expect_other>1;
        int total=1+3*expect_leaves+expect_compound;
        for(fail_at=0;fail_at<=total;fail_at++){
            reset();SearchCOM *result=NULL;HRESULT hr=search_date_condition(&bounds,expect_other?&other:NULL,&result);
            if(!fail_at){assert(hr==S_OK&&result==(expect_compound?&compound:&leaf1)&&compound_calls==expect_compound);search_com_release(result);}else assert(FAILED(hr)&&!result);assert(!refs&&!allocs);tests++;
        }
    }
    printf("v38 typed date COM: %u success and injected failure cases, date-only search folder, local-midnight conversion, VT_FILETIME values, range AND and combined filter ownership passed.\n",tests);return 0;
}
