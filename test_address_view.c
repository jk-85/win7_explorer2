#include <assert.h>
#include <stdio.h>
#include "splitter_layout.h"
#include "address_layout.h"
#include "computer_view_policy.h"
#include "view_policy.h"
#include "view_popup_geometry.h"
int main(void){
    unsigned long cases=0;
    for(int width=SPLITTER_MIN_PANE;width<=7680;width++){
        AddressGeometry g=address_geometry(width);
        assert(g.edit_x==ADDRESS_X && g.edit_width>=36);
        assert(g.search_x==g.edit_x+g.edit_width+ADDRESS_BUTTON_GAP);
        assert(g.search_width>0&&g.search_width<g.edit_width&&g.search_width<=160);
        assert(g.new_x==g.search_x+g.search_width+ADDRESS_BUTTON_GAP);
        assert(g.view_x==g.new_x+g.button_width+ADDRESS_BUTTON_GAP);
        assert(g.view_x+g.view_width==width);
        cases++;
    }
    for(unsigned mode=0;mode<=8;mode++){
        assert(computer_view_mode(0,0,mode)==0);
        assert(computer_view_mode(0,1,mode)==FVM_TILE);
        assert(computer_view_mode(1,1,mode)==FVM_TILE);
        assert(computer_view_mode(1,0,mode)==(mode?mode:FVM_DETAILS));
    }
    unsigned mode;int size;
    for(unsigned i=0;i<VIEW_COUNT;i++){
        assert(view_index(view_modes[i],view_sizes[i])==i);
        assert(view_slider_position(view_modes[i],view_sizes[i])==(int)i*VIEW_SLIDER_STEP);
        view_slider_choice((int)i*VIEW_SLIDER_STEP,&mode,&size);
        assert(mode==view_modes[i]&&size==view_sizes[i]);
    }
    unsigned i=4;const unsigned cycle[]={5,6,7,1,4};
    for(unsigned n=0;n<5;n++){i=next_view_index(i);assert(i==cycle[n]);}
    for(i=0;i<VIEW_COUNT;i++)assert(next_view_index(i)<VIEW_COUNT);
    int prev=256;for(int p=0;p<3*VIEW_SLIDER_STEP;p++){
        view_slider_choice(p,&mode,&size);assert(mode==1&&size>=16&&size<=prev);prev=size;
        int pos=view_slider_position(mode,size);assert(pos>=p-1&&pos<=p+1);
    }
    for(int p=-1;p<=VIEW_SLIDER_MAX+1;p++){
        view_slider_choice(p,&mode,&size);assert(mode>=1&&mode<=8);assert(view_index(mode,size)<VIEW_COUNT);
    }
    /* Verify every row, pixel and slider position against the reference. */
    assert(VIEW_POPUP_WIDTH==182&&VIEW_POPUP_HEIGHT==261);
    assert(view_popup_y_from_position(6*VIEW_SLIDER_STEP)==217);
    for(unsigned row=0;row<VIEW_COUNT;row++){
        assert(view_popup_row_at(VIEW_LABEL_X,view_row_y[row])==(int)row);
        assert(view_row_y[row]-8>=view_row_top[row]);
        assert(view_row_y[row]+8<=view_row_bottom[row]);
        assert(view_popup_y_from_position((int)row*VIEW_SLIDER_STEP)==view_slider_y[row]);
        assert(view_popup_position_from_y(view_slider_y[row])==(int)row*VIEW_SLIDER_STEP);
        view_slider_choice(view_popup_position_from_y(view_slider_y[row]),&mode,&size);
        assert(mode==view_modes[row]&&size==view_sizes[row]);
    }
    for(unsigned n=0;n<4;n++){
        assert(view_popup_row_at(VIEW_LABEL_X,view_separators[n])==-1);
        assert(view_popup_row_at(VIEW_LABEL_X,view_separators[n]+1)==-1);
    }
    unsigned long hit_cases=0;
    for(int y=-1;y<=VIEW_POPUP_HEIGHT;y++)for(int x=-1;x<=VIEW_POPUP_WIDTH;x++){
        int row=view_popup_row_at(x,y);assert(row>=-1&&row<(int)VIEW_COUNT);
        if(x<VIEW_RAIL_WIDTH||x>=VIEW_POPUP_WIDTH||y<0||y>=VIEW_POPUP_HEIGHT)assert(row==-1);
        if(row>=0)assert(y>=view_row_top[row]&&y<view_row_bottom[row]);
        hit_cases++;
    }
    int last=-1;
    for(int y=-10;y<=VIEW_POPUP_HEIGHT+10;y++){
        int pos=view_popup_position_from_y(y);assert(pos>=last&&pos<=VIEW_SLIDER_MAX);last=pos;
        int y2=view_popup_y_from_position(pos);
        if(y>=view_slider_y[0]&&y<=view_slider_y[VIEW_COUNT-1])assert(y2>=y-1&&y2<=y+1);
        assert(y2-VIEW_THUMB_HEIGHT/2>=0&&y2+VIEW_THUMB_HEIGHT/2<VIEW_POPUP_HEIGHT);
    }
    for(int p=0;p<=VIEW_SLIDER_MAX;p++){
        int q=view_popup_position_from_y(view_popup_y_from_position(p));assert(q>=p-1&&q<=p+1);
    }
    printf("%lu popup hit-test cases; 8 exact slider anchors; all slider pixel/position round trips passed.\n",hit_cases);
    assert(CONTENT_TOP==55);assert(CONTENT_BOTTOM(1)==26);assert(CONTENT_BOTTOM(0)==1);
    SplitGeometry g=split_geometry(724,SPLITTER_CENTER,TREE_DEFAULT_WIDTH);
    assert(g.left>=SPLITTER_MIN_PANE && g.right>=SPLITTER_MIN_PANE);
    assert(split_ratio_from_x(g,g.split_x)==SPLITTER_CENTER || g.left-g.right==1);
    printf("%lu address layouts; 36 Computer-policy cases; 8 view presets; 5-step cycle; %d slider positions passed.\n",cases,VIEW_SLIDER_MAX+1);
    return 0;
}
