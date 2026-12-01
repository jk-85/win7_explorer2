#ifndef EXPLORER2_ARCHIVE_INTERNAL_POLICY_H
#define EXPLORER2_ARCHIVE_INTERNAL_POLICY_H
/* Only conventional Windows path components are allowed in staged files.
   No archive-supplied path is ever passed to the OS as an absolute path. */
static WCHAR arc_upper(WCHAR c){return c>=L'a'&&c<=L'z'?c-32:c;}
static BOOL arc_reserved(LPCWSTR p,int n){
    int m=0;while(m<n&&p[m]!=L'.')m++;while(m>0&&p[m-1]==L' ')m--;
    if(m==3){WCHAR a=arc_upper(p[0]),b=arc_upper(p[1]),c=arc_upper(p[2]);
        if((a==L'C'&&b==L'O'&&c==L'N')||(a==L'P'&&b==L'R'&&c==L'N')||
           (a==L'A'&&b==L'U'&&c==L'X')||(a==L'N'&&b==L'U'&&c==L'L'))return 1;}
    if(m==4){WCHAR a=arc_upper(p[0]),b=arc_upper(p[1]),c=arc_upper(p[2]),d=p[3];
        if(((a==L'C'&&b==L'O'&&c==L'M')||(a==L'L'&&b==L'P'&&c==L'T'))&&
           ((d>=L'0'&&d<=L'9')||d==0xb9||d==0xb2||d==0xb3))return 1;}
    if(m==6&&arc_upper(p[0])==L'C'&&arc_upper(p[1])==L'O'&&arc_upper(p[2])==L'N'&&
       ((arc_upper(p[3])==L'I'&&arc_upper(p[4])==L'N'&&p[5]==L'$')))return 1;
    if(m==7&&arc_upper(p[0])==L'C'&&arc_upper(p[1])==L'O'&&arc_upper(p[2])==L'N'&&arc_upper(p[3])==L'O'&&arc_upper(p[4])==L'U'&&arc_upper(p[5])==L'T'&&p[6]==L'$')return 1;
    return 0;
}
static BOOL arc_component_valid(LPCWSTR p,int n){
    if(n<1||n>255||p[n-1]==L'.'||p[n-1]==L' '||arc_reserved(p,n))return 0;
    for(int i=0;i<n;i++)if(p[i]<32||p[i]==L'"'||p[i]==L':'||p[i]==L'?'||p[i]==L'*'||p[i]==L'<'||p[i]==L'>'||p[i]==L'|'||p[i]==L'/'||p[i]==L'\\')return 0;
    return 1;
}
static BOOL arc_relative_valid(LPCWSTR p){
    if(!p||!*p)return 0;int n=0;
    while(*p){int k=0;while(p[k]&&p[k]!=L'\\')k++;if(!arc_component_valid(p,k))return 0;n+=k+1;if(n>32760)return 0;p+=k;if(*p&&!*++p)return 0;}
    return 1;
}
static LPCWSTR arc_basename(LPCWSTR p){LPCWSTR name=p;while(*p){if(*p==L'\\'||*p==L'/')name=p+1;p++;}return name;}
static BOOL arc_prefix(LPCWSTR p,LPCWSTR prefix){while(*prefix){if(*p++!=*prefix++)return 0;}return 1;}
static LPCWSTR arc_child(LPCWSTR path,LPCWSTR folder){
    if(*folder){if(!arc_prefix(path,folder))return 0;path+=lstrlenW(folder);if(*path++!=L'\\')return 0;}
    if(!*path)return 0;for(LPCWSTR p=path;*p;p++)if(*p==L'\\')return 0;return path;
}
static BOOL arc_descendant(LPCWSTR path,LPCWSTR parent){return arc_prefix(path,parent)&&(path[lstrlenW(parent)]==L'\\');}
/* Append a quoted Windows argv token. Doubling trailing backslashes preserves
   an argument's exact contents under CommandLineToArgvW/CRT parsing. */
static BOOL arc_append_arg(LPWSTR out,int cap,int *used,LPCWSTR arg){
    int n=lstrlenW(arg),tail=0;while(tail<n&&arg[n-tail-1]==L'\\')tail++;
    for(int i=0;i<n;i++)if(arg[i]==L'"'||arg[i]<32)return 0;
    if(n+tail+3>cap-*used-1)return 0;int j=*used;if(j)out[j++]=L' ';out[j++]=L'"';
    for(int i=0;i<n;i++)out[j++]=arg[i];while(tail--)out[j++]=L'\\';out[j++]=L'"';out[j]=0;*used=j;return 1;
}
#endif
