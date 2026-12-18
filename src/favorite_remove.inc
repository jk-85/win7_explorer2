/* The queued action carries a copy of the exact source filename from Links,
   never a resolved target PIDL, a display label, or a stale TreeView handle. */
#define FAVORITE_MB_YESNO 4u
#define FAVORITE_MB_ICONQUESTION 0x20u
#define FAVORITE_MB_DEFBUTTON2 0x100u
#define FAVORITE_IDYES 6
#define FAVORITE_DELETE_LABEL L"&Löschen"
#define TREE_RENAME_COMMAND 0x7102u
#define TREE_RENAME_LABEL UI(L"&Umbenennen",L"Rena&me")
static WCHAR favorite_removal_path[PATH_CAP];
static BOOL confirm_favorite_removal(LPCWSTR message){
    return MessageBoxW(mainwin,ui_text(message),ui_text(L"Favorit entfernen"),FAVORITE_MB_YESNO|FAVORITE_MB_ICONQUESTION|FAVORITE_MB_DEFBUTTON2)==FAVORITE_IDYES;
}
static void favorite_remove_error(void){
    MessageBoxW(mainwin,ui_text(L"Der Favorit konnte nicht entfernt werden. Möglicherweise wurde der Eintrag geändert oder der Zugriff verweigert."),ui_text(L"Favorit entfernen"),MB_OK|MB_ICONWARNING);
}
static BOOL remove_favorite(const FavoriteSource *source){
    if(source->kind==FAVORITE_SHORTCUT){
        LPWSTR directory=links_directory();
        BOOL path_ok=favorite_build_source_path(favorite_removal_path,PATH_CAP,directory,source->filename);
        if(directory)CoTaskMemFree(directory);
        if(!path_ok||!favorite_can_delete(source,GetFileAttributesW(favorite_removal_path))){favorite_remove_error();return 0;}
        if(!confirm_favorite_removal(ui_text(L"Diese Favoritenverknüpfung dauerhaft löschen?\n\nDer Zielordner und seine Dateien bleiben unverändert.")))return 0;
        /* Revalidate after the modal confirmation. DeleteFileW cannot delete
           directories and does not dereference a shortcut or symbolic link. */
        if(!favorite_can_delete(source,GetFileAttributesW(favorite_removal_path))||!DeleteFileW(favorite_removal_path)){favorite_remove_error();return 0;}
    }else if(favorite_can_hide(source)){
        if(!confirm_favorite_removal(ui_text(L"Diesen Eintrag aus den Favoriten entfernen?\n\nEs werden keine Ordner oder Dateien gelöscht.")))return 0;
        if(source->kind==FAVORITE_HIDE_ONLY&&!favorite_write_hidden(favorite_hidden_files_key,source->filename)){favorite_remove_error();return 0;}
    }else{favorite_remove_error();return 0;}
    /* If a default shortcut is removed, don't immediately synthesize the
       corresponding virtual fallback. A real shortcut can be added again. */
    if(!favorite_hide_default(source->priority))
        MessageBoxW(mainwin,ui_text(L"Der Favorit wurde entfernt. Die Ausblendung des Standard-Eintrags konnte aber nicht dauerhaft gespeichert werden."),ui_text(L"Favorit entfernen"),MB_OK|MB_ICONWARNING);
    return 1;
}
static void finish_favorite_removal(const FavoriteSource *source){
    if(closing)return;
    forget_removed_favorite(source);
    /* Refresh only an open Links/Favorites view. Never navigate its target. */
    if(valid(active)){int root=root_of(active);for(int i=root;i<=root+1;i++)if(valid(i)&&tabs[i].favorite_view)refresh_pane(i);}
    request_favorite_refresh();request_tree_sync();update_item_counts();
}
/* An unavailable target still has a local shortcut. Return a rename request
   to the tree after closing the popup and releasing the navigation guard. */
static BOOL run_favorite_context(FavoriteSource source,POINT point){
    if(closing||mutating||navigation_depth||menu_loop||menu_preparing||menu_command_running||!valid(active))return 0;
    if(source.kind!=FAVORITE_SHORTCUT&&!favorite_can_hide(&source))return 0;
    navigation_depth++;
    HMENU popup=CreatePopupMenu();BOOL removed=0,rename=0;
    if(popup){
        if(AppendMenuW(popup,MF_STRING,1,ui_text(FAVORITE_DELETE_LABEL))){
            BOOL editable=source.kind!=FAVORITE_SYNTHETIC&&favorite_safe_filename(source.filename);
            if(editable)AppendMenuW(popup,MF_STRING,TREE_RENAME_COMMAND,TREE_RENAME_LABEL);
            UINT choice=TrackPopupMenu(popup,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,point.x,point.y,0,mainwin,NULL);
            rename=editable&&choice==TREE_RENAME_COMMAND;
            if(choice==1&&!closing){menu_command_running=1;removed=remove_favorite(&source);menu_command_running=0;}
        }
        DestroyMenu(popup);
    }
    navigation_depth--;
    if(removed)finish_favorite_removal(&source);
    return rename;
}
