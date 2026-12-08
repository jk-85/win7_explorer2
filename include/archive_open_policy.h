#ifndef EXPLORER2_ARCHIVE_OPEN_POLICY_H
#define EXPLORER2_ARCHIVE_OPEN_POLICY_H
/* Only real absolute filesystem paths are passed to an external archive
   handler. Do not treat other formats, folders or virtual Shell names as 7z. */
static BOOL archive_7z_name(LPCWSTR path){
    if(!path)return 0;int n=lstrlenW(path);
    return n>=3&&path[n-3]==L'.'&&path[n-2]==L'7'&&(path[n-1]==L'z'||path[n-1]==L'Z');
}
static BOOL archive_absolute_path(LPCWSTR p){
    if(!p||!p[0]||!p[1]||!p[2])return 0;
    BOOL drive=((p[0]>=L'A'&&p[0]<=L'Z')||(p[0]>=L'a'&&p[0]<=L'z'))&&p[1]==L':'&&p[2]==L'\\';
    BOOL unc=p[0]==L'\\'&&p[1]==L'\\'&&p[2]!=L'.';
    if(!drive&&!unc)return 0;
    for(int i=0;p[i];i++)if(p[i]==L'"'||p[i]<32)return 0;
    return 1;
}
static inline BOOL archive_quote_path(LPWSTR out,int cap,LPCWSTR path){
    if(!archive_absolute_path(path)||!archive_7z_name(path))return 0;
    int n=lstrlenW(path);if(n>cap-3)return 0;
    out[0]=L'"';for(int i=0;i<n;i++)out[i+1]=path[i];out[n+1]=L'"';out[n+2]=0;return 1;
}
#endif
