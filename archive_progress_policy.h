#ifndef EXPLORER2_ARCHIVE_PROGRESS_POLICY_H
#define EXPLORER2_ARCHIVE_PROGRESS_POLICY_H
/* One atomic integer communicates phase and percentage, without sharing UI
   handles, worker memory buffers or the lifetime of a posted pointer. */
enum {ARC_STAGE_QUEUED,ARC_STAGE_PREPARE,ARC_STAGE_STAGE_FILES,ARC_STAGE_COPY,ARC_STAGE_COMPRESS,ARC_STAGE_VERIFY,ARC_STAGE_COMMIT,ARC_STAGE_CLEANUP};
static int arc_progress_code(int phase,int pct){return phase*102+(pct>=0&&pct<=100?pct+1:0);}
static int arc_progress_phase(int code){return code/102;}
static int arc_progress_percent(int code){return code%102-1;}
/* 7-Zip's -bsp1 stream updates a terminal line using carriage returns and
   backspaces. Read only a leading 0..100% token, not numbers in filenames. */
typedef struct {int n,digits;BOOL ignore;} ArcProgressParser;
static int arc_progress_byte(ArcProgressParser *p,unsigned char c){
    if(c=='\r'||c=='\n'||c=='\b'){*p=(ArcProgressParser){0};return -1;}
    if(p->ignore)return -1;
    if((c==' '||c=='\t')&&!p->digits)return -1;
    if(c>='0'&&c<='9'&&p->digits<3){p->digits++;p->n=p->n*10+c-'0';return -1;}
    p->ignore=1;return c=='%'&&p->digits&&p->n<=100?p->n:-1;
}
static int arc_copy_percent(long long total,long long copied){
    if(total<=0||copied<0)return -1;if(copied>=total)return 100;/* Search the exact integer threshold ceil(total*p/100), without
       multiplying a potentially enormous byte count by 100. */
    int lo=0,hi=100;while(lo+1<hi){int m=(lo+hi)/2;long long threshold=(total/100)*m+((total%100)*m+99)/100;if(copied>=threshold)lo=m;else hi=m;}return lo;
}
#endif
