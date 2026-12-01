#ifndef EXPLORER2_SEARCH_POLICY_H
#define EXPLORER2_SEARCH_POLICY_H
#define RECENT_LIMIT 25 /* address MRU and legacy search registry capacity */
#define SEARCH_RECENT_LIMIT 10
#define SEARCH_CAP 1024
/* Native history can revisit a search-ms folder without a live search scope. */
static inline BOOL search_parsing_name(LPCWSTR path){
    LPCWSTR prefix=L"search-ms:";if(!path)return 0;
    while(*prefix){WCHAR c=*path++;if(c>=L'A'&&c<=L'Z')c+=L'a'-L'A';if(c!=*prefix++)return 0;}return 1;
}
static BOOL search_path(LPCWSTR s){return s&&*s&&((s[0]==L'\\'&&s[1]==L'\\'&&s[2])||(((s[0]>=L'A'&&s[0]<=L'Z')||(s[0]>=L'a'&&s[0]<=L'z'))&&s[1]==L':'&&(s[2]==L'\\'||s[2]==L'/')));}
/* Return the root end for a path inside a 7z. Only used after an
   ordinary Shell navigation fails, so a real directory named *.7z wins. */
static int archive_path_split(LPCWSTR path){
    if(!search_path(path))return 0;for(int i=3;path[i];i++)if(path[i]==L'\\'&&path[i-3]==L'.'&&path[i-2]==L'7'&&(path[i-1]==L'z'||path[i-1]==L'Z')&&path[i+1])return i;return 0;
}
/* Case-insensitive Windows wildcard matching, with substring matching if no
   wildcard was entered. Archive results intentionally do not claim AQS. */
static BOOL search_filename(LPCWSTR name,LPCWSTR query){
    if(!*query)return 1;int n=lstrlenW(query);BOOL wild=0;for(int i=0;i<n;i++)if(query[i]==L'*'||query[i]==L'?')wild=1;
    if(!wild){for(;*name;name++)if(lstrlenW(name)>=n){BOOL eq=1;for(int i=0;i<n;i++){WCHAR a[2]={name[i],0},b[2]={query[i],0};if(lstrcmpiW(a,b)){eq=0;break;}}if(eq)return 1;}return 0;}
    if(!lstrcmpW(query,L"*.*"))return 1;
    LPCWSTR star=NULL,retry=NULL;while(*name){WCHAR a[2]={*name,0},b[2]={*query,0};if(*query==L'?'||(*query&&*query!=L'*'&&!lstrcmpiW(a,b))){name++;query++;}else if(*query==L'*'){star=query++;retry=name;}else if(star){query=star+1;name=++retry;}else return 0;}
    while(*query==L'*')query++;return !*query;
}
#endif
