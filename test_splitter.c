#include <assert.h>
#include <stdio.h>
#include "splitter_layout.h"
int main(void){
    _Static_assert(SPLITTER_WIDTH==1,"Both dividers are one pixel wide");
    unsigned long cases=0;
    for(int width=2*SPLITTER_MIN_PANE+TREE_MIN_WIDTH+2*INNER_MARGIN+2*SPLITTER_WIDTH;width<=7680;width++){
        int candidates[]={-1000,TREE_MIN_WIDTH,TREE_DEFAULT_WIDTH,width/3,width/2,width-2*SPLITTER_MIN_PANE-4,width,100000};
        for(unsigned t=0;t<sizeof(candidates)/sizeof(candidates[0]);t++){
            int tree=candidates[t];
            for(int ratio=0;ratio<=SPLITTER_SCALE;ratio+=100){
                SplitGeometry g=split_geometry(width,ratio,tree);
                assert(g.tree_width>=TREE_MIN_WIDTH);
                assert(g.tree_width<=clamp_tree_width(width,100000));
                assert(g.left>=SPLITTER_MIN_PANE && g.right>=SPLITTER_MIN_PANE);
                assert(g.left+g.right==g.available);
                assert(g.tree_split_x==INNER_MARGIN+g.tree_width);
                assert(g.pane_x==g.tree_split_x+SPLITTER_WIDTH);
                assert(g.split_x==g.pane_x+g.left);
                assert(g.right_x==g.split_x+SPLITTER_WIDTH);
                assert(g.right_x+g.right==width-INNER_MARGIN);
                SplitGeometry roundtrip=split_geometry(width,split_ratio_from_x(g,g.split_x),tree);
                assert(roundtrip.left==g.left);cases++;
            }
            SplitGeometry g=split_geometry(width,SPLITTER_CENTER,tree);
            assert(g.left-g.right>=0 && g.left-g.right<=1);
            assert(split_geometry(width,split_ratio_from_x(g,-10000),tree).left==SPLITTER_MIN_PANE);
            assert(split_geometry(width,split_ratio_from_x(g,100000),tree).right==SPLITTER_MIN_PANE);
        }
    }
    printf("%lu layout cases passed; navigation clamp, both 1px dividers, and center/drag limits verified.\n",cases);
    return 0;
}
