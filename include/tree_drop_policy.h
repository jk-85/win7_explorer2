/* A Favorites drop may never tell the drag source to delete its data. */
#define DROP_NONE 0u
#define DROP_COPY 1u
#define DROP_MOVE 2u
#define DROP_LINK 4u
static DWORD favorite_effect(DWORD allowed,BOOL folders){
    if(!folders)return DROP_NONE;
    if(allowed&DROP_LINK)return DROP_LINK;
    if(allowed&DROP_COPY)return DROP_COPY;
    return DROP_NONE;
}
/* Build a legal, bounded Windows shortcut basename from a Shell display name. */
static void favorite_basename(LPCWSTR source,LPWSTR out){
    int i=0;for(;source[i]&&i<160;i++){
        WCHAR c=source[i];
        out[i]=(c<32||c==L'<'||c==L'>'||c==L':'||c==L'"'||c==L'/'||c==L'\\'||c==L'|'||c==L'?'||c==L'*')?L'_':c;
    }
    while(i&&(out[i-1]==L'.'||out[i-1]==L' '))i--;
    out[i]=0;
    if(!i){out[0]=L'O';out[1]=L'r';out[2]=L'd';out[3]=L'n';out[4]=L'e';out[5]=L'r';out[6]=0;}
    /* Protect DOS device names, including names followed by an extension. */
    WCHAR first[8]={0};int k=0;while(k<7&&out[k]&&out[k]!=L'.'){WCHAR c=out[k];first[k]=c>=L'a'&&c<=L'z'?c-32:c;k++;}
    BOOL reserved=!lstrcmpiW(first,L"CON")||!lstrcmpiW(first,L"PRN")||!lstrcmpiW(first,L"AUX")||!lstrcmpiW(first,L"NUL")||
        !lstrcmpiW(first,L"CONIN$")||!lstrcmpiW(first,L"CONOUT$")||
        (k==4&&first[3]>=L'1'&&first[3]<=L'9'&&((first[0]==L'C'&&first[1]==L'O'&&first[2]==L'M')||(first[0]==L'L'&&first[1]==L'P'&&first[2]==L'T')));
    if(reserved){int n=lstrlenW(out);for(int j=n;j>=0;j--)out[j+1]=out[j];out[0]=L'_';}
}
