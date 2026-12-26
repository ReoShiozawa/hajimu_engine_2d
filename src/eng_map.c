/**
 * src/eng_map.c — CSV タイルマップ実装
 *
 * Copyright (c) 2026 Reo Shiozawa — MIT License
 */
#include "eng_2d.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <limits.h>

/* Keep a single map within 64 MiB on supported (32-bit int) targets. */
#define MAP_CELL_LIMIT (16u * 1024u * 1024u)

#define MAX_MAPS 16

typedef struct {
    int*  tiles;
    int   cols, rows;
    int   tile_w, tile_h;
    bool  used;
} TileMap;

static TileMap g_maps[MAX_MAPS];

static TileMap* get_map(ENG_MapID id) {
    if (id == 0 || id > MAX_MAPS) return NULL;
    return g_maps[id-1].used ? &g_maps[id-1] : NULL;
}

ENG_MapID eng_map_create(const int* tiles, int cols, int rows,
                          int tile_w, int tile_h) {
    if (!tiles || cols <= 0 || rows <= 0 || tile_w <= 0 || tile_h <= 0 ||
        (size_t)cols > MAP_CELL_LIMIT / (size_t)rows) return 0;
    for (int i = 0; i < MAX_MAPS; ++i) {
        if (!g_maps[i].used) {
            TileMap* m = &g_maps[i];
            m->tiles  = malloc(sizeof(int) * cols * rows);
            if (!m->tiles) return 0;
            memcpy(m->tiles, tiles, sizeof(int) * cols * rows);
            m->cols   = cols;
            m->rows   = rows;
            m->tile_w = tile_w;
            m->tile_h = tile_h;
            m->used   = true;
            return (ENG_MapID)(i + 1);
        }
    }
    fprintf(stderr, "[eng_2d] タイルマップスロット満杯\n");
    return 0;
}

ENG_MapID eng_map_load_csv(const char* path, int tile_w, int tile_h) {
    if (!path || tile_w <= 0 || tile_h <= 0) return 0;
    FILE* f = fopen(path, "rb");
    if (!f) return 0;
    size_t used = 0, capacity = 0;
    int *values = NULL, cols = 0, rows = 0, width = 0, c = fgetc(f);
    ENG_MapID id = 0;

    /* Read one integer at a time. Commit a row only after its width is known. */
    for (;;) {
        while (c == ' ' || c == '\t') c = fgetc(f);
        bool negative = c == '-';
        if (negative || c == '+') c = fgetc(f);
        if (c < '0' || c > '9') goto done;
        unsigned int magnitude = 0, limit = negative ? (unsigned)INT_MAX + 1u : (unsigned)INT_MAX;
        do {
            unsigned digit = (unsigned)(c - '0');
            if (magnitude > (limit - digit) / 10u) goto done;
            magnitude = magnitude * 10u + digit;
            c = fgetc(f);
        } while (c >= '0' && c <= '9');
        if (used == MAP_CELL_LIMIT) goto done;
        if (used == capacity) {
            size_t next = capacity ? capacity * 2u : 64u;
            int* larger = realloc(values, next * sizeof(*values));
            if (!larger) goto done;
            values = larger; capacity = next;
        }
        values[used++] = negative ? (magnitude == (unsigned)INT_MAX + 1u
                        ? INT_MIN : -(int)magnitude) : (int)magnitude;
        ++width;
        while (c == ' ' || c == '\t') c = fgetc(f);
        if (c == ',') { c = fgetc(f); continue; }
        if (c == '\r') { c = fgetc(f); if (c != '\n') goto done; }
        if (c != '\n' && c != EOF) goto done;
        if (!cols) cols = width;
        if (cols != width) goto done;
        ++rows;
        width = 0;
        if (c == EOF || (c = fgetc(f)) == EOF) break;
    }
    if (!ferror(f)) id = eng_map_create(values, cols, rows, tile_w, tile_h);
done:
    free(values);
    fclose(f);
    return id;
}

void eng_map_destroy(ENG_MapID id) {
    TileMap* m = get_map(id);
    if (m) { free(m->tiles); memset(m, 0, sizeof(*m)); }
}

int   eng_map_cols(ENG_MapID id)     { TileMap* m=get_map(id); return m?m->cols:0; }
int   eng_map_rows(ENG_MapID id)     { TileMap* m=get_map(id); return m?m->rows:0; }
int   eng_map_tile_w(ENG_MapID id)   { TileMap* m=get_map(id); return m?m->tile_w:0; }
int   eng_map_tile_h(ENG_MapID id)   { TileMap* m=get_map(id); return m?m->tile_h:0; }
float eng_map_pixel_w(ENG_MapID id)  { TileMap* m=get_map(id); return m?(float)m->cols * m->tile_w:0; }
float eng_map_pixel_h(ENG_MapID id)  { TileMap* m=get_map(id); return m?(float)m->rows * m->tile_h:0; }

int eng_map_get(ENG_MapID id, int col, int row) {
    TileMap* m = get_map(id);
    if (!m || col<0 || row<0 || col>=m->cols || row>=m->rows) return -1;
    return m->tiles[row * m->cols + col];
}
void eng_map_set(ENG_MapID id, int col, int row, int tile_idx) {
    TileMap* m = get_map(id);
    if (!m || col<0 || row<0 || col>=m->cols || row>=m->rows) return;
    m->tiles[row * m->cols + col] = tile_idx;
}

bool eng_map_overlaps_rect(ENG_MapID id, float x, float y, float w, float h) {
    TileMap* m = get_map(id);
    if (!m || !isfinite(x) || !isfinite(y) || !isfinite(w) || !isfinite(h)
        || w <= 0 || h <= 0) return false;
    /* Intersect the half-open rectangle with the map before converting to tile indices. */
    double left = fmax(0, x), top = fmax(0, y);
    double right = fmin((double)m->cols*m->tile_w, (double)x+w);
    double bottom = fmin((double)m->rows*m->tile_h, (double)y+h);
    if (left >= right || top >= bottom) return false;
    int c0 = (int)(left / m->tile_w), r0 = (int)(top / m->tile_h);
    int c1 = (int)ceil(right / m->tile_w)-1, r1 = (int)ceil(bottom / m->tile_h)-1;
    for (int r = r0; r <= r1; ++r)
        for (int c = c0; c <= c1; ++c) {
            int ti = eng_map_get(id, c, r);
            if (ti > 0) return true;
        }
    return false;
}

/* Resolve on grid boundaries instead of stepping one pixel at a time. */
extern float eng_body_previous_y(ENG_Physics*, ENG_BodyID);
extern void eng_body_set_tile_grounded(ENG_Physics*, ENG_BodyID);
static bool push_axis(ENG_MapID id, const TileMap* m, bool horizontal,
                      float *x, float *y, float w, float h, float velocity) {
    if (!eng_map_overlaps_rect(id,*x,*y,w,h)) return false;
    float *pos = horizontal ? x : y;
    double extent = horizontal ? w : h;
    int tile = horizontal ? m->tile_w : m->tile_h;
    int steps = horizontal ? m->cols : m->rows;
    /* At most one pass across the grid; stop even if float precision is exhausted. */
    for (int i=0; i<=steps && eng_map_overlaps_rect(id,*x,*y,w,h); ++i) {
        double edge = velocity > 0 ? (ceil(((double)*pos+extent)/tile)-1)*tile-extent
                                   : (floor((double)*pos/tile)+1)*tile;
        float next=(float)edge;
        if (velocity>0 && next>=*pos) next=nextafterf(*pos,-INFINITY);
        if (velocity<=0 && next<=*pos) next=nextafterf(*pos,INFINITY);
        *pos=next;
    }
    return true;
}

void eng_map_resolve_body(ENG_MapID id, ENG_Physics* p, ENG_BodyID body) {
    TileMap* m=get_map(id);
    if (!m || !p || !eng_body_get_active(p,body)) return;
    float x=eng_body_x(p,body), y=eng_body_y(p,body);
    float vx=eng_body_vx(p,body), vy=eng_body_vy(p,body);
    float w=eng_body_w(p,body), h=eng_body_h(p,body);
    float previous_y=eng_body_previous_y(p,body);
    if (vx && push_axis(id,m,true,&x,&previous_y,w,h,vx)) vx=0;
    if (push_axis(id,m,false,&x,&y,w,h,vy)) {
        if (vy>0) eng_body_set_tile_grounded(p,body);
        vy=0;
    }
    eng_body_set_pos(p,body,x,y);
    eng_body_set_vel(p,body,vx,vy);
}

/* ── ピクセル座標からタイルインデックスを返す ─────────────*/
int eng_map_get_tile_at_pixel(ENG_MapID id, float px, float py) {
    TileMap* m = get_map(id);
    if (!m || !isfinite(px) || !isfinite(py) || px < 0 || py < 0 ||
        px >= (double)m->cols * m->tile_w || py >= (double)m->rows * m->tile_h) return -1;
    int col = (int)((double)px / m->tile_w);
    int row = (int)((double)py / m->tile_h);
    if (col < 0 || col >= m->cols || row < 0 || row >= m->rows) return -1;
    return m->tiles[row * m->cols + col];
}
