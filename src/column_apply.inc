/* Shared, mock-testable column application logic. Uses the ColumnRow /
   DetailsDialog / IColumnManager types declared by the host. */
static BOOL visible_order_changed(const DetailsDialog *d,ColumnRow *rows){
    UINT original=0;
    for(UINT i=0;i<d->count;i++)if(rows[i].checked){
        while(original<d->count&&!d->original[original].checked)original++;
        if(original>=d->count||!key_equal(&rows[i].key,&d->original[original].key))return 1;
        original++;
    }
    while(original<d->count&&!d->original[original].checked)original++;
    return original!=d->count;
}
static HRESULT apply_columns(DetailsDialog *d,ColumnRow *rows,BOOL force_order){
    BOOL reset=force_order||visible_order_changed(d,rows);
    UINT n=0;
    for(UINT i=0;i<d->count;i++)if(rows[i].checked)d->keys[n++]=rows[i].key;
    if(!n)return E_FAIL;
    HRESULT hr=S_OK;
    if(reset){hr=d->cm->v->SetColumns(d->cm,d->keys,n);if(FAILED(hr))return hr;}
    for(UINT i=0;i<d->count;i++){
        ColumnRow *r=&rows[i];ColumnInfo info=r->info;
        BOOL was_visible=(info.dwState&DD_CM_VISIBLE_STATE)!=0;
        info.dwMask=0;
        /* SetColumns resets column state. Restore visible/hidden flags and
           preserve the original non-visibility flags. Reapply widths for
           visible or formerly visible columns, and explicit width edits. */
        if(reset&&(r->checked||was_visible||info.dwState)){
            info.dwMask|=DD_CM_STATE;
            if(r->checked)info.dwState|=DD_CM_VISIBLE_STATE;else info.dwState&=~DD_CM_VISIBLE_STATE;
        }
        if(!(info.dwState&DD_CM_FIXEDWIDTH)&&(r->width_edited||(reset&&(r->checked||was_visible||force_order)))){
            if(r->width_edited)info.uWidth=r->width;
            else if(!info.uWidth&&(r->checked||force_order))info.uWidth=(UINT)-1; /* CM_WIDTH_USEDEFAULT */
            if(info.uWidth)info.dwMask|=DD_CM_WIDTH;
        }
        if(info.dwMask){hr=d->cm->v->SetColumnInfo(d->cm,&r->key,&info);if(FAILED(hr))return hr;}
    }
    return S_OK;
}
