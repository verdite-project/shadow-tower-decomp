/*
 * Warps: player_warp fades out, loads the target area and places the
 * viewer there; the warp to the save point and the warp back. Its calls
 * of area_request_load use the promoted view (game/area/area.h).
 * ST.EXE object st.player_warp.
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <psyq/libc.h>
#include <game/core/data.h>
#include <game/cd/cd.h>
#include <game/area/area.h>
#include <game/world/lighting.h>
#include <game/player/player.h>
#include <game/effect/effect.h>
#include <game/world/vis.h>
#include <game/menu/menu.h>
#include <game/creature/creature.h>
#include <game/object/object.h>
#include <game/input/pad.h>
#include <game/sound/sound.h>
#include <game/area/area_ids.h>

/* Fades out, loads `to`'s area and places the viewer there, then fades in;
 * `keep` skips re-collecting the visible sources and the light reset. */
ADDRESS(0x80052894, 0x390)
void player_warp(StWarp *to, int keep_arg) {
    u8 keep = keep_arg;
    AreaObject *e = vis_table_b.entries;
    StEffect *f;
    int i;
    u8 x;
    u8 y;
    u8 z;
    u8 area;
    int j;

    for (i = OBJECT_ROOM; i != 0; i--) {
        if (e->kind == OBJECT_KIND_WARP) {
            e->kind_data.b[0] = 1;
        }

        e++;
    }

    x = to->x;
    y = to->y;
    z = to->z;
    play_warp_sound();
    fade_run_frames(2, 0, 4096, 256);
    area = to->area;
    do {
        cd_wait_frame();
        area_load_update();
    } while (area_state.loading != 0);

    viewer.view_rot.vy = to->yaw;
    viewer.view_rot.vx = 0;
    if (area != area_state.loaded_area) {
        area_request_load(area, area, area, AREA_KEEP, AREA_KEEP, 127, 127, 127, 0, 0, 0);
    } else {
        area_request_load(AREA_KEEP, AREA_KEEP, area, AREA_KEEP, AREA_KEEP, 127, 127, 127, 0, 0, 0);
        viewer.update_all_spawns = 1;
        creatures_bind_previous_zone();
        vis_table_a.zone_history[0] = vis_table_a.zone_history[1] = vis_table_a.zone_history[2] =
                vis_table_a.zone_history[3] = 0xff;
        vis_table_a.prev_zone = 0xff;
    }

    viewer.state = VIEWER_STATE_NORMAL;
    viewer.shake_roll = 0;
    viewer.shake_yaw = 0;
    viewer.shake_pitch = 0;
    viewer.rotation = viewer.view_rot;
    viewer.position.vx = (x << 12) + to->dx;
    viewer.position.vz = (z << 12) + to->dz;
    viewer.position.vy = (y << 12) + to->dy;
    player_stop_motion();
    f = effects.slots;
    vis_table_b.push_z = 0;
    vis_table_b.push_y = 0;
    vis_table_b.push_x = 0;
    vis_lists.floor_push_z = 0;
    vis_lists.floor_push_y = 0;
    vis_lists.floor_push_x = 0;
    vis_table_a.push_z = 0;
    vis_table_a.push_y = 0;
    vis_table_a.push_x = 0;
    viewer.push_z = 0;
    viewer.push_y = 0;
    viewer.push_x = 0;
    j = 128;
    while (j--) {
        f->flags = ST_EFFECT_FREE;
        f++;
    }

    do {
        cd_wait_frame();
        area_load_update();
    } while (area_state.loading != 0);

    if (!keep) {
        vis_lists.n_sources = 0;
        vis_collect_sources((VECTOR *)&viewer.position.vx, NULL, NULL);
        if (vis_lists.n_sources) {
            viewer.block_record = &vis_records[vis_lists.sources[0]];
        }

        creatures_update();
    }

    fade_run_frames(2, 4096, 4096, 0);
    cd_wait_idle();
    play_warp_sound();
    fade_run_frames(2, 4096, 0, -256);
    if (!keep) {
        area_request_load(AREA_KEEP, AREA_KEEP, AREA_KEEP, area, area, 127, 127, 127, 0, 0, 0);
        lighting_clear_requests();
    }

    pad_clear_input();
    player_enter_normal_state();
}

/* Warps to viewer.save_point. */
ADDRESS(0x80052c24, 0x38)
void player_warp_to_save_point(void) {
    player_warp(&viewer.save_point, 0);
    viewer.save_warp_request = 0;
}

/* Warps to viewer.warp_return keeping the current sources. */
ADDRESS(0x80052c5c, 0x48)
void player_warp_back(void) {
    viewer.state = VIEWER_STATE_SCRIPTED;
    player_update_durability_warning();
    player_warp(&viewer.warp_return, 1);
    game_progress.warp_back_request = 0;
}
