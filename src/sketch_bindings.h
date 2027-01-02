#pragma once
#include "eng_sketch.h"
#include <math.h>
#include <stdlib.h>
/* JSON配列と数値ベクトルを明示的に受ける。デフォルト0への暗黙変換はしない。 */
static int sketch_length(const Value* a) {
    if(a->type==VALUE_ARRAY&&a->array.elements)return a->array.length;
    if(a->type==VALUE_NUMERIC_ARRAY&&a->numeric_array.data)return a->numeric_array.length;
    return -1;
}
static bool sketch_number(const Value* a,double* p) {
    if(!a||a->type!=VALUE_NUMBER||!isfinite(a->number))return false;
    *p=a->number;return true;
}
static bool sketch_values(const Value* a,double* p,int n) {
    if(sketch_length(a)!=n)return false;
    for(int i=0;i<n;++i) {
        if(a->type==VALUE_ARRAY) {
            if(!sketch_number(a->array.elements+i,p+i))return false;
        } else switch(a->numeric_array.dtype) {
            case NUMERIC_DTYPE_F64:p[i]=((double*)a->numeric_array.data)[i];break;
            case NUMERIC_DTYPE_F32:p[i]=((float*)a->numeric_array.data)[i];break;
            case NUMERIC_DTYPE_I32:p[i]=((int32_t*)a->numeric_array.data)[i];break;
            case NUMERIC_DTYPE_I64: {
                int64_t x=((int64_t*)a->numeric_array.data)[i];
                if(x<-9007199254740991LL||x>9007199254740991LL)return false;
                p[i]=(double)x;break;
            }
            default:return false;
        }
        if(!isfinite(p[i]))return false;
    }
    return true;
}
static bool read_view(const Value* a,ENG_SketchView* v) {
    double p[7];if(!sketch_values(a,p,7)||(p[6]!=0&&p[6]!=1))return false;
    *v=(ENG_SketchView){{p[0],p[1]},{p[2],p[3]},p[4],p[5],p[6]!=0};
    return eng_sketch_valid(v);
}
static Value sketch_result(const double* p,int n) {
    Value r=hajimu_numeric_from_f64_copy(p,n);
    return r.numeric_array.data?r:NUL;
}
static Value view_result(const ENG_SketchView* v) {
    double p[]={v->anchor_world[0],v->anchor_world[1],v->anchor_screen[0],v->anchor_screen[1],
                v->pixels_per_unit,v->rotation_degrees,v->y_up?1:0};
    return sketch_result(p,7);
}
static Value fn_スケッチ点列変換(int argc,Value* a) {
    ENG_SketchView v;
    if(argc!=3||!read_view(a,&v)||a[2].type!=VALUE_BOOL)return NUL;
    int n=sketch_length(a+1);
    if(n<0||n%2||(uint32_t)n>ENG_SKETCH_MAX_POINTS*2)return NUL;
    double* p=malloc((size_t)(n?n:1)*sizeof(double));
    if(!p)return NUL;
    bool ok=sketch_values(a+1,p,n)&&eng_sketch_points(&v,p,(uint32_t)n/2,a[2].boolean,p);
    Value r=ok?sketch_result(p,n):NUL;free(p);return r;
}
static Value fn_スケッチ平行移動(int argc,Value* a) {
    ENG_SketchView v,after;double dx,dy;
    if(argc!=3||!read_view(a,&v)||!sketch_number(a+1,&dx)||!sketch_number(a+2,&dy)||
       !eng_sketch_pan(&v,dx,dy,&after))return NUL;
    return view_result(&after);
}
static Value fn_スケッチ基準ズーム(int argc,Value* a) {
    ENG_SketchView v,after;double p[2],factor;
    if(argc!=3||!read_view(a,&v)||!sketch_values(a+1,p,2)||!sketch_number(a+2,&factor)||
       !eng_sketch_zoom(&v,p,factor,&after))return NUL;
    return view_result(&after);
}
static Value fn_スケッチ寸法表示線(int argc,Value* a) {
    double p[2],q[2],offset,arrow;ENG_SketchDimension d;
    if(argc!=4||!sketch_values(a,p,2)||!sketch_values(a+1,q,2)||!sketch_number(a+2,&offset)||
       !sketch_number(a+3,&arrow)||!eng_sketch_dimension(p,q,offset,arrow,&d))return NUL;
    double result[30];for(int i=0;i<7;++i)for(int k=0;k<4;++k)result[i*4+k]=d.segments[i][k];
    result[28]=d.label_center[0];result[29]=d.label_center[1];return sketch_result(result,30);
}
static Value fn_スケッチ十字補助線(int argc,Value* a) {
    double n[4],result[8];if(argc!=4)return NUL;
    for(int i=0;i<4;++i)if(!sketch_number(a+i,n+i))return NUL;
    return eng_sketch_crosshair(n[0],n[1],n[2],n[3],result)?sketch_result(result,8):NUL;
}
