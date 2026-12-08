/* Select the requested preset using the documented Shell view interfaces.
   Use the mode-only operation for List/Details/Tiles/Content; explicit icon
   sizes are only needed for the four icon presets. The small-icons preset
   can be represented as FVM_SMALLICON or as FVM_ICON with 16-pixel icons.
   The alternate path is also available for a Shell which reports success
   before a requested mode has actually appeared. */
static HRESULT request_native_view(Browser *b,UINT mode,int size,BOOL alternate){
    FolderView2 *f=NULL;HRESULT hr=E_FAIL;
    if(!FAILED(b->v->GetCurrentView(b,&IID_IFolderView2,(void**)&f))&&f){
        FolderView *base=(FolderView*)f;
        if(mode==2&&size>=0){
            UINT first=alternate?1u:2u,second=alternate?2u:1u;
            hr=f->v->SetViewModeAndIconSize(f,first,size);
            if(FAILED(hr))hr=f->v->SetViewModeAndIconSize(f,second,size);
        }else if(size>=0){
            hr=f->v->SetViewModeAndIconSize(f,mode,size);
        }else if(alternate){
            hr=f->v->SetViewModeAndIconSize(f,mode,-1);
            if(FAILED(hr))hr=f->v->base.SetCurrentViewMode(base,mode);
        }else{
            hr=f->v->base.SetCurrentViewMode(base,mode);
            if(FAILED(hr))hr=f->v->SetViewModeAndIconSize(f,mode,-1);
        }
        f->v->base.Release(base);return hr;
    }
    FolderView *base=NULL;
    if(!FAILED(b->v->GetCurrentView(b,&IID_IFolderView,(void**)&base))&&base){
        hr=base->v->SetCurrentViewMode(base,mode);base->v->Release(base);
    }
    return hr;
}
