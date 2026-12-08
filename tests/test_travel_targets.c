#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "navigation_history.h"
typedef int BOOL;typedef int *PIDL;typedef struct TravelTarget TravelTarget;
typedef struct {PIDL location;NavigationHistory history;TravelTarget *back_targets,*forward_targets;} Pane;
static int allocs;
static void *CoTaskMemAlloc(size_t n){void *p=malloc(n);assert(p);allocs++;return p;}
static void CoTaskMemFree(void *p){if(p){allocs--;free(p);}}
static PIDL ILClone(PIDL a){PIDL p=CoTaskMemAlloc(sizeof(int));*p=*a;return p;}
static BOOL ILIsEqual(PIDL a,PIDL b){return *a==*b;}
#include "travel_targets.inc"
static void move(Pane *t,int *dest,unsigned direction){
    nav_history_begin(&t->history,direction);int same=t->location&&ILIsEqual(t->location,dest);
    remember_travel_target(t,dest,same);nav_history_complete(&t->history,t->location!=NULL,same);t->location=dest;
}
static void check(TravelTarget *t,unsigned count,int first){unsigned n=0;if(t)assert(*t->pidl==first);for(;t;t=t->next)n++;assert(n==count);}
int main(void){
    int a=1,b=2,c=3,d=4;Pane t={0};nav_history_reset(&t.history);
    move(&t,&a,0);move(&t,&b,0);move(&t,&c,0);check(t.back_targets,2,2);check(t.forward_targets,0,0);
    move(&t,&b,NAV_TRAVEL_BACK);check(t.back_targets,1,1);check(t.forward_targets,1,3);
    move(&t,&a,NAV_TRAVEL_BACK);check(t.back_targets,0,0);check(t.forward_targets,2,2);
    move(&t,&b,NAV_TRAVEL_FORWARD);check(t.back_targets,1,1);check(t.forward_targets,1,3);
    move(&t,&b,0);check(t.back_targets,1,1);check(t.forward_targets,1,3);
    move(&t,&d,0);check(t.back_targets,2,2);check(t.forward_targets,0,0);
    nav_history_begin(&t.history,NAV_TRAVEL_BACK);nav_history_failed(&t.history);check(t.back_targets,2,2);
    assert(t.history.back==2&&t.history.forward==0);
    move(&t,&a,NAV_TRAVEL_BACK);check(t.back_targets,0,0);check(t.forward_targets,1,4); /* native travel log diverged */
    free_travel_targets(&t.back_targets);free_travel_targets(&t.forward_targets);assert(!allocs);
    puts("Travel target tests: back/forward target order, branching, same destination, failed navigation, cache divergence, PIDL lifetime passed.");return 0;
}
