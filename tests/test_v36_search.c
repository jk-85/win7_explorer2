/* Exercise production filename matching and persistent MRU. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uint16_t WCHAR;typedef const WCHAR *LPCWSTR;typedef WCHAR *LPWSTR;
typedef int BOOL;typedef uint32_t DWORD;typedef uintptr_t UINT_PTR;
#define PATH_CAP 32768
#define FAVORITE_HKCU 1
static int lstrlenW(LPCWSTR s){int n=0;while(s[n])n++;return n;}
static int lstrcmpW(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b){a++;b++;}return *a-*b;}
static int fold(int c){return c>='a'&&c<='z'?c-32:c==0xe4?0xc4:c==0xf6?0xd6:c==0xfc?0xdc:c;}
static int lstrcmpiW(LPCWSTR a,LPCWSTR b){while(*a&&fold(*a)==fold(*b)){a++;b++;}return fold(*a)-fold(*b);}
static void lstrcpynW(LPWSTR a,LPCWSTR b,int n){if(n<1)return;int i=0;while(i<n-1&&b[i]){a[i]=b[i];i++;}a[i]=0;}
static int allocated;
static void *CoTaskMemAlloc(size_t n){void *p=malloc(n);if(p)allocated++;return p;}
static void CoTaskMemFree(void *p){if(p){allocated--;free(p);}}
static const LPCWSTR keys[]={L"AddressHistoryLeft",L"AddressHistoryRight",L"SearchHistoryLeft",L"SearchHistoryRight"};
static struct {void *data;DWORD bytes;} registry[4];
static int keyindex(LPCWSTR k){for(int i=0;i<4;i++)if(!lstrcmpW(k,keys[i]))return i;assert(0);return -1;}
static int RegSetKeyValueW(int h,LPCWSTR key,LPCWSTR value,DWORD type,const void *data,DWORD bytes){assert(h==1&&!lstrcmpW(key,L"Software\\Explorer2")&&type==7);int i=keyindex(value);free(registry[i].data);registry[i].data=malloc(bytes);assert(registry[i].data);memcpy(registry[i].data,data,bytes);registry[i].bytes=bytes;return 0;}
static int RegGetValueW(int h,LPCWSTR key,LPCWSTR value,DWORD flags,DWORD *type,void *data,DWORD *bytes){assert(h==1&&!lstrcmpW(key,L"Software\\Explorer2")&&flags==0x20&&!type);int i=keyindex(value);if(!registry[i].data)return 2;if(data){assert(*bytes>=registry[i].bytes);memcpy(data,registry[i].data,registry[i].bytes);}*bytes=registry[i].bytes;return 0;}
#include "search_policy.h"
#include "recent_strings.inc"
static void eq(LPCWSTR a,LPCWSTR b){assert(!lstrcmpW(a,b));}
int main(void){
    assert(search_path(L"C:\\")&&search_path(L"d:/Folder")&&search_path(L"\\\\server\\share"));assert(!search_path(L"C:folder")&&!search_path(L"relative")&&!search_path(L"search-ms:query=x")&&!search_path(L""));
    assert(archive_path_split(L"C:\\test.7z\\sub")==10);assert(archive_path_split(L"C:\\test.7Z\\sub\\nested")==10);assert(!archive_path_split(L"C:\\test.7z")&&!archive_path_split(L"C:\\test.zip\\sub")&&!archive_path_split(L"C:\\test.7z\\"));
    const struct {LPCWSTR name,q;BOOL hit;} cases[]={ {L"Video.MP4",L"*.mp4",1},{L"Video.MP4",L"*.txt",0},{L"Video.MP4",L"IDEo",1},{L"A.txt",L"?.txt",1},{L"AB.txt",L"?.txt",0},{L"README",L"*.*",1},{L"README",L"*me",1},{L"README",L"readme*",1},{L"README",L"read?e",1},{L"a-b-c",L"*b*c",1},{L"a-b-d",L"*b*c",0},{L"Größe.txt",L"GRÖßE",1},{L"a",L"",1},{L"a",L"long",0} };
    for(size_t i=0;i<sizeof(cases)/sizeof(*cases);i++)assert(search_filename(cases[i].name,cases[i].q)==cases[i].hit);
    recent_init();assert(!address_recent[0].count&&!address_recent[1].count&&!search_recent[0].count);
    for(int i=0;i<30;i++){WCHAR p[]=L"C:\\Folder00";p[9]=(WCHAR)('0'+i/10);p[10]=(WCHAR)('0'+i%10);recent_record_address(0,p);}
    assert(address_recent[0].count==25);eq(address_recent[0].item[0],L"C:\\Folder29");eq(address_recent[0].item[24],L"C:\\Folder05");
    recent_record_address(2,L"c:\\FOLDER15");assert(address_recent[0].count==25);eq(address_recent[0].item[0],L"C:\\Folder15");eq(address_recent[0].item[1],L"C:\\Folder29");
    recent_record_address(1,L"D:\\Archive.7z\\Subfolder");recent_record_address(3,L"\\\\Server\\Share");assert(address_recent[1].count==2);eq(address_recent[1].item[1],L"D:\\Archive.7z\\Subfolder");
    recent_record_address(0,L"search-ms:query=x");assert(address_recent[0].count==25);eq(address_recent[0].item[0],L"C:\\Folder15");
    recent_record_query(0,L"*.mp4");recent_record_query(1,L"Größe");recent_record_query(0,L"System.Size:>100MB");recent_record_query(2,L"*.MP4");assert(search_recent[0].count==2&&search_recent[1].count==1);eq(search_recent[0].item[0],L"*.mp4");
    recent_shutdown();assert(!allocated);recent_init();assert(address_recent[0].count==25&&address_recent[1].count==2);eq(address_recent[0].item[0],L"C:\\Folder15");eq(address_recent[0].item[24],L"C:\\Folder05");eq(address_recent[1].item[0],L"\\\\Server\\Share");eq(search_recent[0].item[0],L"*.mp4");eq(search_recent[1].item[0],L"Größe");recent_shutdown();assert(!allocated);
    /* Simulate an existing 25-entry registry value from older Explorer2. */
    RecentStrings legacy={0};
    for(int i=0;i<25;i++){WCHAR q[]=L"Size:>00MB";q[6]=(WCHAR)('0'+i/10);q[7]=(WCHAR)('0'+i%10);assert(recent_push(&legacy,q,RECENT_LIMIT));}
    recent_save(&legacy,search_values[0]);recent_free(&legacy);assert(!allocated);
    recent_init();assert(search_recent[0].count==10&&search_recent[1].count==1);eq(search_recent[0].item[0],L"Size:>24MB");eq(search_recent[0].item[9],L"Size:>15MB");
    /* Migration rewrites the on-disk history, too. */
    assert(registry[2].bytes==(10*11+1)*sizeof(WCHAR));
    for(int i=0;i<30;i++){WCHAR q[]=L"DateModified:01.12.20" L"00";q[20]=(WCHAR)('0'+i/10);q[21]=(WCHAR)('0'+i%10);recent_record_query(1,q);}
    assert(search_recent[1].count==10&&search_recent[0].count==10&&address_recent[0].count==25);
    recent_record_query(0,L"Size:>20MB");eq(search_recent[0].item[0],L"Size:>20MB");assert(search_recent[0].count==10);
    recent_record_query(0,L"Size:>100MB");eq(search_recent[0].item[0],L"Size:>100MB");eq(search_recent[0].item[1],L"Size:>20MB");eq(search_recent[0].item[9],L"Size:>16MB");
    recent_shutdown();assert(!allocated);recent_init();assert(search_recent[0].count==10&&search_recent[1].count==10);eq(search_recent[0].item[0],L"Size:>100MB");eq(search_recent[0].item[9],L"Size:>16MB");assert(address_recent[0].count==25);recent_shutdown();assert(!allocated);
    WCHAR bad[]={L'x',L'y',L'z'};RegSetKeyValueW(1,L"Software\\Explorer2",keys[0],7,bad,sizeof(bad));recent_init();assert(!address_recent[0].count);recent_shutdown();assert(!allocated);
    for(int i=0;i<4;i++)free(registry[i].data);
    printf("v36 search: 14 filename matching cases, 7z subpaths, 25-entry address MRU, 10-entry search MRU and legacy migration, cross-tab side isolation, duplicates, registry reload and malformed data passed.\n");
}
