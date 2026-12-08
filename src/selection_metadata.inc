/* Native Windows property handlers, read on dedicated worker apartments.
   The UI obtains only the selected item's identity; it never opens media. */
#include "metadata_format.h"
/* PROPVARIANT x64 layout: 8-byte type/reserved header, 16-byte union.
   Only scalar unsigned types and the allocated LPWSTR form are consumed. */
typedef struct {
    unsigned short vt,res1,res2,res3;
    union {unsigned long long u64;unsigned long u32;unsigned short u16;unsigned char u8;LPWSTR text;void *p;unsigned long long padding[2];} value;
} MetaVariant;
_Static_assert(sizeof(MetaVariant)==24&&__builtin_offsetof(MetaVariant,value)==8,"PROPVARIANT x64 ABI");
typedef struct MetaStore MetaStore;
typedef struct {
    HRESULT (WINAPI *QueryInterface)(MetaStore*,const GUID*,void**);
    ULONG (WINAPI *AddRef)(MetaStore*);
    ULONG (WINAPI *Release)(MetaStore*);
    HRESULT (WINAPI *GetCount)(MetaStore*,DWORD*);
    HRESULT (WINAPI *GetAt)(MetaStore*,DWORD,PropertyKey*);
    HRESULT (WINAPI *GetValue)(MetaStore*,const PropertyKey*,MetaVariant*);
} MetaStoreVtbl;
struct MetaStore {const MetaStoreVtbl *v;};
static const GUID IID_MetaStore={0x886d8eeb,0x8cf2,0x4446,{0x8d,0x02,0xcd,0xba,0x1d,0xbd,0xcf,0x99}};
static const GUID IID_MetaEnumIDList={0x000214f2,0,0,{0xc0,0,0,0,0,0,0,0x46}};
DLL HRESULT WINAPI SHGetPropertyStoreFromIDList(PIDL,DWORD,const GUID*,void**);
DLL HRESULT WINAPI PSGetPropertyKeyFromName(LPCWSTR,PropertyKey*);
DLL HRESULT WINAPI PropVariantClear(MetaVariant*);
static BOOL metadata_get(MetaStore *store,LPCWSTR name,MetaVariant *v){
    PropertyKey key;*v=(MetaVariant){0};
    return !FAILED(PSGetPropertyKeyFromName(name,&key))&&!FAILED(store->v->GetValue(store,&key,v));
}
static BOOL metadata_uint(MetaStore *store,LPCWSTR name,unsigned long long *out){
    MetaVariant v;BOOL ok=metadata_get(store,name,&v);*out=0;
    if(ok){switch(v.vt){case 21:*out=v.value.u64;break;case 19:*out=v.value.u32;break;case 18:*out=v.value.u16;break;case 17:*out=v.value.u8;break;default:ok=0;break;}}
    PropVariantClear(&v);return ok;
}
typedef struct {AsyncJob job;int slot;PIDL item;BOOL english;WCHAR text[META_TEXT_CAP];} MetaRequest;
typedef struct {int slot;PIDL item;MetaRequest *pending;WCHAR text[META_TEXT_CAP];} MetaSelection;
static MetaSelection meta_selection[2]={{.slot=-1},{.slot=-1}};
static void metadata_work(AsyncJob *base){
    MetaRequest *r=(MetaRequest*)base;MetaStore *store=NULL;r->text[0]=0;
    HRESULT hr=SHGetPropertyStoreFromIDList(r->item,0x50u,&IID_MetaStore,(void**)&store); /* BESTEFFORT | OPENSLOWITEM */
    if(FAILED(hr)||!store){if(store)store->v->Release(store);base->result=FAILED(hr)?hr:E_FAIL;return;}
    unsigned long long iw=0,ih=0,vw=0,vh=0,bits=0,duration=0,size=0;
    metadata_uint(store,L"System.Image.HorizontalSize",&iw);
    metadata_uint(store,L"System.Image.VerticalSize",&ih);
    metadata_uint(store,L"System.Video.FrameWidth",&vw);
    metadata_uint(store,L"System.Video.FrameHeight",&vh);
    metadata_uint(store,L"System.Media.Duration",&duration);
    if(vw||vh){metadata_uint(store,L"System.Video.TotalBitrate",&bits);if(!bits)metadata_uint(store,L"System.Video.EncodingBitrate",&bits);}
    else metadata_uint(store,L"System.Audio.EncodingBitrate",&bits);
    meta_dimensions_lang(r->text,META_TEXT_CAP,vw||vh?vw:iw,vw||vh?vh:ih,r->english);
    meta_bitrate(r->text,META_TEXT_CAP,bits);
    if(duration)meta_duration_lang(r->text,META_TEXT_CAP,duration,r->english);
    if(metadata_uint(store,L"System.Size",&size))meta_size_lang(r->text,META_TEXT_CAP,size,r->english);
    MetaVariant type;if(metadata_get(store,L"System.ItemTypeText",&type)&&type.vt==31&&type.value.text&&*type.value.text){meta_sep(r->text,META_TEXT_CAP);meta_append(r->text,META_TEXT_CAP,type.value.text);}
    PropVariantClear(&type);store->v->Release(store);base->result=S_OK;
}
static void metadata_dispose(AsyncJob *base){MetaRequest *r=(MetaRequest*)base;if(r->item)CoTaskMemFree(r->item);CoTaskMemFree(r);}
static void metadata_finish(AsyncJob *base){
    MetaRequest *r=(MetaRequest*)base;MetaSelection *s=&meta_selection[r->slot&1];
    if(s->pending!=r)return;
    s->pending=NULL;
    if(closing||s->slot!=r->slot||!visible(r->slot)||!s->item||!ILIsEqual(s->item,r->item))return;
    if(!FAILED(base->result)){lstrcpynW(s->text,r->text,META_TEXT_CAP);InvalidateRect(statusbar,NULL,0);}
}
static void metadata_clear(MetaSelection *s){
    if(s->pending)async_cancel(&s->pending->job);s->pending=NULL;
    if(s->item)CoTaskMemFree(s->item);s->item=NULL;s->slot=-1;s->text[0]=0;
}
static void reset_selection_metadata(int slot){
    if(slot<0)return;int side=slot&1;
    if(meta_selection[side].slot==slot){metadata_clear(&meta_selection[side]);details_selected[side]=-1;if(statusbar&&!closing)InvalidateRect(statusbar,NULL,0);}
}
/* IShellItemArray supplies an absolute PIDL. Older providers may instead
   support only IEnumIDList; that yields child PIDLs relative to the view. */
static PIDL metadata_selected_item(FolderView *v,Pane *t){
    DropItemArray *a=NULL;PIDL full=NULL;
    HRESULT hr=v->v->Items(v,SVGIO_SELECTION,&IID_DropItemArray,(void**)&a);
    if(!FAILED(hr)&&a){DWORD count=0;ShellItem *item=NULL;
        if(!FAILED(a->v->GetCount(a,&count))&&count==1&&!FAILED(a->v->GetItemAt(a,0,&item))&&item)SHGetIDListFromObject(item,&full);
        if(item)item->v->Release(item);
    }
    if(a)a->v->Release(a);
    if(full)return full;
    if(!t->location)return NULL;NavEnum *e=NULL;
    hr=v->v->Items(v,SVGIO_SELECTION,&IID_MetaEnumIDList,(void**)&e);
    if(!FAILED(hr)&&e){PIDL child=NULL;ULONG n=0;
        if(!FAILED(e->v->Next(e,1,&child,&n))&&n==1&&child)full=ILCombine(t->location,child);
        if(child)CoTaskMemFree(child);
    }
    if(e)e->v->Release(e);return full;
}
/* Ownership of item transfers here. Each selection is read once, not every
   100 ms. Deselecting or switching views invalidates late worker results. */
static BOOL metadata_observe(int slot,PIDL item){
    MetaSelection *s=&meta_selection[slot&1];
    if(s->slot==slot&&((!s->item&&!item)||(s->item&&item&&ILIsEqual(s->item,item)))){if(item)CoTaskMemFree(item);return 0;}
    metadata_clear(s);s->slot=slot;s->item=item;
    if(!item)return 1;
    MetaRequest *r=CoTaskMemAlloc(sizeof(*r));if(!r)return 1;
    *r=(MetaRequest){0};r->slot=slot;r->english=ui_english;r->item=ILClone(item);if(!r->item){CoTaskMemFree(r);return 1;}
    r->job.lane=ASYNC_METADATA;r->job.work=metadata_work;r->job.finish=metadata_finish;r->job.dispose=metadata_dispose;
    s->pending=r;async_submit(&r->job);return 1;
}
