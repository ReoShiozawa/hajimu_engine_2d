#ifndef ENG_SKETCH_H
#define ENG_SKETCH_H
/* 物理世界・文書の精密値とは独立した2D表示変換。論理pixelが単位。 */
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    double anchor_world[2],anchor_screen[2];
    double pixels_per_unit, rotation_degrees;
    bool y_up;
} ENG_SketchView;
#define ENG_SKETCH_MAX_POINTS 262144u
bool eng_sketch_valid(const ENG_SketchView*);
bool eng_sketch_to_screen(const ENG_SketchView*,const double world[2],double screen[2]);
bool eng_sketch_to_world(const ENG_SketchView*,const double screen[2],double world[2]);
/* 全点検証後に出力。入力/出力同一配列も可。中途失敗時は出力を変更しない。 */
bool eng_sketch_points(const ENG_SketchView*,const double* input,uint32_t count,bool inverse,double* output);
bool eng_sketch_pan(const ENG_SketchView*,double dx,double dy,ENG_SketchView* output);
bool eng_sketch_zoom(const ENG_SketchView*,const double screen_anchor[2],double factor,ENG_SketchView* output);
typedef struct {
    /* 2本の補助線、中央の寸法線、各端2本の矢印線。すべて表示論理px。 */
    double segments[7][4],label_center[2];
} ENG_SketchDimension;
bool eng_sketch_dimension(const double screen_a[2],const double screen_b[2],double offset,
                          double arrow_length,ENG_SketchDimension*);
bool eng_sketch_crosshair(double width,double height,double x,double y,double lines[8]);
#ifdef __cplusplus
}
#endif
#endif
