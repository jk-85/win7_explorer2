#ifndef EXPLORER2_COMPUTER_VIEW_POLICY_H
#define EXPLORER2_COMPUTER_VIEW_POLICY_H
#define FVM_DETAILS 4u
#define FVM_TILE 6u
/* Zero means leave the Shell's ordinary navigation view policy alone. */
static unsigned computer_view_mode(int was_computer,int is_computer,unsigned ordinary_mode){
    if(is_computer)return FVM_TILE;
    if(was_computer)return ordinary_mode?ordinary_mode:FVM_DETAILS;
    return 0;
}
#endif
