/* Exercise the exact UTF-16 archive listing parser and path policy on host. */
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
int main(void){
    ArcEntry *e=NULL;BOOL enc,sp;
    assert(parse(L"Path = docs\r\nSize = 0\r\nAttributes = D\r\n\r\nPath = docs/a.txt\r\nSize = 5\r\nAttributes = A\r\nEncrypted = -\r\n\r\nPath = sub/inner/ä.txt\nSize = 4294967297\nAttributes = A",&e,&enc,&sp));
    assert(!enc&&!sp&&arc_find_entry(e,L"docs")->directory&&!arc_find_entry(e,L"docs")->synthetic);
    assert(arc_find_entry(e,L"docs\\a.txt")->size==5&&arc_find_entry(e,L"sub\\inner")->synthetic&&arc_find_entry(e,L"sub\\inner\\ä.txt")->size==4294967297ull);arc_free_entries(e);
    assert(parse(L"",&e,&enc,&sp)&&!e);
    assert(parse(L"Path = secret\nSize = 1\nAttributes = A\nEncrypted = +\n\nPath = link\nSize = 0\nAttributes = A lrwxrwxrwx\n",&e,&enc,&sp)&&enc&&sp);arc_free_entries(e);
    static LPCWSTR invalid[]={L"..\\x",L"C:\\x",L"\\x",L"a\\..\\b",L"a\\",L"a\\\\b",L"file:stream",L"CON.txt",L"con .txt",L"COM1",L"LPT².log",L"NUL",L"a.",L"a ",L"a?",L"a\"b",L"foo/bar",L"a\nb"};
    for(size_t i=0;i<sizeof(invalid)/sizeof(*invalid);i++)assert(!arc_relative_valid(invalid[i]));
    static LPCWSTR bad[]={L"Path = ../escape\nSize = 1\nAttributes = A\n",L"Path = a\nSize = 18446744073709551616\nAttributes = A",L"Path = a\nSize = 1",L"Path = A\nSize = 1\nAttributes = A\n\nPath = a\nSize = 1\nAttributes = A",L"Path = a\nSize = 1\nAttributes = A\n\nPath = a/b\nSize = 1\nAttributes = A",L"Path = a\nSize = 1\nAttributes = A\n\nPath = a\nSize = 2\nAttributes = A"};
    for(size_t i=0;i<sizeof(bad)/sizeof(*bad);i++){assert(!parse(bad[i],&e,&enc,&sp)&&!e);assert(!allocations);}
    assert(arc_relative_valid(L"data\\Ordner mit Leerzeichen\\ä.txt"));
    assert(!arc_child(L"docs2\\x",L"docs")&&arc_child(L"docs\\x",L"docs")&&!arc_child(L"docs\\sub\\x",L"docs"));
    WCHAR cmd[128]={0};int used=0;assert(arc_append_arg(cmd,128,&used,L"C:\\A B\\7z.exe"));assert(arc_append_arg(cmd,128,&used,L"C:\\tmp\\"));assert(!lstrcmpW(cmd,L"\"C:\\A B\\7z.exe\" \"C:\\tmp\\\\\""));assert(!arc_append_arg(cmd,128,&used,L"bad\"arg"));
    assert(!allocations);puts("Archive listing: UTF-16, Unicode paths, inferred folders, 64-bit sizes, encryption/link flags, malformed listings, 18 unsafe paths, and Windows argument quoting passed.");return 0;
}
