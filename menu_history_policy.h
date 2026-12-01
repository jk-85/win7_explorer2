#ifndef EXPLORER2_MENU_HISTORY_POLICY_H
#define EXPLORER2_MENU_HISTORY_POLICY_H
/* Native Shell captions can contain a dynamic operation name, e.g.
   Rückgängig: Verschieben or Undo Delete. Only match complete leading words. */
static BOOL history_prefix(LPCWSTR label,LPCWSTR word){
    int i=0;while(word[i]){if(!label[i])return 0;WCHAR a[2]={label[i],0},b[2]={word[i],0};if(lstrcmpiW(a,b))return 0;i++;}
    return !label[i]||label[i]==L' '||label[i]==L':'||label[i]==L'\t'||label[i]==L'('||label[i]==L'-'||label[i]==0x2013||label[i]==0x2014||label[i]==0x2026;
}
static BOOL history_caption(LPCWSTR label,BOOL redo){
    while(*label==L' ')label++;
    return redo?(history_prefix(label,L"Wiederholen")||history_prefix(label,L"Redo")):(history_prefix(label,L"Rückgängig")||history_prefix(label,L"Undo"));
}
static BOOL history_verb_ascii(const char *p,BOOL redo){
    const char *q=redo?"redo":"undo";while(*q){char c=*p++;if(c>='A'&&c<='Z')c+=32;if(c!=*q++)return 0;}return !*p;
}
#endif
