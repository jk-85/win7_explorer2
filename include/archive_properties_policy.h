#ifndef EXPLORER2_ARCHIVE_PROPERTIES_POLICY_H
#define EXPLORER2_ARCHIVE_PROPERTIES_POLICY_H
/* Selection is a set of immediate children of the open archive directory.
   Hash the complete child path, then scan the listing once. This counts
   recursive contents without counting selected folders' descendants twice. */
typedef struct {unsigned files,folders;unsigned long long bytes;BOOL overflow;} ArcPropertyTotals;
static unsigned arc_property_hash(LPCWSTR path,int n){unsigned h=2166136261u;for(int i=0;i<n;i++)h=(h^(unsigned)path[i])*16777619u;return h;}
static unsigned arc_property_capacity(unsigned count){unsigned cap=2;while(cap<count*2u)cap*=2u;return cap;}
static void arc_property_add(ArcEntry **set,unsigned cap,ArcEntry *e){unsigned i=arc_property_hash(e->path,lstrlenW(e->path))&(cap-1);while(set[i]&&set[i]!=e)i=(i+1)&(cap-1);set[i]=e;}
static ArcEntry *arc_property_find(ArcEntry *const *set,unsigned cap,LPCWSTR path,int n){
    unsigned i=arc_property_hash(path,n)&(cap-1);while(set[i]){LPCWSTR p=set[i]->path;int j=0;while(j<n&&p[j]&&p[j]==path[j])j++;if(j==n&&!p[j])return set[i];i=(i+1)&(cap-1);}return NULL;
}
/* Search results can include both an ancestor and a nested child. Walk
   exact path component boundaries to count each entry only once. */
static ArcEntry *arc_property_selected_ancestor(LPCWSTR path,LPCWSTR folder,ArcEntry *const *set,unsigned cap){
    int prefix=lstrlenW(folder);if(prefix){if(!arc_descendant(path,folder))return NULL;prefix++;}
    for(LPCWSTR p=path+prefix;;p++){if(!*p||*p==L'\\'){ArcEntry *selected=arc_property_find(set,cap,path,(int)(p-path));if(selected&&(!*p||selected->directory))return selected;if(!*p)return NULL;}}
}
static ArcPropertyTotals arc_property_totals(const ArcEntry *entries,LPCWSTR folder,ArcEntry *const *set,unsigned cap,BOOL omit_root_folder){
    ArcPropertyTotals total={0};for(const ArcEntry *e=entries;e;e=e->next){
        ArcEntry *selected=arc_property_selected_ancestor(e->path,folder,set,cap);if(!selected)continue;
        if(e->directory){if(!(omit_root_folder&&e==selected))total.folders++;}
        else{total.files++;if(e->size>~0ull-total.bytes)total.overflow=1;else if(!total.overflow)total.bytes+=e->size;}
    }return total;
}
/* 7z reports the packed length on the first member of a solid block only.
   Never claim it belongs to that member when a block is shared or unknown. */
static BOOL arc_property_packed(const ArcEntry *all,const ArcEntry *e,unsigned long long *packed){
    if(!e||e->directory||!e->meta.packed_known)return 0;
    if(!e->size&&!e->meta.packed&&!e->meta.block_known){*packed=0;return 1;}
    if(!e->meta.block_known)return 0;
    for(;all;all=all->next)if(all!=e&&!all->directory&&((all->meta.block_known&&all->meta.block==e->meta.block)||(!all->meta.block_known&&all->size)))return 0;
    *packed=e->meta.packed;return 1;
}
static void arc_property_number_lang(unsigned long long n,LPWSTR out,int english){
    WCHAR reverse[32];int count=0,digits=0;do{if(digits&&digits%3==0)reverse[count++]=english?L',':L'.';reverse[count++]=(WCHAR)(L'0'+n%10);digits++;n/=10;}while(n);
    int i=0;while(count)out[i++]=reverse[--count];out[i]=0;
}
static void arc_property_size_lang(unsigned long long n,LPWSTR out,int english){
    arc_property_number_lang(n/1024u+(n%1024u!=0),out,english);LPWSTR p=out+lstrlenW(out);LPCWSTR s=L" KB (";while(*s)*p++=*s++;
    arc_property_number_lang(n,p,english);p+=lstrlenW(p);s=english?(n==1?L" byte)":L" bytes)"):(n==1?L" Byte)":L" Bytes)");while((*p++=*s++)){}
}
static inline void arc_property_number(unsigned long long n,LPWSTR out){arc_property_number_lang(n,out,0);}
static inline void arc_property_size(unsigned long long n,LPWSTR out){arc_property_size_lang(n,out,0);}
#endif
