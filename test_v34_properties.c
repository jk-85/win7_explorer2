/* Exercise real listing metadata, exact recursive selection totals and solid block handling. */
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
#include "archive_properties_policy.h"
static unsigned count=0;
static void eq(LPCWSTR a,LPCWSTR b){assert(!lstrcmpW(a,b));count++;}
int main(void){
    ArcEntry *e=NULL;BOOL enc,sp;unsigned long long packed=0;
    assert(parse(L"Path = docs/a.pdf\r\nSize = 1025\r\nPacked Size = 34\r\nModified = 2024-02-29 12:34:56.1234567\r\nCreated = 2020-01-02 03:04:05\r\nAccessed = 2025-11-30 23:59:59\r\nAttributes = A\r\nBlock = 0\r\n\r\nPath = docs\nSize = 0\nAttributes = D\nModified = 2023-10-04 11:22:33\n\nPath = docs/nested/b.txt\nSize = 31\nPacked Size = \nAttributes = A\nBlock = 0\n\nPath = docs2/c.txt\nSize = 7\nPacked Size = 9\nAttributes = RA\nBlock = 1\n\nPath = empty\nSize = 0\nAttributes = D\n\nPath = zero.txt\nSize = 0\nPacked Size = 0\nAttributes = A\nBlock = \n",&e,&enc,&sp));
    ArcEntry *docs=arc_find_entry(e,L"docs"),*a=arc_find_entry(e,L"docs\\a.pdf"),*b=arc_find_entry(e,L"docs\\nested\\b.txt"),*c=arc_find_entry(e,L"docs2\\c.txt"),*z=arc_find_entry(e,L"zero.txt"),*empty=arc_find_entry(e,L"empty");
    assert(docs&&a&&b&&c&&z&&empty);assert(!enc&&!sp&&!docs->synthetic);
    eq(docs->meta.modified,L"04.10.2023 11:22:33");eq(a->meta.modified,L"29.02.2024 12:34:56");eq(a->meta.created,L"02.01.2020 03:04:05");eq(a->meta.accessed,L"30.11.2025 23:59:59");eq(c->meta.attributes,L"RA");eq(b->meta.modified,L"");
    assert(a->meta.packed_known&&a->meta.packed==34&&a->meta.block_known&&a->meta.block==0);assert(!b->meta.packed_known&&b->meta.block_known);
    assert(!arc_property_packed(e,a,&packed)&&!arc_property_packed(e,b,&packed));assert(arc_property_packed(e,c,&packed)&&packed==9);assert(arc_property_packed(e,z,&packed)&&!packed);assert(!arc_property_packed(e,docs,&packed));
    ArcEntry *set[8]={0};arc_property_add(set,8,docs);ArcPropertyTotals t=arc_property_totals(e,L"",set,8,1);assert(t.files==2&&t.folders==1&&t.bytes==1056&&!t.overflow);
    arc_property_add(set,8,z);arc_property_add(set,8,empty);t=arc_property_totals(e,L"",set,8,0);assert(t.files==3&&t.folders==3&&t.bytes==1056&&!t.overflow);
    memset(set,0,sizeof(set));arc_property_add(set,8,a);t=arc_property_totals(e,L"docs",set,8,0);assert(t.files==1&&!t.folders&&t.bytes==1025);
    arc_property_add(set,8,arc_find_entry(e,L"docs\\nested"));t=arc_property_totals(e,L"docs",set,8,0);assert(t.files==2&&t.folders==1&&t.bytes==1056);
    /* Recursive search rows can include an already selected directory and nested results. */
    memset(set,0,sizeof(set));arc_property_add(set,8,docs);arc_property_add(set,8,b);arc_property_add(set,8,arc_find_entry(e,L"docs\\nested"));t=arc_property_totals(e,L"",set,8,0);assert(t.files==2&&t.folders==2&&t.bytes==1056);
    memset(set,0,sizeof(set));arc_property_add(set,8,b);t=arc_property_totals(e,L"docs",set,8,0);assert(t.files==1&&!t.folders&&t.bytes==31);
    memset(set,0,sizeof(set));arc_property_add(set,8,empty);t=arc_property_totals(e,L"",set,8,1);assert(!t.files&&!t.folders&&!t.bytes);
    WCHAR out[80];arc_property_size(0,out);eq(out,L"0 KB (0 Bytes)");arc_property_size(1,out);eq(out,L"1 KB (1 Byte)");arc_property_size(1025,out);eq(out,L"2 KB (1.025 Bytes)");arc_property_size(~0ull,out);eq(out,L"18.014.398.509.481.984 KB (18.446.744.073.709.551.615 Bytes)");
    WCHAR dt[20];static const LPCWSTR bad[]={L"",L"2024-01-01",L"2023-02-29 00:00:00",L"1900-02-29 12:00:00",L"2024-00-01 01:00:00",L"2024-13-01 01:00:00",L"2024-01-00 00:00:00",L"2024-01-32 00:00:00",L"2024-01-01 24:00:00",L"2024-01-01 12:60:00",L"2024-01-01 12:00:60",L"2024-01-01 00:00:00.",L"2024-01-01 00:00:00x",L"2024-01-01T00:00:00"};
    for(unsigned i=0;i<sizeof(bad)/sizeof(*bad);i++){arc_metadata_date(dt,bad[i]);eq(dt,L"");}arc_metadata_date(dt,L"2000-02-29 00:00:00");eq(dt,L"29.02.2000 00:00:00");
    arc_free_entries(e);assert(!allocations);
    assert(parse(L"Path = x\nSize = 18446744073709551615\nPacked Size = 18446744073709551616\nAttributes = A\nModified = invalid\n\nPath = y\nSize = 1\nAttributes = A",&e,&enc,&sp));
    ArcEntry *x=arc_find_entry(e,L"x"),*y=arc_find_entry(e,L"y");assert(!x->meta.packed_known&&!*x->meta.modified);memset(set,0,sizeof(set));arc_property_add(set,8,x);arc_property_add(set,8,y);t=arc_property_totals(e,L"",set,8,0);assert(t.files==2&&t.overflow);
    arc_free_entries(e);assert(!allocations);
    /* Large selection: all immediate children, including collisions, without
       relying on the list view's sort order or scanning each folder separately. */
    unsigned n=10000,cap=arc_property_capacity(n);ArcEntry **many=calloc(cap,sizeof(*many));assert(many);e=NULL;
    for(unsigned i=0;i<n;i++){WCHAR key[32];arc_property_number(i,key);assert(arc_add_entry(&e,key,i,0,0,0,0));arc_property_add(many,cap,e);}
    t=arc_property_totals(e,L"",many,cap,0);assert(t.files==n&&!t.folders&&t.bytes==(unsigned long long)n*(n-1)/2&&!t.overflow);free(many);arc_free_entries(e);assert(!allocations);
    printf("v34 properties: %u exact metadata/format checks, recursive and multi-selection totals, solid/unknown packed sizes, uint64 overflow, 10,000 selected entries, and cleanup passed.\n",count);return 0;
}
