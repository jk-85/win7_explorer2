/* System folder icon and reference Explorer view glyphs. */
#include "address_icon_pixels.h"
#include "navigation_icon_pixels.h"
DLL HICON WINAPI CreateIconFromResourceEx(unsigned char*,DWORD,BOOL,DWORD,int,int,UINT);
static HICON folder_button_icon,view_button_icons[VIEW_COUNT],view_slider_thumb;
static HICON navigation_icons[3][4];
static void icon_put32(unsigned char *p,unsigned v){for(int i=0;i<4;i++)p[i]=(unsigned char)(v>>(i*8));}
static HICON icon_from_pixels_size(const unsigned char *pixels,int width,int height){
    /* RT_ICON DIB: 40-byte header, BGRA bottom-up XOR, 1-bit AND. */
    if(width<1||width>NAV_ICON_SIZE||height<1||height>NAV_ICON_SIZE)return NULL;
    DWORD buffer[(40+NAV_ICON_SIZE*NAV_ICON_SIZE*4+NAV_ICON_SIZE*4)/4]={0};unsigned char *b=(unsigned char*)buffer;
    unsigned xor_size=(unsigned)(width*height*4),and_stride=(unsigned)((width+31)/32)*4;
    icon_put32(b,40);icon_put32(b+4,(unsigned)width);icon_put32(b+8,(unsigned)(height*2));b[12]=1;b[14]=32;
    for(int y=0;y<height;y++)for(int x=0;x<width;x++){
        const unsigned char *src=pixels+4*(y*width+x);unsigned char *dst=b+40+4*((height-1-y)*width+x);
        for(int c=0;c<4;c++)dst[c]=src[c];
        if(!src[3])b[40+xor_size+and_stride*(height-1-y)+x/8]|=(unsigned char)(0x80u>>(x%8));
    }
    return CreateIconFromResourceEx(b,40+xor_size+and_stride*height,1,0x00030000,width,height,0);
}
static HICON icon_from_pixels(const unsigned char *pixels){return icon_from_pixels_size(pixels,16,16);}
static void load_address_icons(void){
    for(int dir=0;dir<3;dir++)for(int state=0;state<4;state++)
        navigation_icons[dir][state]=icon_from_pixels_size(navigation_pixels[dir][state],NAV_ICON_SIZE,NAV_ICON_SIZE);
    FAV_FILEINFO info={0};
    SHGetFileInfoW(L"Ordner",0x10u,&info,sizeof(info),SHGFI_ICON|SHGFI_SMALLICON|0x10u);
    folder_button_icon=info.hIcon;if(!folder_button_icon)folder_button_icon=icon_from_pixels(fallback_folder);
    for(unsigned i=0;i<VIEW_COUNT;i++)view_button_icons[i]=icon_from_pixels(view_pixels[i]);
    view_slider_thumb=icon_from_pixels_size(view_thumb_pixels,19,11);
}
static void release_address_icons(void){
    for(int dir=0;dir<3;dir++)for(int state=0;state<4;state++){if(navigation_icons[dir][state])DestroyIcon(navigation_icons[dir][state]);navigation_icons[dir][state]=NULL;}
    if(folder_button_icon)DestroyIcon(folder_button_icon);folder_button_icon=NULL;
    if(view_slider_thumb)DestroyIcon(view_slider_thumb);view_slider_thumb=NULL;
    for(unsigned i=0;i<VIEW_COUNT;i++){if(view_button_icons[i])DestroyIcon(view_button_icons[i]);view_button_icons[i]=NULL;}
}
