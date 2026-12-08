#ifndef EXPLORER2_SEARCH_FILTERS_H
#define EXPLORER2_SEARCH_FILTERS_H
/* UI aliases are stable in every Windows language. Only the worker sees
   canonical AQS property names. Quoted literal text is never rewritten. */
#define SEARCH_NATIVE_CAP (SEARCH_CAP*3)
static BOOL sf_space(WCHAR c){return c==L' '||c==L'\t'||c==L'\r'||c==L'\n';}
static WCHAR sf_fold(WCHAR c){return c>=L'A'&&c<=L'Z'?(WCHAR)(c+L'a'-L'A'):c;}
static BOOL sf_prefix(LPCWSTR s,LPCWSTR token){for(;*token;token++,s++)if(!*s||sf_fold(*s)!=sf_fold(*token))return 0;return 1;}
static LPCWSTR sf_token(int kind){return kind==1?L"DateModified:":L"Size:";}
static BOOL sf_boundary(LPCWSTR base,LPCWSTR at){return at==base||sf_space(at[-1])||at[-1]==L'('||at[-1]==L'-';}
static int sf_property(LPCWSTR s,int *len){int skip=sf_prefix(s,L"System.")?7:0;for(int k=1;k<=2;k++)if(sf_prefix(s+skip,sf_token(k))){*len=skip+lstrlenW(sf_token(k));return k;}return 0;}
static BOOL sf_write(LPWSTR out,int cap,int *n,LPCWSTR s,int len){if(len<0||*n+len>=cap)return 0;for(int i=0;i<len;i++)out[(*n)++]=s[i];out[*n]=0;return 1;}
/* Supports in-place shortening, but expansion always uses separate storage. */
static BOOL sf_normalize(LPCWSTR s,LPWSTR out,int cap,BOOL canonical){int n=0;BOOL quoted=0,boundary=1;LPCWSTR p=s;if(cap<=0)return 0;
    while(*p){int len=0,k=!quoted&&boundary?sf_property(p,&len):0;WCHAR c=*p;
        if(k){int shortlen=lstrlenW(sf_token(k));if(n+shortlen+(canonical?7:0)>=cap)return 0;if(canonical)for(int i=0;i<7;i++)out[n++]=L"System."[i];for(int i=0;i<shortlen;i++)out[n++]=sf_token(k)[i];p+=len;boundary=0;}
        else{if(c==L'"')quoted=!quoted;/* do not terminate an in-place source until finished */
            if(n+1>=cap)return 0;out[n++]=c;p++;boundary=sf_space(c)||c==L'('||c==L'-';}
    }out[n]=0;return 1;
}
static BOOL sf_has_filter(LPCWSTR s,int kind){BOOL quoted=0;for(LPCWSTR p=s;*p;p++){if(*p==L'"')quoted=!quoted;int len=0;if(!quoted&&sf_boundary(s,p)&&sf_property(p,&len)==kind)return 1;}return 0;}
/* Preserve existing terms, including completed filter values; never append
   a second filter of the same kind or discard the query on overflow. */
static BOOL sf_insert(LPCWSTR old,LPWSTR out,int cap,int kind){if(!sf_normalize(old,out,cap,0))return 0;
    /* Clean up the adjacent empty placeholders produced by v37, but never
       remove a completed predicate or a deliberately quoted literal. */
    BOOL quoted=0;for(LPWSTR p=out;*p;){if(*p==L'"')quoted=!quoted;int len=0,nextlen=0;
        if(!quoted&&sf_boundary(out,p)&&sf_property(p,&len)==kind){LPWSTR next=p+len;while(sf_space(*next))next++;if(sf_property(next,&nextlen)==kind){LPWSTR dst=p;while((*dst++=*next++)){}continue;}}
        p++;
    }
    if(sf_has_filter(out,kind))return 1;int n=lstrlenW(out),len=lstrlenW(sf_token(kind));if(n+len+(n&&!sf_space(out[n-1]))>=cap)return 0;if(n&&!sf_space(out[n-1]))out[n++]=L' ';for(int i=0;i<=len;i++)out[n+i]=sf_token(kind)[i];return 1;
}
typedef struct {int year,month,day;} SearchDate;
typedef struct {SearchDate from,to;BOOL lower,upper;} SearchDateBounds;
static int sf_days(int y,int m){static const int d[]={31,28,31,30,31,30,31,31,30,31,30,31};return m==2?28+(y%4==0&&(y%100!=0||y%400==0)):m>=1&&m<=12?d[m-1]:0;}
static BOOL sf_next_day(SearchDate *d){if(d->day<sf_days(d->year,d->month))d->day++;else{d->day=1;if(d->month<12)d->month++;else{d->month=1;d->year++;}}return d->year<=9999;}
static int sf_date_compare(SearchDate a,SearchDate b){if(a.year!=b.year)return a.year-b.year;if(a.month!=b.month)return a.month-b.month;return a.day-b.day;}
static BOOL sf_digit(WCHAR c){return c>=L'0'&&c<=L'9';}
/* 1 complete date; -1 partial date; -2 invalid dotted date; 0 native syntax. */
static int sf_read_date(LPCWSTR *at,SearchDate *d){LPCWSTR p=*at;int v[3]={0};for(int i=0;i<3;i++){int count=0,max=i==2?4:2;while(sf_digit(*p)){if(++count>max)return i==0?0:-2;v[i]=v[i]*10+*p++-L'0';}if(!count)return *p?-2:-1;if(i<2){if(!*p)return -1;if(*p++!=L'.')return i==0?0:-2;}else if(count!=4)return *p?-2:-1;}
    *d=(SearchDate){v[2],v[1],v[0]};if(d->year<1601||d->year>9999||d->day<1||d->day>sf_days(d->year,d->month))return -2;*at=p;return 1;}
/* A dotted date in a simple implicit-AND query is evaluated as local calendar
   days, not locale-dependent text. Leave arbitrary AQS Boolean expressions,
   named dates, times and other syntaxes to Windows unchanged. */
static int sf_date_plan(LPCWSTR query,LPWSTR rest,int cap,SearchDateBounds *b){
    BOOL quoted=0;int found=0,n=0;LPCWSTR p=query;
    for(;*p;p++){if(*p==L'"')quoted=!quoted;if(quoted)continue;
        if(*p==L'('||*p==L')'||(sf_boundary(query,p)&&(*p==L'-'||(sf_prefix(p,L"OR")&&(sf_space(p[2])||!p[2]))||(sf_prefix(p,L"AND")&&(sf_space(p[3])||!p[3]))||(sf_prefix(p,L"NOT")&&(sf_space(p[3])||!p[3])))))return 0;
    }
    quoted=0;rest[0]=0;*b=(SearchDateBounds){0};
    for(p=query;*p;){int len=0,k=!quoted&&sf_boundary(query,p)?sf_property(p,&len):0;
        if(k==1){if(found)return 0;LPCWSTR val=p+len;while(sf_space(*val))val++;int op=0;
            if(*val==L'='||*val==L'<'||*val==L'>'){op=*val++;if(*val==L'='){op+=256;val++;}while(sf_space(*val))val++;}
            if(!*val)return -1;if(!sf_digit(*val))return 0;
            SearchDate start,end;int r=sf_read_date(&val,&start);if(r!=1)return r;end=start;
            if(val[0]==L'.'&&val[1]==L'.'){if(op&&op!=L'=')return 0;val+=2;r=sf_read_date(&val,&end);if(r!=1)return r;if(sf_date_compare(start,end)>0)return -2;}
            if(*val&&!sf_space(*val))return 0;
            LPCWSTR after=val;while(sf_space(*after))after++;if(sf_digit(*after)){LPCWSTR q=after;while(sf_digit(*q))q++;if(*q==L':')return 0;}
            b->from=start;b->to=end;
            if(op==L'<'){b->upper=1;b->to=start;}
            else if(op==L'>'+256)b->lower=1;
            else if(op==L'>'){b->lower=1;if(!sf_next_day(&b->from))return -2;}
            else if(op==L'<'+256){b->upper=1;if(!sf_next_day(&b->to))return -2;}
            else if(!op||op==L'='){b->lower=b->upper=1;if(!sf_next_day(&b->to))return -2;}
            else return 0;
            found=1;p=val;continue;
        }
        if(*p==L'"')quoted=!quoted;if(!sf_write(rest,cap,&n,p,1))return -2;p++;
    }
    while(n&&sf_space(rest[n-1]))rest[--n]=0;int first=0;while(sf_space(rest[first]))first++;if(first){for(int i=first;i<=n;i++)rest[i-first]=rest[i];}return found;
}
#endif
