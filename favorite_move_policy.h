#ifndef EXPLORER2_FAVORITE_MOVE_POLICY_H
#define EXPLORER2_FAVORITE_MOVE_POLICY_H
/* A gap ranges from before the first row (0) to after the last (count).
   Return the resulting rank of each row, keeping stable tree handles. */
static int favorite_drop_rank(int count,int source,int gap){
    if(count<=0||source<0||source>=count||gap<0||gap>count)return -1;
    return gap>source?gap-1:gap;
}
static int favorite_rank_after_move(int rank,int from,int to){
    if(rank==from)return to;
    if(from<to&&rank>from&&rank<=to)return rank-1;
    if(from>to&&rank>=to&&rank<from)return rank+1;
    return rank;
}
#endif
