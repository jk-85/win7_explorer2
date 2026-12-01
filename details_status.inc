/* Explorer 7-style details area. The existing status-count message interface
   is retained, but painted as one continuous, softly shaded details pane.
   No remote property/thumbnail lookup is performed by the paint handler. */
static const WCHAR details_status_class[]=L"Explorer2.Native.DetailsStatus";
static WCHAR details_status_text[3][256];
static int details_status_edges[3]={-1,-1,-1},details_status_parts=1;
static HICON details_folder_icon;
static int details_selected[2]={-1,-1};
#include "selection_metadata.inc"
static void details_status_init(void){
    FAV_FILEINFO fi={0};
    if(SHGetFileInfoW(L"Ordner",0x10u,&fi,sizeof(fi),SHGFI_ICON|0x10u))details_folder_icon=fi.hIcon;
}
static void details_status_release(void){if(details_folder_icon)DestroyIcon(details_folder_icon);details_folder_icon=NULL;}
static void details_status_line(VIEW_HDC dc,LPCWSTR text,int x,int y,int right,int bottom,DWORD color){
    if(x>=right||y>=bottom)return;
    RECT r={x,y,right,bottom};SetTextColor(dc,color);
    DrawTextW(dc,text,-1,&r,0x20u|0x800u|0x8000u|0x4u); /* SINGLELINE | NOPREFIX | END_ELLIPSIS | VCENTER */
}
static void details_status_draw(VIEW_HDC dc,int w,int h){
    if(w<=0||h<=0)return;
    for(int y=0;y<h;y++){
        int p=h>1?y*100/(h-1):0;
        int r=248-20*p/100,g=252-17*p/100,b=255-10*p/100;
        if(y==0){r=171;g=190;b=207;}else if(y==1){r=255;g=255;b=255;}
        view_fill(dc,0,y,w,y+1,VIEW_RGB(r,g,b));
    }
    HFONT font=CreateFontW(-12,0,0,0,400,0,0,0,1,0,0,5,0,L"Segoe UI");
    HANDLE old=SelectObject(dc,font?font:GetStockObject(17));SetBkMode(dc,1);
    int start=0;
    for(int part=0;part<details_status_parts;part++){
        int end=details_status_edges[part];if(end<0||end>w)end=w;
        if(end<=start)continue;
        int x=start+6;
        if(part==0)details_status_line(dc,details_status_text[0],x,2,end-4,h-1,VIEW_RGB(47,66,85));
        else{
            view_fill(dc,start,3,start+1,h-3,VIEW_RGB(183,200,215));
            if(details_folder_icon&&end-start>90&&h>=20){DrawIconEx(dc,x,(h-16)/2,details_folder_icon,16,16,0,NULL,3);x+=22;}
            WCHAR line[256];lstrcpynW(line,details_status_text[part],256);
            int slot=root_of(active)+part-1;MetaSelection *selection=&meta_selection[part-1];
            if(selection->slot==slot&&details_selected[part-1]>0){
                meta_sep(line,256);
                if(details_selected[part-1]==1&&selection->text[0]){meta_append(line,256,selection->text);}
                else {WCHAR number[32];format_item_count_lang(details_selected[part-1],number,ui_english);meta_append(line,256,number);meta_append(line,256,ui_text(L" ausgewählt"));}
            }
            else {Pane *t=valid(slot)?&tabs[slot]:NULL;LPCWSTR label=t?(t->status&&lstrcmpW(t->status,ready)?ui_text(t->status):(t->label_generated?ui_text(t->label):t->label)):NULL;
                if(label&&*label){int n=lstrlenW(line);lstrcpynW(line+n,L"  |  ",256-n);n=lstrlenW(line);lstrcpynW(line+n,label,256-n);}}
            details_status_line(dc,line,x,2,end-4,h-1,VIEW_RGB(31,50,68));
        }
        start=end;
    }
    if(old)SelectObject(dc,old);if(font)DeleteObject(font);
}
static LRESULT WINAPI details_status_proc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==SB_SETPARTS){
        int n=(int)w;if(n<1||n>3||!l)return 0;
        details_status_parts=n;for(int i=0;i<n;i++)details_status_edges[i]=((const int*)l)[i];
        InvalidateRect(h,NULL,0);return 1;
    }
    if(m==SB_SETTEXTW){int i=(int)w&255;if(i<0||i>=3)return 0;lstrcpynW(details_status_text[i],l?(LPCWSTR)l:L"",256);InvalidateRect(h,NULL,0);return 1;}
    if(m==SB_SETTIPTEXTW)return 1;
    if(m==WM_ERASEBKGND)return 1;
    if(m==WM_PAINT){
        VIEW_PAINTSTRUCT ps={0};VIEW_HDC dc=BeginPaint(h,&ps);RECT r={0};GetClientRect(h,&r);
        if(dc&&r.right>0&&r.bottom>0){
            VIEW_HDC mem=CreateCompatibleDC(dc);HANDLE bm=mem?CreateCompatibleBitmap(dc,r.right,r.bottom):NULL;
            if(mem&&bm){HANDLE old=SelectObject(mem,bm);details_status_draw(mem,r.right,r.bottom);BitBlt(dc,0,0,r.right,r.bottom,mem,0,0,0x00cc0020u);if(old)SelectObject(mem,old);}
            else details_status_draw(dc,r.right,r.bottom);
            if(bm)DeleteObject(bm);if(mem)DeleteDC(mem);
        }
        EndPaint(h,&ps);return 0;
    }
    return DefWindowProcW(h,m,w,l);
}
static void update_details_selection(void){
    if(closing||mutating||navigation_depth||menu_loop||menu_preparing||menu_command_running||!status_visible||!valid(active))return;
    int root=root_of(active);BOOL changed=0;navigation_depth++;
    for(int side=0;side<2;side++){
        int n=-1;Pane *t=&tabs[root+side];FolderView *v=NULL;PIDL item=NULL;
        if(!t->archive&&!t->busy&&t->browser&&!FAILED(t->browser->v->GetCurrentView(t->browser,&IID_IFolderView,(void**)&v))&&v){
            if(FAILED(v->v->ItemCount(v,SVGIO_SELECTION,&n)))n=-1;
            if(n==1)item=metadata_selected_item(v,t);v->v->Release(v);
        }
        if(metadata_observe(root+side,item))changed=1;
        if(details_selected[side]!=n){details_selected[side]=n;changed=1;}
    }
    navigation_depth--;if(changed)InvalidateRect(statusbar,NULL,0);
}
