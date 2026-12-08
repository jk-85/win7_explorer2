#include <assert.h>
#include <stdio.h>
#include "tab_order.h"
#include "focus_policy.h"
int main(void){
    unsigned long moves=0,gaps=0,focus=0;
    for(int n=1;n<=64;n++)for(int from=0;from<n;from++){
        for(int to=0;to<n;to++){
            int order[65];for(int i=0;i<n;i++)order[i]=i*2;
            order[n]=-999; /* Neu... is a sentinel, never a movable logical tab. */
            int changed=move_tab_order(order,n,from,to);assert(changed==(from!=to));
            assert(order[to]==from*2&&order[n]==-999);
            int previous=-1;
            for(int i=0;i<n;i++)if(i!=to){assert(order[i]>previous&&order[i]!=from*2);previous=order[i];}
            assert(!move_tab_order(order,n,to,n));assert(order[n]==-999);moves++;
        }
        for(int gap=-1;gap<=n+1;gap++){
            int target=tab_drop_position(n,from,gap);assert(target>=0&&target<n);
            assert(target==(gap<0?0:gap>n?n-1:gap>from?gap-1:gap));gaps++;
        }
    }
    for(int n=1;n<=16;n++)for(int i=-1;i<n;i++){
        int a=focus_next_index(n,i,0),b=focus_next_index(n,i,1);
        assert(a>=0&&a<n&&b>=0&&b<n);
        if(i>=0){assert(focus_next_index(n,a,1)==i);assert(focus_next_index(n,b,0)==i);}
        else assert(a==0&&b==n-1);focus++;
    }
    for(int i=0;i<128;i++){int j=other_file_pane(i);assert(j!=i&&(j&~1)==(i&~1)&&other_file_pane(j)==i);}
    assert(other_file_pane(-1)==-1&&focus_next_index(0,-1,0)==-1);
    printf("%lu tab moves; %lu drag-gap mappings; %lu focus cases; 128 F6 pane pairs passed.\n",moves,gaps,focus);
    return 0;
}
