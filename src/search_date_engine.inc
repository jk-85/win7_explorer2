/* Explicit local-day boundaries represented as native VT_FILETIME conditions.
   No dependence on the Windows UI language or short-date format. Win7 APIs. */
static const GUID CLSID_SearchConditionFactory={0xe03e85b0,0x7be3,0x4000,{0xba,0x98,0x6c,0x13,0xde,0x9f,0xa4,0x86}};
static const GUID IID_SearchConditionFactory2={0x71d222e1,0x432f,0x429e,{0x8c,0x13,0xb6,0xda,0xfd,0xe5,0x07,0x7a}};
static const GUID IID_SearchCondition={0x0fc988d4,0xc935,0x4b97,{0xa9,0x73,0x46,0x28,0x2e,0xa1,0x75,0xc8}};
typedef struct {unsigned int lo,hi;} SearchFileTime;
typedef struct {unsigned short vt,reserved[3];union {SearchFileTime ft;unsigned long long align[2];} value;} SearchDateVariant;
_Static_assert(sizeof(SearchDateVariant)==24&&__builtin_offsetof(SearchDateVariant,value)==8,"Date PROPVARIANT ABI");
DLL BOOL WINAPI TzSpecificLocalTimeToSystemTime(const void*,const SearchSystemTime*,SearchSystemTime*);
DLL BOOL WINAPI SystemTimeToFileTime(const SearchSystemTime*,SearchFileTime*);
typedef struct {SearchUnknownVtbl base;void *make_not,*make_and_or;
    HRESULT (WINAPI *MakeLeaf)(SearchCOM*,LPCWSTR,int,LPCWSTR,const SearchDateVariant*,void*,void*,void*,BOOL,SearchCOM**);
    void *resolve,*create_true_false,*create_negation,*create_compound_object;
    HRESULT (WINAPI *CreateCompoundFromArray)(SearchCOM*,int,SearchCOM**,ULONG,int,const GUID*,void**);
} SearchDateFactoryVtbl;
_Static_assert(__builtin_offsetof(SearchDateFactoryVtbl,MakeLeaf)==5*8&&__builtin_offsetof(SearchDateFactoryVtbl,CreateCompoundFromArray)==10*8,"Condition factory Win64 ABI");
static HRESULT search_date_leaf(SearchCOM *factory,SearchDate day,int comparison,SearchCOM **leaf){
    SearchSystemTime local={0},utc={0};local.year=(unsigned short)day.year;local.month=(unsigned short)day.month;local.day=(unsigned short)day.day;
    SearchDateVariant value={0};value.vt=64; /* VT_FILETIME */
    *leaf=NULL;if(!TzSpecificLocalTimeToSystemTime(NULL,&local,&utc)||!SystemTimeToFileTime(&utc,&value.value.ft))return E_FAIL;
    const SearchDateFactoryVtbl *f=(const SearchDateFactoryVtbl*)factory->v;
    return f->MakeLeaf(factory,L"System.DateModified",comparison,L"System.StructuredQueryType.DateTime",&value,NULL,NULL,NULL,0,leaf);
}
static HRESULT search_date_condition(const SearchDateBounds *bounds,SearchCOM *other,SearchCOM **out){
    *out=NULL;SearchCOM *factory=NULL,*leaves[3]={0};ULONG count=0;HRESULT hr=CoCreateInstance(&CLSID_SearchConditionFactory,NULL,1,&IID_SearchConditionFactory2,(void**)&factory);
    if(FAILED(hr)||!factory)goto done;
    if(bounds->lower){hr=search_date_leaf(factory,bounds->from,6,&leaves[count]);count++;if(FAILED(hr)||!leaves[count-1])goto done;} /* >= local midnight */
    if(bounds->upper){hr=search_date_leaf(factory,bounds->to,3,&leaves[count]);count++;if(FAILED(hr)||!leaves[count-1])goto done;} /* < next midnight */
    if(!count){hr=E_FAIL;goto done;}
    if(other)leaves[count++]=other;
    if(count==1){*out=leaves[0];leaves[0]=NULL;hr=S_OK;}
    else{const SearchDateFactoryVtbl *f=(const SearchDateFactoryVtbl*)factory->v;hr=f->CreateCompoundFromArray(factory,0,leaves,count,0,&IID_SearchCondition,(void**)out);}
 done:for(ULONG i=0;i<count;i++)if(leaves[i]!=other)search_com_release(leaves[i]);search_com_release(factory);
    if(FAILED(hr)&&*out){search_com_release(*out);*out=NULL;}
    return !FAILED(hr)&&*out?S_OK:FAILED(hr)?hr:E_FAIL;
}
