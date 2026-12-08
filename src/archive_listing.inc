/* Strict parser for the 7z -slt -ba UTF-8 listing. The archive is treated as
   untrusted input. Synthesize implicit folders and reject ambiguous paths. */
static ArcEntry *arc_find_entry(ArcEntry *e,LPCWSTR p){for(;e;e=e->next)if(!lstrcmpiW(e->path,p))return e;return NULL;}
static BOOL arc_add_entry(ArcEntry **head,LPCWSTR path,unsigned long long size,BOOL directory,BOOL synthetic,BOOL encrypted,BOOL special){
    ArcEntry *e=CoTaskMemAlloc(sizeof(*e));if(!e)return 0;*e=(ArcEntry){0};e->path=arc_dup(path);if(!e->path){CoTaskMemFree(e);return 0;}
    e->size=size;e->directory=directory;e->synthetic=synthetic;e->encrypted=encrypted;e->special=special;e->next=*head;*head=e;return 1;
}
static ArcEntry *arc_sort_entries(ArcEntry *e){
    if(!e||!e->next)return e;ArcEntry *slow=e,*fast=e->next;while(fast&&fast->next){slow=slow->next;fast=fast->next->next;}ArcEntry *r=slow->next;slow->next=NULL;e=arc_sort_entries(e);r=arc_sort_entries(r);
    ArcEntry *head=NULL,**tail=&head;while(e&&r){ArcEntry **p=lstrcmpiW(e->path,r->path)<=0?&e:&r;*tail=*p;*p=(*p)->next;tail=&(*tail)->next;}*tail=e?e:r;return head;
}
static BOOL arc_size_value(LPCWSTR p,unsigned long long *out){
    if(!*p)return 0;unsigned long long n=0;while(*p){unsigned d=(unsigned)(*p++-L'0');if(d>9||n>(~0ull-d)/10)return 0;n=n*10+d;}*out=n;return 1;
}
/* Keep display fields bounded and optional. A missing/malformed date or
   packed size must not invalidate an otherwise usable archive listing. */
static void arc_metadata_text(LPWSTR out,int cap,LPCWSTR text){
    out[0]=0;int n=lstrlenW(text);if(n>=cap)return;
    for(int i=0;i<n;i++)if(text[i]<32)return;
    for(int i=0;i<=n;i++)out[i]=text[i];
}
static void arc_metadata_date(LPWSTR out,LPCWSTR text){
    out[0]=0;int n=lstrlenW(text);if(n<19)return;
    for(int i=0;i<19;i++){WCHAR c=text[i];if(i==4||i==7){if(c!=L'-')return;}else if(i==10){if(c!=L' ')return;}else if(i==13||i==16){if(c!=L':')return;}else if(c<L'0'||c>L'9')return;}
    if(n>19){if(text[19]!=L'.'||n==20)return;for(int i=20;i<n;i++)if(text[i]<L'0'||text[i]>L'9')return;}
    unsigned year=0;for(int i=0;i<4;i++)year=year*10u+(unsigned)(text[i]-L'0');
    unsigned month=(unsigned)(text[5]-L'0')*10u+(unsigned)(text[6]-L'0'),day=(unsigned)(text[8]-L'0')*10u+(unsigned)(text[9]-L'0');
    unsigned hour=(unsigned)(text[11]-L'0')*10u+(unsigned)(text[12]-L'0'),minute=(unsigned)(text[14]-L'0')*10u+(unsigned)(text[15]-L'0'),second=(unsigned)(text[17]-L'0')*10u+(unsigned)(text[18]-L'0');
    static const unsigned days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    if(!year||!month||month>12||!day||day>days[month-1]+(month==2&&year%4==0&&(year%100!=0||year%400==0))||hour>23||minute>59||second>59)return;
    /* The 7z CLI displays its timestamp in local time; retain that value. */
    int order[]={8,9,7,5,6,4,0,1,2,3,10,11,12,13,14,15,16,17,18};
    for(int i=0;i<19;i++)out[i]=text[order[i]];out[2]=out[5]=L'.';out[19]=0;
}
static BOOL arc_parse_listing(LPWSTR text,ArcEntry **out,BOOL *encrypted,BOOL *special){
    ArcEntry *head=NULL;LPWSTR path=NULL;BOOL dir=0,have_size=0,enc=0,sp=0,have_attr=0;unsigned long long size=0;unsigned count=0;ArcMetadata meta={0};
    *out=NULL;*encrypted=*special=0;
    if(*text==0xfeff)text++;
    for(LPWSTR line=text;;){
        LPWSTR end=line;while(*end&&*end!=L'\n'&&*end!=L'\r')end++;BOOL eof=!*end;
        LPWSTR next=end;if(!eof){WCHAR c=*next++;*end=0;if(c==L'\r'&&*next==L'\n')next++;}
        if(!*line||eof){
            /* Process a final nonempty field before flushing the block. */
            if(!*line){if(path){if(!have_size||!have_attr||!arc_relative_valid(path)||++count>ARC_MAX_ITEMS||!arc_add_entry(&head,path,size,dir,0,enc,sp))goto fail;
                    head->meta=meta;*encrypted|=enc;*special|=sp;path=NULL;dir=have_size=enc=sp=have_attr=0;size=0;meta=(ArcMetadata){0};}}
        }
        if(*line){
            if(arc_prefix(line,L"Path = ")){if(path)goto fail;path=line+7;for(LPWSTR p=path;*p;p++)if(*p==L'/')*p=L'\\';}
            else if(arc_prefix(line,L"Size = ")){if(!path||have_size||!arc_size_value(line+7,&size))goto fail;have_size=1;}
            else if(arc_prefix(line,L"Attributes = ")){if(!path||have_attr)goto fail;have_attr=1;LPCWSTR p=line+13;arc_metadata_text(meta.attributes,64,p);dir=dir||*p==L'D';for(;*p&&*p!=L' ';p++)if(*p==L'L'||(*p==L'R'&&p[1]==L'P'))sp=1;
                if(*p==L' '&&(p[1]==L'l'||p[1]==L'b'||p[1]==L'c'||p[1]==L'p'||p[1]==L's'))sp=1;}
            else if(arc_prefix(line,L"Packed Size = ")){if(!path)goto fail;meta.packed_known=arc_size_value(line+14,&meta.packed);}
            else if(arc_prefix(line,L"Block = ")){if(!path)goto fail;meta.block_known=arc_size_value(line+8,&meta.block);}
            else if(arc_prefix(line,L"Modified = ")){if(!path)goto fail;arc_metadata_date(meta.modified,line+11);}
            else if(arc_prefix(line,L"Created = ")){if(!path)goto fail;arc_metadata_date(meta.created,line+10);}
            else if(arc_prefix(line,L"Accessed = ")){if(!path)goto fail;arc_metadata_date(meta.accessed,line+11);}
            else if(arc_prefix(line,L"Folder = ")){if(!path)goto fail;if(line[9]==L'+')dir=1;}
            else if(arc_prefix(line,L"Encrypted = ")){if(!path)goto fail;enc=line[12]==L'+';}
            else if(arc_prefix(line,L"Symbolic Link = ")||arc_prefix(line,L"Hard Link = ")||arc_prefix(line,L"Alternate Stream = ")){if(!path)goto fail;sp=1;}
            else if(!path)goto fail;
        }
        if(eof){if(path){if(!have_size||!have_attr||!arc_relative_valid(path)||++count>ARC_MAX_ITEMS||!arc_add_entry(&head,path,size,dir,0,enc,sp))goto fail;head->meta=meta;*encrypted|=enc;*special|=sp;}break;}line=next;
    }
    /* Add ancestor directory rows for archives that omit directory records. */
    for(ArcEntry *e=head;e;){
        ArcEntry *next=e->next;
        for(LPWSTR p=e->path;*p;p++){
            if(*p!=L'\\')continue;
            *p=0;BOOL ok=++count<=ARC_MAX_ITEMS&&arc_add_entry(&head,e->path,0,1,1,0,0);*p=L'\\';if(!ok)goto fail;
        }
        e=next;
    }
    head=arc_sort_entries(head);
    for(ArcEntry *e=head;e&&e->next;){ArcEntry *n=e->next;
        if(lstrcmpiW(e->path,n->path)){e=n;continue;}
        if(lstrcmpW(e->path,n->path)||!e->directory||!n->directory||(!e->synthetic&&!n->synthetic))goto fail;
        if(e->synthetic&&!n->synthetic){e->synthetic=0;e->size=n->size;e->encrypted=n->encrypted;e->special=n->special;e->meta=n->meta;}
        e->next=n->next;n->next=NULL;arc_free_entries(n);
    }
    *out=head;return 1;
 fail:arc_free_entries(head);return 0;
}
