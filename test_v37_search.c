/* Exercise the exact search-folder implementation against mock COM APIs. */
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
typedef uint16_t WCHAR;typedef const WCHAR *LPCWSTR;typedef WCHAR *LPWSTR;
typedef int32_t BOOL,HRESULT;typedef uint32_t ULONG,UINT;typedef void *PIDL;
typedef struct {uint32_t a;uint16_t b,c;uint8_t d[8];} GUID;
static int lstrlenW(LPCWSTR s){int n=0;while(s[n])n++;return n;}
static int lstrcmpW(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b)a++,b++;return *a-*b;}
static int fold(WCHAR c){return c>='a'&&c<='z'?c-32:c;}
static int lstrcmpiW(LPCWSTR a,LPCWSTR b){while(*a&&fold(*a)==fold(*b))a++,b++;return fold(*a)-fold(*b);}
static HRESULT CoCreateInstance(const GUID*,void*,uint32_t,const GUID*,void**);
static int allocs;
#define SEARCH_CAP 1024
#include "search_filters.h"
static void *CoTaskMemAlloc(size_t n){void *p=malloc(n);if(p)allocs++;return p;}
static void CoTaskMemFree(void *p){if(p){free(p);allocs--;}}
#include "search_folder.inc"
#include "history_icon_policy.h"
static int step,fail_at,null_at,refs,releases;
static LPCWSTR expected_query,expected_canonical;
static PIDL expected_scope;
static SearchCOM manager,parser,solution,condition,resolved,array,factory;
static BOOL same(const GUID *a,const GUID *b){return memcmp(a,b,sizeof(*a))==0;}
static ULONG release(SearchCOM *p){assert(p);assert(refs>0);refs--;releases++;return 0;}
static HRESULT stage(int n,SearchCOM *obj,void **out){assert(++step==n);if(out)*out=NULL;if(fail_at==n)return E_FAIL;if(out&&null_at!=n){*out=obj;refs++;}return S_OK;}
static HRESULT create_parser(SearchCOM *p,LPCWSTR catalog,unsigned short lang,const GUID *iid,void **out){assert(p==&manager&&!lstrcmpW(catalog,L"SystemIndex")&&lang==1031&&same(iid,&IID_SearchParser));return stage(2,&parser,out);}
static HRESULT initialize(SearchCOM *p,BOOL nqs,BOOL wildcard,SearchCOM *q){assert(p==&manager&&!nqs&&wildcard&&q==&parser);return stage(3,NULL,NULL);}
static HRESULT parse(SearchCOM *p,LPCWSTR q,void *custom,SearchCOM **out){assert(p==&parser&&!custom&&!lstrcmpW(q,expected_canonical));return stage(4,&solution,(void**)out);}
static HRESULT get_query(SearchCOM *p,SearchCOM **out,void **main_type){assert(p==&solution&&!main_type);return stage(5,&condition,(void**)out);}
BOOL TzSpecificLocalTimeToSystemTime(const void *z,const SearchSystemTime *l,SearchSystemTime *u){(void)z;(void)l;(void)u;assert(0);return 0;}
BOOL SystemTimeToFileTime(const SearchSystemTime *s,SearchFileTime *f){(void)s;(void)f;assert(0);return 0;}
void GetLocalTime(SearchSystemTime *s){s->year=2026;s->month=11;s->day=30;}
unsigned short GetUserDefaultUILanguage(void){return 1031;}
static HRESULT resolve(SearchCOM *p,SearchCOM *c,UINT flags,const SearchSystemTime *now,SearchCOM **out){assert(p==&solution&&c==&condition&&flags==0x40&&now->year==2026&&now->day==30);return stage(6,&resolved,(void**)out);}
HRESULT SHCreateShellItemArrayFromIDLists(UINT n,const PIDL *scope,void **out){assert(n==1&&scope&&*scope==expected_scope);return stage(7,&array,out);}
static HRESULT display(SearchCOM *p,LPCWSTR q){assert(p==&factory&&!lstrcmpW(q,L"Suchergebnisse"));return stage(9,NULL,NULL);}
static HRESULT set_scope(SearchCOM *p,SearchCOM *a){assert(p==&factory&&a==&array);return stage(10,NULL,NULL);}
static HRESULT set_condition(SearchCOM *p,SearchCOM *c){assert(p==&factory&&c==&resolved);return stage(11,NULL,NULL);}
static HRESULT get_id(SearchCOM *p,PIDL *out){assert(p==&factory&&++step==12);*out=NULL;if(null_at!=12){*out=malloc(16);assert(*out);allocs++;}return fail_at==12?E_FAIL:S_OK;}
static const SearchManagerVtbl manager_v={{NULL,NULL,release},create_parser,initialize};
static const SearchParserVtbl parser_v={{NULL,NULL,release},parse};
static const SearchSolutionVtbl solution_v={{NULL,NULL,release},NULL,NULL,NULL,resolve,get_query};
static const SearchFactoryVtbl factory_v={{NULL,NULL,release},display,{0},set_scope,set_condition,NULL,get_id};
static const SearchUnknownVtbl unknown_v={NULL,NULL,release};
static HRESULT CoCreateInstance(const GUID *cls,void *outer,uint32_t ctx,const GUID *iid,void **out){assert(!outer&&ctx==1);if(same(cls,&CLSID_SearchParserManager)){assert(same(iid,&IID_SearchParserManager));return stage(1,&manager,out);}assert(same(cls,&CLSID_SearchFolderFactory)&&same(iid,&IID_SearchFolderFactory));return stage(8,&factory,out);}
int main(void){
    manager.v=&manager_v.base;parser.v=&parser_v.base;solution.v=&solution_v.base;factory.v=&factory_v.base;condition.v=resolved.v=array.v=&unknown_v;
    const LPCWSTR queries[]={L"*.mp4",L"Größe & Sonderzeichen",L"System.Size:>100MB",L"System.DateModified:heute",L"search-ms:query=abc",L"Size:>100MB",L"DateModified:heute"};
    const LPCWSTR canon[]={L"*.mp4",L"Größe & Sonderzeichen",L"System.Size:>100MB",L"System.DateModified:heute",L"search-ms:query=abc",L"System.Size:>100MB",L"System.DateModified:heute"};
    int tests=0;for(int side=0;side<2;side++)for(unsigned q=0;q<sizeof(queries)/sizeof(*queries);q++){
        expected_scope=(void*)(uintptr_t)(side+1);expected_query=queries[q];expected_canonical=canon[q];
        for(fail_at=0;fail_at<=12;fail_at++){step=refs=releases=0;null_at=0;PIDL result=NULL;HRESULT hr=make_search_folder(expected_query,expected_scope,&result,0,0);assert(!refs);if(!fail_at){assert(hr==S_OK&&result&&step==12&&releases==7);CoTaskMemFree(result);}else assert(FAILED(hr)&&!result&&step==fail_at);assert(!allocs);tests++;}
        fail_at=0;const int nulls[]={1,2,4,5,6,7,8,12};for(unsigned k=0;k<sizeof(nulls)/sizeof(*nulls);k++){null_at=nulls[k];step=refs=releases=0;PIDL result=NULL;assert(FAILED(make_search_folder(expected_query,expected_scope,&result,0,0))&&!result&&!refs&&!allocs&&step==null_at);tests++;}
    }
    PIDL result=(void*)1;assert(FAILED(make_search_folder(L"",(void*)1,&result,0,0))&&!result);assert(FAILED(make_search_folder(L"a",NULL,&result,0,0))&&!result);
    struct {LPCWSTR path;BOOL mapped;int kind;} icons[]={
        {L"C:\\",0,HIST_DRIVE},{L"z:/",1,HIST_MAPPED_DRIVE},{L"Z:\\some\\folder",1,HIST_FOLDER},{L"\\\\Server",0,HIST_SERVER},{L"\\\\Server\\",0,HIST_SERVER},{L"\\\\Server\\Share",0,HIST_SHARE},{L"\\\\Server\\Share\\Folder",0,HIST_FOLDER},{L"C:\\Archive.7Z",0,HIST_7Z},{L"C:\\a.ZIP",0,HIST_ZIP},{L"C:\\a.7z\\sub",0,HIST_FOLDER},{L"C:\\Ordner",0,HIST_FOLDER},{L"Computer",0,HIST_COMPUTER},{L"",0,HIST_FOLDER},{L"\\\\?\\C:\\Ordner",0,HIST_FOLDER},{L"\\\\Server\\Share\\a.7z",0,HIST_7Z}};
    for(unsigned i=0;i<sizeof(icons)/sizeof(*icons);i++)assert(history_icon_kind(icons[i].path,icons[i].mapped)==icons[i].kind);
    for(int i=0;i<26;i++){WCHAR p[]={L'a'+i,L':',L'\\',0};assert(history_drive_letter(p)==i);p[0]=L'A'+i;assert(history_drive_letter(p)==i);}
    printf("v37 search: %d scoped COM success/failure/null-result cases, query fidelity, exact scope, all releases, no protocol activation; history path icon classes and 52 drive-letter cases passed.\n",tests);return 0;
}
