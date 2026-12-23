/*
 * ST.EXE lighting environments (src/game/world/lighting.c): the table at 0x8018b6d0
 * that holds the per-area light selection and the 0x6c-byte environments,
 * the 0x30-byte defaults it is filled from, and the selection and blend
 * functions. Address-derived names stay until behaviour is proven.
 */
#ifndef ST_LIGHTING_H
#define ST_LIGHTING_H

#include <kf/lib/types.h>
#include <kf/lib/port_area_room.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/gfx/gfx.h>

/* One 0x30-byte default environment (lighting_load_defaults expands it to an
 * StLight); lighting_blend blends the parts its flags select. */
typedef struct {
    StLightMatrix light;
    StLightMatrix color;
    CVECTOR back;
    s16 depth_cue_near;
    s16 depth_cue_far;
} StLightInit;

/*
 * The lighting table: state bytes, one light-select halfword per area
 * (high nibble: row flags 0x10..0x80, low nibble: column flags 1..4) and
 * the environments. 0..11 are the row/column grid lighting_grid_index indexes,
 * 12..18 the special selections of lighting_select, 43 and 44 the current
 * and blend-start environments, 45..47 lighting_load_gte's blend targets.
 */
typedef struct {
    u8 unk0;
    u8 unk1;
    u8 rebuild_matrices; /* 0x02: set when the light matrices need rebuilding */
    u8 column_request;
    u8 row_request;
    u8 columns; /* 0x05: column flags last applied */
    u8 rows; /* 0x06: row flags last applied */
    u8 last_area; /* 0x07: area last seen */
    u8 entry_step;
    u8 force_first_column;
    u8 paused;
    u8 unkB;
    s16 area_mode[AREA_ROOM]; /* 0x0c */
    StLight light[64]; /* 0x6c */
} StLighting;

extern StLighting lighting;
/* The 64 default environments in the load image (0x8007f78c). */
extern StLightInit lighting_defaults[64];

/* src/game/world/lighting.c */
void lighting_load_defaults(void);
void lighting_build_matrices(void);
void lighting_blend(int flags, StLightInit *init, short t);
int lighting_grid_index(int flags);
void lighting_select(int rows, int columns, int blend);
void lighting_start(void);
void lighting_clear_requests(void);
void lighting_update(void);
void lighting_blend_matrix(StLightInit *init, StLight *light, short t);
void lighting_blend_color(StLightInit *init, StLight *light, short t);
void lighting_blend_back(StLightInit *init, StLight *light, short t);
void lighting_blend_near(StLightInit *init, StLight *light, short t);
void lighting_blend_far(StLightInit *init, StLight *light, short t);
/* Old-style definition; its promoted prototype. */
void lighting_blend_back_ranges(int r, int g, int b, int depth_cue_near, int depth_cue_far, int t);
void lighting_blend_matrices(StLightMatrix color, StLightMatrix matrix, short t);
#endif
