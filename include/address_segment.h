/* Select a backslash-delimited component, never the separator itself.
   At a separator prefer the next component, or the previous one at the end. */
static void address_segment(const WCHAR *text,int n,int at,int *first,int *last){
    if(at<0)at=0;if(at>n)at=n;
    int i=at;
    while(i<n&&text[i]==L'\\')i++;
    if(i==n){i=at;while(i>0&&(i==n||text[i]==L'\\'))i--;}
    if(i==n||text[i]==L'\\'){*first=*last=at;return;}
    int a=i,b=i+1;while(a>0&&text[a-1]!=L'\\')a--;while(b<n&&text[b]!=L'\\')b++;
    *first=a;*last=b;
}
