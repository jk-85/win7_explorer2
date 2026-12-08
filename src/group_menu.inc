/* Build the Group by submenu from the active view's column properties.
   Use Shell-localized column captions; the controls owned by Explorer2 use
   the selected UI language. Grouping by Type never shows the Type column. */
typedef struct GroupPropertyDescription GroupPropertyDescription;
typedef struct {
    void *QueryInterface,*AddRef;
    ULONG (WINAPI *Release)(GroupPropertyDescription*);
    void *GetPropertyKey,*GetCanonicalName,*GetPropertyType,*GetDisplayName,*GetEditInvitation;
    HRESULT (WINAPI *GetTypeFlags)(GroupPropertyDescription*,DWORD,DWORD*);
} GroupPropertyDescriptionVtbl;
struct GroupPropertyDescription {const GroupPropertyDescriptionVtbl *v;};
static const GUID IID_GroupPropertyDescription={0x6f79d558,0x3e96,0x4549,{0xa1,0xd1,0x7d,0x75,0xd2,0x28,0x88,0x14}};
DLL HRESULT WINAPI PSGetPropertyDescription(const PropertyKey*,const GUID*,void**);
static BOOL groupable_property(const PropertyKey *key){
    GroupPropertyDescription *p=NULL;DWORD flags=0;
    if(FAILED(PSGetPropertyDescription(key,&IID_GroupPropertyDescription,(void**)&p))||!p)return 1; /* legacy Shell columns */
    HRESULT hr=p->v->GetTypeFlags(p,8u,&flags);p->v->Release(p);
    return FAILED(hr)||(flags&8u)!=0;
}
typedef struct {PropertyKey key;WCHAR label[80];} GroupMenuOption;
static GroupMenuOption group_menu_options[GROUP_MENU_LIMIT];
static UINT group_menu_count;
static GroupPreference group_menu_current;
static DWORD group_menu_epoch;
static void append_group_option(HMENU menu,ColumnManager *cm,const PropertyKey *key){
    if(group_menu_count>=GROUP_MENU_LIMIT||type_key_equal(key,&no_group_key))return;
    for(UINT j=0;j<group_menu_count;j++)if(type_key_equal(key,&group_menu_options[j].key))return;
    BOOL current=type_key_equal(key,&group_menu_current.key);
    if(!current&&!groupable_property(key))return;
    ColumnInfo info={.cbSize=sizeof(info),.dwMask=8u};
    if(FAILED(cm->v->GetColumnInfo(cm,key,&info))||!info.wszName[0])return;
    info.wszName[79]=0;
    /* Avoid duplicate captions for aliases, e.g. System.ItemType and
       System.ItemTypeText. Keep the currently selected property reachable. */
    for(UINT j=0;j<group_menu_count;j++)if(!lstrcmpiW(info.wszName,group_menu_options[j].label)&&!current)return;
    WCHAR label[160];UINT n=0;
    for(UINT j=0;info.wszName[j];j++){if(info.wszName[j]==L'&')label[n++]=L'&';label[n++]=info.wszName[j];}label[n]=0;
    if(AppendMenuW(menu,MF_STRING|(current?MFS_CHECKED:0),GROUP_MENU_FIRST+group_menu_count,label)){
        GroupMenuOption *o=&group_menu_options[group_menu_count++];o->key=*key;lstrcpynW(o->label,info.wszName,80);
    }
}
static void attach_group_popup(PopupSlot *slot,BOOL has_view){
    group_menu_count=0;
    if(!has_view||!slot->fallback||slot->attached)return;
    Pane *t=&tabs[menu_slot];FolderView2 *f=current_folder_view2();if(!f)return;
    BOOL available=get_group_preference(f,&group_menu_current);f->v->base.Release((FolderView*)f);
    if(!available)return;
    HMENU popup=CreatePopupMenu();if(!popup)return;
    BOOL grouped=!group_is_none(&group_menu_current);
    if(!AppendMenuW(popup,MF_STRING|(grouped?0:MFS_CHECKED),GROUP_MENU_NONE,ui_text(L"Keine"))){DestroyMenu(popup);return;}
    ColumnManager *cm=pane_column_manager(t->browser);
    if(cm){
        UINT n=0;PropertyKey *keys=column_keys(cm,2u,&n);
        if(grouped)append_group_option(popup,cm,&group_menu_current.key);
        if(keys){for(UINT i=0;i<n;i++)append_group_option(popup,cm,&keys[i]);CoTaskMemFree(keys);}
        HMENU more=CreatePopupMenu();if(more){
            UINT start=group_menu_count;keys=column_keys(cm,1u,&n);
            if(keys){for(UINT i=0;i<n;i++)append_group_option(more,cm,&keys[i]);CoTaskMemFree(keys);}
            if(start==group_menu_count||!AppendMenuW(popup,MF_POPUP,(UINT_PTR)more,ui_text(L"Mehr..."))){DestroyMenu(more);group_menu_count=start;}
        }
        cm->v->Release(cm);
    }
    AppendMenuW(popup,MF_SEPARATOR,0,NULL);
    AppendMenuW(popup,MF_STRING|(grouped?(group_menu_current.ascending?MFS_CHECKED:0):MFS_DISABLED),GROUP_MENU_ASC,ui_text(L"Aufsteigend"));
    AppendMenuW(popup,MF_STRING|(grouped?(!group_menu_current.ascending?MFS_CHECKED:0):MFS_DISABLED),GROUP_MENU_DESC,ui_text(L"Absteigend"));
    group_menu_epoch=t->type_epoch;
    if(swap_popup(slot,popup,0))slot->attached=popup;else{DestroyMenu(popup);group_menu_count=0;}
}
static BOOL group_menu_command(UINT id){
    if(id!=GROUP_MENU_NONE&&id!=GROUP_MENU_ASC&&id!=GROUP_MENU_DESC&&(id<GROUP_MENU_FIRST||id>GROUP_MENU_LAST))return 0;
    /* A stale menu must not modify another folder, tab or pane. */
    if(!popup_slots[3].attached||menu_slot!=active||!valid(active)||!visible(active))return 1;
    Pane *t=&tabs[active];if(t->busy||t->archive||!t->browser||t->type_epoch!=group_menu_epoch)return 1;
    GroupPreference g=group_menu_current;
    if(id==GROUP_MENU_NONE)g=(GroupPreference){.ascending=1};
    else if(id==GROUP_MENU_ASC||id==GROUP_MENU_DESC){if(group_is_none(&g))return 1;g.ascending=id==GROUP_MENU_ASC;}
    else {UINT index=id-GROUP_MENU_FIRST;if(index>=group_menu_count)return 1;g.key=group_menu_options[index].key;}
    remember_ordinary_view(t);
    menu_command_running=1;
    HRESULT hr=apply_group_preference(t->browser,&g,1,is_computer_path(t->path));
    if(!FAILED(hr)){
        sync_type_columns(t);remember_ordinary_view(t);
        if(!save_group_preference(t->view_state_key,&g))set_status(active,L"Die Einstellung konnte nicht gespeichert werden. Sie gilt nur bis zum Beenden.");
    }else set_status(active,L"Gruppierung ist für diese Ansicht nicht verfügbar.");
    menu_command_running=0;
    return 1;
}
