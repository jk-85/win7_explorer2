#ifndef EXPLORER2_FAVORITE_REMOVE_POLICY_H
#define EXPLORER2_FAVORITE_REMOVE_POLICY_H
/* Preserve the source identity from the Links directory enumeration. Never
   resolve the shortcut target to decide what may be removed. */
#define FAVORITE_SYNTHETIC 0
#define FAVORITE_SHORTCUT 1
#define FAVORITE_HIDE_ONLY 2
#define FAVORITE_ATTR_DIRECTORY 0x10u
#define FAVORITE_ATTR_REPARSE 0x400u
#define FAVORITE_BAD_ATTRIBUTES 0xffffffffu
typedef struct FavoriteSource {WCHAR filename[260];int kind,priority;} FavoriteSource;
static int favorite_default_bit(int priority){return priority>=0&&priority<=1?1:priority==2?2:0;}
static BOOL favorite_safe_filename(LPCWSTR name){
    int n=lstrlenW(name);if(n<1||n>=260||name[n-1]==L'.'||name[n-1]==L' ')return 0;
    for(int i=0;i<n;i++)if(name[i]<32||name[i]==L'\\'||name[i]==L'/'||name[i]==L':'||name[i]==L'*'||name[i]==L'?'||name[i]==L'"'||name[i]==L'<'||name[i]==L'>'||name[i]==L'|')return 0;
    return 1;
}
static BOOL favorite_is_shortcut_name(LPCWSTR name){
    int n=lstrlenW(name);return favorite_safe_filename(name)&&n>4&&!lstrcmpiW(name+n-4,L".lnk");
}
static int favorite_source_kind(LPCWSTR name,DWORD attrs){
    return attrs!=FAVORITE_BAD_ATTRIBUTES&&!(attrs&(FAVORITE_ATTR_DIRECTORY|FAVORITE_ATTR_REPARSE))&&favorite_is_shortcut_name(name)?FAVORITE_SHORTCUT:FAVORITE_HIDE_ONLY;
}
static BOOL favorite_can_delete(const FavoriteSource *source,DWORD attrs){
    return source->kind==FAVORITE_SHORTCUT&&favorite_source_kind(source->filename,attrs)==FAVORITE_SHORTCUT;
}
static BOOL favorite_can_hide(const FavoriteSource *source){
    return source->kind==FAVORITE_SYNTHETIC?favorite_default_bit(source->priority)!=0:
        source->kind==FAVORITE_HIDE_ONLY&&favorite_safe_filename(source->filename);
}
static BOOL favorite_build_source_path(LPWSTR out,int cap,LPCWSTR directory,LPCWSTR filename){
    if(!directory||!favorite_safe_filename(filename))return 0;
    int n=lstrlenW(directory),m=lstrlenW(filename);
    if(n<1||n>=cap||m>=cap-n-1)return 0;
    lstrcpynW(out,directory,cap);
    if(out[n-1]!=L'\\')out[n++]=L'\\';
    lstrcpynW(out+n,filename,cap-n);return 1;
}
#endif
