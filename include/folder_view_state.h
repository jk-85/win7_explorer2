#ifndef EXPLORER2_FOLDER_VIEW_STATE_H
#define EXPLORER2_FOLDER_VIEW_STATE_H
/* Native SORTCOLUMN ABI; use property keys, not localized column captions. */
typedef struct {PropertyKey key;int direction;} SortColumn;
#define FOLDER_STATE_VERSION 1u
#define FOLDER_SORT_LIMIT 32
/* Fixed-size versioned REG_BINARY. Zero mode/sort count means unavailable. */
typedef struct {DWORD version;UINT mode;int size,sort_count;SortColumn sort[FOLDER_SORT_LIMIT];} FolderState;
_Static_assert(sizeof(SortColumn)==24 && sizeof(FolderState)==784,"folder state ABI");
static BOOL folder_mode_valid(UINT mode,int size){return mode>=1&&mode<=8&&size>=-1&&size<=4096;}
static BOOL folder_sort_valid(const FolderState *s){
    if(s->sort_count<1||s->sort_count>FOLDER_SORT_LIMIT)return 0;
    for(int i=0;i<s->sort_count;i++)if(s->sort[i].direction!=1&&s->sort[i].direction!=-1)return 0;
    return 1;
}
static BOOL folder_state_valid(const FolderState *s){
    return s->version==FOLDER_STATE_VERSION&&folder_mode_valid(s->mode,s->size)&&(s->sort_count==0||folder_sort_valid(s));
}
static BOOL folder_sort_equal(const FolderState *a,const FolderState *b){
    if(a->sort_count!=b->sort_count)return 0;
    for(int i=0;i<a->sort_count;i++){
        const unsigned char *x=(const unsigned char*)&a->sort[i],*y=(const unsigned char*)&b->sort[i];
        for(unsigned j=0;j<sizeof(SortColumn);j++)if(x[j]!=y[j])return 0;
    }
    return 1;
}
static void folder_copy_sort(FolderState *to,const FolderState *from){
    to->sort_count=from->sort_count;
    for(int i=0;i<FOLDER_SORT_LIMIT;i++)to->sort[i]=i<from->sort_count?from->sort[i]:(SortColumn){0};
}
/* Merge only changes relative to the pane's last observation. Hidden tabs
   displaying the same folder must not overwrite more recent preferences. */
static BOOL folder_state_merge(FolderState *stored,FolderState *baseline,const FolderState *now){
    BOOL changed=0;
    if(folder_mode_valid(now->mode,now->size)){
        if(folder_mode_valid(baseline->mode,baseline->size)&&(now->mode!=baseline->mode||now->size!=baseline->size)){
            stored->mode=now->mode;stored->size=now->size;changed=1;
        }
        baseline->mode=now->mode;baseline->size=now->size;
    }
    if(folder_sort_valid(now)){
        if(folder_sort_valid(baseline)&&!folder_sort_equal(baseline,now)){folder_copy_sort(stored,now);changed=1;}
        folder_copy_sort(baseline,now);
    }
    return changed;
}
#endif
