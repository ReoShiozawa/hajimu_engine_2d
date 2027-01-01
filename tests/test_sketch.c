#include "eng_sketch.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#define MUST(x) do{if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1;}}while(0)
static int close2(const double a[2],const double b[2],double eps) {
    return fabs(a[0]-b[0])<=eps && fabs(a[1]-b[1])<=eps;
}
int main(void) {
    ENG_SketchView view={{1e9,-1e9},{64,48},8,0,true};
    double w[]={1e9+.125,-1e9+.25},screen[2],unproject[2];
    MUST(eng_sketch_to_screen(&view,w,screen)&&close2(screen,(double[]){65,46},0));
    MUST(eng_sketch_to_world(&view,screen,unproject)&&close2(unproject,w,0));
    for(int i=-180;i<=180;i+=45)for(int up=0;up<2;++up) {
        view.rotation_degrees=i;view.y_up=up;
        for(int j=0;j<256;++j) {
            double p[]={1e9+(j-128)*.125,-1e9+((j*37)%256-128)*.25};
            MUST(eng_sketch_to_screen(&view,p,screen)&&eng_sketch_to_world(&view,screen,unproject));
            MUST(close2(p,unproject,1.2e-7));
            ENG_SketchView next;
            MUST(eng_sketch_zoom(&view,screen,3.25,&next)&&eng_sketch_to_screen(&next,p,unproject));
            MUST(close2(screen,unproject,1e-9));
            MUST(eng_sketch_pan(&next,4,-8,&next)&&eng_sketch_to_screen(&next,p,unproject));
            MUST(close2((double[]){screen[0]+4,screen[1]-8},unproject,1e-9));
        }
    }
    double in[]={1e9,-1e9,NAN,0},out[]={1,2,3,4};
    MUST(!eng_sketch_points(&view,in,2,false,out)&&memcmp(out,(double[]){1,2,3,4},sizeof(out))==0);
    double a[]={1e9,-1e9,1e9+.125,-1e9+.25},b[4];
    MUST(eng_sketch_points(&view,a,2,false,b)&&eng_sketch_points(&view,b,2,true,b)&&memcmp(a,b,sizeof(a))==0);
    MUST(!eng_sketch_zoom(&view,screen,0,&view)&&!eng_sketch_points(&view,a,ENG_SKETCH_MAX_POINTS+1,false,b));
    ENG_SketchDimension dim;
    MUST(eng_sketch_dimension((double[]){8,20},(double[]){80,20},12,5,&dim));
    MUST(memcmp(dim.segments[2],(double[]){8,32,80,32},sizeof(dim.segments[2]))==0);
    MUST(close2(dim.label_center,(double[]){44,40},0));
    MUST(eng_sketch_dimension((double[]){8,20},(double[]){10,20},12,5,&dim)&&dim.segments[3][2]<8&&dim.segments[5][2]>10);
    MUST(!eng_sketch_dimension((double[]){1,1},(double[]){1,1},8,4,&dim));
    double cross[8];MUST(eng_sketch_crosshair(128,96,32,48,cross)&&memcmp(cross,(double[]){0,48,128,48,32,0,32,96},sizeof(cross))==0);
    printf("PASS 4,608 world/logical/zoom/pan groups, in-place batch, no partial failure, annotations/crosshair\n");return 0;
}
