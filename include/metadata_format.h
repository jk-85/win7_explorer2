#ifndef EXPLORER2_METADATA_FORMAT_H
#define EXPLORER2_METADATA_FORMAT_H
/* Integer-only formatting: no CRT and no floating point conversion helpers. */
#define META_TEXT_CAP 256
static void meta_append(LPWSTR out,int cap,LPCWSTR value){
    int n=lstrlenW(out);if(n<cap-1)lstrcpynW(out+n,value,cap-n);
}
static void meta_number(LPWSTR out,int cap,unsigned long long value,unsigned minimum){
    WCHAR digits[24];unsigned n=0;
    do{digits[n++]=(WCHAR)(L'0'+value%10);value/=10;}while(value);
    while(n<minimum&&n<23)digits[n++]=L'0';
    int pos=lstrlenW(out);while(n&&pos<cap-1)out[pos++]=digits[--n];out[pos]=0;
}
static void meta_sep(LPWSTR out,int cap){if(*out)meta_append(out,cap,L" | ");}
static void meta_duration_lang(LPWSTR out,int cap,unsigned long long ticks,int english){
    unsigned long long seconds=ticks/10000000ULL;
    meta_sep(out,cap);meta_append(out,cap,english?L"Duration: ":L"Länge: ");
    if(seconds>=3600){meta_number(out,cap,seconds/3600,1);meta_append(out,cap,L":");}
    meta_number(out,cap,(seconds/60)%60,2);meta_append(out,cap,L":");meta_number(out,cap,seconds%60,2);
}
static void meta_dimensions_lang(LPWSTR out,int cap,unsigned long long w,unsigned long long h,int english){
    if(!w&&!h)return;
    meta_sep(out,cap);
    if(w&&h){meta_number(out,cap,w,1);meta_append(out,cap,L" × ");meta_number(out,cap,h,1);meta_append(out,cap,L" px");}
    else{meta_append(out,cap,english?(w?L"Width: ":L"Height: "):(w?L"Breite: ":L"Höhe: "));meta_number(out,cap,w?w:h,1);meta_append(out,cap,L" px");}
}
static void meta_bitrate(LPWSTR out,int cap,unsigned long long bits){
    if(!bits)return;
    meta_sep(out,cap);meta_number(out,cap,bits/1000+(bits%1000>=500),1);meta_append(out,cap,L" kbit/s");
}
static void meta_size_lang(LPWSTR out,int cap,unsigned long long bytes,int english){
    static const LPCWSTR units[]={L" B",L" KiB",L" MiB",L" GiB",L" TiB",L" PiB",L" EiB"};
    unsigned unit=0;unsigned long long divisor=1;
    while(unit<6&&bytes/divisor>=1024){divisor*=1024;unit++;}
    meta_sep(out,cap);meta_number(out,cap,bytes/divisor,1);
    if(unit){unsigned long long rem=bytes%divisor;unsigned tenth=(unsigned)((rem*10)/divisor);meta_append(out,cap,english?L".":L",");meta_number(out,cap,tenth,1);}
    meta_append(out,cap,units[unit]);
}
static inline void meta_duration(LPWSTR out,int cap,unsigned long long ticks){meta_duration_lang(out,cap,ticks,0);}
static inline void meta_dimensions(LPWSTR out,int cap,unsigned long long w,unsigned long long h){meta_dimensions_lang(out,cap,w,h,0);}
static inline void meta_size(LPWSTR out,int cap,unsigned long long bytes){meta_size_lang(out,cap,bytes,0);}
#endif
