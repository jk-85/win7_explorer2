#ifndef EXPLORER2_ARCHIVE_SORT_POLICY_H
#define EXPLORER2_ARCHIVE_SORT_POLICY_H
/* Match Explorer's rounded-up KB (1024 bytes), without overflowing uint64. */
static unsigned long long arc_display_kb(unsigned long long bytes){return bytes/1024u+(bytes%1024u!=0);}
static void arc_type_text_lang(const ArcEntry *e,WCHAR *out,int english){
    if(e->directory){LPCWSTR s=english?L"File folder":L"Dateiordner";while((*out++=*s++)) {}return;}
    LPCWSTR name=arc_basename(e->path),dot=NULL;for(LPCWSTR p=name;*p;p++)if(*p==L'.')dot=p;
    if(dot&&dot!=name&&dot[1]){for(LPCWSTR p=dot+1;*p;p++)*out++=arc_upper(*p);*out++=english?L' ':L'-';}
    LPCWSTR s=english?L"File":L"Datei";while((*out++=*s++)) {}
}
static inline void arc_type_text(const ArcEntry *e,WCHAR *out){arc_type_text_lang(e,out,0);}
/* Folder-first in both directions. Use bytes, not the rounded display text,
   and a deterministic name tie-break for type and size. */
static int arc_compare_rows(const ArcEntry *a,const ArcEntry *b,int column,BOOL descending){
    if(!!a->directory!=!!b->directory)return a->directory?-1:1;
    int cmp=0;
    if(column==2&&!a->directory)cmp=(a->size>b->size)-(a->size<b->size);
    else if(column==1){WCHAR x[264],y[264];arc_type_text(a,x);arc_type_text(b,y);cmp=lstrcmpiW(x,y);}
    else if(column==0)cmp=lstrcmpiW(arc_basename(a->path),arc_basename(b->path));
    if(cmp)return descending?(cmp>0?-1:1):(cmp>0?1:-1);
    cmp=lstrcmpiW(arc_basename(a->path),arc_basename(b->path));if(!cmp)cmp=lstrcmpW(a->path,b->path);return cmp;
}
#endif
