#ifndef EXPLORER2_PORTABLE_TREE_POLICY_H
#define EXPLORER2_PORTABLE_TREE_POLICY_H
/* SHCONTF/SFGAO constants from the Windows 7 SDK. Ordinary folders retain
   navigation enumeration; Computer and device storage use browse enumeration. */
#define PORTABLE_BROWSABLE 0x08000000u
#define PORTABLE_FILESYSTEM 0x40000000u
#define PORTABLE_STREAM 0x00400000u
#define PORTABLE_STORAGE_ANCESTOR 0x00800000u
static unsigned tree_enum_flags(int computer,int portable){return computer||portable?0x60u:0x1020u;}
static int tree_container_candidate(int broad,int failed,unsigned attrs){
    if(failed)return !broad;
    if(attrs&0x20000000u)return 1;
    if(!broad||(attrs&(PORTABLE_FILESYSTEM|PORTABLE_STREAM)))return 0;
    return (attrs&(PORTABLE_BROWSABLE|PORTABLE_STORAGE_ANCESTOR|0x80000000u))!=0;
}
static int tree_try_bind_candidate(int broad,int failed,unsigned attrs){
    return broad&&(failed||!(attrs&(PORTABLE_FILESYSTEM|PORTABLE_STREAM|0x20000000u)));
}
static int tree_portable_child(int broad,int failed,unsigned attrs){return broad&&(failed||!(attrs&PORTABLE_FILESYSTEM));}
static int tree_child_expandable(int computer,int portable,int failed,unsigned attrs){
    return computer||portable||failed||(attrs&0x80000000u)!=0;
}
#endif
