/*
 * ST.EXE area loading (src/game/area/area_load.c): the area request in area_state
 * (game/core/data.h), its load state machine and the CD callbacks it queues.
 * Address-derived names stay until behaviour is proven.
 */
#ifndef ST_AREA_H
#define ST_AREA_H

#include <kf/lib/types.h>
#include <sys/types.h>
#include <game/cd/cd.h>
#include <game/area/hooks.h>

/* 0x800881dc: set to the overlay area start next to overlay_area_hooks; the area
 * module addresses it as an extern with lui, not $gp, and as an aggregate:
 * retail keeps its load in front of a store through a pointer, which the
 * scheduler only does for an in-struct read. */
extern u8 *overlay_load_target[1];
/* Tables game_load_common_data fills from its pack; WIP extents. */
extern u8 common_anim_pack[];
/* src/game/area/area_load.c */
extern u8 *overlay_area_hooks;

void area_hook_none(void);
void image_stream_set_ready(StCdRequest *request);
void area_reload_images(void);
void game_load_common_data(void);

/* (a port may give them more room, for maps that never were on the disc) */
#ifndef AREA_COLLISION_BYTES
#define AREA_COLLISION_BYTES 0x9800
#endif
#ifndef AREA_WORLD_BYTES
#define AREA_WORLD_BYTES 0x20000
#endif

/* 0x800f2c88 (after the block heap) and 0x800fc488: the buffers
 * area_load_current_blocking puts in world_state.area_geometry[1] and [0]; WIP extents. */
extern u_long area_collision_buffer[];
extern u_long area_world_buffer[];

/* src/game/area/area_load.c: the blocking load */
void area_load_current_blocking(void);
void player_shift_position(int dx, int dy, int dz);
/* src/game/area/area_load.c: the load steps and their CD callbacks */
void area_load_reset_step(void);
void area_load_records_done(void);
void area_load_overlay_done(void);
void area_load_tables_done(void);
void area_load_world_done(void);
void area_load_collision_done(void);
void area_load_images_done(StCdRequest *request);
void area_stream_set_ready(StCdRequest *request);
void area_load_skip_to_commit(void);
void area_request_commit(void);

/* 0x8008038c: the handlers an area uses until its own are loaded (load
 * data, WIP owner; src/game/area/area_load.c). */
extern AreaHooks area_hooks_default;

/*
 * src/game/area/area_load.c. Retail compiled st.objects and st.player_warp
 * without this prototype in scope: their calls pass the arguments promoted
 * (the last three as sign-extended bytes, as calls through an implicit
 * declaration do). Those units define ST_AREA_REQUEST_LOAD_OLD_STYLE
 * (config/units.toml) and see the promoted parameters instead; the
 * definition takes u8 a0..a4, s8 f0..f2 and u8 f3..f5.
 */
#ifndef ST_AREA_REQUEST_LOAD_OLD_STYLE
KF_VALUELESS_S32 area_request_load(
        u8 a0, u8 a1, u8 a2, u8 a3, u8 a4, s8 f0, s8 f1, s8 f2, u8 f3, u8 f4, u8 f5);
#else
KF_VALUELESS_S32 area_request_load(
        int a0, int a1, int a2, int a3, int a4, int f0, int f1, int f2, int f3, int f4, int f5);
#endif

/* WIP prototypes of the rest of the area code */
void area_load_update(void);
#endif
