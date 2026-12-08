#ifndef EXPLORER2_STATUS_COUNT_POLICY_H
#define EXPLORER2_STATUS_COUNT_POLICY_H
/* UTF-16 buffers, no C runtime. 32 characters accommodate every int count. */
#define COUNT_UNKNOWN (-1)
#define COUNT_LOADING (-2)
#define COUNT_EMPTY_PART (-3)
static void format_item_count_lang(int count,WCHAR out[32],int english){
    int n=0;
    if(count==COUNT_EMPTY_PART){out[0]=0;return;}
    if(count==COUNT_LOADING){out[n++]=0x2026;}
    else if(count<0){out[n++]=0x2013;}
    else {
        WCHAR reverse[10];int digits=0;unsigned value=(unsigned)count;
        do {reverse[digits++]=(WCHAR)(L'0'+value%10);value/=10;}while(value);
        while(digits)out[n++]=reverse[--digits];
    }
    const WCHAR *suffix=english?(count==1?L" item":L" items"):(count==1?L" Element":L" Elemente");
    while(*suffix)out[n++]=*suffix++;
    out[n]=0;
}
static inline void format_item_count(int count,WCHAR out[32]){format_item_count_lang(count,out,0);}
#endif
