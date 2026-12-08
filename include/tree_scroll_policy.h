#ifndef EXPLORER2_TREE_SCROLL_POLICY_H
#define EXPLORER2_TREE_SCROLL_POLICY_H
/* Mirror Win32 SCROLLINFO's inclusive range and page size. */
static int tree_scroll_last(int min,int max,unsigned page){
    long long last=(long long)max-(page?(long long)page-1:0);
    return last<min?min:(int)last;
}
static int tree_scroll_clamp(int pos,int min,int max,unsigned page){
    int last=tree_scroll_last(min,max,page);
    return pos<min?min:pos>last?last:pos;
}
static int tree_scroll_height(int height,int metric){
    if(height<=1)return 0;
    if(metric<1)metric=1;
    return metric>=height?height-1:metric;
}
#endif
