#ifndef EXPLORER2_NAVIGATION_HISTORY_H
#define EXPLORER2_NAVIGATION_HISTORY_H
/* Reflect successful native ExplorerBrowser navigations. The Shell still
   performs travel-log navigation using its original SBSP flags. */
enum {NAV_TRAVEL_NORMAL,NAV_TRAVEL_BACK,NAV_TRAVEL_FORWARD};
typedef struct {unsigned back,forward,pending;} NavigationHistory;
static void nav_history_reset(NavigationHistory *h){h->back=h->forward=h->pending=0;}
static void nav_history_begin(NavigationHistory *h,unsigned direction){h->pending=direction;}
static void nav_history_failed(NavigationHistory *h){h->pending=NAV_TRAVEL_NORMAL;}
static void nav_history_complete(NavigationHistory *h,int had_previous,int same_item){
    if(h->pending==NAV_TRAVEL_BACK){if(h->back)h->back--;if(h->forward!=~0u)h->forward++;}
    else if(h->pending==NAV_TRAVEL_FORWARD){if(h->forward)h->forward--;if(h->back!=~0u)h->back++;}
    else if(had_previous&&!same_item){if(h->back!=~0u)h->back++;h->forward=0;}
    h->pending=NAV_TRAVEL_NORMAL;
}
#endif
