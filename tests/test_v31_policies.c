/* Run actual archive comparator, KB policy, phase protocol and native caption
   recognition with Windows-compatible 16-bit wchar semantics. */
#include <assert.h>
#include <limits.h>
#include <stdio.h>
typedef unsigned short WCHAR;
typedef const WCHAR *LPCWSTR;
typedef WCHAR *LPWSTR;
typedef int BOOL;
static int lstrlenW(LPCWSTR p){int n=0;while(*p++)n++;return n;}
static int lstrcmpW(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b){a++;b++;}return (int)*a-*b;}
static WCHAR upper(WCHAR c){if(c>='a'&&c<='z')return c-32;if(c==0xfc)return 0xdc;if(c==0xe4)return 0xc4;return c;}
static int lstrcmpiW(LPCWSTR a,LPCWSTR b){while(*a&&upper(*a)==upper(*b)){a++;b++;}return (int)upper(*a)-upper(*b);}
typedef struct ArcEntry ArcEntry;
struct ArcEntry{ArcEntry *next;LPWSTR path;unsigned long long size;BOOL directory,synthetic,encrypted,special;};
#include "archive_internal_policy.h"
#include "archive_sort_policy.h"
#include "archive_progress_policy.h"
#include "menu_history_policy.h"
static int sign(int n){return (n>0)-(n<0);}
int main(void){
    unsigned cases=0;
    assert(history_caption(L"Rückgängig",0));assert(history_caption(L"RÜCKGÄNGIG: Verschieben",0));
    assert(history_caption(L"Rückgängig machen (Löschen)",0));assert(history_caption(L" Undo Delete",0));
    assert(history_caption(L"Wiederholen: Kopieren",1));assert(history_caption(L"Redo Rename",1));
    assert(!history_caption(L"Undone",0)&&!history_caption(L"Undoable",0)&&!history_caption(L"Wiederholung",1));
    assert(!history_caption(L"Redo Rename",0)&&!history_caption(L"Undo Move",1)&&!history_caption(L"",0));
    assert(history_verb_ascii("UNDO",0)&&history_verb_ascii("rEdO",1)&&!history_verb_ascii("UndoOther",0)&&!history_verb_ascii("",1));
    assert(arc_display_kb(0)==0&&arc_display_kb(1)==1&&arc_display_kb(1023)==1&&arc_display_kb(1024)==1&&arc_display_kb(1025)==2&&arc_display_kb(ULLONG_MAX)==18014398509481984ull);
    ArcEntry a[]={
      {.path=(LPWSTR)L"folder\\Z",.directory=1}, {.path=(LPWSTR)L"folder\\A",.directory=1},
      {.path=(LPWSTR)L"folder\\a.txt",.size=9}, {.path=(LPWSTR)L"folder\\b.txt",.size=100},
      {.path=(LPWSTR)L"folder\\C.zip",.size=4294967297ull}, {.path=(LPWSTR)L"folder\\d",.size=0},
      {.path=(LPWSTR)L"folder\\.hidden",.size=ULLONG_MAX}, {.path=(LPWSTR)L"folder\\a.BIN",.size=100},
      {.path=(LPWSTR)L"folder\\z.bin",.size=1025}
    };int n=sizeof(a)/sizeof(*a);
    WCHAR out[264];arc_type_text(&a[0],out);assert(!lstrcmpW(out,L"Dateiordner"));arc_type_text(&a[2],out);assert(!lstrcmpW(out,L"TXT-Datei"));arc_type_text(&a[6],out);assert(!lstrcmpW(out,L"Datei"));
    for(int col=0;col<3;col++)for(int desc=0;desc<2;desc++)for(int i=0;i<n;i++)for(int j=0;j<n;j++){
        int cmp=arc_compare_rows(&a[i],&a[j],col,desc);assert(sign(cmp)==-sign(arc_compare_rows(&a[j],&a[i],col,desc)));assert(i!=j||!cmp);
        if(a[i].directory!=a[j].directory)assert(cmp==(a[i].directory?-1:1));
        if(col==2&&!a[i].directory&&!a[j].directory&&a[i].size!=a[j].size)assert(cmp==((a[i].size<a[j].size)^desc?-1:1));
        for(int k=0;k<n;k++)if(cmp<=0&&arc_compare_rows(&a[j],&a[k],col,desc)<=0){assert(arc_compare_rows(&a[i],&a[k],col,desc)<=0);cases++;}
    }
    for(int stage=0;stage<=ARC_STAGE_CLEANUP;stage++)for(int pct=-1;pct<=100;pct++){int code=arc_progress_code(stage,pct);assert(arc_progress_phase(code)==stage&&arc_progress_percent(code)==pct);}
    const char *stream="  0%\b\b\b\b  1% 4 + file99%\r 25% 1 + 100% file\n 99%\b100%\n101%\n-1%\n0001%\nword 55%\n";
    int want[]={0,1,25,99,100},j=0;ArcProgressParser parser={0};for(const char *p=stream;*p;p++){int pct=arc_progress_byte(&parser,*p);if(pct>=0){assert(j<5&&pct==want[j]);j++;}}assert(j==5);
    assert(arc_copy_percent(0,0)==-1&&arc_copy_percent(100,-1)==-1&&arc_copy_percent(LLONG_MAX,LLONG_MAX)==100&&arc_copy_percent(LLONG_MAX,LLONG_MAX-1)==99);
    for(int total=1;total<1000;total++)for(int copied=0;copied<=total;copied++)assert(arc_copy_percent(total,copied)==copied*100/total);
    printf("v31 policies: native dynamic captions and verbs, exact 64-bit rounded KB, %u comparator transitivity checks, 816 phase codes, split progress tokens and 500499 exact copy percentages passed.\n",cases);return 0;
}
