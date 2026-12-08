#ifndef EXPLORER2_VIEW_POLICY_H
#define EXPLORER2_VIEW_POLICY_H
/* Native Shell FOLDERVIEWMODE and icon-size presets, in Explorer order. */
#define VIEW_COUNT 8u
static const unsigned view_modes[VIEW_COUNT]={1,1,1,2,3,4,6,8};
static const int view_sizes[VIEW_COUNT]={256,96,48,16,-1,-1,-1,-1};
static unsigned view_index(unsigned mode,int size){
    if(mode==1||mode==5){if(size>=176)return 0;if(size>=72)return 1;if(size>=32||size<0)return 2;return 3;}
    for(unsigned i=3;i<VIEW_COUNT;i++)if(view_modes[i]==mode)return i;
    return 5;
}
/* The ordinary Explorer button rotates through five main modes. */
static unsigned next_view_index(unsigned index){
    switch(index){case 4:return 5;case 5:return 6;case 6:return 7;case 7:return 1;default:return 4;}
}
/* Slider: icon sizes vary continuously between presets; the remaining
   modes snap to their closest labelled positions. */
#define VIEW_SLIDER_STEP 32
#define VIEW_SLIDER_MAX (7*VIEW_SLIDER_STEP)
static int view_slider_position(unsigned mode,int size){
    if((mode==1||mode==5)&&size>=16){
        for(int i=0;i<3;i++)if(size>=view_sizes[i+1]){
            int span=view_sizes[i]-view_sizes[i+1];int d=view_sizes[i]-size;
            if(d<0)d=0;return i*VIEW_SLIDER_STEP+(d*VIEW_SLIDER_STEP+span/2)/span;
        }
        return 3*VIEW_SLIDER_STEP;
    }
    return (int)view_index(mode,size)*VIEW_SLIDER_STEP;
}
static void view_slider_choice(int pos,unsigned *mode,int *size){
    if(pos<0)pos=0;if(pos>VIEW_SLIDER_MAX)pos=VIEW_SLIDER_MAX;
    if(pos<3*VIEW_SLIDER_STEP){int i=pos/VIEW_SLIDER_STEP,part=pos%VIEW_SLIDER_STEP;*mode=1;*size=view_sizes[i]-(view_sizes[i]-view_sizes[i+1])*part/VIEW_SLIDER_STEP;}
    else{unsigned i=(unsigned)(pos+VIEW_SLIDER_STEP/2)/VIEW_SLIDER_STEP;*mode=view_modes[i];*size=view_sizes[i];}
}
#endif
