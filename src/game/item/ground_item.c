/*
 * Ground items (table C): clearing the table and the item model slots,
 * the picked-up records, loading an area's items, finding the item in
 * reach, picking it up, and the per-frame update.
 * ST.EXE object st.ground_item.
 */
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/core/data.h>
#include <game/player/player.h>
#include <game/world/vis.h>
#include <INLINE_C.H>
#include <game/math/math.h>
#include <game/collision/collision.h>
#include <game/world/world.h>
#include <game/item/item.h>

RODATA(0x80012738, 0x14)

/* Frees every table C entry and clears the group counts and id bits. */
ADDRESS(0x80052ca4, 0x6c)
void ground_items_clear(void) {
    GroundItem *c = vis_table_c.entries;
    int i;

    vis_table_c.ground_item_counts[5] = 0;
    vis_table_c.ground_item_counts[4] = 0;
    vis_table_c.ground_item_counts[3] = 0;
    vis_table_c.ground_item_counts[2] = 0;
    i = GROUND_ITEM_ROOM;
    while (i--) {
        c->item = 0xffff;
        c->state = GROUND_ITEM_NONE;
        c++;
    }

    /* Ten words each; the tenth of collected_bits is the first of model_slots. */
    i = ITEM_PLACED_WORDS;
    while (i--) {
        vis_table_c.placed_bits[i] = 0;
        vis_table_c.collected_bits[i] = 0;
    }
}

/* Unassigns every ItemType slot. */
ADDRESS(0x80052d10, 0x30)
void item_model_slots_clear(void) {
    int i = MODEL_ITEM_SLOTS;

    while (i--) {
        vis_table_c.model_slots[i] = 0xff;
    }

    vis_table_c.next_model_slot = 0;
}

/* 0 when id has been collected (ids below ITEM_CUNES keep a bit), else 1. */
ADDRESS(0x80052d40, 0x58)
int item_is_uncollected(int id) {
    if (ITEM_IS_GEAR(id)) {
        if (vis_table_c.collected_bits[id / 32] & (1 << (id % 32))) {
            return 0;
        }
    }

    return 1;
}

/* Counts the pick-up of item *id and marks it collected. */
ADDRESS(0x80052d98, 0xb8)
void item_record_pickup(u16 *id) {
    inventory.counts[*id].count++;
    if (*id == ITEM_CUNES) {
        viewer.cunes_found++;
    }

    if (ITEM_IS_GEAR(*id)) {
        viewer.items_found++;
        vis_table_c.collected_bits[*id >> 5] |= 1 << (*id & 0x1f);
    }
}

/* Removes an entry, closing up the rest of its group (32..47 or 48..63). */
ADDRESS(0x80052e50, 0xe0)
void ground_item_remove(GroundItem *c) {
    int i = ((u8 *)c - (u8 *)vis_table_c.entries) / sizeof(GroundItem);
    int n;

    if (GROUND_ITEM_IS_PLACED(i)) {
        vis_table_c.ground_item_counts[1]--;
    } else {
        if (i < 48) {
            n = 47 - i;
            vis_table_c.ground_item_counts[2]--;
        } else {
            n = 63 - i;
            vis_table_c.ground_item_counts[3]--;
        }

        while (n--) {
            c[0] = c[1];
            c++;
        }
    }

    c->state = GROUND_ITEM_NONE;
}

/* Loads the first 32 entries from an area file, then drops the collected
 * ones of the 16 from entry 32. */
ADDRESS(0x80052f30, 0x244)
void ground_items_load(GroundItemFileEntry *src) {
    GroundItem *c = vis_table_c.entries;
    ItemType *rec;
    int i;

    vis_table_c.ground_item_counts[0] = 0;
    for (i = 0; i < 32; c++, src++, i++) {
        c->item = src->item;
        c->block = src->block;
        c->position.vx = (src->cell_x << 12) + src->offset_x;
        c->position.vy = (src->cell_y << 12) + src->offset_y;
        c->position.vz = (src->cell_z << 12) + src->offset_z;
        c->rotation.vx = src->rot_x & 0xfff;
        c->rotation.vy = src->facing & 0xfff;
        c->rotation.vz = src->rot_z & 0xfff;
        c->item_flags = src->item_flags;
        c->vertical_speed = 0;
        if (c->item == 0xffff) {
            c->state = GROUND_ITEM_NONE;
            continue;
        }

        rec = &vis_table_c.types[c->item];
        c->area = area_state.area;
        c->depth_bias = rec->ground_depth_bias;
        vis_table_c.placed_bits[c->item >> 5] |= 1 << (c->item & 0x1f);
        vis_table_c.ground_item_counts[1]++;
        vis_table_c.ground_item_counts[0]++;
        if (vis_table_c.model_slots[ITEM_MODEL(rec)] == 0xff) {
            vis_table_c.model_slots[ITEM_MODEL(rec)] = ITEM_PICTURE_SLOT(ITEM_MODEL(rec));
        }

        if (i >= 28 || item_is_uncollected(c->item)) {
            c->state = GROUND_ITEM_RESTING;
        } else {
            c->state = GROUND_ITEM_NONE;
        }
    }

    c = &vis_table_c.entries[32];
    for (i = 0; i < 16; i++) {
        if (item_is_uncollected(c->item) == 0) {
            ground_item_remove(c);
        } else {
            c++;
        }
    }

    KF_PORT_HOOK(ground_items_load, src - 32);
}

/* The nearest lying item in view of the viewer within the request's reach
 * (its record's radius plus req->radius); -1 when none. */
ADDRESS(0x80053174, 0x1e8)
int ground_item_find_in_reach(CollisionRequest *req, int unused) {
    GroundItem *c;
    ItemType *rec;
    int best = -1;
    int nearest = 0x7fffffff;
    int i;
    int dx;
    int dz;
    int dist;

    (void)unused;
    c = vis_table_c.entries;
    for (i = 0; i < GROUND_ITEM_ROOM; i++, c++) {
        if (c->state != GROUND_ITEM_FALLING && c->state != GROUND_ITEM_RESTING) {
            continue;
        }

        if (c->area != area_state.area) {
            continue;
        }

        rec = &vis_table_c.types[c->item];
        if (rec->pickup_radius == 0) {
            continue;
        }

        if (c->position.vy < viewer.position.vy - 1024 ||
                c->position.vy > viewer.position.vy + 2624) {
            continue;
        }

        if (!angle_within(viewer.view_rot.vy,
                    angle_from_xz(c->position.vx - viewer.position.vx,
                            c->position.vz - viewer.position.vz),
                    300)) {
            continue;
        }

        dx = c->position.vx - req->position.vx;
        if (dx < -10240 || dx > 10240) {
            continue;
        }

        dz = c->position.vz - req->position.vz;
        if (dz < -10240 || dz > 10240) {
            continue;
        }

        dist = SquareRoot0(dx * dx + dz * dz);
        if (dist < rec->pickup_radius * 256 + req->radius && dist < nearest) {
            nearest = dist;
            best = i;
        }
    }

    return best;
}

/* Shows entry c in front of the viewer until a button takes it (bit 10)
 * or puts it back (bit 11, unless forced). */
ADDRESS(0x8005335c, 0x748)
void ground_item_pick_up(GroundItem *c, int forced) {
    GroundItem save;
    VECTOR a;
    VECTOR b;
    SVECTOR r;
    SVECTOR r2;
    ItemType *info;
    int take;
    int i;
    int j;

    info = &vis_table_c.types[c->item];
    save = *c;
    viewer.state = VIEWER_STATE_PICK_UP;
    KF_PORT_HOOK(ground_item_held, c);
    gte_SetRotMatrix(&viewer.camera_matrix);
    gte_ldv0((SVECTOR *)info->hold_offset);
    gte_rtv0();
    gte_stlvnl(&a);
    {
        VECTOR *position = &viewer.position;

        a.vx += position->vx;
        a.vy += position->vy;
        a.vz += position->vz;
    }
    switch (info->pickup_pose) {
    case 0:
        r.vx = -viewer.rotation.vx;
        r.vy = r.vz = 0;
        break;
    case 1:
        r.vx = 1024 - viewer.rotation.vx;
        r.vy = r.vz = 0;
        break;
    case 2:
        r.vx = -1024 - viewer.rotation.vx;
        r.vy = r.vz = 0;
        break;
    case 3:
        r.vx = 0;
        r.vy = 1024;
        r.vz = viewer.rotation.vx - 256;
        break;
    }

    r.vy += viewer.rotation.vy;
    if (r.vx - c->rotation.vx > 2048) {
        r.vx -= 4096;
    }

    if (r.vx - c->rotation.vx < -2048) {
        r.vx += 4096;
    }

    if (r.vy - c->rotation.vy > 2048) {
        r.vy -= 4096;
    }

    if (r.vy - c->rotation.vy < -2048) {
        r.vy += 4096;
    }

    i = 16;
    c->depth_bias -= 8;
    while (1) {
        if (forced == 0 && (pad_state.pressed & pad_state.buttons[PAD_ACTION_MAGIC_MENU])) {
            take = 0;
            a = c->position;
            b = save.position;
            r = c->rotation;
            r2 = save.rotation;
            i = 16 - i;
            break;
        }

        if ((pad_state.pressed & pad_state.buttons[PAD_ACTION_EVENT]) && !pad_state.combo_timer) {
            take = 1;
            a = c->position;
            b = viewer.position;
            b.vy += 800;
            r = c->rotation;
            r2 = r;
            i = 16;
            break;
        }

        j = 16 - i;
        c->position.vx = (i * save.position.vx + j * a.vx) >> 4;
        c->position.vy = (i * save.position.vy + j * a.vy) >> 4;
        c->position.vz = (i * save.position.vz + j * a.vz) >> 4;
        if (i >= 9) {
            c->rotation.vx = save.rotation.vx;
            c->rotation.vy = ((i - 8) * save.rotation.vy + j * r.vy) >> 3;
            c->rotation.vz = save.rotation.vz;
        } else {
            c->rotation.vx = (i * save.rotation.vx + (8 - i) * r.vx) >> 3;
            c->rotation.vy = r.vy;
            c->rotation.vz = (i * save.rotation.vz + (8 - i) * r.vz) >> 3;
        }

        world_render_frame(0, 0);
        player_update_status(0);
        if (i > 0) {
            i--;
        }
    }

    pad_state.pressed = 0;
    while (i--) {
        j = 16 - i;
        c->position.vx = (i * a.vx + j * b.vx) >> 4;
        c->position.vy = (i * a.vy + j * b.vy) >> 4;
        c->position.vz = (i * a.vz + j * b.vz) >> 4;
        if (i >= 9) {
            c->rotation.vx = ((i - 8) * r.vx + j * r2.vx) >> 3;
            c->rotation.vy = r.vy;
            c->rotation.vz = ((i - 8) * r.vz + j * r2.vz) >> 3;
        } else {
            c->rotation.vx = r2.vx;
            c->rotation.vy = (i * r.vy + (8 - i) * r2.vy) >> 3;
            c->rotation.vz = r2.vz;
        }

        world_render_frame(0, 0);
        player_update_status(0);
    }

    c->depth_bias += 8;
    if (!take) {
        *c = save;
        c->state = c->prev_state;
    } else {
        KF_PORT_HOOK(item_picked_up, c->item);
        item_record_pickup(&c->item);
        ground_item_remove(c);
    }

    KF_PORT_HOOK(ground_item_released, take);
}

/* The per-frame table C pass: drops fall and bounce, a pick-up runs. */
ADDRESS(0x80053aa4, 0x294)
void ground_items_update(void) {
    CollisionRequest req;
    GroundItem *c = vis_table_c.entries;
    ItemType *rec;
    int i = GROUND_ITEM_ROOM;
    int h;

    while (i--) {
        if (c->item == 0xffff || c->area != area_state.loaded_area) {
            c++;
            continue;
        }

        rec = &vis_table_c.types[c->item];
        c->draw_flags = 0;
        c->player_dist_xz = SquareRoot0(
                (c->position.vx - viewer.position.vx) * (c->position.vx - viewer.position.vx) +
                (c->position.vz - viewer.position.vz) * (c->position.vz - viewer.position.vz));
        switch (c->state) {
        case GROUND_ITEM_NONE:
        case GROUND_ITEM_RESTING:
        case GROUND_ITEM_HIDDEN:
            break;
        case GROUND_ITEM_FALLING:
            if (c->bounces < 4) {
                req.position = c->position;
                req.radius = rec->fall_radius;
                req.height = 512;
                req.tests = 2;
                req.velocity.vz = 0;
                req.velocity.vx = 0;
                req.position.vy -= 512;
                req.velocity.vy = c->vertical_speed;
                req.speed = 0;
                req.heading = 0;
                collision_test_map((CollisionState *)&req);
                h = vis_lists.next_floor_dist - 512;
                if (h > 0) {
                    c->position.vy += c->vertical_speed;
                    if (c->vertical_speed < 256) {
                        c->vertical_speed += 8;
                    }
                } else {
                    h = 0;
                    c->bounces++;
                    c->position.vy -= 512 - vis_lists.next_floor_dist;
                    c->vertical_speed = -(c->vertical_speed >> 1);
                }

                if (viewer.position.vy + 0x8000 < c->position.vy) {
                    ground_item_remove(c);
                }

                if (c->item < 71) {
                    c->rotation.vx = h;
                }
            } else if (c->bounces == 4) {
                c->state = GROUND_ITEM_RESTING;
                c->rotation.vx = 0;
            }

            break;
        case GROUND_ITEM_PICKED_UP:
            ground_item_pick_up(c, 0);
            viewer.state = VIEWER_STATE_NORMAL;
            break;
        }

        c++;
    }
}
