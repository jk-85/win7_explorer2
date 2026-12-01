#ifndef EXPLORER2_COLUMN_MANAGER_H
#define EXPLORER2_COLUMN_MANAGER_H
typedef struct {GUID fmtid;DWORD pid;} PropertyKey;
typedef struct {DWORD cbSize,dwMask,dwState;UINT uWidth,uDefaultWidth,uIdealWidth;WCHAR wszName[80];} ColumnInfo;
typedef struct ColumnManager ColumnManager;
typedef struct {
    HRESULT (WINAPI *QueryInterface)(ColumnManager*,const GUID*,void**);
    ULONG (WINAPI *AddRef)(ColumnManager*);
    ULONG (WINAPI *Release)(ColumnManager*);
    HRESULT (WINAPI *SetColumnInfo)(ColumnManager*,const PropertyKey*,const ColumnInfo*);
    HRESULT (WINAPI *GetColumnInfo)(ColumnManager*,const PropertyKey*,ColumnInfo*);
    HRESULT (WINAPI *GetColumnCount)(ColumnManager*,UINT,UINT*);
    HRESULT (WINAPI *GetColumns)(ColumnManager*,UINT,PropertyKey*,UINT);
    HRESULT (WINAPI *SetColumns)(ColumnManager*,const PropertyKey*,UINT);
} ColumnManagerVtbl;
struct ColumnManager {const ColumnManagerVtbl *v;};
static const GUID IID_IColumnManager={0xd8ec27bb,0x3f3b,0x4042,{0xb1,0x0a,0x4a,0xcf,0xd9,0x24,0xd4,0x53}};
_Static_assert(sizeof(PropertyKey)==20&&sizeof(ColumnInfo)==184,"IColumnManager ABI");
#endif
