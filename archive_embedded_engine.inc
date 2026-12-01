/* Standalone official 7za.exe, stored as a PE RCDATA resource. Never look up
   an installed executable, PATH, the working directory or a registry value.
   Each worker owns a fresh temporary directory and a read-only file guard.
   This is a separate CLI process, not an in-process 7-Zip library. */
#define ARC_ENGINE_ID 7001u
#define ARC_LICENSE_ID 7002u
#define ARC_RCDATA 10u
#define ARC_ENGINE_MAX (32u*1024u*1024u)
DLL HANDLE WINAPI FindResourceW(HINSTANCE,LPCWSTR,LPCWSTR);
DLL HANDLE WINAPI LoadResource(HINSTANCE,HANDLE);
DLL DWORD WINAPI SizeofResource(HINSTANCE,HANDLE);
DLL void *WINAPI LockResource(HANDLE);
typedef struct {ArcTemp *temp;LPWSTR path;HANDLE guard;} ArcEngine;
static unsigned arc_engine_u16(const unsigned char *p){return (unsigned)p[0]|((unsigned)p[1]<<8);}
static unsigned arc_engine_u32(const unsigned char *p){return arc_engine_u16(p)|(arc_engine_u16(p+2)<<16);}
static BOOL arc_engine_valid(const unsigned char *p,DWORD n){
    if(!p||n<94||n>ARC_ENGINE_MAX||p[0]!='M'||p[1]!='Z')return 0;
    unsigned off=arc_engine_u32(p+60);if(off<64||off>n-94)return 0;
    const unsigned char *h=p+off;
    return arc_engine_u32(h)==0x4550u&&arc_engine_u16(h+4)==0x8664u&&
        arc_engine_u16(h+20)>=70u&&(arc_engine_u16(h+22)&0x2002u)==2u&&
        arc_engine_u16(h+24)==0x20bu&&arc_engine_u16(h+92)==3u;
}
static void arc_release_engine(ArcEngine *e){
    if(e->guard&&e->guard!=INVALID_HANDLE_VALUE)CloseHandle(e->guard);
    if(e->path)CoTaskMemFree(e->path);
    arc_free_temp(e->temp);*e=(ArcEngine){0};
}
static BOOL arc_prepare_engine(ArcEngine *e){
    HINSTANCE mod=GetModuleHandleW(NULL);if(!mod)return 0;
    HANDLE res=FindResourceW(mod,(LPCWSTR)(UINT_PTR)ARC_ENGINE_ID,(LPCWSTR)(UINT_PTR)ARC_RCDATA);
    HANDLE lic=FindResourceW(mod,(LPCWSTR)(UINT_PTR)ARC_LICENSE_ID,(LPCWSTR)(UINT_PTR)ARC_RCDATA);
    if(!res||!lic||!SizeofResource(mod,lic))return 0;
    DWORD bytes=SizeofResource(mod,res);if(bytes<94||bytes>ARC_ENGINE_MAX)return 0;
    HANDLE loaded=LoadResource(mod,res);const unsigned char *data=loaded?LockResource(loaded):NULL;
    if(!arc_engine_valid(data,bytes))return 0;
    e->temp=arc_new_temp();if(!e->temp)goto fail;
    e->path=arc_join(e->temp->path,L"7za.exe");if(!e->path)goto fail;
    HANDLE f=CreateFileW(e->path,ARC_WRITE,0,NULL,ARC_NEW,ARC_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE)goto fail;
    DWORD written=0;BOOL ok=WriteFile(f,data,bytes,&written,NULL)&&written==bytes;
    if(!CloseHandle(f)||!ok)goto fail;
    /* Deny subsequent writes/deletes while the CLI is in use. The CLI loader
       may read/map the image. No external DLL or executable is required. */
    e->guard=CreateFileW(e->path,ARC_READ,ARC_SHARE_READ,NULL,ARC_EXISTING,ARC_NORMAL|ARC_OPEN_REPARSE,NULL);
    if(e->guard==INVALID_HANDLE_VALUE)goto fail;
    return 1;
 fail:arc_release_engine(e);return 0;
}
