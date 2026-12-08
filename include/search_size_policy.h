#ifndef EXPLORER2_SEARCH_SIZE_POLICY_H
#define EXPLORER2_SEARCH_SIZE_POLICY_H
/* Numeric Win10 Size: predicates are byte comparisons, independent of the
   localized AQS unit parser and its Windows-version-specific size buckets. */
typedef struct {unsigned long long bytes;int op;} SearchSizeBound;
typedef struct {SearchSizeBound bound[2];int count;} SearchSizePlan;
typedef struct {unsigned long long bytes;BOOL fractional;} SearchSizeValue;
#define SIZE_UINT64_MAX (~0ull)
/* 1 numeric value, 0 native syntax, -1 incomplete/invalid numeric value. */
static int sf_read_size(LPCWSTR *at,SearchSizeValue *v){
    LPCWSTR p=*at;unsigned long long whole=0,part=0,denom=1,mult=1;
    if(!sf_digit(*p))return 0;
    while(sf_digit(*p)){unsigned d=(unsigned)(*p++-L'0');if(whole>(SIZE_UINT64_MAX-d)/10)return -1;whole=whole*10+d;}
    if((*p==L'.'||*p==L',')&&p[1]!=L'.'){
        p++;if(!sf_digit(*p))return -1;
        while(sf_digit(*p)){if(denom>=1000000000ull)return -1;denom*=10;part=part*10+(unsigned)(*p++-L'0');}
    }
    LPCWSTR unit=p;while(sf_space(*unit))unit++;
    /* Do not consume a following filename/search term as a size unit. */
    static const struct {LPCWSTR name;unsigned long long multiplier;} units[]={
        {L"bytes",1},{L"byte",1},{L"KiB",1024ull},{L"MiB",1048576ull},{L"GiB",1073741824ull},{L"TiB",1099511627776ull},
        {L"KB",1024ull},{L"MB",1048576ull},{L"GB",1073741824ull},{L"TB",1099511627776ull},{L"B",1}};
    for(unsigned i=0;i<sizeof(units)/sizeof(*units);i++){
        int n=lstrlenW(units[i].name);
        if(sf_prefix(unit,units[i].name)&&(!unit[n]||sf_space(unit[n])||(unit[n]==L'.'&&unit[n+1]==L'.'))){mult=units[i].multiplier;p=unit+n;break;}
    }
    if(*p&&!sf_space(*p)&&!(p[0]==L'.'&&p[1]==L'.'))return -1;
    if(whole>SIZE_UINT64_MAX/mult)return -1;
    /* Split multiplication to avoid 64-bit overflow for fractional TiB. */
    unsigned long long rem=part*(mult%denom),extra=part*(mult/denom)+rem/denom;
    whole*=mult;if(whole>SIZE_UINT64_MAX-extra)return -1;
    v->bytes=whole+extra;v->fractional=rem%denom!=0;
    if(v->fractional&&v->bytes==SIZE_UINT64_MAX)return -1;
    *at=p;return 1;
}
static void sf_size_bound(SearchSizePlan *plan,SearchSizeValue v,int op){
    /* File sizes are integral. For an exact fractional-byte threshold use
       floor for > and <=; ceil for < and >=. */
    if(v.fractional&&op==1){plan->bound[plan->count++]=(SearchSizeBound){v.bytes+1,6};plan->bound[plan->count++]=(SearchSizeBound){v.bytes,5};return;}
    if(v.fractional&&(op==3||op==6))v.bytes++;
    plan->bound[plan->count++]=(SearchSizeBound){v.bytes,op};
}
/* Extract one numeric size predicate from a simple implicit-AND query.
   Boolean AQS, named size categories and quoted literals stay native. */
static int sf_size_plan(LPCWSTR query,LPWSTR rest,int cap,SearchSizePlan *plan){
    BOOL quoted=0;int found=0,n=0;LPCWSTR p=query;
    *plan=(SearchSizePlan){0};
    for(;*p;p++){
        if(*p==L'"')quoted=!quoted;if(quoted)continue;
        if(*p==L'('||*p==L')'||(sf_boundary(query,p)&&(*p==L'-'||(sf_prefix(p,L"OR")&&(sf_space(p[2])||!p[2]))||(sf_prefix(p,L"AND")&&(sf_space(p[3])||!p[3]))||(sf_prefix(p,L"NOT")&&(sf_space(p[3])||!p[3])))))return 0;
    }
    if(quoted)return 0;rest[0]=0;
    for(p=query;*p;){int len=0,k=!quoted&&sf_boundary(query,p)?sf_property(p,&len):0;
        if(k==2){
            if(found)return 0;LPCWSTR val=p+len;while(sf_space(*val))val++;
            int op=1;
            if(*val==L'='||*val==L'<'||*val==L'>'){
                WCHAR c=*val++;BOOL equal=*val==L'=';if(equal)val++;
                op=c==L'<'?(equal?5:3):c==L'>'?(equal?6:4):1;
                while(sf_space(*val))val++;
            }
            if(!*val)return -1;
            SearchSizeValue from={0},to={0};int r=sf_read_size(&val,&from);if(r!=1)return r;
            LPCWSTR end=val;while(sf_space(*end))end++;
            if(end[0]==L'.'&&end[1]==L'.'){
                if(op!=1)return -1;val=end+2;while(sf_space(*val))val++;
                if(sf_read_size(&val,&to)!=1||from.bytes>to.bytes||(from.bytes==to.bytes&&from.fractional&&!to.fractional))return -1;
                sf_size_bound(plan,from,6);sf_size_bound(plan,to,5);
            }else sf_size_bound(plan,from,op);
            found=1;p=val;continue;
        }
        if(*p==L'"')quoted=!quoted;if(!sf_write(rest,cap,&n,p,1))return -1;p++;
    }
    while(n&&sf_space(rest[n-1]))rest[--n]=0;int first=0;while(sf_space(rest[first]))first++;
    if(first)for(int i=first;i<=n;i++)rest[i-first]=rest[i];
    return found;
}
#endif
