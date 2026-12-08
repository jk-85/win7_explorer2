/* Exercise the production archive edit manifest planner, without Windows. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned short WCHAR;
typedef const WCHAR *LPCWSTR;
typedef WCHAR *LPWSTR;
typedef int BOOL;
static int lstrlenW(LPCWSTR p){int n=0;while(p[n])n++;return n;}
static int lstrcmpW(LPCWSTR p,LPCWSTR q){while(*p&&*p==*q){p++;q++;}return (int)*p-*q;}
static int upper(int c){return c>='a'&&c<='z'?c-32:c;}
static int lstrcmpiW(LPCWSTR p,LPCWSTR q){while(*p&&upper(*p)==upper(*q)){p++;q++;}return upper(*p)-upper(*q);}
static int allocations;
static void *CoTaskMemAlloc(size_t n){void *p=malloc(n);if(p)allocations++;return p;}
static void CoTaskMemFree(void *p){if(p){allocations--;free(p);}}
static LPWSTR arc_dup(LPCWSTR p){size_t n=(lstrlenW(p)+1)*sizeof(WCHAR);LPWSTR q=CoTaskMemAlloc(n);memcpy(q,p,n);return q;}
#include "archive_entry.h"
static void arc_free_entries(ArcEntry *e){while(e){ArcEntry *n=e->next;CoTaskMemFree(e->path);CoTaskMemFree(e);e=n;}}
#define ARC_MAX_ITEMS 200000u
#include "archive_internal_policy.h"
#include "archive_listing.inc"
static BOOL parse(LPCWSTR p,ArcEntry **e,BOOL *enc,BOOL *sp){LPWSTR text=arc_dup(p);BOOL ok=arc_parse_listing(text,e,enc,sp);CoTaskMemFree(text);return ok;}
typedef struct ArcInput ArcInput;
struct ArcInput{ArcInput *next;LPWSTR path,relative;unsigned long long size;BOOL directory;};
static LPWSTR arc_join(LPCWSTR a,LPCWSTR b){int x=lstrlenW(a),y=lstrlenW(b);BOOL slash=x&&y&&a[x-1]!=L'\\';LPWSTR p=CoTaskMemAlloc((x+y+slash+1)*sizeof(WCHAR));if(!p)return NULL;memcpy(p,a,x*sizeof(WCHAR));if(slash)p[x++]=L'\\';memcpy(p+x,b,(y+1)*sizeof(WCHAR));return p;}
#include "archive_edit_policy.h"
static ArcEntry *entry(ArcEntry *list,LPCWSTR path,BOOL dir,unsigned long long size){ArcEntry *e=arc_find_entry(list,path);assert(e&&e->directory==dir&&e->size==size&&!lstrcmpW(e->path,path));return e;}
int main(void){
    ArcEntry *before=NULL,*expected=NULL,*after=NULL;BOOL enc,sp;
    assert(parse(L"Path = docs\nSize = 0\nAttributes = D\n\nPath = docs/a.txt\nSize = 3\nAttributes = A\n\nPath = docs/deep/b.bin\nSize = 18446744073709551615\nAttributes = A\n\nPath = docs2/a.txt\nSize = 5\nAttributes = A\n\nPath = other.txt\nSize = 0\nAttributes = A\n\nPath = @name.txt\nSize = 7\nAttributes = A\n",&before,&enc,&sp));
    ArcInput docs={.path=(LPWSTR)L"docs",.directory=1},other={.path=(LPWSTR)L"other.txt"},at={.path=(LPWSTR)L"@name.txt",.size=7};
    assert(arc_write_operation(ARC_OP_ADD)&&arc_write_operation(ARC_OP_DELETE)&&arc_write_operation(ARC_OP_MKDIR)&&arc_write_operation(ARC_OP_RENAME)&&!arc_write_operation(ARC_OP_SHA256)&&!arc_write_operation(0));
    assert(arc_expected_edit(ARC_OP_DELETE,before,&docs,NULL,&expected));assert(!arc_find_entry(expected,L"docs")&&!arc_find_entry(expected,L"docs\\a.txt")&&!arc_find_entry(expected,L"docs\\deep\\b.bin"));entry(expected,L"docs2\\a.txt",0,5);entry(expected,L"other.txt",0,0);entry(expected,L"@name.txt",0,7);
    assert(parse(L"Path = docs2/a.txt\nSize = 5\nAttributes = A\n\nPath = other.txt\nSize = 0\nAttributes = A\n\nPath = @name.txt\nSize = 7\nAttributes = A\n",&after,&enc,&sp));assert(arc_manifest_matches(expected,after));ArcEntry *a=arc_find_entry(after,L"docs2\\a.txt");a->size++;assert(!arc_manifest_matches(expected,after));a->size--;assert(arc_manifest_matches(expected,after));arc_free_entries(after);arc_free_entries(expected);
    docs.next=&other;other.next=&at;assert(arc_expected_edit(ARC_OP_DELETE,before,&docs,NULL,&expected));assert(expected&&!expected->next&&!lstrcmpW(expected->path,L"docs2\\a.txt"));arc_free_entries(expected);docs.next=NULL;other.next=NULL;
    assert(arc_expected_edit(ARC_OP_RENAME,before,&docs,L"new name",&expected));entry(expected,L"new name",1,0);entry(expected,L"new name\\deep\\b.bin",0,~0ull);entry(expected,L"new name\\a.txt",0,3);entry(expected,L"docs2\\a.txt",0,5);assert(!arc_find_entry(expected,L"docs"));assert(!arc_manifest_matches(expected,before));arc_free_entries(expected);
    ArcInput synthetic={.path=(LPWSTR)L"docs\\deep",.directory=1};assert(arc_expected_edit(ARC_OP_RENAME,before,&synthetic,L"docs\\renamed",&expected));entry(expected,L"docs\\renamed\\b.bin",0,~0ull);assert(!arc_find_entry(expected,L"docs\\deep\\b.bin"));arc_free_entries(expected);
    assert(arc_expected_edit(ARC_OP_RENAME,before,&at,L"@NAME.txt",&expected));entry(expected,L"@NAME.txt",0,7);assert(!arc_manifest_matches(expected,before));arc_free_entries(expected);
    assert(arc_expected_edit(ARC_OP_MKDIR,before,NULL,L"docs\\Neue Bilder",&expected));entry(expected,L"docs\\Neue Bilder",1,0);assert(!arc_manifest_matches(expected,before));arc_free_entries(expected);
    assert(!arc_expected_edit(ARC_OP_MKDIR,before,NULL,L"docs2",&expected));assert(!arc_expected_edit(ARC_OP_RENAME,before,&docs,L"docs2",&expected));assert(!arc_expected_edit(ARC_OP_MKDIR,before,NULL,L"..\\escape",&expected));
    assert(!arc_expected_edit(ARC_OP_DELETE,before,NULL,NULL,&expected));at.size++;assert(!arc_expected_edit(ARC_OP_DELETE,before,&at,NULL,&expected));at.size--;docs.next=&at;assert(!arc_expected_edit(ARC_OP_RENAME,before,&docs,L"renamed",&expected));docs.next=NULL;
    assert(arc_expected_edit(ARC_OP_MKDIR,NULL,NULL,L"empty",&expected));assert(expected&&!expected->next);arc_free_entries(expected);
    ArcEntry *single=NULL;assert(arc_add_entry(&single,L"@name.txt",7,0,0,0,0));assert(arc_expected_edit(ARC_OP_DELETE,single,&at,NULL,&expected)&&!expected&&arc_manifest_matches(NULL,NULL)&&!arc_manifest_matches(NULL,single));arc_free_entries(single);
    unsigned char digest[32]={0xe3,0xb0,0xc4,0x42,0x98,0xfc,0x1c,0x14,0x9a,0xfb,0xf4,0xc8,0x99,0x6f,0xb9,0x24,0x27,0xae,0x41,0xe4,0x64,0x9b,0x93,0x4c,0xa4,0x95,0x99,0x1b,0x78,0x52,0xb8,0x55};WCHAR hex[65];arc_sha_hex(digest,hex);assert(!lstrcmpW(hex,L"e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
    for(int i=0;i<32;i++)digest[i]=(unsigned char)(i*7);arc_sha_hex(digest,hex);assert(lstrlenW(hex)==64&&hex[0]==L'0'&&hex[1]==L'0'&&hex[62]==L'd'&&hex[63]==L'9');
    arc_free_entries(before);assert(!allocations);puts("v33 archive edit policies: recursive/multi-delete, synthetic folders, Unicode-safe names, case-only rename, exact manifest, collision/stale rejection, empty archive, SHA-256 hex and allocation cleanup passed.");return 0;
}
