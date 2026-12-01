/* Native, in-memory search folder. No search-ms URI, ShellExecute or external
   window. Public Vista/Windows 7 structured query and search-folder interfaces.
   All COM objects are created/released inside the private worker apartment.
   Only the absolute PIDL is returned to the embedded IExplorerBrowser. */
static const GUID CLSID_SearchParserManager={0x5088b39a,0x29b4,0x4d9d,{0x82,0x45,0x4e,0xe2,0x89,0x22,0x2f,0x66}};
static const GUID IID_SearchParserManager={0xa879e3c4,0xaf77,0x44fb,{0x8f,0x37,0xeb,0xd1,0x48,0x7c,0xf9,0x20}};
static const GUID IID_SearchParser={0x2ebdee67,0x3505,0x43f8,{0x99,0x46,0xea,0x44,0xab,0xc8,0xe5,0xb0}};
static const GUID CLSID_SearchFolderFactory={0x14010e02,0xbbbd,0x41f0,{0x88,0xe3,0xed,0xa3,0x71,0x21,0x65,0x84}};
static const GUID IID_SearchFolderFactory={0xa0ffbc28,0x5482,0x4366,{0xbe,0x27,0x3e,0x81,0xe7,0x8e,0x06,0xc2}};
typedef struct SearchCOM SearchCOM;
typedef struct {HRESULT (WINAPI *QueryInterface)(SearchCOM*,const GUID*,void**);ULONG (WINAPI *AddRef)(SearchCOM*);ULONG (WINAPI *Release)(SearchCOM*);} SearchUnknownVtbl;
struct SearchCOM {const SearchUnknownVtbl *v;};
typedef struct {SearchUnknownVtbl base;HRESULT (WINAPI *CreateLoadedParser)(SearchCOM*,LPCWSTR,unsigned short,const GUID*,void**);HRESULT (WINAPI *InitializeOptions)(SearchCOM*,BOOL,BOOL,SearchCOM*);} SearchManagerVtbl;
typedef struct {SearchUnknownVtbl base;HRESULT (WINAPI *Parse)(SearchCOM*,LPCWSTR,void*,SearchCOM**);} SearchParserVtbl;
typedef struct {unsigned short year,month,day_of_week,day,hour,minute,second,millisecond;} SearchSystemTime;
DLL void WINAPI GetLocalTime(SearchSystemTime*);
DLL unsigned short WINAPI GetUserDefaultUILanguage(void);
DLL HRESULT WINAPI SHCreateShellItemArrayFromIDLists(UINT,const PIDL*,void**);
typedef struct {SearchUnknownVtbl base;void *make_not,*make_and_or,*make_leaf;HRESULT (WINAPI *Resolve)(SearchCOM*,SearchCOM*,UINT,const SearchSystemTime*,SearchCOM**);HRESULT (WINAPI *GetQuery)(SearchCOM*,SearchCOM**,void**);} SearchSolutionVtbl;
typedef struct {SearchUnknownVtbl base;HRESULT (WINAPI *SetDisplayName)(SearchCOM*,LPCWSTR);void *reserved[7];HRESULT (WINAPI *SetScope)(SearchCOM*,SearchCOM*);HRESULT (WINAPI *SetCondition)(SearchCOM*,SearchCOM*);void *get_shell_item;HRESULT (WINAPI *GetIDList)(SearchCOM*,PIDL*);} SearchFactoryVtbl;
_Static_assert(__builtin_offsetof(SearchSolutionVtbl,Resolve)==6*8&&__builtin_offsetof(SearchSolutionVtbl,GetQuery)==7*8&&__builtin_offsetof(SearchFactoryVtbl,SetScope)==11*8&&__builtin_offsetof(SearchFactoryVtbl,GetIDList)==14*8,"Search COM ABI");
static void search_com_release(SearchCOM *p){if(p)p->v->Release(p);}
#include "search_date_engine.inc"
#include "search_size_engine.inc"
static HRESULT make_search_folder(LPCWSTR query,PIDL scope,PIDL *target,BOOL win10,BOOL english){
    SearchCOM *manager=NULL,*parser=NULL,*solution=NULL,*condition=NULL,*resolved=NULL,*date_condition=NULL,*size_condition=NULL,*factory=NULL,*array=NULL;
    HRESULT hr=E_FAIL;*target=NULL;if(!query||!*query||!scope)return E_FAIL;
    /* Keep the human-readable query separate from its canonical representation.
       German absolute date filters in simple AND queries are native conditions. */
    LPWSTR text=CoTaskMemAlloc((SEARCH_CAP+SEARCH_NATIVE_CAP+(win10?SEARCH_CAP:0))*sizeof(WCHAR));if(!text)return E_FAIL;
    LPWSTR canonical=text+SEARCH_CAP;SearchDateBounds bounds={0};int dated=sf_date_plan(query,text,SEARCH_CAP,&bounds);
    if(dated<0)goto done;
    LPCWSTR remainder=dated?text:query;SearchSizePlan size_plan={0};int sized=0;
    if(win10){
        LPWSTR size_text=canonical+SEARCH_NATIVE_CAP;
        sized=sf_size_plan(remainder,size_text,SEARCH_CAP,&size_plan);
        if(sized<0)goto done;if(sized)remainder=size_text;
    }
    if(!sf_normalize(remainder,canonical,SEARCH_NATIVE_CAP,1))goto done;
    if(*canonical){
        hr=CoCreateInstance(&CLSID_SearchParserManager,NULL,1,&IID_SearchParserManager,(void**)&manager);
        if(FAILED(hr)||!manager)goto done;
        const SearchManagerVtbl *m=(const SearchManagerVtbl*)manager->v;
        hr=m->CreateLoadedParser(manager,L"SystemIndex",GetUserDefaultUILanguage(),&IID_SearchParser,(void**)&parser);
        if(FAILED(hr)||!parser)goto done;
        hr=m->InitializeOptions(manager,0,1,parser);if(FAILED(hr))goto done;
        const SearchParserVtbl *p=(const SearchParserVtbl*)parser->v;
        hr=p->Parse(parser,canonical,NULL,&solution);if(FAILED(hr)||!solution)goto done;
        const SearchSolutionVtbl *s=(const SearchSolutionVtbl*)solution->v;
        hr=s->GetQuery(solution,&condition,NULL);if(FAILED(hr)||!condition)goto done;
        SearchSystemTime now={0};GetLocalTime(&now);
        hr=s->Resolve(solution,condition,0x40u,&now,&resolved);if(FAILED(hr)||!resolved)goto done;
    }
    if(dated){hr=search_date_condition(&bounds,resolved,&date_condition);if(FAILED(hr)||!date_condition)goto done;}
    if(sized){hr=search_size_condition(&size_plan,dated?date_condition:resolved,&size_condition);if(FAILED(hr)||!size_condition)goto done;}
    if(!dated&&!sized&&!resolved)goto done;
    hr=SHCreateShellItemArrayFromIDLists(1,&scope,(void**)&array);if(FAILED(hr)||!array)goto done;
    hr=CoCreateInstance(&CLSID_SearchFolderFactory,NULL,1,&IID_SearchFolderFactory,(void**)&factory);if(FAILED(hr)||!factory)goto done;
    const SearchFactoryVtbl *f=(const SearchFactoryVtbl*)factory->v;
    /* A Shell travel-log revisit must not turn a query into a tab heading. */
    hr=f->SetDisplayName(factory,english?L"Search results":L"Suchergebnisse");if(FAILED(hr))goto done;
    hr=f->SetScope(factory,array);if(FAILED(hr))goto done;
    hr=f->SetCondition(factory,sized?size_condition:dated?date_condition:resolved);if(FAILED(hr))goto done;
    hr=f->GetIDList(factory,target);
 done:
    search_com_release(factory);search_com_release(array);search_com_release(size_condition);search_com_release(date_condition);search_com_release(resolved);search_com_release(condition);search_com_release(solution);search_com_release(parser);search_com_release(manager);CoTaskMemFree(text);
    if(FAILED(hr)&&*target){CoTaskMemFree(*target);*target=NULL;}
    return *target&&!FAILED(hr)?S_OK:FAILED(hr)?hr:E_FAIL;
}
