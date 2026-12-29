/* Exercise the exact production queue without a Windows runtime. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define DLL
#define WINAPI
typedef uintptr_t UINT_PTR;
typedef uint32_t DWORD;
typedef int BOOL,HRESULT;
typedef void *HANDLE;
#define E_FAIL (-1)
#define FAILED(h) ((h)<0)
static int closing,mutating,navigation_depth,menu_loop,menu_preparing,menu_command_running;
static int init_fail,thread_fail,waits,closed,cancels,initialized,uninitialized;
static HRESULT OleInitialize(void *p){assert(!p);initialized++;return init_fail?-1:0;}
static void OleUninitialize(void){uninitialized++;}
static int archive_ole_drag;
static HANDLE tree_edit_item;
#include "async_jobs.inc"
typedef struct {DWORD (*run)(void*);void *arg;int done;} MockThread;
void *CoTaskMemAlloc(UINT_PTR n){return malloc(n);}
HANDLE CreateThread(void *a,UINT_PTR b,DWORD (*run)(void*),void *arg,DWORD f,DWORD *id){
    assert(!a&&!b&&!f&&!id);if(thread_fail)return NULL;
    MockThread *t=malloc(sizeof(*t));assert(t);*t=(MockThread){run,arg,0};return t;
}
DWORD WaitForSingleObject(HANDLE h,DWORD timeout){assert(timeout==0);waits++;return ((MockThread*)h)->done?0:258;}
BOOL CloseHandle(HANDLE h){closed++;free(h);return 1;}
BOOL CancelSynchronousIo(HANDLE h){assert(h);cancels++;return 1;}
BOOL SetThreadErrorMode(DWORD mode,DWORD *old){if(old){assert(mode==0x8001u);*old=0;}else assert(!mode);return 1;}
typedef struct {AsyncJob job;int works,finishes,disposes,append;HRESULT result;} Job;
static Job follow;
static void work(AsyncJob *j){((Job*)j)->works++;j->result=42;}
static void dispose(AsyncJob *j){((Job*)j)->disposes++;}
static void finish(AsyncJob *j){Job *q=(Job*)j;q->finishes++;q->result=j->result;if(q->append){async_submit(&follow.job);async_poll();}}
static void init(Job *j,unsigned lane){memset(j,0,sizeof(*j));j->job.lane=lane;j->job.work=work;j->job.finish=finish;j->job.dispose=dispose;}
static void complete(Job *j){MockThread *t=j->job.thread;assert(t&&!t->done);t->run(t->arg);t->done=1;}
int main(void){
    Job j[ASYNC_LANES][12];for(unsigned l=0;l<ASYNC_LANES;l++)for(int i=0;i<12;i++){init(&j[l][i],l);async_submit(&j[l][i].job);}
    mutating=1;async_poll();assert(!async_running[0]);mutating=0;async_poll();
    for(unsigned l=0;l<ASYNC_LANES;l++){assert(async_running[l]==async_limits[l]);for(unsigned i=0;i<12;i++)assert(!!j[l][i].job.thread==(i<async_limits[l]));}
    assert(async_running[ASYNC_METADATA]==2);
    async_cancel(&j[0][0].job);async_cancel(&j[0][0].job);assert(cancels==1);async_cancel(&j[0][11].job);
    async_poll();assert(!j[0][0].disposes&&j[0][11].disposes==1&&!j[0][11].finishes);
    complete(&j[0][0]);complete(&j[1][0]);complete(&j[2][0]);
    tree_edit_item=&j[1][0];async_poll();
    assert(!j[1][0].finishes&&!j[1][0].disposes&&j[2][0].finishes==1);
    tree_edit_item=NULL;async_poll();
    assert(j[0][0].disposes==1&&!j[0][0].finishes&&j[0][0].works==1);
    assert(j[1][0].result==42&&j[1][0].finishes==1&&j[2][0].finishes==1);
    assert(j[0][8].job.thread&&j[1][4].job.thread&&j[2][4].job.thread);
    while(async_head){for(AsyncJob *a=async_head;a;a=a->next)if(a->thread)complete((Job*)a);async_poll();}
    assert(!async_tail);for(unsigned l=0;l<ASYNC_LANES;l++){assert(!async_running[l]);for(int i=0;i<12;i++)assert(j[l][i].disposes==1);}
    Job err;init(&err,ASYNC_NAV);thread_fail=1;async_submit(&err.job);async_poll();assert(err.finishes==1&&err.result==E_FAIL&&err.disposes==1&&!err.works);thread_fail=0;
    init(&err,ASYNC_TREE);init_fail=1;async_submit(&err.job);async_poll();complete(&err);async_poll();assert(err.result==E_FAIL&&!err.works&&err.disposes==1);init_fail=0;
    init(&follow,ASYNC_ICON);init(&err,ASYNC_NAV);err.append=1;async_submit(&err.job);async_poll();complete(&err);async_poll();assert(follow.job.thread&&!async_polling);complete(&follow);async_poll();assert(follow.finishes==1&&follow.disposes==1&&!async_head);
    Job live,done,queued;init(&live,ASYNC_NAV);init(&done,ASYNC_NAV);init(&queued,ASYNC_NAV);async_submit(&live.job);async_submit(&done.job);async_poll();complete(&done);async_submit(&queued.job);closing=1;async_shutdown();assert(!live.disposes&&done.disposes==1&&queued.disposes==1&&!done.finishes&&!queued.finishes&&!async_head&&!async_tail);
    assert(waits>0&&closed>0&&initialized==uninitialized+1);
    puts("Async worker tests: independent lane limits, zero-timeout polling, running/queued cancellation, canceled late-result suppression, initialization/start errors, reentrant finish callback, nonwaiting shutdown passed.");return 0;
}
