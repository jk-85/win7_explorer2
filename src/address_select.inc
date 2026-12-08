/* Native EDIT selection: first click selects the entire path; a later click
   to the right of the actual rendered string clears the selection. The
   second click in a double-click selects only a backslash-delimited segment.
   Determine the end using the edit's own scrolled character coordinates. */
#include "address_segment.h"
#define ADDRESS_MOUSE_FLAG ((UINT_PTR)1<<32)
#define ADDRESS_ALL_FLAG ((UINT_PTR)1<<33)
typedef struct {LONG cx,cy;} AddressSize;
DLL HANDLE WINAPI GetDC(HWND);
DLL int WINAPI ReleaseDC(HWND,HANDLE);
DLL BOOL WINAPI GetTextExtentPoint32W(HANDLE,LPCWSTR,int,AddressSize*);
DLL HANDLE WINAPI SelectObject(HANDLE,HANDLE);
static WCHAR address_select_text[PATH_CAP];
static BOOL address_blank_click(HWND h,LPARAM l,int n){
    if(!n)return 1;
    int x=(short)(l&0xffffu);
    /* A last glyph's starting position plus its actual font advance. Start
       at the beginning of a surrogate pair if the path ends in one. */
    int last=n-1;
    if(last>0&&address_select_text[last]>=0xdc00&&address_select_text[last]<=0xdfff&&
       address_select_text[last-1]>=0xd800&&address_select_text[last-1]<=0xdbff)last--;
    LRESULT pos=SendMessageW(h,0x00d6u,(WPARAM)last,0); /* EM_POSFROMCHAR */
    if(pos==-1)return 0; /* end isn't visible: do not mistake clipped text for whitespace */
    HANDLE dc=GetDC(h);if(!dc)return 0;
    HANDLE font=(HANDLE)SendMessageW(h,0x0031u,0,0),old=NULL; /* WM_GETFONT */
    if(font)old=SelectObject(dc,font);
    AddressSize extent={0};BOOL ok=GetTextExtentPoint32W(dc,address_select_text+last,n-last,&extent);
    if(old)SelectObject(dc,old);ReleaseDC(h,dc);
    return ok&&extent.cx>0&&x>=(int)(short)(pos&0xffffu)+extent.cx;
}
static void address_apply_selection(HWND h,UINT_PTR state){
    if(state&ADDRESS_ALL_FLAG)SendMessageW(h,EM_SETSEL,0,-1);
    else SendMessageW(h,EM_SETSEL,state&0xffffu,(LPARAM)((state>>16)&0xffffu));
}
static LRESULT WINAPI address_select_proc(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR id,UINT_PTR data){
    if(m==WM_NCDESTROY){RemoveWindowSubclass(h,address_select_proc,id);return DefSubclassProc(h,m,w,l);}
    if(m==WM_LBUTTONDOWN||m==WM_LBUTTONDBLCLK){
        int n=GetWindowTextW(h,address_select_text,PATH_CAP),a=n,b=n;
        BOOL blank=address_blank_click(h,l,n);
        UINT_PTR state=ADDRESS_MOUSE_FLAG;
        if(m==WM_LBUTTONDOWN&&(GetFocus()!=h||!blank))state|=ADDRESS_ALL_FLAG;
        else if(m==WM_LBUTTONDBLCLK&&!blank){
            int at=(int)(SendMessageW(h,0x00d7u,0,l)&0xffffu); /* EM_CHARFROMPOS */
            address_segment(address_select_text,n,at,&a,&b);
        }
        state|=((UINT_PTR)b<<16)|(UINT_PTR)a;
        SetWindowSubclass(h,address_select_proc,id,state);
        LRESULT r=DefSubclassProc(h,m,w,l);address_apply_selection(h,state);return r;
    }
    if(m==WM_CANCELMODE||m==0x0008u) /* WM_KILLFOCUS */
        SetWindowSubclass(h,address_select_proc,id,0);
    LRESULT r=DefSubclassProc(h,m,w,l);
    if(m==WM_LBUTTONUP&&(data&ADDRESS_MOUSE_FLAG)){
        address_apply_selection(h,data);SetWindowSubclass(h,address_select_proc,id,0);
    }
    return r;
}
