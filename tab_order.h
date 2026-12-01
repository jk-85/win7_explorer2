#ifndef EXPLORER2_TAB_ORDER_H
#define EXPLORER2_TAB_ORDER_H
/* Only logical tabs move. Stable pane/COM slots and the trailing Neu action stay put. */
static int move_tab_order(int *order,int count,int from,int to){
    if(from<0||to<0||from>=count||to>=count||from==to)return 0;
    int root=order[from];
    if(from<to)for(int i=from;i<to;i++)order[i]=order[i+1];
    else for(int i=from;i>to;i--)order[i]=order[i-1];
    order[to]=root;return 1;
}
/* The action tab is not part of the order. The gap before/after a real tab
   is mapped to a final real-tab position after removing the dragged tab. */
static int tab_drop_position(int count,int from,int gap){
    if(count<=0||from<0||from>=count)return -1;
    if(gap<0)gap=0;if(gap>count)gap=count;
    return gap>from?gap-1:gap;
}
#endif
