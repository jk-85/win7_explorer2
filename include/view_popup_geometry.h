#ifndef EXPLORER2_VIEW_POPUP_GEOMETRY_H
#define EXPLORER2_VIEW_POPUP_GEOMETRY_H
#include "view_policy.h"
/* Reference client area at 96 DPI. The existing DPI-unaware application is
   scaled by Windows above 96 DPI, including this owned popup. */
#define VIEW_POPUP_WIDTH 182
#define VIEW_POPUP_HEIGHT 261
#define VIEW_RAIL_WIDTH 33
#define VIEW_ICON_X 44
#define VIEW_LABEL_X 63
#define VIEW_THUMB_X 8
#define VIEW_THUMB_WIDTH 19
#define VIEW_THUMB_HEIGHT 11
static const int view_row_y[VIEW_COUNT]={16,56,83,127,156,186,216,245};
static const int view_row_top[VIEW_COUNT]={1,42,70,113,144,174,203,232};
static const int view_row_bottom[VIEW_COUNT]={31,70,98,142,172,201,230,260};
static const int view_slider_y[VIEW_COUNT]={16,56,83,127,157,187,217,245};
static const int view_separators[4]={142,172,201,230};
static int view_popup_row_at(int x,int y){
    if(x<VIEW_RAIL_WIDTH||x>=VIEW_POPUP_WIDTH)return -1;
    for(unsigned i=0;i<VIEW_COUNT;i++)if(y>=view_row_top[i]&&y<view_row_bottom[i])return (int)i;
    return -1;
}
static int view_popup_y_from_position(int pos){
    if(pos<=0)return view_slider_y[0];
    if(pos>=VIEW_SLIDER_MAX)return view_slider_y[VIEW_COUNT-1];
    int i=pos/VIEW_SLIDER_STEP,part=pos%VIEW_SLIDER_STEP;
    int span=view_slider_y[i+1]-view_slider_y[i];
    return view_slider_y[i]+(span*part+VIEW_SLIDER_STEP/2)/VIEW_SLIDER_STEP;
}
static int view_popup_position_from_y(int y){
    if(y<=view_slider_y[0])return 0;
    if(y>=view_slider_y[VIEW_COUNT-1])return VIEW_SLIDER_MAX;
    for(unsigned i=0;i<VIEW_COUNT-1;i++)if(y<=view_slider_y[i+1]){
        int span=view_slider_y[i+1]-view_slider_y[i];
        return (int)i*VIEW_SLIDER_STEP+((y-view_slider_y[i])*VIEW_SLIDER_STEP+span/2)/span;
    }
    return VIEW_SLIDER_MAX;
}
#endif
