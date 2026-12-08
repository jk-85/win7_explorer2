/* Exercise the exact production desktop discovery and preference routines
   with mocked Win32/registry APIs (not a Windows integration test). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <stdint.h>
#undef NULL
#define NULL 0
#define DLL
#define WINAPI
#define WM_COMMAND 0x111u
typedef int HWND,BOOL;
typedef unsigned UINT;
typedef uint32_t DWORD;
typedef int32_t LONG;
typedef uintptr_t WPARAM;
typedef intptr_t LPARAM;
typedef wchar_t WCHAR;
typedef const WCHAR *LPCWSTR;
typedef struct {HWND parent;DWORD pid;int cls;} Window;
static Window windows[16];
static HWND shell,posted_window;
static UINT posted_message,posted_id,posted_count;
static BOOL can_post;
static HWND GetShellWindow(void){return shell;}
static DWORD GetWindowThreadProcessId(HWND h,DWORD *pid){if(h<=0||h>=16||!windows[h].pid)return 0;*pid=windows[h].pid;return 1;}
static HWND FindWindowExW(HWND p,HWND prev,LPCWSTR c,LPCWSTR title){
    (void)title;int cls=c[0]==L'W'?1:2;
    for(int h=prev+1;h<16;h++)if(windows[h].pid&&windows[h].parent==p&&windows[h].cls==cls)return h;
    return 0;
}
static BOOL PostMessageW(HWND h,UINT message,WPARAM command,LPARAM l){
    assert(!l);posted_count++;posted_window=h;posted_message=message;posted_id=(UINT)command;return can_post;
}
#include "desktop_history.inc"
#include "splitter_layout.h"
#define FAVORITE_HKCU 1
static const WCHAR scroll_settings_key[]=L"Software\\Explorer2";
static BOOL tabbar_visible=1;
static DWORD reg_value,reg_size;
static LONG read_result,write_result;
static BOOL key_ok(LPCWSTR n){return n[0]==L'S'&&n[4]==L'T'&&n[7]==L'B'&&n[10]==0;}
static LONG RegGetValueW(int key,LPCWSTR sub,LPCWSTR name,DWORD flags,void *type,void *data,DWORD *size){
    assert(key==1&&sub==scroll_settings_key&&key_ok(name)&&flags==0x10&&!type&&*size==4);
    *(DWORD*)data=reg_value;*size=reg_size;return read_result;
}
static LONG RegSetKeyValueW(int key,LPCWSTR sub,LPCWSTR name,DWORD type,const void *data,DWORD size){
    assert(key==1&&sub==scroll_settings_key&&key_ok(name)&&type==4&&size==4);
    if(!write_result)reg_value=*(const DWORD*)data;return write_result;
}
#include "tab_preferences.inc"
int main(void){
    unsigned n=0;
    for(int form=0;form<6;form++)for(int mismatch=0;mismatch<2;mismatch++)for(int post=0;post<2;post++)for(int redo=0;redo<2;redo++){
        memset(windows,0,sizeof(windows));shell=1;windows[1]=(Window){0,42,0};
        /* An ordinary folder view in Explorer must never be picked. */
        windows[2]=(Window){0,42,0};windows[3]=(Window){2,42,2};
        /* Unrelated WorkerW with an identically named child is ignored. */
        windows[4]=(Window){0,9,1};windows[5]=(Window){4,9,2};
        DWORD pid=mismatch?9:42;HWND want=0;
        if(form==0){windows[6]=(Window){1,pid,2};want=6;}
        if(form==1){windows[6]=(Window){1,42,1};windows[7]=(Window){6,pid,2};want=7;}
        if(form==2){windows[6]=(Window){0,42,1};windows[7]=(Window){6,pid,2};want=7;}
        if(form==3){windows[6]=(Window){0,pid,1};windows[7]=(Window){6,42,2};want=7;}
        if(form==4){shell=0;}
        if(mismatch)want=0;
        assert(desktop_history_view()==want);can_post=post;posted_count=0;posted_window=0;
        assert(desktop_history_dispatch(redo)==(want&&post));
        assert(posted_count==(want?1u:0u));
        if(want)assert(posted_window==want&&posted_message==WM_COMMAND&&posted_id==(redo?28704u:28699u));
        n++;
    }
    unsigned prefs=0;
    for(int v=0;v<4;v++)for(int size=0;size<=8;size++)for(int err=0;err<2;err++){
        reg_value=v;reg_size=size;read_result=err;tabbar_visible=0;load_tabbar_preference();
        assert(tabbar_visible==((!err&&size==4&&v<=1)?v!=0:1));prefs++;
    }
    for(int err=0;err<2;err++)for(int show=0;show<2;show++){
        write_result=err;reg_value=!show;reg_size=4;read_result=0;
        assert(save_tabbar_preference(show)==!err&&tabbar_visible==show);
        assert(reg_value==(DWORD)(err?!show:show));load_tabbar_preference();assert(tabbar_visible==(err?!show:show));prefs++;
    }
    assert(ADDRESS_TOP_FOR(1)==ADDRESS_TOP&&CONTENT_TOP_FOR(1)==CONTENT_TOP);
    assert(ADDRESS_TOP_FOR(0)==INNER_MARGIN&&CONTENT_TOP_FOR(0)==INNER_MARGIN+ADDRESS_HEIGHT+INNER_MARGIN);
    assert(CONTENT_TOP_FOR(1)-CONTENT_TOP_FOR(0)==TAB_HEIGHT+INNER_MARGIN);
    printf("v32 policies: %u desktop lookup/dispatch cases, %u registry default/persistence cases, exact reclaimed tab height passed.\n",n,prefs);
    return 0;
}
