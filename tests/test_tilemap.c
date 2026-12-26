#ifdef NDEBUG
#undef NDEBUG
#endif
#include "eng_2d.h"
#include <assert.h>
#include <stdio.h>

static ENG_MapID load(const char *path, const char *csv) {
    FILE* f = fopen(path, "wb"); assert(f); fputs(csv, f); assert(!fclose(f));
    return eng_map_load_csv(path, 16, 16);
}
int main(int argc, char** argv) {
    assert(argc == 2);
    ENG_MapID m = load(argv[1], "3"); assert(m);
    assert(eng_map_cols(m)==1 && eng_map_rows(m)==1 && eng_map_get(m,0,0)==3);
    assert(eng_map_get_tile_at_pixel(m,-0.5f,0)==-1);
    assert(!eng_map_overlaps_rect(m,-1,0,1,1));
    assert(eng_map_overlaps_rect(m,-0.5f,0,1,1));
    eng_map_destroy(m);
    m = load(argv[1], "1\r\n2\r\n3"); assert(m && eng_map_rows(m)==3 && eng_map_get(m,0,2)==3);
    eng_map_destroy(m);
    m = load(argv[1],"1, -2\n3, +4\n"); assert(m && eng_map_get(m,1,0)==-2 && eng_map_get(m,1,1)==4);
    eng_map_destroy(m);
    assert(!load(argv[1],"1,2\n3")); assert(!load(argv[1],"")); assert(!load(argv[1],"1,"));
    int floor_tiles[]={0,0,1,1};
    m=eng_map_create(floor_tiles,2,2,16,16);
    ENG_Physics* world=eng_phys_create(0,0);
    ENG_BodyID hero=eng_body_create(world,ENG_BODY_DYNAMIC,2,11,4,4);
    eng_body_set_vel(world,hero,1,2); eng_phys_update(world,1);
    eng_map_resolve_body(m,world,hero);
    assert(eng_body_x(world,hero)==3 && eng_body_y(world,hero)==12);
    assert(eng_body_on_ground(world,hero) && eng_body_vy(world,hero)==0);
    eng_phys_destroy(world); eng_map_destroy(m);
    puts("tile-map tests passed"); return 0;
}
