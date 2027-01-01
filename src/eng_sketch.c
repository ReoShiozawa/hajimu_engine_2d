#include "eng_sketch.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define PI 3.14159265358979323846264338327950288
static bool within(double x,double limit) {return isfinite(x)&&fabs(x)<=limit;}
static bool point_ok(const double p[2],double limit) {return p&&within(p[0],limit)&&within(p[1],limit);}
bool eng_sketch_valid(const ENG_SketchView* v) {
    return v&&point_ok(v->anchor_world,1e15)&&point_ok(v->anchor_screen,1e12)&&
           v->pixels_per_unit>=1e-9&&v->pixels_per_unit<=1e9&&within(v->rotation_degrees,360);
}
typedef struct {double c,s,sign;} Basis;
static Basis basis(const ENG_SketchView* v) {
    double a=v->rotation_degrees*PI/180;
    return (Basis){cos(a),sin(a),v->y_up?-1:1};
}
static bool transform(const ENG_SketchView* v,const Basis b,const double p[2],bool inv,double out[2]) {
    if(!out||!point_ok(p,inv?1e12:1e15))return false;
    double x,y;
    if(inv) {
        double u=(p[0]-v->anchor_screen[0])/v->pixels_per_unit;
        double z=b.sign*(p[1]-v->anchor_screen[1])/v->pixels_per_unit;
        x=v->anchor_world[0]+(b.c*u+b.s*z);
        y=v->anchor_world[1]+(-b.s*u+b.c*z);
    } else {
        // 近傍原点を先に引き、大きな設計原点由来の不要な丸めを防ぐ。
        double dx=p[0]-v->anchor_world[0],dy=p[1]-v->anchor_world[1];
        x=v->anchor_screen[0]+v->pixels_per_unit*(b.c*dx-b.s*dy);
        y=v->anchor_screen[1]+b.sign*v->pixels_per_unit*(b.s*dx+b.c*dy);
    }
    double result[]={x,y};if(!point_ok(result,inv?1e15:1e12))return false;
    memcpy(out,result,sizeof(result));return true;
}
bool eng_sketch_to_screen(const ENG_SketchView* v,const double p[2],double out[2]) {
    return eng_sketch_valid(v)&&transform(v,basis(v),p,false,out);
}
bool eng_sketch_to_world(const ENG_SketchView* v,const double p[2],double out[2]) {
    return eng_sketch_valid(v)&&transform(v,basis(v),p,true,out);
}
bool eng_sketch_points(const ENG_SketchView* v,const double* in,uint32_t n,bool inverse,double* out) {
    if(!eng_sketch_valid(v)||n>ENG_SKETCH_MAX_POINTS||(n&&(!in||!out)))return false;
    if(!n)return true;
    size_t bytes=(size_t)n*2*sizeof(double);
    double* tmp=malloc(bytes);if(!tmp)return false;
    Basis b=basis(v);
    bool ok=true;
    for(uint32_t i=0;i<n&&ok;++i)ok=transform(v,b,in+2*i,inverse,tmp+2*i);
    if(ok)memmove(out,tmp,bytes);
    free(tmp);return ok;
}
bool eng_sketch_pan(const ENG_SketchView* v,double dx,double dy,ENG_SketchView* out) {
    if(!eng_sketch_valid(v)||!out||!within(dx,1e12)||!within(dy,1e12))return false;
    ENG_SketchView next=*v;next.anchor_screen[0]+=dx;next.anchor_screen[1]+=dy;
    if(!eng_sketch_valid(&next))return false;*out=next;return true;
}
bool eng_sketch_zoom(const ENG_SketchView* v,const double p[2],double factor,ENG_SketchView* out) {
    if(!eng_sketch_valid(v)||!point_ok(p,1e12)||!out||!(factor>=.001&&factor<=1000))return false;
    // 投影をpixel基準で拡縮し、アンカーのworld逆変換による余計な丸めを避ける。
    ENG_SketchView next=*v;next.pixels_per_unit*=factor;
    for(int k=0;k<2;++k)next.anchor_screen[k]=p[k]+factor*(v->anchor_screen[k]-p[k]);
    if(!eng_sketch_valid(&next))return false;*out=next;return true;
}
static void segment(double dst[4],double a,double b,double c,double d) {
    dst[0]=a;dst[1]=b;dst[2]=c;dst[3]=d;
}
bool eng_sketch_dimension(const double a[2],const double b[2],double offset,double arrow,
                          ENG_SketchDimension* out) {
    if(!out||!point_ok(a,1e9)||!point_ok(b,1e9)||!within(offset,1e6)||!(arrow>=.25&&arrow<=128))return false;
    double dx=b[0]-a[0],dy=b[1]-a[1],dist=hypot(dx,dy);
    if(!(dist>=1e-6))return false;
    double ux=dx/dist,uy=dy/dist,nx=-uy,ny=ux;
    double x1=a[0]+offset*nx,y1=a[1]+offset*ny,x2=b[0]+offset*nx,y2=b[1]+offset*ny;
    double sign=offset<0?-1:1,extension=4*sign;
    ENG_SketchDimension d;
    segment(d.segments[0],a[0],a[1],x1+extension*nx,y1+extension*ny);
    segment(d.segments[1],b[0],b[1],x2+extension*nx,y2+extension*ny);
    segment(d.segments[2],x1,y1,x2,y2);
    double tip=(dist>=2*arrow)?arrow:-arrow,half=arrow*.40;
    segment(d.segments[3],x1,y1,x1+tip*ux+half*nx,y1+tip*uy+half*ny);
    segment(d.segments[4],x1,y1,x1+tip*ux-half*nx,y1+tip*uy-half*ny);
    segment(d.segments[5],x2,y2,x2-tip*ux+half*nx,y2-tip*uy+half*ny);
    segment(d.segments[6],x2,y2,x2-tip*ux-half*nx,y2-tip*uy-half*ny);
    d.label_center[0]=(x1+x2)*.5+8*sign*nx;
    d.label_center[1]=(y1+y2)*.5+8*sign*ny;
    *out=d;return true;
}
bool eng_sketch_crosshair(double w,double h,double x,double y,double out[8]) {
    if(!out||!(w>0&&w<=16384&&h>0&&h<=16384&&x>=0&&x<=w&&y>=0&&y<=h))return false;
    double result[]={0,y,w,y,x,0,x,h};memcpy(out,result,sizeof(result));return true;
}
