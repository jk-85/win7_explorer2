/* Native UInt64 System.Size conditions; no localized text or 32-bit size
   conversion reaches the Windows 10 query parser for numeric Size: filters. */
#include "search_size_policy.h"
typedef struct {GUID fmtid;unsigned int pid;} SearchSizeKey;
static const SearchSizeKey search_size_key={{0xb725f130,0x47ef,0x101a,{0xa5,0xf1,0x02,0x60,0x8c,0x9e,0xeb,0xac}},12};
typedef struct {unsigned short vt,reserved[3];unsigned long long value[2];} SearchSizeVariant;
typedef struct {
    SearchDateFactoryVtbl base;
    void *create_string_leaf,*create_integer_leaf,*create_boolean_leaf;
    HRESULT (WINAPI *CreateLeaf)(SearchCOM*,const SearchSizeKey*,int,const SearchSizeVariant*,LPCWSTR,LPCWSTR,void*,void*,void*,int,const GUID*,void**);
} SearchSizeFactoryVtbl;
_Static_assert(sizeof(SearchSizeKey)==20&&sizeof(SearchSizeVariant)==24&&__builtin_offsetof(SearchSizeFactoryVtbl,CreateLeaf)==14*8,"Size condition ABI");
static HRESULT search_size_condition(const SearchSizePlan *plan,SearchCOM *other,SearchCOM **out){
    *out=NULL;SearchCOM *factory=NULL,*leaves[3]={0};ULONG count=0;
    HRESULT hr=CoCreateInstance(&CLSID_SearchConditionFactory,NULL,1,&IID_SearchConditionFactory2,(void**)&factory);
    if(FAILED(hr)||!factory)goto done;
    const SearchSizeFactoryVtbl *f=(const SearchSizeFactoryVtbl*)factory->v;
    for(int i=0;i<plan->count;i++){
        SearchSizeVariant v={0};v.vt=21;v.value[0]=plan->bound[i].bytes; /* VT_UI8 */
        hr=f->CreateLeaf(factory,&search_size_key,plan->bound[i].op,&v,NULL,NULL,NULL,NULL,NULL,0,&IID_SearchCondition,(void**)&leaves[count]);
        count++;if(FAILED(hr)||!leaves[count-1])goto done;
    }
    if(!count){hr=E_FAIL;goto done;}
    if(other)leaves[count++]=other;
    if(count==1){*out=leaves[0];leaves[0]=NULL;hr=S_OK;}
    else hr=f->base.CreateCompoundFromArray(factory,0,leaves,count,0,&IID_SearchCondition,(void**)out);
 done:
    for(ULONG i=0;i<count;i++)if(leaves[i]!=other)search_com_release(leaves[i]);search_com_release(factory);
    if(FAILED(hr)&&*out){search_com_release(*out);*out=NULL;}
    return !FAILED(hr)&&*out?S_OK:FAILED(hr)?hr:E_FAIL;
}
