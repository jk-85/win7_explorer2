/* Cache only absolute PIDL copies, not Shell objects. This lets back/forward
   be checked before invoking the native travel log, without doing I/O in the
   UI thread to discover the destination. */
struct TravelTarget {TravelTarget *next;PIDL pidl;};
static void free_travel_targets(TravelTarget **head){
    while(*head){TravelTarget *p=*head;*head=p->next;CoTaskMemFree(p->pidl);CoTaskMemFree(p);}
}
static void push_travel_target(TravelTarget **head,PIDL pidl){
    if(!pidl)return;TravelTarget *n=CoTaskMemAlloc(sizeof(*n));if(!n)return;
    n->pidl=ILClone(pidl);if(!n->pidl){CoTaskMemFree(n);return;}n->next=*head;*head=n;
}
static void pop_travel_target(TravelTarget **head){
    if(*head){TravelTarget *p=*head;*head=p->next;CoTaskMemFree(p->pidl);CoTaskMemFree(p);}
}
static void remember_travel_target(Pane *t,PIDL next,BOOL same){
    if(!t->location)return;
    if(t->history.pending==NAV_TRAVEL_BACK){
        if(t->back_targets&&ILIsEqual(t->back_targets->pidl,next))pop_travel_target(&t->back_targets);
        else free_travel_targets(&t->back_targets);
        push_travel_target(&t->forward_targets,t->location);
    }else if(t->history.pending==NAV_TRAVEL_FORWARD){
        if(t->forward_targets&&ILIsEqual(t->forward_targets->pidl,next))pop_travel_target(&t->forward_targets);
        else free_travel_targets(&t->forward_targets);
        push_travel_target(&t->back_targets,t->location);
    }else if(!same){push_travel_target(&t->back_targets,t->location);free_travel_targets(&t->forward_targets);}
}
