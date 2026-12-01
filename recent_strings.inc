/* Independent MRU lists for left and right, saved as per-user REG_MULTI_SZ.
   All entries are successful locations or explicitly executed search terms. */
typedef struct {LPWSTR item[RECENT_LIMIT];int count;} RecentStrings;
static RecentStrings address_recent[2],search_recent[2];
static const LPCWSTR address_values[]={L"AddressHistoryLeft",L"AddressHistoryRight"};
static const LPCWSTR search_values[]={L"SearchHistoryLeft",L"SearchHistoryRight"};
static LPWSTR recent_dup(LPCWSTR text){int n=lstrlenW(text)+1;LPWSTR p=CoTaskMemAlloc((UINT_PTR)n*sizeof(WCHAR));if(p)lstrcpynW(p,text,n);return p;}
static void recent_free(RecentStrings *r){for(int i=0;i<r->count;i++)CoTaskMemFree(r->item[i]);r->count=0;}
static BOOL recent_push(RecentStrings *r,LPCWSTR text,int capacity){
    if(!text||!*text)return 0;int found=-1;for(int i=0;i<r->count;i++)if(!lstrcmpiW(r->item[i],text)){found=i;break;}
    if(found==0)return 0;LPWSTR p=found>=0?r->item[found]:recent_dup(text);if(!p)return 0;
    if(found<0){if(r->count==capacity){CoTaskMemFree(r->item[capacity-1]);found=capacity-1;}else found=r->count++;}
    for(int i=found;i>0;i--)r->item[i]=r->item[i-1];r->item[0]=p;return 1;
}
static void recent_save(RecentStrings *r,LPCWSTR key){
    int chars=1;for(int i=0;i<r->count;i++)chars+=lstrlenW(r->item[i])+1;if(chars==1)chars++;
    LPWSTR p=CoTaskMemAlloc((UINT_PTR)chars*sizeof(WCHAR));if(!p)return;int n=0;
    for(int i=0;i<r->count;i++){int len=lstrlenW(r->item[i])+1;lstrcpynW(p+n,r->item[i],len);n+=len;}while(n<chars)p[n++]=0;
    RegSetKeyValueW(FAVORITE_HKCU,L"Software\\Explorer2",key,7,p,(DWORD)(chars*sizeof(WCHAR)));CoTaskMemFree(p);
}
static void recent_load(RecentStrings *r,LPCWSTR key,int limit,BOOL paths){
    int capacity=paths?RECENT_LIMIT:SEARCH_RECENT_LIMIT;BOOL truncated=0;
    DWORD bytes=0;if(RegGetValueW(FAVORITE_HKCU,L"Software\\Explorer2",key,0x20u,NULL,NULL,&bytes)||bytes<4||bytes>(DWORD)((RECENT_LIMIT*limit+2)*sizeof(WCHAR))||bytes%sizeof(WCHAR))return;
    LPWSTR p=CoTaskMemAlloc(bytes);if(!p)return;DWORD byte_capacity=bytes;
    if(!RegGetValueW(FAVORITE_HKCU,L"Software\\Explorer2",key,0x20u,NULL,p,&bytes)&&bytes<=byte_capacity&&bytes%sizeof(WCHAR)==0){
        int end=bytes/sizeof(WCHAR),i=0;while(i<end&&p[i]&&r->count<capacity){int start=i;while(i<end&&p[i])i++;if(i==end)break;int len=i-start;
            if(len<limit&&(!paths||search_path(p+start))){BOOL dup=0;for(int k=0;k<r->count;k++)if(!lstrcmpiW(r->item[k],p+start))dup=1;if(!dup){LPWSTR s=recent_dup(p+start);if(s)r->item[r->count++]=s;}}i++;}
        /* Accept the old 25-entry registry value and migrate its newest ten
           search terms rather than dropping the whole history on upgrade. */
        truncated=!paths&&r->count==capacity&&i<end&&p[i]!=0;
    }CoTaskMemFree(p);if(truncated)recent_save(r,key);
}
static void recent_record_address(int slot,LPCWSTR path){if(search_path(path)&&lstrlenW(path)<PATH_CAP&&recent_push(&address_recent[slot&1],path,RECENT_LIMIT))recent_save(&address_recent[slot&1],address_values[slot&1]);}
static void recent_record_query(int slot,LPCWSTR query){if(recent_push(&search_recent[slot&1],query,SEARCH_RECENT_LIMIT))recent_save(&search_recent[slot&1],search_values[slot&1]);}
static void recent_init(void){for(int i=0;i<2;i++){recent_load(&address_recent[i],address_values[i],PATH_CAP,1);recent_load(&search_recent[i],search_values[i],SEARCH_CAP,0);}}
static void recent_shutdown(void){for(int i=0;i<2;i++){recent_free(&address_recent[i]);recent_free(&search_recent[i]);}}
