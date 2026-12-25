/*
 * Visibility: the visible map block list built from the viewer's vis sources,
 * the view planes and range culling, and the per-frame visible lists of
 * creatures (table A), area objects (table B) and ground items (table C).
 * Part of ST.EXE object st.render (config/units.toml lists its sources).
 */
#include <kf/lib/abi.h>
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <game/core/memory.h>
#include <game/core/scratch.h>
#include <game/world/vis.h>
#include <game/effect/effect.h>
#include <kf/lib/countof.h>

ADDRESS(0x8001c100, 0x164)
void vis_build_visible(u8 *arg) {
    u_long mask[16];
    u_long unused[4];
    u_long *bits;
    int i;
    int j;
    int k;
    u16 id;

    vis_lists.n_sources = 0;
    vis_collect_sources((VECTOR *)arg, 0, 0);
    fill_words(mask, 0, WORD_COUNT(mask));
    i = vis_lists.n_sources;
    while (i--) {
        bits = vis_source_masks[vis_lists.sources[i]].bits;
        for (j = 0; j < ARRAY_COUNT(mask); j++) {
            mask[j] |= *bits++;
        }
    }

    vis_lists.n_visible = 0;
    for (id = j = 0; j < ARRAY_COUNT(mask); j++) {
        for (k = 0; k < 32; k++) {
            if (mask[j] & 1) {
                if (area_state.loading != 1 || area_state.loading_world == 0) {
                    KF_UNCHECKED_STORE(vis_lists.visible, vis_lists.n_visible,
                            ARRAY_COUNT(vis_lists.visible)) = id;
                    vis_lists.n_visible++;
                    KF_LIST_ROOM(vis_lists.n_visible, ARRAY_COUNT(vis_lists.visible));
                }
            }

            mask[j] >>= 1;
            id++;
        }
    }
}

/*
 * Builds the viewer's two side planes for vis_measure_position: the view
 * apex sits behind the viewer along its yaw, and the half-angle widens with
 * the pitch (folded to 0..2048).
 */
ADDRESS(0x8001c264, 0x264)
void vis_build_planes(void) {
    ScratchPad *sp = SCRATCHPAD;
    Viewer *cam = &viewer;
    int yaw;
    int pitch;
    int half;
    int c;
    int s;
    int cl;
    int sl;
    int cr;
    int sr;
    int cp;
    int back;
    int len;
    int near;
    short ox;
    short oz;
    short lx;
    short lz;
    short rx;
    short rz;

    yaw = cam->rotation.vy + 1024;
    pitch = cam->rotation.vx;
    if (pitch > 2048) {
        half = 4096 - pitch;
    } else {
        half = pitch;
    }

    half = half * 584 / 1024 + 512;
    c = rcos(yaw);
    s = rsin(yaw);
    cl = rcos(yaw - half);
    sl = rsin(yaw - half);
    cr = rcos(yaw + half);
    sr = rsin(yaw + half);
    cp = rcos(pitch);
    sp->pitch_sin = rsin(pitch);
    back = cp * -11 >> 12;
    len = cp * 16 >> 12;
    near = cp * -8 >> 12;
    ox = back * c >> 12;
    oz = back * s >> 12;
    lx = (len * cl + back * c) >> 12;
    lz = (len * sl + back * s) >> 12;
    rx = (len * cr + back * c) >> 12;
    rz = (len * sr + back * s) >> 12;
    sp->plane[0] = lz - oz;
    sp->plane[2] = lx - ox;
    sp->plane[1] = rz - oz;
    sp->plane[3] = rx - ox;
    sp->offset_x = near * c >> 12;
    sp->offset_z = near * s >> 12;
    sp->plane[4] = -sp->plane[0] * ox + sp->plane[2] * oz;
    sp->plane[5] = -sp->plane[1] * ox + sp->plane[3] * oz;
}

/*
 * Squared distance (in 2048ths) from the viewer to the scratchpad position,
 * or 256 when the position is outside the two view planes. The distance is
 * written out on both paths; the compiler merges the copies.
 */
ADDRESS(0x8001c4c8, 0x144)
int vis_measure_position(void) {
    ScratchPad *sp = SCRATCHPAD;
    Viewer *cam = &viewer;
    int x;
    int z;
    int y;
    int a;
    int c;
    int ox;
    int oz;

    x = (sp->x - cam->position.vx) / 2048 + (ox = sp->offset_x);
    z = (sp->z - cam->position.vz) / 2048 + (oz = sp->offset_z);
    if (sp->no_plane_test) {
        sp->offset_y = -(sp->pitch_sin * 8) >> 12;
        y = (sp->y - cam->position.vy) / 2048;

        return (x - ox) * (x - ox) + (z - oz) * (z - oz) + y * y;
    }

    a = sp->plane[0] * x - sp->plane[2] * z + sp->plane[4];
    c = sp->plane[1] * x - sp->plane[3] * z + sp->plane[5];
    if (a > 0 || c < 0) {
        return 256;
    }

    sp->offset_y = -(sp->pitch_sin * 8) >> 12;
    y = (sp->y - cam->position.vy) / 2048;

    return (x - ox) * (x - ox) + (z - oz) * (z - oz) + y * y;
}

ADDRESS(0x8001c60c, 0x1f4)
void vis_cull_by_range(void) {
    ScratchPad *sp = SCRATCHPAD;
    MapBlock *rec;
    int range_near;
    int range_mid;
    int range_far;
    int d;
    int i;
    int k;

    range_near = (world_state.range_near >> 11) * (world_state.range_near >> 11);
    range_mid = (world_state.range_mid >> 11) * (world_state.range_mid >> 11);
    i = vis_lists.n_visible;
    range_far = (world_state.light->depth_cue_far / 2048 + 2) *
                (world_state.light->depth_cue_far / 2048 + 2);
    while (i--) {
        rec = &vis_records[vis_lists.visible[i]];
        sp->x = rec->cell_x << 12;
        sp->y = (rec->cell_y << 12) + ((rec->y_offset - 128) << 7);
        sp->z = rec->cell_z << 12;
        sp->no_plane_test = world_state.no_plane_test;
        rec->draw_flags &= 1;
        d = vis_measure_position();
        if (d > range_far) {
            vis_lists.n_visible--;
            for (k = i; k < vis_lists.n_visible; k++) {
                vis_lists.visible[k] = vis_lists.visible[k + 1];
            }
        } else if (d >= range_near || d <= range_mid) {
            rec->draw_flags |= 2;
        }
    }
}

ADDRESS(0x8001c800, 0x8c)
int vis_record_is_visible(int a, int b, int c) {
    MapBlock *rec;
    int i;

    i = vis_lists.n_visible;
    while (i--) {
        rec = &vis_records[vis_lists.visible[i]];
        if (rec->cell_x == a && rec->cell_y == b && rec->cell_z == c) {
            return 1;
        }
    }

    return 0;
}

ADDRESS(0x8001c88c, 0x54)
int vis_id_is_visible(u16 id) {
    int i;

    i = vis_lists.n_visible;
    while (i--) {
        if (id == vis_lists.visible[i]) {
            return 1;
        }
    }

    return 0;
}

ADDRESS(0x8001c8e0, 0xe8)
void vis_collect_creatures(void) {
    Creature *e;
    int i;

    vis_table_a.count = 0;
    e = vis_table_a.entries;
    i = CREATURE_ROOM;
    while (i--) {
        if (e->visibility != 2 &&
                (e->state == CREATURE_STATE_ACTIVE || e->state == CREATURE_STATE_DYING) &&
                (e->visibility == 1 || vis_id_is_visible(e->block))) {
            if (vis_table_a.count >= CREATURES_IN_VIEW) {
                return;
            }

            vis_table_a.list[vis_table_a.count] = CREATURE_ROOM - 1 - i;
            vis_table_a.count++;
        } else {
            e->draw_state = 0;
        }

        e++;
    }
}

ADDRESS(0x8001c9c8, 0xf0)
void vis_collect_objects(void) {
    AreaObject *e;
    int i;

    e = vis_table_b.entries;
    vis_table_b.count = 0;
    i = OBJECT_ROOM;
    while (i--) {
        if (e->type < 280) {
            e->flags &= 0x7f;
            if (vis_id_is_visible(e->block) || e->kind == OBJECT_KIND_SOUND) {
                if (vis_table_b.count >= OBJECTS_IN_VIEW) {
                    return;
                }

                e->flags |= 0x80;
                vis_table_b.list[vis_table_b.count] = OBJECT_ROOM - 1 - i;
                vis_table_b.count++;
            }
        } else {
            e->drawn = 0;
        }

        e++;
    }
}

ADDRESS(0x8001cab8, 0xd0)
void vis_collect_ground_items(void) {
    GroundItem *e;
    int i;

    e = vis_table_c.entries;
    vis_table_c.count = 0;
    i = GROUND_ITEM_ROOM;
    while (i--) {
        if (e->item != 0xffff && e->area == area_state.area && vis_id_is_visible(e->block)) {
            vis_table_c.list[vis_table_c.count] = GROUND_ITEM_ROOM - 1 - i;
            vis_table_c.count++;
        }

        e++;
    }
}
