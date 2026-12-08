/* Explorer2: pure layout arithmetic for the navigation and folder splitters. */
#ifndef EXPLORER2_SPLITTER_LAYOUT_H
#define EXPLORER2_SPLITTER_LAYOUT_H
#define SPLITTER_WIDTH 1
#define INNER_MARGIN 1
#define TAB_HEIGHT 26
#define ADDRESS_TOP (INNER_MARGIN+TAB_HEIGHT+INNER_MARGIN)
#define ADDRESS_HEIGHT 26
#define CONTENT_TOP (ADDRESS_TOP+ADDRESS_HEIGHT+INNER_MARGIN)
#define ADDRESS_TOP_FOR(tabs_shown) ((tabs_shown)?ADDRESS_TOP:INNER_MARGIN)
#define CONTENT_TOP_FOR(tabs_shown) (ADDRESS_TOP_FOR(tabs_shown)+ADDRESS_HEIGHT+INNER_MARGIN)
#define STATUS_HEIGHT 24
#define CONTENT_BOTTOM(status) (INNER_MARGIN+((status)?STATUS_HEIGHT+INNER_MARGIN:0))
#define SPLITTER_MIN_PANE 260
#define TREE_MIN_WIDTH 80
#define TREE_DEFAULT_WIDTH 220
#define SPLITTER_SCALE 10000
#define SPLITTER_CENTER (SPLITTER_SCALE/2)
typedef struct {
    int tree_width, tree_split_x, pane_x, available, left, right, split_x, right_x;
} SplitGeometry;
static int clamp_tree_width(int client_width,int tree_width){
    int max=client_width-2*INNER_MARGIN-2*SPLITTER_WIDTH-2*SPLITTER_MIN_PANE;
    if(max<TREE_MIN_WIDTH)max=TREE_MIN_WIDTH;
    if(tree_width<TREE_MIN_WIDTH)return TREE_MIN_WIDTH;
    return tree_width>max?max:tree_width;
}
static int clamp_split_left(int available,int left){
    int min=available/2;
    if(min>SPLITTER_MIN_PANE)min=SPLITTER_MIN_PANE;
    if(left<min)return min;
    if(left>available-min)return available-min;
    return left;
}
static SplitGeometry split_geometry(int client_width,int ratio,int tree_width){
    SplitGeometry g;
    int bw=client_width-2*INNER_MARGIN;if(bw<1)bw=1;
    g.tree_width=clamp_tree_width(client_width,tree_width);
    g.tree_split_x=INNER_MARGIN+g.tree_width;
    g.pane_x=g.tree_split_x+SPLITTER_WIDTH;
    g.available=bw-g.tree_width-2*SPLITTER_WIDTH;
    if(g.available<0)g.available=0;
    if(ratio<0)ratio=0;if(ratio>SPLITTER_SCALE)ratio=SPLITTER_SCALE;
    g.left=clamp_split_left(g.available,(int)(((long long)g.available*ratio+SPLITTER_CENTER)/SPLITTER_SCALE));
    g.right=g.available-g.left;
    g.split_x=g.pane_x+g.left;
    g.right_x=g.split_x+SPLITTER_WIDTH;
    return g;
}
static int split_ratio_from_x(SplitGeometry g,int x){
    if(!g.available)return SPLITTER_CENTER;
    int left=clamp_split_left(g.available,x-g.pane_x);
    return (int)(((long long)left*SPLITTER_SCALE+g.available/2)/g.available);
}
#endif
