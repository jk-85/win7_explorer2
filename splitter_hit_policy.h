/* The divider stays one pixel wide. Only mouse hit testing is expanded. */
#ifndef EXPLORER2_SPLITTER_HIT_POLICY_H
#define EXPLORER2_SPLITTER_HIT_POLICY_H
#define SPLITTER_HIT_MARGIN 5
static int splitter_hit_rect(int x,int y,int left,int top,int right,int bottom){
    return x>=left-SPLITTER_HIT_MARGIN && x<right+SPLITTER_HIT_MARGIN && y>=top && y<bottom;
}
static int splitter_click_near(int x,int y,int old_x,int old_y,int cx,int cy){
    long long dx=(long long)x-old_x,dy=(long long)y-old_y;
    if(dx<0)dx=-dx;if(dy<0)dy=-dy;
    return 2*dx<=cx && 2*dy<=cy;
}
static int splitter_double_click(unsigned now,unsigned then,unsigned limit,int x,int y,int old_x,int old_y,int cx,int cy){
    /* Unsigned subtraction also handles the Windows tick-count wraparound. */
    return now-then<=limit && splitter_click_near(x,y,old_x,old_y,cx,cy);
}
#endif
