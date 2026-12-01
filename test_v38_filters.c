/* Exact production helpers, without a Windows runtime. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uint16_t WCHAR;typedef const WCHAR *LPCWSTR;typedef WCHAR *LPWSTR;typedef int BOOL;
#define SEARCH_CAP 1024
static int lstrlenW(LPCWSTR s){int n=0;while(s[n])n++;return n;}
static void eq(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b)a++,b++;assert(*a==*b);}
#include "search_filters.h"
static void check_date(LPCWSTR query,int expect,SearchDate from,SearchDate to,int lower,int upper,LPCWSTR remainder){
    WCHAR rest[SEARCH_CAP];SearchDateBounds b;assert(sf_date_plan(query,rest,SEARCH_CAP,&b)==expect);
    if(expect==1){assert(b.lower==lower&&b.upper==upper);if(lower)assert(!sf_date_compare(b.from,from));if(upper)assert(!sf_date_compare(b.to,to));eq(rest,remainder);}
}
#define D(y,m,d) ((SearchDate){y,m,d})
int main(void){
    WCHAR a[SEARCH_CAP],b[SEARCH_CAP],canonical[SEARCH_NATIVE_CAP];unsigned selections=0,days=0;
    struct {LPCWSTR initial,expected;} cases[]={ {L"",L"DateModified:"},{L"*.pdf",L"*.pdf DateModified:"},{L"System.DateModified:",L"DateModified:"},{L"System.DateModified: System.DateModified: System.DateModified:",L"DateModified:"},{L"*.pdf System.DateModified: System.DateModified:20.05.2023",L"*.pdf DateModified:20.05.2023"},{L"dateModified:20.05.2023",L"DateModified:20.05.2023"},{L"\"DateModified:\"",L"\"DateModified:\" DateModified:"},{L"Size:>100MB",L"Size:>100MB DateModified:"} };
    for(unsigned i=0;i<sizeof(cases)/sizeof(*cases);i++){assert(sf_insert(cases[i].initial,a,SEARCH_CAP,1));eq(a,cases[i].expected);for(int j=0;j<100;j++){assert(sf_insert(a,b,SEARCH_CAP,1));eq(a,b);memcpy(a,b,(lstrlenW(b)+1)*sizeof(WCHAR));selections++;}}
    assert(sf_insert(L"DateModified:20.05.2023",a,SEARCH_CAP,2));eq(a,L"DateModified:20.05.2023 Size:");for(int j=0;j<100;j++){assert(sf_insert(a,b,SEARCH_CAP,2));eq(a,b);selections++;}
    assert(sf_insert(L"System.Size:>10MB",a,SEARCH_CAP,2));eq(a,L"Size:>10MB");
    assert(sf_normalize(L"Size:>10MB (datemodified:heute OR \"Size:123\")",canonical,SEARCH_NATIVE_CAP,1));eq(canonical,L"System.Size:>10MB (System.DateModified:heute OR \"Size:123\")");
    assert(sf_normalize(L"System.DateModified:20.05.2023 SYSTEM.SIZE:>5KB \"System.Size:\"",a,SEARCH_CAP,0));eq(a,L"DateModified:20.05.2023 Size:>5KB \"System.Size:\"");assert(sf_normalize(a,a,SEARCH_CAP,0));eq(a,L"DateModified:20.05.2023 Size:>5KB \"System.Size:\"");
    assert(sf_normalize(L"System.DateModified:20.05.2023",a,SEARCH_CAP,0));for(int j=0;j<100;j++){assert(sf_insert(a,a,SEARCH_CAP,1));eq(a,L"DateModified:20.05.2023");selections++;}
    assert(!sf_insert(L"long query",a,12,1));eq(a,L"long query");
    for(int i=0;i<SEARCH_CAP-1;i++)a[i]=L'x';a[SEARCH_CAP-1]=0;assert(!sf_insert(a,b,SEARCH_CAP,2));eq(a,b);
    check_date(L"DateModified:20.05.2023",1,D(2023,5,20),D(2023,5,21),1,1,L"");
    check_date(L"*.pdf DateModified: 20.05.2023 Size:>100MB",1,D(2023,5,20),D(2023,5,21),1,1,L"*.pdf  Size:>100MB");
    check_date(L"System.DateModified:01.05.2023..31.05.2023",1,D(2023,5,1),D(2023,6,1),1,1,L"");
    check_date(L"DateModified:>=20.05.2023",1,D(2023,5,20),D(0,0,0),1,0,L"");
    check_date(L"DateModified:>20.05.2023",1,D(2023,5,21),D(0,0,0),1,0,L"");
    check_date(L"DateModified:<=20.05.2023",1,D(0,0,0),D(2023,5,21),0,1,L"");
    check_date(L"DateModified:<20.05.2023",1,D(0,0,0),D(2023,5,20),0,1,L"");
    check_date(L"DateModified:29.02.2024",1,D(2024,2,29),D(2024,3,1),1,1,L"");
    check_date(L"DateModified:31.12.2023",1,D(2023,12,31),D(2024,1,1),1,1,L"");
    const LPCWSTR partial[]={L"DateModified:",L"DateModified:2",L"DateModified:20.",L"DateModified:20.05.",L"DateModified:20.05.202",L"DateModified:20.05.2023..",L"DateModified:>="};
    for(unsigned i=0;i<sizeof(partial)/sizeof(*partial);i++)check_date(partial[i],-1,D(0,0,0),D(0,0,0),0,0,L"");
    const LPCWSTR invalid[]={L"DateModified:31.02.2023",L"DateModified:29.02.2023",L"DateModified:20.13.2023",L"DateModified:00.05.2023",L"DateModified:31.05.2023..01.05.2023"};
    for(unsigned i=0;i<sizeof(invalid)/sizeof(*invalid);i++)check_date(invalid[i],-2,D(0,0,0),D(0,0,0),0,0,L"");
    const LPCWSTR native[]={L"DateModified:heute",L"DateModified:2023-05-20",L"DateModified:5/20/2023",L"\"DateModified:20.05.2023\"",L"DateModified:20.05.2023 OR *.pdf",L"(DateModified:20.05.2023)",L"DateModified:20.05.2023 19:00",L"Size:>10MB"};
    for(unsigned i=0;i<sizeof(native)/sizeof(*native);i++)check_date(native[i],0,D(0,0,0),D(0,0,0),0,0,L"");
    for(int y=1601;y<=2400;y++)for(int m=1;m<=12;m++)for(int day=1;day<=sf_days(y,m);day++){
        SearchDate d=D(y,m,day);assert(sf_next_day(&d));assert(sf_date_compare(d,D(y,m,day))>0);assert(d.day<=sf_days(d.year,d.month));if(day<sf_days(y,m))assert(d.day==day+1&&d.year==y&&d.month==m);else assert(d.day==1&&d.month==(m==12?1:m+1)&&d.year==y+(m==12));days++;
    }
    printf("v38 filters: %u repeat selections, canonical/UI aliases, quoted literals, capacity safety, date/range/operators and %u calendar day transitions passed.\n",selections,days);return 0;
}
