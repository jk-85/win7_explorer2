/* Exercise production resource extraction/lifetime logic with mocked Win32.
   The byte fixture is a PE header, NOT an actual 7-Zip binary. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define DLL
#define WINAPI
#define ARC_READ 0x80000000u
#define ARC_WRITE 0x40000000u
#define ARC_SHARE_READ 1u
#define ARC_NEW 1u
#define ARC_EXISTING 3u
#define ARC_NORMAL 0x80u
#define ARC_OPEN_REPARSE 0x00200000u
#define INVALID_HANDLE_VALUE ((void*)(intptr_t)-1)
typedef uint16_t WCHAR;typedef const WCHAR *LPCWSTR;typedef WCHAR *LPWSTR;
typedef uint32_t DWORD;typedef uintptr_t UINT_PTR;typedef int BOOL;typedef void *HANDLE,*HINSTANCE;
typedef struct {WCHAR path[260];} ArcTemp;
static unsigned char image[512];static int fail_step,dirs,paths,writer,guard,cleanups,write_calls,guard_closed,license_size=1;
static HINSTANCE GetModuleHandleW(LPCWSTR s){assert(!s);return fail_step==1?NULL:(void*)1;}
static ArcTemp *arc_new_temp(void){if(fail_step==6)return NULL;ArcTemp *t=calloc(1,sizeof(*t));assert(t);t->path[0]='C';t->path[1]=':';t->path[2]='\\';t->path[3]='x';dirs++;return t;}
static void arc_free_temp(ArcTemp *t){if(t){assert(dirs==1&&!writer&&!guard);dirs--;cleanups++;free(t);}}
static LPWSTR arc_join(LPCWSTR a,LPCWSTR b){assert(dirs==1&&a&&b&&b[0]=='7');if(fail_step==7)return NULL;LPWSTR p=calloc(20,sizeof(WCHAR));assert(p);p[0]='C';p[1]=':';p[2]='\\';p[3]='x';p[4]='\\';memcpy(p+5,b,8*sizeof(WCHAR));paths++;return p;}
static void CoTaskMemFree(void *p){if(p){assert(paths==1);paths--;free(p);}}
HANDLE FindResourceW(HINSTANCE mod,LPCWSTR name,LPCWSTR type){assert(mod==(void*)1&&(uintptr_t)type==10);if((uintptr_t)name==7001)return fail_step==2?NULL:(void*)2;assert((uintptr_t)name==7002);return fail_step==3?NULL:(void*)3;}
DWORD SizeofResource(HINSTANCE m,HANDLE r){assert(m==(void*)1);return r==(void*)3?(DWORD)license_size:fail_step==4?93:sizeof(image);}
HANDLE LoadResource(HINSTANCE m,HANDLE r){assert(m==(void*)1&&r==(void*)2);return fail_step==5?NULL:(void*)4;}
void *LockResource(HANDLE h){assert(h==(void*)4);return fail_step==13?NULL:image;}
static HANDLE CreateFileW(LPCWSTR p,DWORD access,DWORD share,void *sa,DWORD disposition,DWORD flags,HANDLE t){assert(p&&p[5]=='7'&&!sa&&!t&&dirs&&paths);
 if(disposition==ARC_NEW){assert(access==ARC_WRITE&&!share&&flags==ARC_NORMAL&&!writer&&!guard);if(fail_step==8)return INVALID_HANDLE_VALUE;writer=1;return (void*)5;}
 assert(disposition==ARC_EXISTING&&access==ARC_READ&&share==ARC_SHARE_READ&&flags==(ARC_NORMAL|ARC_OPEN_REPARSE)&&!writer&&!guard);
 if(fail_step==12)return INVALID_HANDLE_VALUE;guard=1;return (void*)6;
}
static BOOL WriteFile(HANDLE h,const void *p,DWORD n,DWORD *written,void *overlap){assert(h==(void*)5&&writer&&p==image&&n==sizeof(image)&&!overlap);write_calls++;*written=fail_step==10?n-1:n;return fail_step!=9;}
static BOOL CloseHandle(HANDLE h){if(h==(void*)5){assert(writer);writer=0;return fail_step!=11;}assert(h==(void*)6&&guard);guard=0;guard_closed++;return 1;}
#include "archive_embedded_engine.inc"
static void put16(unsigned at,unsigned v){image[at]=v;image[at+1]=v>>8;}
static void reset_image(void){memset(image,0,sizeof(image));image[0]='M';image[1]='Z';image[60]=64;image[64]='P';image[65]='E';put16(68,0x8664);put16(84,240);put16(86,2);put16(88,0x20b);put16(156,3);}
int main(void){
 reset_image();assert(arc_engine_valid(image,sizeof(image)));assert(!arc_engine_valid(NULL,sizeof(image)));for(unsigned n=0;n<158;n++)assert(!arc_engine_valid(image,n));
 put16(68,0x14c);assert(!arc_engine_valid(image,sizeof(image)));reset_image();put16(156,2);assert(!arc_engine_valid(image,sizeof(image)));reset_image();put16(86,0x2002);assert(!arc_engine_valid(image,sizeof(image)));reset_image();image[63]=255;assert(!arc_engine_valid(image,sizeof(image)));reset_image();
 ArcEngine e={0};for(fail_step=1;fail_step<=13;fail_step++){assert(!arc_prepare_engine(&e));assert(!e.path&&!e.temp&&!e.guard&&!dirs&&!paths&&!writer&&!guard);arc_release_engine(&e);}
 fail_step=0;license_size=0;assert(!arc_prepare_engine(&e));license_size=1;
 for(int i=0;i<4;i++){assert(arc_prepare_engine(&e));assert(e.path&&e.temp&&e.guard&&dirs==1&&paths==1&&guard==1);arc_release_engine(&e);arc_release_engine(&e);assert(!e.path&&!e.temp&&!e.guard&&!dirs&&!paths&&!guard);}
 assert(guard_closed==4&&cleanups>4&&write_calls>4);
 puts("embedded engine: validation, missing resources, all 13 failure stages, short writes, per-job release, guard and repeated cleanup passed (mock Win32).");return 0;
}
