/* Exercise the exact Win10 numeric parser and scoped search COM wiring. */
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
static SearchCOM condition_factory,folder_factory,manager,parser,solution,condition,resolved,array,leaves[2],date_leaves[2],size_and,date_and;
static BOOL english;
static SearchDate expected_day={2023,5,20};
static int refs,steps,fail_at,size_calls,date_calls,and_calls,parse_calls;
static SearchSizePlan expected;static LPCWSTR expected_text;static BOOL expect_date;
static PIDL scope=(void*)1;
static HRESULT step(void){return ++steps==fail_at?E_FAIL:S_OK;}
static HRESULT give(SearchCOM *p,void **out){*out=NULL;HRESULT hr=step();if(!FAILED(hr)){*out=p;refs++;}return hr;}
static ULONG release(SearchCOM *p){assert(p&&refs>0);return --refs;}
static HRESULT size_leaf(SearchCOM *p,const SearchSizeKey *key,int op,const SearchSizeVariant *v,LPCWSTR type,LPCWSTR locale,void *a,void *b,void *c,int flags,const GUID *iid,void **out){
    assert(p==&condition_factory&&!memcmp(key,&search_size_key,sizeof(*key))&&key->pid==12&&v->vt==21&&!type&&!locale&&!a&&!b&&!c&&!flags&&!memcmp(iid,&IID_SearchCondition,sizeof(*iid)));
    int i=size_calls++;assert(i<expected.count&&op==expected.bound[i].op&&v->value[0]==expected.bound[i].bytes);return give(&leaves[i],out);
}
static HRESULT date_leaf(SearchCOM *p,LPCWSTR property,int op,LPCWSTR semantic,const SearchDateVariant *v,void *a,void *b,void *c,BOOL expand,SearchCOM **out){
    assert(p==&condition_factory&&expect_date&&!lstrcmpW(property,L"System.DateModified")&&v->vt==64&&semantic&&!a&&!b&&!c&&!expand);
    int i=date_calls++;assert(i<2&&op==(i?3:6)&&v->value.ft.lo==(unsigned)(expected_day.day+i));return give(&date_leaves[i],(void**)out);
}
static HRESULT compound(SearchCOM *p,int type,SearchCOM **items,ULONG n,int flags,const GUID *iid,void **out){
    assert(p==&condition_factory&&type==0&&!flags&&!memcmp(iid,&IID_SearchCondition,sizeof(*iid)));and_calls++;
    if(items[0]==&date_leaves[0]){assert(expect_date&&n==(unsigned)(2+(*expected_text!=0))&&items[1]==&date_leaves[1]);if(*expected_text)assert(items[2]==&resolved);return give(&date_and,out);}
    assert(items[0]==&leaves[0]&&n==(unsigned)(expected.count+(expect_date||*expected_text)));if(expected.count==2)assert(items[1]==&leaves[1]);
    if(expect_date)assert(items[n-1]==&date_and);else if(*expected_text)assert(items[n-1]==&resolved);return give(&size_and,out);
}
BOOL TzSpecificLocalTimeToSystemTime(const void *z,const SearchSystemTime *l,SearchSystemTime *u){assert(!z&&l->year==expected_day.year&&l->month==expected_day.month&&l->hour==0);*u=*l;return !FAILED(step());}
BOOL SystemTimeToFileTime(const SearchSystemTime *s,SearchFileTime *f){f->lo=s->day;return !FAILED(step());}
void GetLocalTime(SearchSystemTime *s){s->year=2026;}
unsigned short GetUserDefaultUILanguage(void){return 1031;}
static HRESULT create_parser(SearchCOM *p,LPCWSTR catalog,unsigned short lang,const GUID *iid,void **out){assert(p==&manager&&lang==1031&&!lstrcmpW(catalog,L"SystemIndex")&&!memcmp(iid,&IID_SearchParser,sizeof(*iid)));return give(&parser,out);}
static HRESULT initialize(SearchCOM *p,BOOL nqs,BOOL wildcard,SearchCOM *q){assert(p==&manager&&!nqs&&wildcard&&q==&parser);return step();}
static HRESULT parse(SearchCOM *p,LPCWSTR text,void *custom,SearchCOM **out){assert(p==&parser&&!custom&&!lstrcmpW(text,expected_text));parse_calls++;return give(&solution,(void**)out);}
static HRESULT get_query(SearchCOM *p,SearchCOM **out,void **main_type){assert(p==&solution&&!main_type);return give(&condition,(void**)out);}
static HRESULT resolve(SearchCOM *p,SearchCOM *c,UINT flags,const SearchSystemTime *now,SearchCOM **out){assert(p==&solution&&c==&condition&&flags==0x40&&now->year==2026);return give(&resolved,(void**)out);}
HRESULT SHCreateShellItemArrayFromIDLists(UINT n,const PIDL *p,void **out){assert(n==1&&*p==scope);return give(&array,out);}
static HRESULT display(SearchCOM *p,LPCWSTR q){assert(p==&folder_factory&&!lstrcmpW(q,english?L"Search results":L"Suchergebnisse"));return step();}
static HRESULT set_scope(SearchCOM *p,SearchCOM *a){assert(p==&folder_factory&&a==&array);return step();}
static HRESULT set_condition(SearchCOM *p,SearchCOM *c){assert(p==&folder_factory);assert(c==(!expected.count?(expect_date?&date_and:&resolved):expected.count==1&&!expect_date&&!*expected_text?&leaves[0]:&size_and));return step();}
static HRESULT get_id(SearchCOM *p,PIDL *out){assert(p==&folder_factory);HRESULT hr=step();if(!FAILED(hr))*out=CoTaskMemAlloc(1);return hr;}
static const SearchUnknownVtbl unknown={NULL,NULL,release};
static const SearchSizeFactoryVtbl size_v={{{NULL,NULL,release},NULL,NULL,date_leaf,NULL,NULL,NULL,NULL,compound},NULL,NULL,NULL,size_leaf};
static const SearchFactoryVtbl factory_v={{NULL,NULL,release},display,{0},set_scope,set_condition,NULL,get_id};
static const SearchManagerVtbl manager_v={{NULL,NULL,release},create_parser,initialize};
static const SearchParserVtbl parser_v={{NULL,NULL,release},parse};
static const SearchSolutionVtbl solution_v={{NULL,NULL,release},NULL,NULL,NULL,resolve,get_query};
static HRESULT CoCreateInstance(const GUID *cls,void *outer,uint32_t ctx,const GUID *iid,void **out){
    assert(!outer&&ctx==1);
    if(!memcmp(cls,&CLSID_SearchConditionFactory,sizeof(*cls))){assert(!memcmp(iid,&IID_SearchConditionFactory2,sizeof(*iid)));return give(&condition_factory,out);}
    if(!memcmp(cls,&CLSID_SearchParserManager,sizeof(*cls))){assert(!memcmp(iid,&IID_SearchParserManager,sizeof(*iid)));return give(&manager,out);}
    assert(!memcmp(cls,&CLSID_SearchFolderFactory,sizeof(*cls))&&!memcmp(iid,&IID_SearchFolderFactory,sizeof(*iid)));return give(&folder_factory,out);
}
static void reset(void){assert(!refs&&!allocs);steps=size_calls=date_calls=and_calls=parse_calls=0;}
static unsigned exercise(LPCWSTR q,BOOL win10){
    fail_at=0;reset();PIDL result=NULL;assert(make_search_folder(q,scope,&result,win10,english)==S_OK&&result&&size_calls==expected.count&&date_calls==(expect_date?2:0)&&parse_calls==(*expected_text!=0));CoTaskMemFree(result);assert(!refs&&!allocs);
    int total=steps;for(fail_at=1;fail_at<=total;fail_at++){reset();assert(FAILED(make_search_folder(q,scope,&result,win10,english))&&!result&&!refs&&!allocs);}
    return (unsigned)(total+1);
}
int main(void){
    condition_factory.v=&size_v.base.base;folder_factory.v=&factory_v.base;manager.v=&manager_v.base;parser.v=&parser_v.base;solution.v=&solution_v.base;
    condition.v=resolved.v=array.v=leaves[0].v=leaves[1].v=date_leaves[0].v=date_leaves[1].v=size_and.v=date_and.v=&unknown;
    struct {LPCWSTR q,rest;int count;unsigned long long a,b;int op1,op2;} cases[]={
        {L"Size:>100MB",L"",1,104857600,0,4,0},{L"Size:<1MB",L"",1,1048576,0,3,0},
        {L"Size:10KB..20KB",L"",2,10240,20480,6,5},{L"Size:>=5GB",L"",1,5368709120ull,0,6,0},
        {L"*.mp4 SYSTEM.SIZE: > 100 MB",L"*.mp4",1,104857600,0,4,0},{L"size:<=1,5GiB *.pdf",L"*.pdf",1,1610612736,0,5,0},
        {L"Size:0",L"",1,0,0,1,0},{L"Size:18446744073709551615B",L"",1,~0ull,0,1,0},
        {L"Size:<0.1KB",L"",1,103,0,3,0},{L"Size:>=0.1KB",L"",1,103,0,6,0},
        {L"Size:>0.1KB",L"",1,102,0,4,0},{L"Size:0.1KB",L"",2,103,102,6,5},
        {L"Size:1.5TB",L"",1,1649267441664ull,0,1,0},{L"Size: 10 KB .. 20 KB",L"",2,10240,20480,6,5}};
    unsigned tests=0;
    for(unsigned i=0;i<sizeof(cases)/sizeof(*cases);i++){
        WCHAR rest[SEARCH_CAP];SearchSizePlan plan={0};assert(sf_size_plan(cases[i].q,rest,SEARCH_CAP,&plan)==1&&!lstrcmpW(rest,cases[i].rest));
        assert(plan.count==cases[i].count&&plan.bound[0].bytes==cases[i].a&&plan.bound[0].op==cases[i].op1);
        if(plan.count==2)assert(plan.bound[1].bytes==cases[i].b&&plan.bound[1].op==cases[i].op2);
        expected=plan;expected_text=cases[i].rest;tests+=exercise(cases[i].q,1);
    }
    expected=(SearchSizePlan){.bound={{1048576,4}},.count=1};expected_text=L"*.pdf";expect_date=1;
    tests+=exercise(L"*.pdf DateModified:20.05.2023 Size:>1MB",1);
    /* Exact edited AQS examples: each newly generated condition must contain
       the new year and (when present) the >5120 byte filter. Both OS paths. */
    for(int win10=0;win10<=1;win10++){
        expected=(SearchSizePlan){0};expected_text=L"";expected_day=(SearchDate){2013,10,10};
        tests+=exercise(L"DateModified:10.10.2013",win10);
        expected_day.year=2014;tests+=exercise(L"DateModified:10.10.2014",win10);
        if(win10){expected=(SearchSizePlan){.bound={{5120,4}},.count=1};expected_text=L"";}
        else expected_text=L"System.Size:>5KB";
        tests+=exercise(L"DateModified:10.10.2014 Size:>5KB",win10);
        expected_day.year=2013;tests+=exercise(L"DateModified:10.10.2013 Size:>5KB",win10);
    }
    expect_date=0;expected=(SearchSizePlan){0};expected_text=L"System.Size:>100MB";tests+=exercise(L"Size:>100MB",0);
    english=1;tests+=exercise(L"Size:>100MB",0);expected=(SearchSizePlan){.bound={{104857600,4}},.count=1};expected_text=L"";tests+=exercise(L"Size:>100MB",1);
    const LPCWSTR native[]={L"Size:large",L"\"Size:10KB\"",L"Size:>1KB OR *.pdf",L"(Size:>1KB)",L"Size:>1KB Size:<1MB",L"-Size:10KB"};
    for(unsigned i=0;i<sizeof(native)/sizeof(*native);i++){WCHAR r[SEARCH_CAP];SearchSizePlan p;assert(sf_size_plan(native[i],r,SEARCH_CAP,&p)==0);}
    const LPCWSTR invalid[]={L"Size:",L"Size:>",L"Size:20KB..10KB",L"Size:18446744073709551616B",L"Size:18446744073709551615GB",L"Size:10KB..",L"Size:1.2.3MB"};
    for(unsigned i=0;i<sizeof(invalid)/sizeof(*invalid);i++){WCHAR r[SEARCH_CAP];SearchSizePlan p;assert(sf_size_plan(invalid[i],r,SEARCH_CAP,&p)<0);}
    printf("Win10 size: %u successful/injected failure COM paths; 64-bit byte values, locale decimals, range bounds, combined filename/date filters, native fallback and Win7 path passed.\n",tests);return 0;
}
