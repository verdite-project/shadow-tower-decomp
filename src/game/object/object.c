/*
 * Area objects (table B, vis_table_b): finding the entry in reach or the
 * usable one, starting a kind, allocating entries, switches and their
 * keys, the viewer-in-rectangle tests, moving a child entry, and the
 * debris pieces an entry breaks into. fade_run_frames and
 * world_shift_position are strays retail links among them.
 * Part of ST.EXE object st.objects (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <psyq/libc.h>
#include <game/core/data.h>
#include <game/cd/cd.h>
#include <game/gfx/gfx.h>
#include <game/player/player.h>
#include <game/effect/effect.h>
#include <game/world/vis.h>
#include <kf/lib/bool.h>
#include <game/math/math.h>
#include <game/object/object.h>
#include <game/sound/sound.h>
#include <game/world/world.h>

RODATA(0x800125d0, 0x168)

/* The first entry (other than vis_table_b.current) whose record radius, widened by the
 * request's and shortened along its heading, reaches the request at a
 * matching height; -1 when none. */
ADDRESS(0x8004f53c, 0x1dc)
int object_find_in_reach(CollisionRequest *req) {
    AreaObject *e = vis_table_b.entries;
    AreaObjectType *r;
    int i;
    int dx;
    int dz;
    int dist;

    for (i = 0; i < OBJECT_ROOM; i++, e++) {
        if (e->type == 0xffff || e == vis_table_b.current) {
            continue;
        }

        r = &vis_table_b.types[e->type];
        if (r->radius == 0) {
            continue;
        }

        dx = e->position.vx - req->position.vx;
        if (dx < -10240 || dx > 10240) {
            continue;
        }

        dz = e->position.vz - req->position.vz;
        if (dz < -10240 || dz > 10240) {
            continue;
        }

        dist = SquareRoot0(dx * dx + dz * dz);
        if (dist - req->speed * rcos(req->heading - (short)ratan2(dz, dx)) / 4096 >=
                r->radius + req->radius) {
            continue;
        }

        if (e->position.vy < req->position.vy) {
            if (e->position.vy < req->position.vy - req->height) {
                return -1;
            }
        } else if (req->position.vy < e->position.vy - e->height) {
            return -1;
        }

        return i;
    }

    return -1;
}

/* From entry `i`, the first switch-like entry whose trigger radius holds
 * the request at its height and, for a facing record, faces the viewer;
 * -1 when none. */
ADDRESS(0x8004f718, 0x25c)
int object_find_usable(int start, CollisionState *req) {
    AreaObject *e = &vis_table_b.entries[start];
    AreaObjectType *r;
    short i;
    int dx;
    int dz;
    int dist;
    short d;
    u8 k;

    for (i = start; i < OBJECT_ROOM; i++, e++) {
        if (e->type == 0xffff) {
            continue;
        }

        r = &vis_table_b.types[e->type];
        if (r->use_radius == 0) {
            continue;
        }

        dx = e->position.vx - req->position.vx;
        if (dx < -10240 || dx > 10240) {
            continue;
        }

        dz = e->position.vz - req->position.vz;
        if (dz < -10240 || dz > 10240) {
            continue;
        }

        dist = SquareRoot0(dx * dx + dz * dz);
        ratan2(dz, dx);
        if (dist >= r->use_radius) {
            continue;
        }

        if (e->position.vy < req->position.vy
                        ? e->position.vy < req->position.vy - req->height
                        : req->position.vy < e->position.vy - (e->height + 768)) {
            continue;
        }

        d = (viewer.rotation.vy - e->player_heading) & 0xfff;
        if (d > 2048) {
            d |= 0xf000;
        }

        if ((r->flags & 8) && (u16)(d + 400) > 800) {
            continue;
        }

        k = r->kind;
        if ((k >= 50 && k <= 52) || k == 1 || k == 0 || k == 254 || k == 225 || k == 226 ||
                k == 14) {
            return i;
        }
    }

    return -1;
}

/* Starts kind `kind` on an idle entry. */
ADDRESS(0x8004f974, 0x20)
void object_start_kind(AreaObject *e, int kind_arg) {
    u8 kind = kind_arg;

    if (e->kind == OBJECT_KIND_NONE) {
        e->kind = kind;
        e->state = 0;
    }
}

/* A free entry among `n` from `start`; exits when there is none. */
ADDRESS(0x8004f994, 0xa4)
AreaObject *object_alloc(int start, int n, int now) {
    AreaObject *e = &vis_table_b.entries[start];
    int oldest = 0;
    int age;

    do {
        if (e->type == 0xffff) {
            return e;
        }

        if (now != -1) {
            age = now - e->params.h[2];
            if (age < 0) {
                age += 0x10000;
            }

            if (oldest < age) {
                oldest = age;
            }
        }

        e++;
    } while (--n);

    exit(1);

    return e;
}

/* Flips the switches keyed `key`. */
ADDRESS(0x8004fa38, 0x150)

#ifndef __cplusplus
void objects_toggle_by_link_id(key) u8 key;
#else
/* C++ has no old-style definitions: its view takes the promoted types
 * (C keeps the old-style form, which retail's register allocation needs). */
void objects_toggle_by_link_id(int key)
#endif

{
    AreaObject *e = vis_table_b.entries;
    u16 i;

    if (key == 0xff) {
        return;
    }

    i = OBJECT_ROOM;
    while (i--) {
        switch (e->kind) {
        case 'T':
        case 162:
        case 163:
            if (e->params.b[0] == key) {
                e->params.b[0] = 0xff;
            }

            break;
        case '_':
            if (e->params.b[0] == key) {
                e->state = 1;
                e->params.b[7] = e->params.b[7] == 0;
            }

            break;
        case 'X':
            if (e->params.b[1] == key) {
                e->state = 1;
                e->params.b[0] = e->params.b[0] == 0;
            }

            break;
        case 'Q':
            if (e->params.b[5] == key) {
                e->params.b[0] = e->params.b[0] ? 0 : 0xff;
            }

            break;
        case 'R':
        case 'U':
        case 'Z':
            if (e->params.b[7] == key) {
                e->params.b[0] = e->params.b[0] ? 0 : 0xff;
            }

            break;
        case 'Y':
            if (e->params.b[0] == key) {
                e->state = 1;
            }

            break;
        case 'V':
            if (e->params.b[2] == key) {
                e->params.b[1] = e->params.b[1] ? 0 : 0xff;
            }

            break;
        }

        e++;
    }
}

/* For a switch-like entry at rest: 2 when it has no key, 1 (and the key is
 * used up) when `id` is its key item, 3 otherwise; 0 for other entries. */
ADDRESS(0x8004fb88, 0x84)
int object_try_key(AreaObject *e, int id) {
    switch (e->kind) {
    case OBJECT_KIND_DOOR:
    case OBJECT_KIND_MODEL_DOOR:
    case OBJECT_KIND_GATE:
    case OBJECT_KIND_ITEM_GATE:
    case OBJECT_KIND_GROUP_GATE:
        if (e->state != 0) {
            return 0;
        }

        if (e->params.door.lock >= 0xfe) {
            return 2;
        }

        if (e->params.door.lock == id - DOOR_KEY_ITEM_BASE) {
            e->params.door.lock = DOOR_UNLOCKED;

            return 1;
        }

        return 3;
    }

    return 0;
}

/* Offers item `key` to every entry. */
ADDRESS(0x8004fc0c, 0x78)

#ifndef __cplusplus
void objects_try_key(key) u8 key;
#else
/* C++ has no old-style definitions: its view takes the promoted types
 * (C keeps the old-style form, which retail's register allocation needs). */
void objects_try_key(int key)
#endif

{
    AreaObject *e = vis_table_b.entries;
    u16 i;

    if (key == 0xff) {
        return;
    }

    i = OBJECT_ROOM;
    while (i--) {
        object_try_key(e, key);
        e++;
    }
}

ADDRESS(0x8004fc84, 0x10)
void func_8004fc84(void) {
    int unused[4];
}

/* Whether the viewer's cell lies in the w x d cells at (x, z) and, unless
 * y is 0x8000, within 4096 below height y. */
ADDRESS(0x8004fc94, 0x94)
KfBool player_in_cell_rect(int x, int z, int w, int d, int y) {
    int cx = (viewer.position.vx + 2048) >> 12;
    int cz = (viewer.position.vz + 2048) >> 12;

    if (cx < x || cx >= x + w) {
        return KF_FALSE;
    }

    if (cz < z) {
        return KF_FALSE;
    }

    if (cz >= z + d) {
        return KF_FALSE;
    }

    if (y == 0x8000 || (y >= viewer.position.vy && viewer.position.vy >= y - 4096)) {
        return KF_TRUE;
    }

    return KF_FALSE;
}

/* The same test for the point half a w x d box past the viewer. */
ADDRESS(0x8004fd28, 0xa8)
KfBool player_in_centred_rect(int x, int z, int w, int d, int y) {
    int px = viewer.position.vx + w / 2;
    int pz = viewer.position.vz + d / 2;

    if (px < x) {
        return KF_FALSE;
    }

    if (px >= x + w) {
        return KF_FALSE;
    }

    if (pz < z) {
        return KF_FALSE;
    }

    if (pz >= z + d) {
        return KF_FALSE;
    }

    if (y == 0x8000 || (y >= viewer.position.vy && viewer.position.vy >= y - 4096)) {
        return KF_TRUE;
    }

    return KF_FALSE;
}

/* Moves `e` from `from` to `to` (both turned by src's rotation, relative to
 * src) over `steps` calls, fading it in when `fade`; returns 1 when done.
 */
ADDRESS(0x8004fdd0, 0x2dc)
int object_move_child(
        AreaObject *src, AreaObject *e, SVECTOR *from, SVECTOR *to, int fade, int steps) {
    VECTOR a;
    VECTOR b;
    int t;

    switch (src->state) {
    case 0:
        if (src->params.b[0] == 0xff) {
            return 0;
        }

        if (e->params.b[0] == 0) {
            src->kind_data.b[0] = 0;
        } else {
            src->kind_data.b[0] = steps - 1;
        }

        src->state = 1;
        object_reset(e);
        e->kind = 112;
        e->unk01 = src->unk01;
        switch (e->type) {
        case 136:
            e->rotation.vx = 1024;
            e->depth_bias = 100;
            break;
        case 133:
            e->depth_bias = -220;
            break;
        }

        if (fade) {
            e->anim = 0;
        } else {
            e->anim = 0x80;
        }

        vector_rotate(&src->rotation, from, &e->position);
        e->position.vx += src->position.vx;
        e->position.vy += src->position.vy;
        e->position.vz += src->position.vz;
        e->rotation.vy = src->rotation.vy;
        e->kind_data.part.h50 = src - vis_table_b.entries;
    case 1:
        break;
    default:
        return 0;
    }

    if (fade) {
        e->anim_frame += 204;
        if (e->anim_frame >= 4096) {
            e->anim_frame = 4095;
        }
    }

    vector_rotate(&src->rotation, from, &a);
    vector_rotate(&src->rotation, to, &b);
    (src->kind_data.b[0])++;
    t = (src->kind_data.b[0] << 12) / steps;
    e->position.vx = src->position.vx + math_lerp(a.vx, b.vx, t);
    e->position.vy = src->position.vy + math_lerp(a.vy, b.vy, t);
    e->position.vz = src->position.vz + math_lerp(a.vz, b.vz, t);
    if (src->kind_data.b[0] >= steps) {
        if (fade) {
            e->anim_frame = 4095;
        }

        if (area_state.loading == 0) {
            e->params.b[0] = 0xff;
        }

        src->state = 99;

        return 1;
    }

    return 0;
}

/* Runs frames while the screen fades from level `start` to `end` by
 * `delta`. */
ADDRESS(0x800500ac, 0xc4)
void fade_run_frames(int mode, int start, int end, int delta) {
    VECTOR pos;
    SVECTOR rot;
    int c;
    int step = delta;
    int v = start;

    for (;;) {
        c = v * v >> 16;
        if (c > 255) {
            c = 255;
        }

        fade_add_color(c, c, c, 4096, mode);
        cd_wait_idle();
        sound_bank_transfer_body();
        image_stream_update();
        player_get_camera(&pos, &rot);
        world_render_frame(&pos, &rot);
        player_update_status(0);
        if (v == end) {
            break;
        }

        v += step;
    }
}

/* Shifts the viewer, the effects and the table A entries by (dx, dy, dz). */
ADDRESS(0x80050170, 0x118)
void world_shift_position(int dx, int dy, int dz) {
    StEffect *f = effects.slots;
    Creature *e;
    u16 i;
    u16 j;

    viewer.position.vx += dx;
    viewer.position.vz += dz;
    viewer.position.vy += dy;
    i = 128;
    while (i--) {
        if (f->flags != ST_EFFECT_FREE && (f->draw_mode & 0xc) != 0xc) {
            f->position.vx += dx;
            f->position.vz += dz;
            f->position.vy += dy;
        }

        f++;
    }

    e = vis_table_a.entries;
    j = CREATURE_ROOM;
    while (j--) {
        if (e->spawn_chance != 0xff) {
            e->position.vx += dx;
            e->position.vz += dz;
            e->position.vy += dy;
        }

        e++;
    }
}

/* Spawns a debris entry of `kind` beside src, `size` units out along its
 * yaw turned by `angle`. */
ADDRESS(0x80050288, 0x1e0)

#ifndef __cplusplus
AreaObject *object_spawn_part(src, kind, state, arg3, size, angle, ox, oy, oz)
AreaObject *src;
u8 kind;
u16 state;
s16 arg3;
u8 size;
short angle;
int ox;
int oy;
int oz;
#else
/* C++ has no old-style definitions: its view takes the promoted types
 * (C keeps the old-style form, which retail's register allocation needs). */
AreaObject *object_spawn_part(
        AreaObject *src, int kind, int state, int arg3, int size, int angle, int ox, int oy, int oz)
#endif

{
    AreaObject *e = object_alloc(0, 300, -1);
    int c;
    int n;

    e->type = kind;
    e->params.b[0] = 0;
    e->block = src->block;
    e->kind = state;
    e->kind_data.part.h50 = arg3;
    e->state = size;
    c = rcos(src->rotation.vy - angle) / 16;
    e->kind_data.part.motion[2] = rsin(src->rotation.vy - angle) / 16;
    e->flags = 0x40;
    e->kind_data.part.motion[0] = c;
    e->kind_data.part.motion[1] = 0;
    e->visibility = 0;
    e->anim = 0x80;
    e->rotation.vx = 0;
    e->rotation.vz = rand() / 8;
    e->rotation.vy = src->rotation.vy;
    e->depth_bias = src->depth_bias;
    e->draw_flags = 15;
    e->unk06 = 0xff;
    e->light = 2048;
    n = size;
    e->scale.vx = e->scale.vy = e->scale.vz = n << 10;
    e->position.vx = src->position.vx + (n * 256 - ox) * rcos(src->rotation.vy) / 4096;
    e->position.vy = src->position.vy - oy;
    e->position.vz = src->position.vz + (n * 256 - oz) * rsin(src->rotation.vy) / 4096;

    return e;
}

/* Breaks src into four kind-175 pieces. */
ADDRESS(0x80050468, 0xfc)

#ifndef __cplusplus
void object_spawn_side_parts(e, arg) AreaObject *e;
u16 arg;
#else
/* C++ has no old-style definitions: its view takes the promoted types
 * (C keeps the old-style form, which retail's register allocation needs). */
void object_spawn_side_parts(AreaObject *e, int arg)
#endif

{
    object_spawn_part(e, 175, 4, arg, 4, 1024, 0, 1280, 0);
    object_spawn_part(e, 175, 4, arg, 3, 1024, 0, 1280, 0);
    object_spawn_part(e, 175, 4, arg, 2, 1024, 0, 1280, 0);
    object_spawn_part(e, 175, 4, arg, 1, 1024, 0, 1280, 0);
    e->kind = OBJECT_KIND_NONE;
}

/* The same with state 6, offset pieces. */
ADDRESS(0x80050564, 0x108)

#ifndef __cplusplus
void object_spawn_forward_parts(e, arg) AreaObject *e;
u16 arg;
#else
/* C++ has no old-style definitions: its view takes the promoted types
 * (C keeps the old-style form, which retail's register allocation needs). */
void object_spawn_forward_parts(AreaObject *e, int arg)
#endif

{
    object_spawn_part(e, 175, 6, arg, 4, 1024, 1280, 2000, 1280);
    object_spawn_part(e, 175, 6, arg, 3, 1024, 1280, 2000, 1280);
    object_spawn_part(e, 175, 6, arg, 2, 1024, 1280, 2000, 1280);
    object_spawn_part(e, 175, 6, arg, 1, 1024, 1280, 2000, 1280);
    e->kind = OBJECT_KIND_NONE;
}

/* Four kind-171 pieces with state 8. */
ADDRESS(0x8005066c, 0xfc)

#ifndef __cplusplus
void object_spawn_side_parts_alt(e, arg) AreaObject *e;
u16 arg;
#else
/* C++ has no old-style definitions: its view takes the promoted types
 * (C keeps the old-style form, which retail's register allocation needs). */
void object_spawn_side_parts_alt(AreaObject *e, int arg)
#endif

{
    object_spawn_part(e, 171, 8, arg, 4, 1024, 0, 1280, 0);
    object_spawn_part(e, 171, 8, arg, 3, 1024, 0, 1280, 0);
    object_spawn_part(e, 171, 8, arg, 2, 1024, 0, 1280, 0);
    object_spawn_part(e, 171, 8, arg, 1, 1024, 0, 1280, 0);
    e->kind = OBJECT_KIND_NONE;
}
