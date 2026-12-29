/* Explorer2 V4: resource-derived menu with live native Shell submenus. */
#include "original_menu.h"
#include "menu_history_policy.h"
#include "desktop_history.inc"
#define MENU_BG_FIRST 0x5000u
#define MENU_BG_LAST  0x5fffu
#define MENU_SEL_FIRST 0x6000u
#define MENU_SEL_LAST  0x6fffu
#define MENU_NEW_POPUP 0x7200u
#define MIIM_STATE 1u
#define MIIM_ID 2u
#define MIIM_SUBMENU 4u
#define MIIM_FTYPE 0x100u
#define MIIM_STRING 0x40u
#define MFS_DISABLED 3u
#define MFS_CHECKED 8u
#define MF_BYPOSITION 0x400u
#define WM_INITMENU 0x116
#define WM_INITMENUPOPUP 0x117
#define WM_MENUCHAR 0x120
#define WM_ENTERMENULOOP 0x211
#define WM_EXITMENULOOP 0x212
#define WM_MEASUREITEM 0x2c
#define WM_DRAWITEM 0x2b
#define WM_UNINITMENUPOPUP 0x125
#define CMF_CANRENAME 0x10u
#define CMF_SYNCCASCADEMENU 0x1000u

typedef struct { UINT cbSize,fMask,fType,fState,wID; HMENU hSubMenu; HANDLE hbmpChecked,hbmpUnchecked; UINT_PTR dwItemData; LPWSTR dwTypeData; UINT cch; HANDLE hbmpItem; } MENUITEMINFOW;
_Static_assert(sizeof(MENUITEMINFOW)==80,"Win64 MENUITEMINFO ABI");
DLL HMENU WINAPI LoadMenuIndirectW(const void*);
DLL int WINAPI GetMenuItemCount(HMENU);
DLL BOOL WINAPI GetMenuItemInfoW(HMENU,UINT,BOOL,MENUITEMINFOW*);
DLL BOOL WINAPI SetMenuItemInfoW(HMENU,UINT,BOOL,const MENUITEMINFOW*);
DLL BOOL WINAPI RemoveMenu(HMENU,UINT,UINT);
DLL BOOL WINAPI InsertMenuItemW(HMENU,UINT,BOOL,const MENUITEMINFOW*);
DLL BOOL WINAPI DrawMenuBar(HWND);
DLL int WINAPI ShellAboutW(HWND,LPCWSTR,LPCWSTR,HICON);

typedef struct ContextMenuEx ContextMenuEx;
typedef struct { ContextMenuVtbl base; HRESULT (WINAPI *HandleMenuMsg)(ContextMenuEx*,UINT,WPARAM,LPARAM); HRESULT (WINAPI *HandleMenuMsg2)(ContextMenuEx*,UINT,WPARAM,LPARAM,LRESULT*); } ContextMenuExVtbl;
struct ContextMenuEx { const ContextMenuExVtbl *v; };
static const GUID IID_IContextMenu2={0x000214f4,0,0,{0xc0,0,0,0,0,0,0,0x46}};
static const GUID IID_IContextMenu3={0xbcfce0a0,0xec17,0x11d0,{0x8d,0x10,0,0xa0,0xc9,0x0f,0x27,0x19}};

typedef struct { ContextMenu *cm; ContextMenuEx *ex; int exversion; HMENU root; UINT first,last,limit; } NativeMenu;
typedef struct { UINT id; HMENU parent; UINT pos; HMENU fallback,attached; } PopupSlot;
static HMENU menu_root,view_menu;
/* Context-dependent legacy commands disappear only while unavailable.
   Restore the original entries before rebuilding the live Shell menu. */
typedef struct {UINT pos;MENUITEMINFOW info;WCHAR label[256];} HiddenViewItem;
static HiddenViewItem hidden_view[24];
static UINT hidden_view_count;
static NativeMenu bg_menu,sel_menu;
static PopupSlot popup_slots[]={{MENU_NEW_POPUP,NULL,0,NULL,NULL},{28678,NULL,0,NULL,NULL},{28673,NULL,0,NULL,NULL},{28676,NULL,0,NULL,NULL}};
static int menu_slot=-1;
static UINT details_native_id,customize_native_id;
static HWND menu_focus;

typedef struct { UINT id; UINT native_id; BOOL selected; } MenuBinding;
/* Exact MUI IDs for shell commands which may exist in a live native menu. */
static MenuBinding bindings[]={
 {ID_OPEN,0,1},{28688,0,1},{28689,0,1},{28691,0,1},
 {28696,0,1},{28697,0,1},{28702,0,1},{28703,0,1},
 {28698,0,0},{28700,0,0},{28699,0,0},{28704,0,0},
 {28727,0,0},{28785,0,0},{28788,0,0},{28755,0,0},{28756,0,0}
};
static BOOL read_menu_item(HMENU menu,UINT pos,MENUITEMINFOW *info,WCHAR *text,UINT cap){
    MENUITEMINFOW zero={0};*info=zero;info->cbSize=sizeof(*info);info->fMask=MIIM_ID|MIIM_STATE|MIIM_SUBMENU|MIIM_FTYPE;
    if(text&&cap){text[0]=0;info->fMask|=MIIM_STRING;info->dwTypeData=text;info->cch=cap;}
    return GetMenuItemInfoW(menu,pos,1,info);
}
static BOOL restore_hidden_view(void){
    while(hidden_view_count){HiddenViewItem *h=&hidden_view[hidden_view_count-1];
        h->info.dwTypeData=h->label;
        if(!InsertMenuItemW(view_menu,h->pos,1,&h->info))return 0;
        hidden_view_count--;
    }
    return 1;
}
static BOOL hide_view_item(UINT pos){
    if(!view_menu||hidden_view_count>=sizeof(hidden_view)/sizeof(hidden_view[0]))return 0;
    HiddenViewItem *h=&hidden_view[hidden_view_count];h->pos=pos;
    if(!read_menu_item(view_menu,pos,&h->info,h->label,256)||!RemoveMenu(view_menu,pos,MF_BYPOSITION))return 0;
    hidden_view_count++;return 1;
}
static void hide_unavailable_view_items(void){
    /* Do not remove the two requested commands, or ordinary contextual
       sorting/grouping commands. Keep legacy capabilities when supported. */
    for(int i=GetMenuItemCount(view_menu)-1;i>=0;i--){
        MENUITEMINFOW info;if(!read_menu_item(view_menu,(UINT)i,&info,NULL,0))continue;
        UINT id=info.wID;
        if((info.fState&MFS_DISABLED)&&(id==28727||id==28785||id==28788||id==28755||id==28756||id==28678))hide_view_item((UINT)i);
    }
    /* Avoid empty sections and duplicate separators after pruning. */
    BOOL next_separator=1;
    for(int i=GetMenuItemCount(view_menu)-1;i>=0;i--){MENUITEMINFOW info;if(!read_menu_item(view_menu,(UINT)i,&info,NULL,0))continue;
        BOOL sep=(info.fType&MF_SEPARATOR)!=0;
        if(sep&&(next_separator||i==0))hide_view_item((UINT)i);else next_separator=sep;
    }
}
static BOOL find_menu_id(HMENU menu,UINT id,HMENU *parent,UINT *position,MENUITEMINFOW *out){
    int n=GetMenuItemCount(menu);for(int i=0;i<n;i++){MENUITEMINFOW info;
        if(!read_menu_item(menu,(UINT)i,&info,NULL,0))continue;
        if(info.wID==id){if(parent)*parent=menu;if(position)*position=(UINT)i;if(out)*out=info;return 1;}
        if(info.hSubMenu&&find_menu_id(info.hSubMenu,id,parent,position,out))return 1;
    }return 0;
}
static void menu_state(UINT id,BOOL enable,BOOL checked){
    HMENU p;UINT pos;MENUITEMINFOW info;
    if(!find_menu_id(menu_root,id,&p,&pos,&info))return;
    info.fMask=MIIM_STATE;info.fState=(enable?0:MFS_DISABLED)|(checked?MFS_CHECKED:0);SetMenuItemInfoW(p,pos,1,&info);
}
static void clean_label(LPCWSTR src,WCHAR *dst){
    int n=0;for(int i=0;src[i]&&src[i]!=L'\t'&&n<255;i++)if(src[i]!=L'&')dst[n++]=src[i];
    while(n&&(dst[n-1]==L' '||dst[n-1]==L'.'||dst[n-1]==0x2026))n--;dst[n]=0;
}
static BOOL label_eq(LPCWSTR a,LPCWSTR b){WCHAR x[256],y[256];clean_label(a,x);clean_label(b,y);return !lstrcmpiW(x,y);}
/* Compare both frame languages when finding native Shell commands. Never
   translate a live Shell menu or use the chosen application language as a verb. */
static BOOL frame_label_eq(LPCWSTR a,LPCWSTR b){
    if(label_eq(a,b))return 1;
    if((label_eq(a,L"Öffnen")&&label_eq(b,L"Open"))||(label_eq(a,L"Open")&&label_eq(b,L"Öffnen")))return 1;
    for(unsigned i=0;i<sizeof(ui_menu_labels)/sizeof(ui_menu_labels[0]);i++){
        const UiMenuLabel *m=&ui_menu_labels[i];
        if((label_eq(a,m->de)&&label_eq(b,m->en))||(label_eq(a,m->en)&&label_eq(b,m->de)))return 1;
    }return 0;
}
static BOOL find_menu_label(HMENU menu,LPCWSTR label,BOOL popup,BOOL recurse,HMENU *parent,UINT *position,MENUITEMINFOW *out){
    int n=GetMenuItemCount(menu);for(int i=0;i<n;i++){
        MENUITEMINFOW info;WCHAR text[256];if(!read_menu_item(menu,(UINT)i,&info,text,256))continue;
        if((info.hSubMenu!=NULL)==popup&&frame_label_eq(text,label)){if(parent)*parent=menu;if(position)*position=(UINT)i;if(out)*out=info;return 1;}
        if(recurse&&info.hSubMenu&&find_menu_label(info.hSubMenu,label,popup,recurse,parent,position,out))return 1;
    }return 0;
}
static BOOL native_valid(NativeMenu *m,UINT id){return m->cm&&id>=m->first&&id<m->limit&&id<=m->last;}
static void native_free(NativeMenu *m){
    if(m->root)DestroyMenu(m->root);if(m->ex)m->ex->v->base.Release((ContextMenu*)m->ex);if(m->cm)m->cm->v->Release(m->cm);
    NativeMenu zero={0};*m=zero;
}
static BOOL native_load(NativeMenu *m,ShellView *v,UINT scope,UINT first,UINT last){
    m->first=first;m->last=last;
    if(FAILED(v->v->GetItemObject(v,scope,&IID_IContextMenu,(void**)&m->cm))||!m->cm){native_free(m);return 0;}
    m->root=CreatePopupMenu();if(!m->root){native_free(m);return 0;}
    HRESULT hr=m->cm->v->QueryContextMenu(m->cm,m->root,0,first,last,CMF_CANRENAME|CMF_SYNCCASCADEMENU);
    if(FAILED(hr)){native_free(m);return 0;}
    m->limit=first+((UINT)hr&0xffffu);if(m->limit>last+1)m->limit=last+1;
    if(!FAILED(m->cm->v->QueryInterface(m->cm,&IID_IContextMenu3,(void**)&m->ex))&&m->ex)m->exversion=3;
    else if(!FAILED(m->cm->v->QueryInterface(m->cm,&IID_IContextMenu2,(void**)&m->ex))&&m->ex)m->exversion=2;
    return 1;
}
/* RemoveMenu preserves submenu ownership; SetMenuItemInfo(MIIM_SUBMENU)
   can destroy the old submenu on Windows. Transfer using remove/insert. */
static BOOL swap_popup(PopupSlot *slot,HMENU replacement,UINT state){
    MENUITEMINFOW original;WCHAR label[256];
    if(!read_menu_item(slot->parent,slot->pos,&original,label,256))return 0;
    MENUITEMINFOW changed=original;changed.hSubMenu=replacement;changed.fState=state;
    if(!RemoveMenu(slot->parent,slot->pos,MF_BYPOSITION))return 0;
    if(InsertMenuItemW(slot->parent,slot->pos,1,&changed))return 1;
    /* Restore the removed item if insertion fails. */
    InsertMenuItemW(slot->parent,slot->pos,1,&original);return 0;
}
static void clear_native_menus(void){
    /* Restore any hidden menu entries before using saved popup positions. */
    if(!restore_hidden_view())return;
    /* Restore all persistent fallback submenus before freeing transferred HMENUs. */
    BOOL restored=1;
    for(UINT i=0;i<sizeof(popup_slots)/sizeof(popup_slots[0]);i++){
        PopupSlot *s=&popup_slots[i];if(!s->attached)continue;
        if(swap_popup(s,s->fallback,MFS_DISABLED)){DestroyMenu(s->attached);s->attached=NULL;}else restored=0;
    }
    if(!restored)return; /* retain native owner-draw state if detachment failed */
    native_free(&bg_menu);native_free(&sel_menu);menu_slot=-1;menu_focus=NULL;menu_tree_item=NULL;details_native_id=customize_native_id=0;
    for(UINT i=0;i<sizeof(bindings)/sizeof(bindings[0]);i++)bindings[i].native_id=0;
}
static void attach_native_popup(PopupSlot *s,LPCWSTR label){
    if(!bg_menu.root||!s->fallback||s->attached)return;
    HMENU source;UINT pos;MENUITEMINFOW found;
    if(!find_menu_label(bg_menu.root,label,1,0,&source,&pos,&found))return;
    if(!RemoveMenu(source,pos,MF_BYPOSITION))return;
    if(swap_popup(s,found.hSubMenu,found.fState))s->attached=found.hSubMenu;else DestroyMenu(found.hSubMenu);
}
static FolderView2 *current_folder_view2(void){
    FolderView2 *f=NULL;if(valid(active)&&!tabs[active].archive&&tabs[active].browser)tabs[active].browser->v->GetCurrentView(tabs[active].browser,&IID_IFolderView2,(void**)&f);return f;
}
#include "rename.inc"
static void invert_selection(void){
    FolderView2 *f=current_folder_view2();if(!f)return;FolderView *base=(FolderView*)f;int count_items=0;
    if(!FAILED(f->v->base.ItemCount(base,SVGIO_ALLVIEW,&count_items)))for(int i=0;i<count_items;i++){
        PIDL pidl=NULL;DWORD state=0;if(!FAILED(f->v->base.Item(base,i,&pidl))&&pidl){if(!FAILED(f->v->GetSelectionState(f,pidl,&state)))f->v->base.SelectItem(base,i,(state&SVSI_SELECT)?0:SVSI_SELECT);CoTaskMemFree(pidl);}
    }
    f->v->base.Release(base);
}
static const UINT view_ids[]={28749,28751,28750,28752,28753,28747,28748,28754};
static void change_view_size(UINT index){
    if(index>=VIEW_COUNT)return;
    cancel_view_wheel_steps(active);
    set_pane_view(active,view_modes[index],view_sizes[index],1);
}
static UINT view_checked(UINT mode,int size){
    return mode?view_ids[view_index(mode,size)]:0;
}
#include "details_dialog.inc"
#include "group_menu.inc"
static UINT native_command_label(NativeMenu *m,HMENU root,LPCWSTR label,BOOL recurse){
    MENUITEMINFOW info;
    if(!root||!find_menu_label(root,label,0,recurse,NULL,NULL,&info)||!native_valid(m,info.wID)||(info.fState&MFS_DISABLED))return 0;
    return info.wID;
}
/* Bind the very same IContextMenu instance and numeric command that the
   native folder-background menu exposes. Never synthesize a file operation. */
static UINT native_history_command(NativeMenu *m,BOOL redo){
    if(!m->root||!m->cm)return 0;UINT fallback=0;
    for(int i=0;i<GetMenuItemCount(m->root);i++){
        MENUITEMINFOW info;WCHAR label[256],clean[256];
        if(!read_menu_item(m->root,(UINT)i,&info,label,256)||info.hSubMenu||(info.fType&MF_SEPARATOR)||(info.fState&MFS_DISABLED)||!native_valid(m,info.wID))continue;
        UINT offset=info.wID-m->first;WCHAR verb[256]={0};
        HRESULT hr=m->cm->v->GetCommandString(m->cm,offset,4,NULL,(char*)verb,256);verb[255]=0;
        if(hr==S_OK&&!lstrcmpiW(verb,redo?L"redo":L"undo"))return info.wID;
        char ansi[256]={0};hr=m->cm->v->GetCommandString(m->cm,offset,0,NULL,ansi,256);ansi[255]=0;
        if(hr==S_OK&&history_verb_ascii(ansi,redo))return info.wID;
        clean_label(label,clean);if(!fallback&&history_caption(clean,redo))fallback=info.wID;
    }return fallback;
}
static void update_language_menu_checks(void);
static void prepare_menu(void){
    if(menu_preparing||menu_command_running||closing)return;
    menu_preparing=1;clear_native_menus();if(hidden_view_count||bg_menu.cm||sel_menu.cm){menu_preparing=0;return;}menu_focus=GetFocus();sync_pane(menu_focus);menu_slot=active;
    if(menu_focus==tree_host)menu_tree_item=tree_next(NULL,TVGN_CARET);
    BOOL has_view=valid(active)&&!tabs[active].archive&&tabs[active].browser&&!tabs[active].busy;
    BOOL text_edit=has_view&&is_edit(menu_focus);int selection=0;UINT mode=0;int size=0;BOOL has_view2=0,has_folder_view=0;
    if(has_view){
        FolderView *f=current_folder_view();if(f){has_folder_view=1;f->v->ItemCount(f,SVGIO_SELECTION,&selection);f->v->GetCurrentViewMode(f,&mode);f->v->Release(f);}
        FolderView2 *f2=current_folder_view2();if(f2){has_view2=1;f2->v->GetViewModeAndIconSize(f2,&mode,&size);f2->v->base.Release((FolderView*)f2);}
        ShellView *v=current_view();if(v){native_load(&bg_menu,v,SVGIO_BACKGROUND,MENU_BG_FIRST,MENU_BG_LAST);if(selection>0&&!text_edit)native_load(&sel_menu,v,SVGIO_SELECTION,MENU_SEL_FIRST,MENU_SEL_LAST);v->v->Release(v);}
    }
    /* Resolve ordinary native commands by original localized captions.
       History is an exception: prefer dispatch to the real desktop view. */
    BOOL desktop_history_ready=has_view&&desktop_history_view()!=NULL;
    DWORD actions=selection_actions(menu_focus,selection);
    for(UINT i=0;i<sizeof(bindings)/sizeof(bindings[0]);i++){
        MenuBinding *b=&bindings[i];NativeMenu *m=b->selected?&sel_menu:&bg_menu;HMENU p;UINT pos;WCHAR text[256];MENUITEMINFOW original,found;BOOL enabled=0,checked=0;
        DWORD flag=b->id==28689?SFGAO_CANDELETE:b->id==28691?SFGAO_HASPROPSHEET:0;
        if(flag&&menu_focus==tree_host){
            menu_state(b->id,(actions&flag)!=0,0);continue;
        }
        if(b->id==28699||b->id==28704){
            /* The frame's Edit > Undo/Redo is Windows file history even
               when the address edit retained focus. Text Ctrl+Z is separate. */
            b->native_id=native_history_command(&bg_menu,b->id==28704);
            menu_state(b->id,has_view&&(desktop_history_ready||b->native_id!=0),0);continue;
        }
        if(m->root&&find_menu_id(menu_root,b->id,&p,&pos,NULL)&&read_menu_item(p,pos,&original,text,256)&&find_menu_label(m->root,b->id==ID_OPEN?L"Öffnen":text,0,1,NULL,NULL,&found)&&native_valid(m,found.wID)){
            b->native_id=found.wID;enabled=!(found.fState&MFS_DISABLED)||(actions&flag);checked=(found.fState&MFS_CHECKED)!=0;
        }
        /* Standard canonical verbs remain available for selection actions even
           when shell extensions provide a different localized caption. */
        if(!b->native_id&&selection>0&&!text_edit&&((b->id>=28688&&b->id<=28691)||b->id==28696||b->id==28697||b->id==ID_OPEN))enabled=1;
        if(text_edit&&(b->id==28696||b->id==28697||b->id==28698||b->id==28699))enabled=1;
        menu_state(b->id,enabled,checked);
    }
    menu_state(28690,(actions&SFGAO_CANRENAME)!=0,0);
    if(menu_focus!=tree_host&&archive_is_active(active))menu_state(28691,!tabs[active].pending_archive&&archive_selected_count(tabs[active].archive)>0,0);
    /* The German caption differs between the frame and context menu.
       Resolve explicit commands before transferring the native submenus. */
    details_native_id=native_command_label(&bg_menu,bg_menu.root,L"Details auswählen",1);
    if(!details_native_id)details_native_id=native_command_label(&bg_menu,bg_menu.root,L"Choose Details",1);
    /* Win7's Sort by > More has the same Choose Details command (28723)
       in the original resource. Do not bind a random More from other menus. */
    if(!details_native_id&&bg_menu.root){MENUITEMINFOW sort;
        if(find_menu_label(bg_menu.root,L"Sortieren nach",1,0,NULL,NULL,&sort))details_native_id=native_command_label(&bg_menu,sort.hSubMenu,L"Mehr",0);
        else if(find_menu_label(bg_menu.root,L"Sort by",1,0,NULL,NULL,&sort))details_native_id=native_command_label(&bg_menu,sort.hSubMenu,L"More",0);
    }
    customize_native_id=native_command_label(&bg_menu,bg_menu.root,L"Ordner anpassen",0);
    if(!customize_native_id)customize_native_id=native_command_label(&bg_menu,bg_menu.root,L"Diesen Ordner anpassen",0);
    if(!customize_native_id)customize_native_id=native_command_label(&bg_menu,bg_menu.root,L"Customize this folder",0);
    menu_state(28723,(has_view&&(details_native_id||can_choose_details()))||(archive_is_active(active)&&!tabs[active].pending_archive),0);
    menu_state(28722,has_view&&(customize_native_id||filesystem_folder()),0);
    for(UINT i=0;i<3;i++){
        PopupSlot *p=&popup_slots[i];MENUITEMINFOW info;WCHAR text[256];
        if(read_menu_item(p->parent,p->pos,&info,text,256))attach_native_popup(p,text);
    }
    attach_group_popup(&popup_slots[3],has_view);
    BOOL filesystem=0;if(has_view){DWORD attr=GetFileAttributesW(tabs[active].path);filesystem=attr!=0xffffffffu&&(attr&0x10u);}
    if(!popup_slots[0].attached){MENUITEMINFOW info={0};info.cbSize=sizeof(info);info.fMask=MIIM_STATE;info.fState=filesystem?0:MFS_DISABLED;SetMenuItemInfoW(popup_slots[0].parent,popup_slots[0].pos,1,&info);menu_state(ID_NEW_FOLDER,filesystem,0);}
    menu_state(28705,has_folder_view||text_edit,0);menu_state(28706,has_view2&&!text_edit,0);
    menu_state(ID_SCROLL_CURSOR,1,scroll_under_cursor);
    menu_state(ID_SHOW_TABBAR,1,tabbar_visible);
    UINT checked=view_checked(mode,size);for(UINT i=0;i<8;i++)menu_state(view_ids[i],has_folder_view&&(has_view2||i>=3),view_ids[i]==checked);
    menu_state(41474,1,status_visible);menu_state(33104,has_view,0);menu_state(41249,has_view,0);menu_state(41250,has_view,0);menu_state(40994,has_view,0);menu_state(41504,has_view,0);
    update_language_menu_checks();
    hide_unavailable_view_items();
    if(mainwin)DrawMenuBar(mainwin);menu_preparing=0;
}
static void update_language_menu_checks(void){
    menu_state(ID_LANGUAGE_DE,1,!ui_english);menu_state(ID_LANGUAGE_EN,1,ui_english);
}
static void localize_frame_menu(void){
    for(unsigned i=0;i<sizeof(ui_menu_labels)/sizeof(ui_menu_labels[0]);i++){
        const UiMenuLabel *entry=&ui_menu_labels[i];HMENU parent;UINT pos;MENUITEMINFOW info;
        if(find_menu_id(menu_root,entry->id,&parent,&pos,&info)){
            info.fMask=MIIM_STRING;info.dwTypeData=(LPWSTR)(ui_english?entry->en:entry->de);
            SetMenuItemInfoW(parent,pos,1,&info);
        }
    }
    update_language_menu_checks();
}
static BOOL install_menu(HWND h){
    menu_root=LoadMenuIndirectW(original_menu_template);if(!menu_root)return 0;
    MENUITEMINFOW view_info;
    if(!find_menu_id(menu_root,32896,NULL,NULL,&view_info)||!view_info.hSubMenu){DestroyMenu(menu_root);menu_root=NULL;return 0;}
    view_menu=view_info.hSubMenu;
    /* Rename only the frame command; keep matching the Shell's original Open verb. */
    HMENU file_menu=NULL;UINT open_pos=0;MENUITEMINFOW open_info={0},tools_info;
    if(!find_menu_id(menu_root,ID_OPEN,&file_menu,&open_pos,&open_info)||!find_menu_id(menu_root,32960,NULL,NULL,&tools_info)||!tools_info.hSubMenu){DestroyMenu(menu_root);menu_root=NULL;return 0;}
    open_info.fMask=MIIM_STRING;open_info.dwTypeData=(LPWSTR)L"Mit explorer.exe öffnen";
    if(!SetMenuItemInfoW(file_menu,open_pos,1,&open_info)){DestroyMenu(menu_root);menu_root=NULL;return 0;}
    if(!AppendMenuW(tools_info.hSubMenu,MF_STRING,ID_SCROLL_CURSOR,L"Fenster unter Cursor scrollen")||
       !AppendMenuW(tools_info.hSubMenu,MF_STRING,ID_SHOW_TABBAR,L"Tab-Leiste anzeigen")){
        DestroyMenu(menu_root);menu_root=NULL;return 0;
    }
    /* Keep AQS help and About, but remove the obsolete Windows Help entry. */
    MENUITEMINFOW help_info,help_item={0};
    help_item.cbSize=sizeof(help_item);help_item.fMask=MIIM_ID|MIIM_STRING|MIIM_STATE|MIIM_FTYPE;
    help_item.wID=ID_AQS_HELP;help_item.dwTypeData=(LPWSTR)L"&AQS-Suchfilter – Hilfe...";
    if(!find_menu_id(menu_root,33024,NULL,NULL,&help_info)||!help_info.hSubMenu||
       !InsertMenuItemW(help_info.hSubMenu,0,1,&help_item)||
       !InsertMenuItemW(help_info.hSubMenu,1,1,&(MENUITEMINFOW){.cbSize=sizeof(MENUITEMINFOW),.fMask=MIIM_FTYPE,.fType=MF_SEPARATOR})){
        DestroyMenu(menu_root);menu_root=NULL;return 0;
    }
    HMENU language=CreatePopupMenu();
    if(!language||!AppendMenuW(language,MF_STRING,ID_LANGUAGE_DE,L"Deutsch")||
       !AppendMenuW(language,MF_STRING,ID_LANGUAGE_EN,L"Englisch")){
        if(language)DestroyMenu(language);DestroyMenu(menu_root);menu_root=NULL;return 0;
    }
    MENUITEMINFOW lang={0};lang.cbSize=sizeof(lang);lang.fMask=MIIM_ID|MIIM_STRING|MIIM_SUBMENU;
    lang.wID=ID_LANGUAGE_MENU;lang.dwTypeData=(LPWSTR)L"Sprache";lang.hSubMenu=language;
    if(!InsertMenuItemW(tools_info.hSubMenu,GetMenuItemCount(tools_info.hSubMenu),1,&lang)){
        DestroyMenu(language);DestroyMenu(menu_root);menu_root=NULL;return 0;
    }
    menu_state(ID_SCROLL_CURSOR,1,scroll_under_cursor);
    menu_state(ID_SHOW_TABBAR,1,tabbar_visible);
    for(UINT i=0;i<sizeof(popup_slots)/sizeof(popup_slots[0]);i++){
        PopupSlot *p=&popup_slots[i];MENUITEMINFOW info;
        const LPCWSTR labels[]={L"Neu",L"Anordnen nach",L"Sortieren nach",L"Gruppieren nach"};
        if((!find_menu_id(menu_root,p->id,&p->parent,&p->pos,&info)&&!find_menu_label(menu_root,labels[i],1,1,&p->parent,&p->pos,&info))||!info.hSubMenu){DestroyMenu(menu_root);menu_root=NULL;return 0;}p->fallback=info.hSubMenu;
    }
    localize_frame_menu();
    if(!SetMenu(h,menu_root)){DestroyMenu(menu_root);menu_root=NULL;return 0;}return 1;
}
static BOOL contains_popup(HMENU parent,HMENU child){
    if(!parent||!child)return 0;if(parent==child)return 1;
    int n=GetMenuItemCount(parent);for(int i=0;i<n;i++){MENUITEMINFOW info;if(read_menu_item(parent,(UINT)i,&info,NULL,0)&&info.hSubMenu&&contains_popup(info.hSubMenu,child))return 1;}return 0;
}
static BOOL forward_menu_message(UINT m,WPARAM w,LPARAM l,LRESULT *result){
    if(!menu_loop||!bg_menu.ex)return 0;
    if(m==WM_INITMENUPOPUP||m==WM_UNINITMENUPOPUP||m==WM_MENUCHAR){
        HMENU sub=(HMENU)(m==WM_MENUCHAR?l:w);BOOL is_native=0;
        for(UINT i=0;i<3;i++)if(contains_popup(popup_slots[i].attached,sub)){is_native=1;break;}
        if(!is_native)return 0;
    }else if((m==WM_DRAWITEM||m==WM_MEASUREITEM)&&w!=0)return 0;
    HRESULT hr=E_FAIL;if(bg_menu.exversion==3)hr=bg_menu.ex->v->HandleMenuMsg2(bg_menu.ex,m,w,l,result);
    else if(bg_menu.exversion==2&&m!=WM_MENUCHAR)hr=bg_menu.ex->v->HandleMenuMsg(bg_menu.ex,m,w,l);
    return hr==S_OK;
}
static HRESULT invoke_native_at(NativeMenu *m,UINT id,int slot){
    if(!native_valid(m,id)||slot!=active||!valid(active))return E_FAIL;
    CMINVOKECOMMANDINFO ci={0};ci.cbSize=sizeof(ci);ci.hwnd=mainwin;ci.lpVerb=(const char*)(UINT_PTR)(id-m->first);ci.nShow=SW_SHOW;
    TypeEdit edit={0};if(id==details_native_id&&m==&bg_menu)edit=begin_type_edit(&tabs[slot]);
    menu_command_running=1;HRESULT hr=m->cm->v->InvokeCommand(m->cm,&ci);menu_command_running=0;
    end_type_edit(edit,!FAILED(hr));
    if(FAILED(hr))set_status(active,L"Befehl ist für die aktuelle Auswahl nicht verfügbar.");
    return hr;
}
static HRESULT invoke_native(NativeMenu *m,UINT id){return invoke_native_at(m,id,menu_slot);}
/* Send the command to the real Windows desktop Shell view, which owns
   the session-wide file history. A local context menu is only a fallback
   when dispatch to the desktop could not be queued. Never dispatch twice. */
static BOOL invoke_history(BOOL redo){
    if(!valid(active)||archive_is_active(active)||tabs[active].busy)return 1;
    int slot=active;
    if(desktop_history_dispatch(redo))return 1;
    NativeMenu m={0};ShellView *v=current_view();
    menu_command_running=1;if(v){native_load(&m,v,SVGIO_BACKGROUND,MENU_BG_FIRST,MENU_BG_LAST);v->v->Release(v);}menu_command_running=0;
    UINT cmd=native_history_command(&m,redo);
    if(cmd)invoke_native_at(&m,cmd,slot);else set_status(slot,L"Windows-Dateiverlauf ist nicht erreichbar oder kein Vorgang verfügbar.");
    native_free(&m);return 1;
}
static BOOL original_menu_command(UINT id){
    if(group_menu_command(id))return 1;
    if(id>=MENU_BG_FIRST&&id<=MENU_BG_LAST){invoke_native(&bg_menu,id);return 1;}
    if(id>=MENU_SEL_FIRST&&id<=MENU_SEL_LAST){invoke_native(&sel_menu,id);return 1;}
    if(id==28699||id==28704)return invoke_history(id==28704);
    HWND focus=menu_focus;if(!focus||!IsWindow(focus)||!IsWindowVisible(focus)||pane_for_window(focus)!=active)focus=GetFocus();
    if(is_edit(focus)){
        UINT msg=id==28696?WM_CUT:id==28697?WM_COPY:id==28698?WM_PASTE:id==28689?WM_CLEAR:0;
        if(msg){SendMessageW(focus,msg,0,0);return 1;}
        if(id==28705){SendMessageW(focus,EM_SETSEL,0,-1);return 1;}
    }
    for(UINT i=0;i<sizeof(bindings)/sizeof(bindings[0]);i++)if(bindings[i].id==id&&bindings[i].native_id){invoke_native(bindings[i].selected?&sel_menu:&bg_menu,bindings[i].native_id);return 1;}
    for(UINT i=0;i<8;i++)if(id==view_ids[i]){change_view_size(i);return 1;}
    switch(id){
    case 40993:SendMessageW(mainwin,WM_CLOSE,0,0);break;
    case 28688:shell_verb(SVGIO_SELECTION,"link");break;
    case 28689:shell_verb(SVGIO_SELECTION,"delete");break;
    case 28691:shell_verb(SVGIO_SELECTION,"properties");break;
    case 28696:shell_verb(SVGIO_SELECTION,"cut");break;
    case 28697:shell_verb(SVGIO_SELECTION,"copy");break;
    case 28698:shell_verb(SVGIO_BACKGROUND,"paste");break;
    case 28705:select_all();break;
    case 28706:invert_selection();break;
    case 28723:if(can_choose_details())choose_details();else if(!details_native_id||FAILED(invoke_native(&bg_menu,details_native_id)))choose_details();break;
    case 28722:if(!customize_native_id||FAILED(invoke_native(&bg_menu,customize_native_id)))customize_folder();break;
    case 41474:status_visible=!status_visible;ShowWindow(statusbar,status_visible?SW_SHOW:SW_HIDE);layout();break;
    case 41249:navigate(SBSP_NAVIGATEBACK);break;
    case 41250:navigate(SBSP_NAVIGATEFORWARD);break;
    case 40994:navigate(SBSP_PARENT);break;
    case 41504:refresh_view();break;
    case 41089:WNetConnectionDialog(mainwin,1);break;
    case 41090:WNetDisconnectDialog(mainwin,1);break;
    case 41096:open_control(L"/name Microsoft.SyncCenter");break;
    case 41251:open_control(L"/name Microsoft.FolderOptions");break;
    case 41218:ShellAboutW(mainwin,L"Explorer2",L"Explorer2",LoadIconW(instance,(LPCWSTR)(UINT_PTR)1));break;
    default:return 0;
    }return 1;
}
