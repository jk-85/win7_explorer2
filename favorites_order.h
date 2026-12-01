/* Ordered display only; never changes the user's Links directory. */
static int favorite_name_priority(LPCWSTR name){
    if(!lstrcmpiW(name,L"Kürzlich"))return 0;
    if(!lstrcmpiW(name,L"RecentPlaces")||!lstrcmpiW(name,L"Recent Places")||
       !lstrcmpiW(name,L"Recent")||!lstrcmpiW(name,L"Recent Items")||
       !lstrcmpiW(name,L"Zuletzt besucht")||!lstrcmpiW(name,L"Kürzlich besucht")||
       !lstrcmpiW(name,L"Zuletzt verwendete Orte")||!lstrcmpiW(name,L"Zuletzt verwendet")||
       !lstrcmpiW(name,L"Zuletzt verwendete Elemente"))return 1;
    if(!lstrcmpiW(name,L"Desktop"))return 2;
    return 3;
}
static BOOL favorite_visible_file(LPCWSTR name,DWORD attributes){
    if(!lstrcmpiW(name,L".")||!lstrcmpiW(name,L"..")||!lstrcmpiW(name,L"desktop.ini"))return 0;
    if(attributes&0x10u)return 1; /* actual directories */
    int n=lstrlenW(name);return n>4&&!lstrcmpiW(name+n-4,L".lnk");
}
static BOOL favorite_before_or_equal(int a,LPCWSTR an,int b,LPCWSTR bn){
    return a<b||(a==b&&lstrcmpiW(an,bn)<=0);
}
