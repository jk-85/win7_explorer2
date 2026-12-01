#ifndef EXPLORER2_ADDRESS_LAYOUT_H
#define EXPLORER2_ADDRESS_LAYOUT_H
#define ADDRESS_BUTTON_WIDTH 24
#define NAV_BUTTON_WIDTH 25
#define ADDRESS_BUTTON_GAP 1
#define VIEW_BUTTON_WIDTH 40
#define ADDRESS_X (3*(NAV_BUTTON_WIDTH+ADDRESS_BUTTON_GAP))
#define ADDRESS_ACTION_WIDTH (ADDRESS_BUTTON_WIDTH+VIEW_BUTTON_WIDTH+2*ADDRESS_BUTTON_GAP)
typedef struct {int edit_x,edit_width,search_x,search_width,new_x,view_x,button_width,view_width;} AddressGeometry;
static AddressGeometry address_geometry(int width){
    AddressGeometry g;
    g.edit_x=ADDRESS_X;
    g.button_width=ADDRESS_BUTTON_WIDTH;g.view_width=VIEW_BUTTON_WIDTH;
    int available=width-ADDRESS_X-ADDRESS_ACTION_WIDTH-ADDRESS_BUTTON_GAP;
    if(available<2)available=2;
    g.search_width=available/3;if(g.search_width>160)g.search_width=160;
    if(g.search_width<1)g.search_width=1;
    g.edit_width=available-g.search_width;
    g.search_x=g.edit_x+g.edit_width+ADDRESS_BUTTON_GAP;
    g.new_x=g.search_x+g.search_width+ADDRESS_BUTTON_GAP;
    g.view_x=g.new_x+g.button_width+ADDRESS_BUTTON_GAP;
    return g;
}
#endif
