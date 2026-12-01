/* Hidden 7-Zip CLI backend. No file associations and no command interpreter.
   Extraction always writes to a caller-created file using stdout, never to an
   archive-controlled filesystem path. Updates use a same-directory clone. */
#include "archive_internal_policy.h"
#include "archive_progress_policy.h"
#define ARC_MAX_LIST (64u*1024u*1024u)
#define ARC_REPARSE 0x400u
#define ARC_DIR 0x10u
#define ARC_INVALID 0xffffffffu
#define ARC_SHARE_READ 1u
#define ARC_SHARE_DELETE 4u
#define ARC_READ 0x80000000u
#define ARC_WRITE 0x40000000u
#define ARC_NEW 1u
#define ARC_EXISTING 3u
#define ARC_NORMAL 0x80u
#define ARC_OPEN_REPARSE 0x00200000u
#define ARC_COPY 1u
#define ARC_MAX_ITEMS 200000u
#define ARC_TEMP_CAP 260
#define ARC_HKLM ((HANDLE)(UINT_PTR)(long long)(LONG)0x80000002u)
typedef struct {DWORD length;void *security;BOOL inherit;} ArcSecurity;
typedef struct {DWORD cb;LPWSTR reserved,desktop,title;DWORD x,y,xsize,ysize,xchars,ychars,fill,flags;unsigned short show,reserved2;unsigned char *reserved_ptr;HANDLE in,out,err;} ArcStartup;
typedef struct {HANDLE process,thread;DWORD pid,tid;} ArcProcess;
typedef struct {DWORD attrs;FAV_FILETIME creation,access,write;DWORD volume,sizehi,sizelo,links,indexhi,indexlo;} ArcStamp;
_Static_assert(sizeof(ArcSecurity)==24&&sizeof(ArcStartup)==104&&sizeof(ArcProcess)==24&&sizeof(ArcStamp)==52,"archive Win64 ABI");
DLL BOOL WINAPI CreateProcessW(LPCWSTR,LPWSTR,void*,void*,BOOL,DWORD,void*,LPCWSTR,ArcStartup*,ArcProcess*);
DLL BOOL WINAPI GetExitCodeProcess(HANDLE,DWORD*);
DLL BOOL WINAPI ReadFile(HANDLE,void*,DWORD,DWORD*,void*);
DLL BOOL WINAPI WriteFile(HANDLE,const void*,DWORD,DWORD*,void*);
DLL BOOL WINAPI GetFileSizeEx(HANDLE,long long*);
DLL BOOL WINAPI GetFileInformationByHandle(HANDLE,ArcStamp*);
typedef DWORD (WINAPI *ArcCopyProgress)(long long,long long,long long,long long,DWORD,DWORD,HANDLE,HANDLE,void*);
DLL BOOL WINAPI CopyFileExW(LPCWSTR,LPCWSTR,ArcCopyProgress,void*,BOOL*,DWORD);
DLL BOOL WINAPI CreatePipe(HANDLE*,HANDLE*,ArcSecurity*,DWORD);
DLL BOOL WINAPI SetHandleInformation(HANDLE,DWORD,DWORD);
static void arc_report(int *progress,int phase,int pct){if(progress)__atomic_store_n(progress,arc_progress_code(phase,pct),__ATOMIC_RELAXED);}
static int arc_progress_read(int *progress){return __atomic_load_n(progress,__ATOMIC_RELAXED);}
typedef struct {int *progress,phase;} ArcCopyState;
static DWORD WINAPI arc_copy_callback(long long total,long long copied,long long stream_size,long long stream_done,DWORD stream,DWORD reason,HANDLE src,HANDLE dst,void *arg){
    (void)stream_size;(void)stream_done;(void)stream;(void)reason;(void)src;(void)dst;ArcCopyState *s=arg;arc_report(s->progress,s->phase,arc_copy_percent(total,copied));return 0;
}
static BOOL arc_copy_file(LPCWSTR src,LPCWSTR dst,BOOL new_only,int *progress,int phase){
    ArcCopyState state={progress,phase};arc_report(progress,phase,-1);
    return CopyFileExW(src,dst,arc_copy_callback,&state,NULL,new_only?1u:0u);
}
DLL BOOL WINAPI MoveFileExW(LPCWSTR,LPCWSTR,DWORD);
DLL BOOL WINAPI RemoveDirectoryW(LPCWSTR);
DLL BOOL WINAPI SetFileAttributesW(LPCWSTR,DWORD);
DLL DWORD WINAPI GetTempPathW(DWORD,LPWSTR);
DLL HRESULT WINAPI CoCreateGuid(GUID*);
DLL int WINAPI MultiByteToWideChar(UINT,DWORD,const char*,int,LPWSTR,int);
DLL int WINAPI WideCharToMultiByte(UINT,DWORD,LPCWSTR,int,char*,int,const char*,BOOL*);

#include "archive_entry.h"
typedef struct ArcInput ArcInput;
struct ArcInput{ArcInput *next;LPWSTR path,relative;unsigned long long size;BOOL directory;};
typedef struct ArcTemp ArcTemp;
struct ArcTemp{ArcTemp *next;WCHAR path[ARC_TEMP_CAP];};
static ArcTemp *arc_retained;
static LPWSTR arc_dup(LPCWSTR s){if(!s)return NULL;int n=lstrlenW(s)+1;LPWSTR r=CoTaskMemAlloc((UINT_PTR)n*sizeof(WCHAR));if(r)lstrcpynW(r,s,n);return r;}
static LPWSTR arc_join(LPCWSTR a,LPCWSTR b){
    int x=lstrlenW(a),y=lstrlenW(b);BOOL slash=x&&y&&a[x-1]!=L'\\';
    if(x+y+slash>=PATH_CAP)return NULL;LPWSTR p=CoTaskMemAlloc((UINT_PTR)(x+y+slash+1)*sizeof(WCHAR));if(!p)return NULL;
    lstrcpynW(p,a,x+1);if(slash)p[x++]=L'\\';lstrcpynW(p+x,b,y+1);return p;
}
static void arc_free_entries(ArcEntry *e){while(e){ArcEntry *n=e->next;CoTaskMemFree(e->path);CoTaskMemFree(e);e=n;}}
static void arc_free_inputs(ArcInput *e){while(e){ArcInput *n=e->next;CoTaskMemFree(e->path);if(e->relative)CoTaskMemFree(e->relative);CoTaskMemFree(e);e=n;}}
static BOOL arc_push_input(ArcInput ***tail,LPCWSTR p,LPCWSTR rel,BOOL dir,unsigned long long size){
    ArcInput *i=CoTaskMemAlloc(sizeof(*i));if(!i)return 0;*i=(ArcInput){0};i->path=arc_dup(p);i->relative=rel?arc_dup(rel):NULL;i->directory=dir;i->size=size;
    if(!i->path||(rel&&!i->relative)){arc_free_inputs(i);return 0;}**tail=i;*tail=&i->next;return 1;
}
static BOOL arc_guid_name(LPWSTR p,int cap,LPCWSTR suffix){
    GUID id;if(FAILED(CoCreateGuid(&id)))return 0;const unsigned char *b=(const unsigned char*)&id;static const WCHAR hex[]=L"0123456789abcdef";
    int n=lstrlenW(suffix);if(32+n>=cap)return 0;for(int i=0;i<16;i++){p[2*i]=hex[b[i]>>4];p[2*i+1]=hex[b[i]&15];}lstrcpynW(p+32,suffix,cap-32);return 1;
}
static ArcTemp *arc_new_temp(void){
    ArcTemp *t=CoTaskMemAlloc(sizeof(*t));if(!t)return NULL;*t=(ArcTemp){0};
    DWORD n=GetTempPathW(ARC_TEMP_CAP,t->path);if(!n||n>=ARC_TEMP_CAP-48||!archive_absolute_path(t->path))goto fail;
    if(t->path[n-1]!=L'\\')t->path[n++]=L'\\';lstrcpynW(t->path+n,L"Explorer2-",11);n+=10;
    if(!arc_guid_name(t->path+n,ARC_TEMP_CAP-(int)n,L"")||!CreateDirectoryW(t->path,NULL))goto fail;return t;
 fail:CoTaskMemFree(t);return NULL;
}
/* Do not traverse reparse points, even during cleanup. */
static void arc_remove_tree(LPCWSTR path){
    DWORD a=GetFileAttributesW(path);if(a==ARC_INVALID)return;
    if(!(a&ARC_DIR)){if(a&1u)SetFileAttributesW(path,ARC_NORMAL);DeleteFileW(path);return;}
    if(!(a&ARC_REPARSE)){
        LPWSTR pattern=arc_join(path,L"*");if(pattern){FAV_FIND_DATA f={0};HANDLE h=FindFirstFileW(pattern,&f);CoTaskMemFree(pattern);
            if(h!=INVALID_HANDLE_VALUE){do{if(!lstrcmpW(f.name,L".")||!lstrcmpW(f.name,L".."))continue;LPWSTR child=arc_join(path,f.name);if(child){arc_remove_tree(child);CoTaskMemFree(child);}}while(FindNextFileW(h,&f));FindClose(h);}}
    }RemoveDirectoryW(path);
}
static void arc_free_temp(ArcTemp *t){if(t){arc_remove_tree(t->path);CoTaskMemFree(t);}}
static ArcTemp *arc_retain_temp(ArcTemp *t){if(t){t->next=arc_retained;arc_retained=t;}return t;}
static void arc_cleanup_temps(void){while(arc_retained){ArcTemp *t=arc_retained;arc_retained=t->next;arc_free_temp(t);}}
static BOOL arc_engine_candidate(LPWSTR dir,int cap,LPCWSTR exe){
    if(!archive_absolute_path(dir))return 0;int n=lstrlenW(dir),k=lstrlenW(exe);if(n+k+2>cap)return 0;
    if(dir[n-1]!=L'\\')dir[n++]=L'\\';lstrcpynW(dir+n,exe,cap-n);DWORD a=GetFileAttributesW(dir);return a!=ARC_INVALID&&!(a&ARC_DIR);
}
static BOOL arc_find_engine(LPWSTR out,int cap){
    /* Search the installed engine only, never the current directory or PATH. */
    static const LPCWSTR names[]={L"Path64",L"Path",L"Path32"};static const DWORD views[]={0x00010000u,0x00020000u,0};
    for(unsigned root=0;root<2;root++)for(unsigned view=0;view<3;view++)for(unsigned k=0;k<3;k++){
        DWORD bytes=(DWORD)cap*sizeof(WCHAR);out[0]=out[cap-1]=0;
        LONG result=RegGetValueW(root?FAVORITE_HKCU:ARC_HKLM,L"Software\\7-Zip",names[k],0x6u|views[view],NULL,out,&bytes);
        if(!result&&bytes>=sizeof(WCHAR)&&bytes<=(DWORD)cap*sizeof(WCHAR)&&!(bytes%sizeof(WCHAR))&&!out[bytes/sizeof(WCHAR)-1]&&arc_engine_candidate(out,cap,L"7z.exe"))return 1;
    }
    static const LPCWSTR locations[]={L"%ProgramW6432%\\7-Zip",L"%ProgramFiles%\\7-Zip",L"%ProgramFiles(x86)%\\7-Zip"};
    for(unsigned i=0;i<sizeof(locations)/sizeof(*locations);i++){DWORD n=ExpandEnvironmentStringsW(locations[i],out,(DWORD)cap);if(n&&n<=(DWORD)cap&&arc_engine_candidate(out,cap,L"7z.exe"))return 1;}
    out[0]=0;return 0;
}
/* Execute a fixed executable with quoted argv, inherited NUL stdin, a file or
   NUL stdout, no window, no stderr prompts. Exit code zero alone is success. */
static BOOL arc_run_impl(LPCWSTR exe,LPCWSTR cwd,LPCWSTR output,const LPCWSTR *args,int *progress,int phase){
    LPWSTR cmd=CoTaskMemAlloc(PATH_CAP*sizeof(WCHAR));if(!cmd)return 0;int used=0;cmd[0]=0;BOOL ok=arc_append_arg(cmd,PATH_CAP,&used,exe);
    for(int i=0;ok&&args[i];i++)ok=arc_append_arg(cmd,PATH_CAP,&used,args[i]);
    ArcSecurity sa={sizeof(sa),NULL,1};HANDLE nul=INVALID_HANDLE_VALUE,out=INVALID_HANDLE_VALUE,rd=NULL,wr=NULL;
    if(ok){nul=CreateFileW(L"NUL",ARC_READ|ARC_WRITE,3,&sa,ARC_EXISTING,ARC_NORMAL,NULL);ok=nul!=INVALID_HANDLE_VALUE;}
    if(ok&&output){out=CreateFileW(output,ARC_WRITE,ARC_SHARE_READ,&sa,ARC_NEW,ARC_NORMAL,NULL);ok=out!=INVALID_HANDLE_VALUE;}
    if(ok&&progress){arc_report(progress,phase,-1);ok=CreatePipe(&rd,&wr,&sa,0)&&SetHandleInformation(rd,1u,0);}
    if(ok){ArcStartup si={0};ArcProcess pi={0};si.cb=sizeof(si);si.flags=0x100u;si.in=nul;si.out=progress?wr:output?out:nul;si.err=nul;
        ok=CreateProcessW(exe,cmd,NULL,NULL,1,0x08000000u,NULL,cwd,&si,&pi);
        if(wr){CloseHandle(wr);wr=NULL;}
        if(ok){DWORD code=1;CloseHandle(pi.thread);
            if(progress){ArcProgressParser parser={0};unsigned char bytes[1024];DWORD got=0;
                while(ReadFile(rd,bytes,sizeof(bytes),&got,NULL)&&got){for(DWORD i=0;i<got;i++){int pct=arc_progress_byte(&parser,bytes[i]);if(pct>=0)arc_report(progress,phase,pct);}}
                CloseHandle(rd);rd=NULL;
            }
            ok=WaitForSingleObject(pi.process,0xffffffffu)==0&&GetExitCodeProcess(pi.process,&code)&&!code;CloseHandle(pi.process);}}
    if(rd)CloseHandle(rd);if(wr)CloseHandle(wr);
    if(out!=INVALID_HANDLE_VALUE)CloseHandle(out);if(nul!=INVALID_HANDLE_VALUE)CloseHandle(nul);CoTaskMemFree(cmd);return ok;
}
static BOOL arc_run(LPCWSTR exe,LPCWSTR cwd,LPCWSTR output,const LPCWSTR *args){return arc_run_impl(exe,cwd,output,args,NULL,0);}
static BOOL arc_stamp_handle(HANDLE h,ArcStamp *s){return h!=INVALID_HANDLE_VALUE&&GetFileInformationByHandle(h,s)&&!(s->attrs&(ARC_DIR|ARC_REPARSE));}
static HANDLE arc_open_original(LPCWSTR p,ArcStamp *s){
    HANDLE h=CreateFileW(p,ARC_READ,ARC_SHARE_READ|ARC_SHARE_DELETE,NULL,ARC_EXISTING,ARC_NORMAL|ARC_OPEN_REPARSE,NULL);
    if(!arc_stamp_handle(h,s)){if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);return INVALID_HANDLE_VALUE;}return h;
}
static BOOL arc_same_stamp(const ArcStamp *a,const ArcStamp *b){return a->volume==b->volume&&a->indexhi==b->indexhi&&a->indexlo==b->indexlo&&a->sizehi==b->sizehi&&a->sizelo==b->sizelo&&a->write.lo==b->write.lo&&a->write.hi==b->write.hi;}
static BOOL arc_current_stamp(LPCWSTR p,const ArcStamp *expected){ArcStamp s={0};HANDLE h=arc_open_original(p,&s);if(h==INVALID_HANDLE_VALUE)return 0;CloseHandle(h);return arc_same_stamp(&s,expected);}
static LPWSTR arc_read_listing(LPCWSTR path){
    HANDLE h=CreateFileW(path,ARC_READ,ARC_SHARE_READ,NULL,ARC_EXISTING,ARC_NORMAL,NULL);if(h==INVALID_HANDLE_VALUE)return NULL;
    long long len=0;LPWSTR result=NULL;char *raw=NULL;
    if(GetFileSizeEx(h,&len)&&len>=0&&len<=ARC_MAX_LIST){
        if(!len){result=arc_dup(L"");goto done;}raw=CoTaskMemAlloc((UINT_PTR)len);DWORD got=0;
        if(raw&&ReadFile(h,raw,(DWORD)len,&got,NULL)&&got==(DWORD)len){int n=MultiByteToWideChar(65001,8,raw,(int)len,NULL,0);if(n>0){result=CoTaskMemAlloc((UINT_PTR)(n+1)*sizeof(WCHAR));if(result){if(MultiByteToWideChar(65001,8,raw,(int)len,result,n)!=n){CoTaskMemFree(result);result=NULL;}else {result[n]=0;for(int i=0;i<n;i++)if(!result[i]){CoTaskMemFree(result);result=NULL;break;}}}}}
    }
 done:if(raw)CoTaskMemFree(raw);CloseHandle(h);return result;
}
#include "archive_listing.inc"
static BOOL arc_list(LPCWSTR exe,LPCWSTR archive,ArcTemp *tmp,ArcEntry **out,BOOL *encrypted,BOOL *special){
    LPWSTR log=arc_join(tmp->path,L"listing.txt");if(!log)return 0;DeleteFileW(log);
    LPCWSTR args[]={L"l",L"-t7z",L"-slt",L"-ba",L"-sccUTF-8",L"-bd",L"--",archive,NULL};
    BOOL ok=arc_run(exe,tmp->path,log,args);LPWSTR text=ok?arc_read_listing(log):NULL;
    ok=text&&arc_parse_listing(text,out,encrypted,special);if(text)CoTaskMemFree(text);DeleteFileW(log);CoTaskMemFree(log);return ok;
}
static BOOL arc_file_size(LPCWSTR path,unsigned long long size){
    HANDLE h=CreateFileW(path,ARC_READ,ARC_SHARE_READ,NULL,ARC_EXISTING,ARC_NORMAL,NULL);long long n=0;
    BOOL ok=h!=INVALID_HANDLE_VALUE&&GetFileSizeEx(h,&n)&&n>=0&&(unsigned long long)n==size;if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);return ok;
}
/* Make only safe, validated descendants of the newly created staging root. */
static BOOL arc_mkdirs(LPWSTR path,int rootlen,BOOL last){
    int n=lstrlenW(path);if(n>=ARC_TEMP_CAP)return 0;
    for(int i=rootlen+1;i<=n;i++)if(path[i]==L'\\'||(last&&!path[i])){WCHAR saved=path[i];path[i]=0;DWORD a=GetFileAttributesW(path);
        BOOL ok=a==ARC_INVALID?CreateDirectoryW(path,NULL):((a&ARC_DIR)&&!(a&ARC_REPARSE));path[i]=saved;if(!ok)return 0;}
    return 1;
}
static BOOL arc_extract_inputs(LPCWSTR exe,LPCWSTR archive,ArcTemp *tmp,ArcInput *inputs){
    for(ArcInput *i=inputs;i;i=i->next){if(!arc_relative_valid(i->relative)||!arc_relative_valid(i->path))return 0;
        LPWSTR dest=arc_join(tmp->path,i->relative);if(!dest)return 0;BOOL ok=arc_mkdirs(dest,lstrlenW(tmp->path),i->directory);
        if(ok&&!i->directory){int n=lstrlenW(i->path);LPWSTR filter=CoTaskMemAlloc((UINT_PTR)(n+4)*sizeof(WCHAR));if(!filter)ok=0;else{
            lstrcpynW(filter,L"-i!",4);lstrcpynW(filter+3,i->path,n+1);
            LPCWSTR args[]={L"x",L"-t7z",L"-so",L"-spd",L"-bd",L"-bsp0",L"-y",filter,L"--",archive,NULL};
            ok=arc_run(exe,tmp->path,dest,args)&&arc_file_size(dest,i->size);CoTaskMemFree(filter);}}
        CoTaskMemFree(dest);if(!ok)return 0;
    }return 1;
}
/* Copy input directories without following junctions or symlinks. No source
   file is removed or renamed. Limit recursion for legacy Windows paths. */
static BOOL arc_nested_under(LPCWSTR path,LPCWSTR parent){int n=lstrlenW(parent);if(lstrlenW(path)<=n||path[n]!=L'\\')return 0;LPWSTR p=arc_dup(path);if(!p)return 1;p[n]=0;BOOL same=!lstrcmpiW(p,parent);CoTaskMemFree(p);return same;}
static BOOL arc_copy_input(LPCWSTR source,LPCWSTR dest,unsigned depth,int *progress){
    DWORD a=GetFileAttributesW(source);if(a==ARC_INVALID||(a&ARC_REPARSE)||depth>64||lstrlenW(dest)>=ARC_TEMP_CAP)return 0;
    if(!(a&ARC_DIR))return arc_copy_file(source,dest,1,progress,ARC_STAGE_STAGE_FILES);
    if(!CreateDirectoryW(dest,NULL))return 0;LPWSTR pattern=arc_join(source,L"*");if(!pattern)return 0;
    FAV_FIND_DATA f={0};HANDLE h=FindFirstFileW(pattern,&f);CoTaskMemFree(pattern);if(h==INVALID_HANDLE_VALUE)return GetLastError()==2;
    BOOL ok=1;do{if(!lstrcmpW(f.name,L".")||!lstrcmpW(f.name,L".."))continue;if(!arc_component_valid(f.name,lstrlenW(f.name))){ok=0;break;}
        LPWSTR p=arc_join(source,f.name),q=arc_join(dest,f.name);ok=p&&q&&arc_copy_input(p,q,depth+1,progress);if(p)CoTaskMemFree(p);if(q)CoTaskMemFree(q);if(!ok)break;
    }while(FindNextFileW(h,&f));if(ok&&GetLastError()!=18u)ok=0;FindClose(h);return ok;
}
static BOOL arc_write_utf8_line(HANDLE h,LPCWSTR p){
    int n=lstrlenW(p),bytes=WideCharToMultiByte(65001,0,p,n,NULL,0,NULL,NULL);if(bytes<=0)return 0;
    char *buf=CoTaskMemAlloc((UINT_PTR)bytes+2);if(!buf)return 0;BOOL ok=WideCharToMultiByte(65001,0,p,n,buf,bytes,NULL,NULL)==bytes;
    DWORD wrote=0;buf[bytes]='\r';buf[bytes+1]='\n';ok=ok&&WriteFile(h,buf,(DWORD)(bytes+2),&wrote,NULL)&&wrote==(DWORD)(bytes+2);CoTaskMemFree(buf);return ok;
}
/* The copy lives beside the original, so the final rename is same-volume.
   Validate the original identity and the new archive before any replacement. */
static LPWSTR arc_sibling_copy(LPCWSTR path){
    LPCWSTR name=arc_basename(path);int n=(int)(name-path);if(n<=0||n+50>=PATH_CAP)return NULL;
    LPWSTR p=CoTaskMemAlloc((UINT_PTR)(n+50)*sizeof(WCHAR));if(!p)return NULL;for(int i=0;i<n;i++)p[i]=path[i];p[n]=0;
    lstrcpynW(p+n,L".Explorer2-",12);if(!arc_guid_name(p+n+11,39,L".7z")){CoTaskMemFree(p);return NULL;}return p;
}
static BOOL arc_update(LPCWSTR exe,LPCWSTR archive,const ArcStamp *stamp,ArcTemp *tmp,ArcInput *inputs,ArcEntry **result,ArcStamp *new_stamp,BOOL *encrypted,BOOL *special,int *progress){
    ArcStamp actual={0};HANDLE original=arc_open_original(archive,&actual);if(original==INVALID_HANDLE_VALUE)return 0;
    LPWSTR copy=NULL,root=NULL,list=NULL,filter=NULL;BOOL ok=0,created_copy=0;
    if(!arc_same_stamp(&actual,stamp)||actual.attrs&1u)goto done;
    copy=arc_sibling_copy(archive);root=arc_join(tmp->path,L"payload");list=arc_join(tmp->path,L"input.txt");
    if(!copy||!root||!list||!CreateDirectoryW(root,NULL))goto done;
    HANDLE h=CreateFileW(list,ARC_WRITE,0,NULL,ARC_NEW,ARC_NORMAL,NULL);if(h==INVALID_HANDLE_VALUE)goto done;
    arc_report(progress,ARC_STAGE_STAGE_FILES,-1);ok=1;for(ArcInput *i=inputs;ok&&i;i=i->next){
        LPWSTR dest=arc_join(root,i->relative);ok=dest&&!arc_nested_under(dest,i->path)&&arc_relative_valid(i->relative)&&arc_mkdirs(dest,lstrlenW(root),0)&&arc_copy_input(i->path,dest,0,progress)&&arc_write_utf8_line(h,i->relative);if(dest)CoTaskMemFree(dest);
    }CloseHandle(h);if(!ok)goto done;ok=0;
    HANDLE reservation=CreateFileW(copy,ARC_WRITE,0,NULL,ARC_NEW,ARC_NORMAL,NULL);if(reservation==INVALID_HANDLE_VALUE)goto done;CloseHandle(reservation);created_copy=1;
    if(!arc_copy_file(archive,copy,0,progress,ARC_STAGE_COPY))goto done;
    int n=lstrlenW(list);filter=CoTaskMemAlloc((UINT_PTR)(n+4)*sizeof(WCHAR));if(!filter)goto done;lstrcpynW(filter,L"-i@",4);lstrcpynW(filter+3,list,n+1);
    LPCWSTR add[]={L"a",L"-t7z",L"-spd",L"-up1q1r2x1y1z1w1",L"-scsUTF-8",L"-sccUTF-8",L"-bso0",L"-bse0",L"-bsp1",L"-y",filter,L"--",copy,NULL};
    LPCWSTR test[]={L"t",L"-t7z",L"-bso0",L"-bse0",L"-bsp1",L"-y",L"--",copy,NULL};
    if(!arc_run_impl(exe,root,NULL,add,progress,ARC_STAGE_COMPRESS)||!arc_run_impl(exe,root,NULL,test,progress,ARC_STAGE_VERIFY))goto done;
    arc_report(progress,ARC_STAGE_COMMIT,-1);
    if(!arc_list(exe,copy,tmp,result,encrypted,special)||*encrypted||*special)goto done;
    for(ArcInput *i=inputs;i;i=i->next)if(!arc_find_entry(*result,i->relative))goto done;
    ArcStamp updated={0};HANDLE check=arc_open_original(copy,&updated);if(check==INVALID_HANDLE_VALUE)goto done;CloseHandle(check);
    if(!arc_current_stamp(archive,stamp))goto done;
    /* Legacy Windows may refuse replacement while the original is open. */
    CloseHandle(original);original=INVALID_HANDLE_VALUE;if(!arc_current_stamp(archive,stamp))goto done;
    if(!MoveFileExW(copy,archive,0x1u|0x8u))goto done;created_copy=0;*new_stamp=updated;ok=1;
 done:arc_report(progress,ARC_STAGE_CLEANUP,-1);if(original!=INVALID_HANDLE_VALUE)CloseHandle(original);if(created_copy)DeleteFileW(copy);if(copy)CoTaskMemFree(copy);if(root)CoTaskMemFree(root);if(list)CoTaskMemFree(list);if(filter)CoTaskMemFree(filter);
    if(!ok){arc_free_entries(*result);*result=NULL;}return ok;
}

#include "archive_edit_engine.inc"
