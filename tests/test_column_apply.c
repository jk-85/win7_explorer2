/* Tests the actual column application routine with a mock IColumnManager. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef int BOOL,HRESULT;
typedef unsigned UINT,DWORD;
#define S_OK 0
#define E_FAIL (-1)
#define FAILED(h) ((h)<0)
#define DD_CM_VISIBLE_STATE 1u
#define DD_CM_FIXEDWIDTH 2u
#define DD_CM_STATE 16u
#define DD_CM_WIDTH 1u
typedef struct {UINT id;} PropertyKey;
typedef struct {UINT dwMask,dwState,uWidth;} ColumnInfo;
typedef struct {PropertyKey key;ColumnInfo info;BOOL checked;UINT width;BOOL width_edited;} ColumnRow;
typedef struct ColumnManager ColumnManager;
typedef struct {HRESULT (*SetColumns)(ColumnManager*,const PropertyKey*,UINT);HRESULT (*SetColumnInfo)(ColumnManager*,const PropertyKey*,const ColumnInfo*);} CMVtbl;
struct ColumnManager {const CMVtbl *v;};
typedef struct {ColumnRow *rows,*original;PropertyKey *keys;UINT count;ColumnManager *cm;} DetailsDialog;
static BOOL key_equal(const PropertyKey*a,const PropertyKey*b){return a->id==b->id;}
#include "column_apply.inc"
static UINT order[5],n_order,order_calls,info_calls;
static ColumnInfo written[6];
static BOOL fail_columns,fail_info;
static HRESULT set_columns(ColumnManager *cm,const PropertyKey*keys,UINT n){(void)cm;order_calls++;if(fail_columns)return E_FAIL;n_order=n;for(UINT i=0;i<n;i++)order[i]=keys[i].id;return S_OK;}
static HRESULT set_info(ColumnManager *cm,const PropertyKey *k,const ColumnInfo *info){(void)cm;info_calls++;if(fail_info)return E_FAIL;written[k->id]=*info;return S_OK;}
static void clear(void){n_order=order_calls=info_calls=0;memset(written,0,sizeof(written));fail_info=fail_columns=0;}
int main(void){
    CMVtbl vt={set_columns,set_info};ColumnManager cm={&vt};
    ColumnRow orig[]={{{1},{0,1|8,240},1,240,0},{{2},{0,1|2,100},1,100,0},{{3},{0,1,160},1,160,0},{{4},{0,0,0},0,160,0},{{5},{0,0,130},0,130,0}};
    ColumnRow rows[5];memcpy(rows,orig,sizeof(rows));PropertyKey keys[5];DetailsDialog d={rows,orig,keys,5,&cm};
    assert(apply_columns(&d,rows,0)==S_OK&&!order_calls&&!info_calls); /* OK without edits */
    rows[2].width=250;rows[2].width_edited=1;
    assert(apply_columns(&d,rows,0)==S_OK&&!order_calls&&info_calls==1&&written[3].dwMask==DD_CM_WIDTH&&written[3].uWidth==250);
    clear();rows[1].checked=0;rows[3].checked=1;rows[3].width=175;rows[3].width_edited=1;
    ColumnRow tmp=rows[3];rows[3]=rows[2];rows[2]=tmp;
    assert(apply_columns(&d,rows,0)==S_OK&&order_calls==1&&n_order==3&&order[0]==1&&order[1]==4&&order[2]==3);
    assert((written[1].dwState&9)==9&&written[1].uWidth==240);
    assert(!(written[2].dwState&1)&&!(written[2].dwMask&DD_CM_WIDTH));
    assert(written[4].uWidth==175&&(written[4].dwState&1));
    assert(written[3].uWidth==250);
    clear();fail_columns=1;assert(FAILED(apply_columns(&d,rows,0))&&order_calls==1&&!info_calls);
    clear();fail_info=1;assert(FAILED(apply_columns(&d,rows,0))&&order_calls==1&&info_calls==1);
    clear();assert(apply_columns(&d,orig,1)==S_OK&&order_calls==1&&n_order==3&&order[0]==1&&order[1]==2&&order[2]==3);
    assert(written[3].uWidth==160&&written[4].uWidth==(UINT)-1&&written[5].uWidth==130);
    clear();for(int i=0;i<5;i++)rows[i].checked=0;assert(FAILED(apply_columns(&d,rows,0))&&!order_calls&&!info_calls);
    puts("Column-model tests passed: unchanged OK, width-only, show/hide, ordering, fixed widths, failures and rollback.");
    return 0;
}
