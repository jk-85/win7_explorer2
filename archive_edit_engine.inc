#include "archive_edit_policy.h"
/* Same-volume transaction: the original is never passed to a mutating 7-Zip
   command. Validate the clone's exact post-operation manifest and integrity. */
static BOOL arc_edit_archive(LPCWSTR exe,LPCWSTR archive,const ArcStamp *stamp,ArcTemp *tmp,int op,ArcInput *inputs,LPCWSTR target,ArcEntry **result,ArcStamp *new_stamp,BOOL *encrypted,BOOL *special,int *progress){
    ArcStamp actual={0};HANDLE original=arc_open_original(archive,&actual);if(original==INVALID_HANDLE_VALUE)return 0;
    LPWSTR copy=NULL,root=NULL,list=NULL,filter=NULL,folder=NULL;ArcEntry *before=NULL,*expected=NULL;BOOL ok=0,created_copy=0,enc=0,sp=0;
    if(!arc_same_stamp(&actual,stamp)||(actual.attrs&1u))goto done;
    copy=arc_sibling_copy(archive);root=arc_join(tmp->path,L"payload");list=arc_join(tmp->path,L"edit.txt");
    if(!copy||!root||!list||!CreateDirectoryW(root,NULL))goto done;
    HANDLE reservation=CreateFileW(copy,ARC_WRITE,0,NULL,ARC_NEW,ARC_NORMAL,NULL);if(reservation==INVALID_HANDLE_VALUE)goto done;CloseHandle(reservation);created_copy=1;
    if(!arc_copy_file(archive,copy,0,progress,ARC_STAGE_COPY)||!arc_list(exe,copy,tmp,&before,&enc,&sp)||enc||sp||!arc_expected_edit(op,before,inputs,target,&expected))goto done;
    if(op==ARC_OP_RENAME){
        LPCWSTR args[]={L"rn",L"-t7z",L"-spd",L"-bso0",L"-bse0",L"-bsp1",L"-y",L"--",copy,inputs->path,target,NULL};
        if(!arc_run_impl(exe,root,NULL,args,progress,ARC_STAGE_COMPRESS))goto done;
    }else{
        HANDLE h=CreateFileW(list,ARC_WRITE,0,NULL,ARC_NEW,ARC_NORMAL,NULL);if(h==INVALID_HANDLE_VALUE)goto done;
        BOOL listed=1;
        if(op==ARC_OP_MKDIR){folder=arc_join(root,target);listed=folder&&arc_mkdirs(folder,lstrlenW(root),1)&&arc_write_utf8_line(h,target);}
        else for(ArcEntry *e=before;listed&&e;e=e->next)if(!e->synthetic&&arc_selected_path(inputs,e->path))listed=arc_write_utf8_line(h,e->path);
        CloseHandle(h);if(!listed)goto done;
        int n=lstrlenW(list);filter=CoTaskMemAlloc((UINT_PTR)(n+4)*sizeof(WCHAR));if(!filter)goto done;lstrcpynW(filter,L"-i@",4);lstrcpynW(filter+3,list,n+1);
        LPCWSTR args[]={op==ARC_OP_MKDIR?L"a":L"d",L"-t7z",L"-spd",L"-r-",L"-scsUTF-8",L"-bso0",L"-bse0",L"-bsp1",L"-y",filter,L"--",copy,NULL};
        if(!arc_run_impl(exe,root,NULL,args,progress,ARC_STAGE_COMPRESS))goto done;
    }
    LPCWSTR test[]={L"t",L"-t7z",L"-bso0",L"-bse0",L"-bsp1",L"-y",L"--",copy,NULL};
    if(!arc_run_impl(exe,root,NULL,test,progress,ARC_STAGE_VERIFY))goto done;
    arc_report(progress,ARC_STAGE_COMMIT,-1);
    if(!arc_list(exe,copy,tmp,result,encrypted,special)||*encrypted||*special||!arc_manifest_matches(expected,*result))goto done;
    ArcStamp updated={0};HANDLE check=arc_open_original(copy,&updated);if(check==INVALID_HANDLE_VALUE)goto done;CloseHandle(check);
    if(!arc_current_stamp(archive,stamp))goto done;
    CloseHandle(original);original=INVALID_HANDLE_VALUE;if(!arc_current_stamp(archive,stamp))goto done;
    if(!MoveFileExW(copy,archive,0x1u|0x8u))goto done;created_copy=0;*new_stamp=updated;ok=1;
 done:arc_report(progress,ARC_STAGE_CLEANUP,-1);if(original!=INVALID_HANDLE_VALUE)CloseHandle(original);if(created_copy)DeleteFileW(copy);
    arc_free_entries(before);arc_free_entries(expected);if(copy)CoTaskMemFree(copy);if(root)CoTaskMemFree(root);if(list)CoTaskMemFree(list);if(filter)CoTaskMemFree(filter);if(folder)CoTaskMemFree(folder);
    if(!ok){arc_free_entries(*result);*result=NULL;}return ok;
}
/* CryptoAPI's SHA-256 provider is available on Windows 7. Hash the extracted
   byte stream, not the compressed data, file name, or archive itself. */
DLL BOOL WINAPI CryptAcquireContextW(UINT_PTR*,LPCWSTR,LPCWSTR,DWORD,DWORD);
DLL BOOL WINAPI CryptCreateHash(UINT_PTR,DWORD,UINT_PTR,DWORD,UINT_PTR*);
DLL BOOL WINAPI CryptHashData(UINT_PTR,const unsigned char*,DWORD,DWORD);
DLL BOOL WINAPI CryptGetHashParam(UINT_PTR,DWORD,unsigned char*,DWORD*,DWORD);
DLL BOOL WINAPI CryptDestroyHash(UINT_PTR);
DLL BOOL WINAPI CryptReleaseContext(UINT_PTR,DWORD);
static BOOL arc_hash_file(LPCWSTR path,WCHAR digest[65],int *progress){
    UINT_PTR provider=0,hash=0;HANDLE f=INVALID_HANDLE_VALUE;unsigned char *buf=NULL,bytes[32];DWORD got=0,n=sizeof(bytes);long long size=0,read=0;BOOL ok=0;
    if(!CryptAcquireContextW(&provider,NULL,NULL,24u,0xf0000000u)||!CryptCreateHash(provider,0x800cu,0,0,&hash))goto done;
    f=CreateFileW(path,ARC_READ,ARC_SHARE_READ,NULL,ARC_EXISTING,ARC_NORMAL,NULL);if(f==INVALID_HANDLE_VALUE||!GetFileSizeEx(f,&size)||size<0)goto done;
    buf=CoTaskMemAlloc(65536);if(!buf)goto done;arc_report(progress,ARC_STAGE_VERIFY,0);
    for(;;){if(!ReadFile(f,buf,65536,&got,NULL))goto done;if(!got)break;if(!CryptHashData(hash,buf,got,0))goto done;read+=got;arc_report(progress,ARC_STAGE_VERIFY,arc_copy_percent(size,read));}
    if(read!=size||!CryptGetHashParam(hash,2u,bytes,&n,0)||n!=32)goto done;arc_sha_hex(bytes,digest);arc_report(progress,ARC_STAGE_VERIFY,100);ok=1;
 done:if(buf)CoTaskMemFree(buf);if(f!=INVALID_HANDLE_VALUE)CloseHandle(f);if(hash)CryptDestroyHash(hash);if(provider)CryptReleaseContext(provider,0);return ok;
}
