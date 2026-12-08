#ifndef EXPLORER2_FOCUS_POLICY_H
#define EXPLORER2_FOCUS_POLICY_H
/* TAB walks the explicitly enumerated visible controls. F6 uses only the
   paired Shell slots; the navigation tree is not part of this policy. */
static int focus_next_index(int count,int current,int reverse){
    if(count<=0)return -1;
    if(current<0||current>=count)return reverse?count-1:0;
    return (current+count+(reverse?-1:1))%count;
}
static int other_file_pane(int slot){return slot<0?-1:slot^1;}
#endif
