/* Live language change. Never rebuild a browser, tree, tab or archive list:
   only change owned captions and redraw the existing controls. */
static void localize_control_tip(HWND control,LPCWSTR text,BOOL button){
    if(!control)return;
    if(button)SetWindowTextW(control,ui_text(text));
    if(tooltip){TOOLINFOW ti={0};ti.cbSize=sizeof(ti);ti.uFlags=TTF_IDISHWND;ti.hwnd=mainwin;ti.uId=(UINT_PTR)control;ti.lpszText=(LPWSTR)ui_text(text);
        SendMessageW(tooltip,TTM_UPDATETIPTEXTW,0,(LPARAM)&ti);}
}
static void localize_archive_view(int slot){
    ArchiveView *v=tabs[slot].archive;if(!v)return;
    static const LPCWSTR columns[]={L"Name",L"Größe",L"Typ"};
    for(int col=0;col<(v->type_visible?3:2);col++){ArcLVColumn c={0};c.mask=4u;c.text=(LPWSTR)ui_text(columns[col]);
        SendMessageW(v->list,ARC_LVM_FIRST+96u,col,(LPARAM)&c); /* LVM_SETCOLUMNW */
    }
    archive_update_type_text(v);InvalidateRect(v->list,NULL,1);
    v->shown_progress=-1;archive_progress_show(slot);
}
static void change_language(BOOL english){
    if(closing)return;
    if(ui_english==english){
        /* Also persist an explicit choice of the current system default. */
        if(!save_language_preference())MessageBoxW(mainwin,ui_text(L"Die Einstellung konnte nicht gespeichert werden. Sie gilt nur bis zum Beenden."),app_title,MB_OK|MB_ICONWARNING);
        return;
    }
    /* Detach all borrowed native menus before editing only frame labels. */
    clear_native_menus();if(hidden_view_count||bg_menu.cm||sel_menu.cm)return;
    close_view_popup();
    BOOL refresh[MAX_PANES]={0};
    for(int i=0;i<MAX_PANES;i++)if(valid(i)&&tabs[i].address&&!tabs[i].editing){
        LPCWSTR old=display_address(&tabs[i]);
        GetWindowTextW(tabs[i].address,address_display_check,PATH_CAP);
        refresh[i]=!lstrcmpW(old,address_display_check);
    }
    menu_command_running=1;
    ui_english=english;
    localize_frame_menu();DrawMenuBar(mainwin);
    TCITEMW plus={0};plus.mask=TCIF_TEXT;plus.pszText=(LPWSTR)ui_text(L"Neu...");
    SendMessageW(tabbar,TCM_SETITEMW,(WPARAM)count,(LPARAM)&plus);
    localize_control_tip(splitter,tip_splitter,0);localize_control_tip(tree_splitter,tip_tree_splitter,0);
    for(int i=0;i<MAX_PANES;i++)if(valid(i)){
        Pane *t=&tabs[i];localize_control_tip(t->back,tip_back,1);localize_control_tip(t->forward,tip_forward,1);
        localize_control_tip(t->up,tip_up,1);localize_control_tip(t->new_folder_button,tip_new_folder,1);localize_control_tip(t->view_button,tip_view,1);
        if(t->search){SendMessageW(t->search,EM_SETCUEBANNER,0,(LPARAM)ui_text(L"Suchen"));SendMessageW(t->search_box,0x1703u,0,(LPARAM)ui_text(L"Suchen"));}
        /* Only replace an intact display address. Preserve partial paths,
           active searches, selection, and ongoing asynchronous jobs. */
        if(refresh[i]){t->updating=1;SetWindowTextW(t->address,display_address(t));t->updating=0;}
        if(t->browser)t->browser->v->SetEmptyText(t->browser,ui_text(L"Dieser Ordner ist leer."));
        localize_archive_view(i);update_label(i);reset_selection_metadata(i);
    }
    if(favorites_root){localize_favorite_node(favorites_root);
        for(HANDLE h=tree_next(favorites_root,TVGN_CHILD);h;h=tree_next(h,TVGN_NEXT))localize_favorite_node(h);}
    /* Reformat both count parts even if the numeric values did not change. */
    int old_counts[2]={displayed_counts[0],displayed_counts[1]};
    displayed_counts[0]=displayed_counts[1]=-100;
    if(valid(active)){for(int i=0;i<2;i++)if(old_counts[i]!=-100)set_count_part(i,old_counts[i]);status_message(tabs[active].status?tabs[active].status:ready);}
    else status_message(ready);
    InvalidateRect(statusbar,NULL,0);InvalidateRect(tabbar,NULL,0);sync_tree_scroll();
    BOOL saved=save_language_preference();menu_command_running=0;
    update_item_counts();update_details_selection();
    if(!saved)MessageBoxW(mainwin,ui_text(L"Die Einstellung konnte nicht gespeichert werden. Sie gilt nur bis zum Beenden."),app_title,MB_OK|MB_ICONWARNING);
}
