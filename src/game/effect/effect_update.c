/*
 * The per-kind effect update: effect_update runs the current effect for one
 * frame (movement, animation, attacks, the effects a kind turns into). Uses
 * SCALE and REACH from <game/effect/effect_local.h>.
 * ST.EXE object st.effect_update.
 */
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <psyq/libc.h>
#include <game/core/data.h>
#include <game/world/vis.h>
#include <game/player/player.h>
#include <game/effect/effect.h>
#include <LIBGPU.H>
#include <game/anim/anim.h>
#include <game/math/math.h>
#include <game/effect/effect_kinds.h>
#include <game/effect/effect_local.h>

RODATA(0x800118a4, 0x3d8)
/* The script's flame frames, smoke strip VRAM source and spark frames. */
SDATA(0x80088018, 0x14)

/* Fades the effect in over its last 32 frames. */
#define FADE_IN(e)      \
    if ((e)->life < 32) \
    (e)->light = (e)->life * 128

/* The table A entry the last attack request hit. */
#define HIT_ENTRY() (&vis_table_a.entries[vis_lists.creature_in_reach])

/* Emits for a hit `r`, unless it hit an entry that is dead or in state 1. */
#define EMIT_LIVE(r)                               \
    if ((r) & 0x10) {                              \
        Creature *t = HIT_ENTRY();                 \
        if (t->hp != 0 && t->status.bytes[3] != 1) \
            effect_emit_behind(r);                 \
    } else {                                       \
        effect_emit_behind(r);                     \
    }

/* A hit ends the effect, emitting when it hit the viewer. */
#define HIT_ENDS(e, r)               \
    if (r) {                         \
        if ((r) & 0x80)              \
            effect_emit_behind(r);   \
        (e)->flags = ST_EFFECT_FREE; \
    }

/* The spell sound: 29, or 37 with flag 0x20. */
#define SPELL_SOUND(e) effect_play_sound(e, (((e)->flags & 0x20) >> 2) + 29)

/* Spawns an effect of kind `kind` with the current effect's flags and the
 * remaining arguments. */
#define SPAWN(e, kind, args...) effect_spawn(10, (e)->flags, kind, args)

/* The two effects a kind turns into, at its place. */
#define SPAWN_PAIR(e, first, second)                                                \
    SPAWN(e, first, &(e)->position, &(e)->velocity, (e)->scale.vx, &(e)->rotation,  \
            (e)->model - 16, e);                                                    \
    SPAWN(e, second, &(e)->position, &(e)->velocity, (e)->scale.vx, &(e)->rotation, \
            (e)->model - 16, e)

/* A piece falling off the effect: its speed and place. */
#define DEBRIS(e, dir, pos, up)                                  \
    (dir).vx = (e)->velocity.vx / 4 - (s16)(rand() / 1024 - 16); \
    (dir).vy = (e)->velocity.vy / 4 - (up);                      \
    (dir).vz = (e)->velocity.vz / 4 - (s16)(rand() / 1024 - 16); \
    (pos).vx = (e)->position.vx - (dir).vx;                      \
    (pos).vy = (e)->position.vy;                                 \
    (pos).vz = (e)->position.vz - (dir).vz

/* A splash piece: its speed and place. */
#define SPLASH(e, dir, pos)                 \
    (dir).vx = 8 - rand() / 2024;           \
    (dir).vy = -48 - rand() / 1024;         \
    (dir).vz = 8 - rand() / 2024;           \
    (pos).vx = (e)->position.vx - (dir).vx; \
    (pos).vy = (e)->position.vy;            \
    (pos).vz = (e)->position.vz - (dir).vz

/* A spell bolt's own movement. */
#define BOLT_MOVE(e)                       \
    (e)->position.vx += (e)->velocity.vx;  \
    (e)->position.vy += (e)->velocity.vy;  \
    (e)->position.vz += (e)->velocity.vz;  \
    (e)->scale.vx += (e)->state.h;         \
    (e)->scale.vz = (e)->scale.vx;         \
    if ((e)->step < 3)                     \
        (e)->scale.vy = (e)->scale.vx * 2; \
    else                                   \
        (e)->scale.vy -= (e)->state.h;     \
    (e)->step++

/*
 * Runs the current effect (effects.cur) for one frame.
 *
 * Three sets of locals are here only because retail's frame has their
 * bytes and nothing reads or writes them; their real declarations are not
 * known: `unused` (32 bytes ahead of the first block's locals, as in
 * VS.EXE's effect_update), `spare` in the ring kinds' block (8 bytes: the
 * debris pair of kinds 0x57... only fits behind it) and `spare_dir` /
 * `spare_pos` (24 bytes behind the last pair; put in the last block, their
 * place among the later kinds is a guess).
 */
ADDRESS(0x800385b0, 0x3660)
void effect_update(void) {
    StEffect *e = effects.cur;
    int r = 0;
    int kind = e->kind;
    int step = e->step;
    int i = 0;
    VECTOR unused[2];
    int c;
    int x;
    int y;
    int z;
    int n;

    switch (kind) {
    case EFFECT_KIND_EXPLOSIVE:
    case EFFECT_KIND_CORROSIVE_ELEMENTS: {
        VECTOR pos;
        SVECTOR rot;
        SVECTOR dir;

        r = effect_attack_move(e->reach, e->attack_height, 0);
        if (r == 0)
            break;

        EMIT_LIVE(r);
        SPELL_SOUND(e);
        pos.vx = e->position.vx;
        pos.vy = e->position.vy;
        pos.vz = e->position.vz;
        dir.vx = e->velocity.vx >> 1;
        dir.vy = e->velocity.vy >> 1;
        dir.vz = e->velocity.vz >> 1;
        if (r & 1) {
            dir.vy = 32;
            rot.vx = 0;
            rot.vy = 0;
            rot.vz = 0;
        } else if (r & 2) {
            r = ratan2(vis_lists.wall_normal.vz, vis_lists.wall_normal.vx) + 1024;
            c = rcos(ratan2(dir.vz, dir.vx) - r) * 300 / 4096;
            dir.vx = c * rcos(r) / 4096;
            dir.vz = c * rsin(r) / 4096;
            rot.vx = 1024;
            rot.vy = r;
            rot.vz = 0;
        } else if (r & 4) {
            dir.vy = 0;
            rot.vx = 2048;
            rot.vy = 0;
            rot.vz = 0;
        } else {
            rot.vx = 0;
            rot.vy = 0;
            rot.vz = 0;
        }

        SPAWN(e, 0xac, &pos, &dir, 1024, 1024, 6, 0, 0, 13, &rot);
        SPAWN(e, 0xad, &pos, &dir, 1024, 1024, 6, 1, 0, 15, &rot);
        SPAWN(e, 0xae, &pos, &dir, 0, 2048, 14, 2, 0, 15, &rot);
        SPAWN(e, 0xae, &pos, &dir, 2024, 2048, 12, 2, 0, 15, &rot);
        SPAWN(e, 0xae, &pos, &dir, 4096, 2048, 10, 2, 0, 15, &rot);
        e->flags = ST_EFFECT_FREE;
        break;
    }
    case 0xab:
        if (e->parent->flags != ST_EFFECT_FREE)
            e->position = e->parent->position;
        else
            e->flags = ST_EFFECT_FREE;

        if (e->life < 8)
            e->light = e->life * 512;

        break;
    case 0xaa:
        if (e->parent->flags != ST_EFFECT_FREE) {
            u8 frames[6] = { 0, 1, 2, 3, 2, 1 };

            e->state.b[0]++;
            if (e->state.b[0] >= 6)
                e->state.b[0] = 0;

            e->part = frames[e->state.b[0]] | 0x80;
            e->position = e->parent->position;
        } else {
            e->flags = ST_EFFECT_FREE;
        }

        if (e->life < 8)
            e->light = e->life * 512;

        break;
    case 0xac:
        e->velocity.vy += e->state2.h;
        e->position.vx += e->velocity.vx;
        e->position.vz += e->velocity.vz;
        e->position.vy += e->velocity.vy;
        if (e->step < 6)
            e->scale.vx += e->state.h;
        else
            e->scale.vx -= e->state.h;

        e->scale.vz = e->scale.vx;
        e->scale.vy = e->scale.vx;
        e->step++;
        if (e->life < 8)
            e->light = e->life * 512;

        break;
    case 0xad:
        e->velocity.vy += e->state2.h;
        e->position.vx += e->velocity.vx;
        e->position.vz += e->velocity.vz;
        e->scale.vx += e->state.h;
        e->scale.vz = e->scale.vx;
        e->position.vy += e->velocity.vy;
        if (e->step < 3)
            e->scale.vy = e->scale.vx * 2;
        else
            e->scale.vy -= e->state.h;

        e->step++;
        if (e->life < 8)
            e->light = e->life * 512;

        break;
    case 0xae:
        e->velocity.vy += e->state2.h;
        e->position.vx += e->velocity.vx;
        e->position.vz += e->velocity.vz;
        e->scale.vx += e->state.h - e->step * 128;
        e->scale.vz = e->scale.vx;
        e->step++;
        e->position.vy += e->velocity.vy;
        if (e->life < 8)
            e->light = e->life * 512;

        break;
    case EFFECT_KIND_DUAL_POISON: {
        RECT strip = { 768, 352, 16, 64 };
        DVECTOR to;

        to.vx = 784;
        to.vy = 352;
        vram_roll(((e->flags & 0x20) >> 5) != 0, &e->state.ub[0], &strip, &to);
        e->state.ub[0] += 4;
        if (step == 0) {
            SVECTOR dir;
            VECTOR pos;
            SVECTOR rot;
            s16 depth;

            e->state.b[1]++;
            if (e->state.b[1] < 10)
                e->velocity.vy -= 56;

            r = effect_attack_move(e->reach, e->attack_height, 0);
            if (r != 0) {
                EMIT_LIVE(r);
                SPELL_SOUND(e);
                pos.vx = e->position.vx;
                pos.vy = e->position.vy;
                pos.vz = e->position.vz;
                dir.vx = e->velocity.vx >> 1;
                dir.vy = e->velocity.vy >> 1;
                dir.vz = e->velocity.vz >> 1;
                if (r & 0x11) {
                    e->step = 1;
                    dir.vy = 0;
                    rot.vx = 0;
                    rot.vy = 0;
                    rot.vz = 0;
                    SPAWN(e, 0xb3, &pos, &dir, 512, 256, 8, 4, 15);
                    e->state2.ub[0] = 0;
                    e->state2.ub[1] = 0;
                } else {
                    e->step = 2;
                    e->velocity.vx = 0;
                    e->velocity.vy = 8;
                    e->velocity.vz = 0;
                }
            }

            depth = 2048 - vis_lists.floor_dist;
            if (depth > 0) {
                pos.vx = e->position.vx;
                pos.vy = e->position.vy + vis_lists.floor_dist;
                pos.vz = e->position.vz;
                dir.vx = e->velocity.vx >> 1;
                dir.vy = e->velocity.vy >> 1;
                dir.vz = e->velocity.vz >> 1;
                SPAWN(e, 0xb1, &pos, &dir, depth >> 2, depth >> 3, 6, 2, 15);
            }

            break;
        }

        if (step == 1) {
            SVECTOR dir;
            VECTOR pos;
            SVECTOR v;
            MATRIX m;
            SVECTOR rot;

            e->state2.b[0]++;
            e->state2.ub[1]++;
            if (e->state2.b[0] >= 14) {
                e->flags = ST_EFFECT_FREE;
            } else if (e->state2.b[0] < 8) {
                dir.vx = e->velocity.vx >> 1;
                dir.vy = 0;
                dir.vz = e->velocity.vz >> 1;
                rot.vx = -e->rotation.vx;
                rot.vy = -e->rotation.vy;
                rot.vz = -e->rotation.vz;
                RotMatrixZYX(&rot, &m);
                v.vx = rcos(e->state2.b[0] * 512 + 2048) / 16 + 256;
                v.vy = 0;
                v.vz = rsin(e->state2.b[0] * 512 + 2048) / 16;
                ApplyMatrixSV(&m, &v, &v);
                pos.vx = e->position.vx + v.vx;
                pos.vy = e->position.vy;
                pos.vz = e->position.vz + v.vz;
                SPAWN(e, 0xb2, &pos, &dir, 256, 128, 6, 3, 15);
                v.vx = rcos(e->state2.b[0] * 512) / 16 - 256;
                v.vy = 0;
                v.vz = rsin(e->state2.b[0] * 512) / 16;
                ApplyMatrixSV(&m, &v, &v);
                pos.vx = e->position.vx + v.vx;
                pos.vy = e->position.vy;
                pos.vz = e->position.vz + v.vz;
                SPAWN(e, 0xb2, &pos, &dir, 256, 128, 6, 3, 15);
            }

            break;
        }

        e->rotation.vx += 64;
        if (e->step++ >= 14)
            e->flags = ST_EFFECT_FREE;

        break;
    }
    case 0xaf:
        if (e->parent->flags != ST_EFFECT_FREE && e->parent->step != 1) {
            if (e->parent->step == 0) {
                e->position = e->parent->position;
            } else {
                e->state.b[0]++;
                e->position.vy += e->state.b[0] * 16;
            }

            e->rotation = e->parent->rotation;
        } else {
            e->flags = ST_EFFECT_FREE;
        }

        if (e->life < 8)
            e->light = e->life * 512;

        break;
    case 0xb0:
        if (e->parent->flags != ST_EFFECT_FREE && e->parent->step != 1) {
            if (e->parent->step == 0) {
                e->position = e->parent->position;
            } else {
                e->state.b[0]++;
                e->position.vy += e->state.b[0] * 4;
            }

            e->state.b[1]++;
            if (e->state.b[1] >= 4)
                e->state.b[1] = 0;

            e->part = e->state.ub[1] | 0x80;
        } else {
            e->flags = ST_EFFECT_FREE;
        }

        if (e->life < 8)
            e->light = e->life * 512;

        break;
    case 0xb1:
        BOLT_MOVE(e);
        if (e->life < 8)
            e->light = e->life * 512;

        break;
    case 0xb2:
        BOLT_MOVE(e);
        if (e->life < 8)
            e->light = e->life * 512;

        break;
    case 0xb3:
        BOLT_MOVE(e);
        if (e->life < 8)
            e->light = e->life * 512;

        break;
    case EFFECT_KIND_FROZEN_HORNET:
        if ((e->life >> 3) & 1)
            e->scale.vx -= 64;
        else
            e->scale.vx += 64;

    case EFFECT_KIND_QUEEN_EYES:
        r = 0;
        goto bolt;
    case EFFECT_KIND_BUBBLE_SHOWER:
        e->rotation.vy += e->state2.h;
        e->velocity.vx += 32 - rand() / 512;
        e->velocity.vy += 16 - rand() / 1024;
        e->velocity.vz += 32 - rand() / 512;
        goto bolt;
    case EFFECT_KIND_ICE_SABRE:
        r = 128;
        i = 1;
        goto bolt;
    case EFFECT_KIND_JUDGEMENT:
        r = 384;
        goto bolt;
    case EFFECT_KIND_CLEANSING_RAY:
        r = 384;
        i = 1;
        goto bolt;
    case EFFECT_KIND_SLAYER:
        e->rotation.vx = 0;
        e->rotation.vy += 384;
bolt:
        r = effect_attack_move(e->reach, e->attack_height, r);
        if (r != 0) {
            if (r & 0x10) {
                Creature *t = HIT_ENTRY();

                if (t->hp != 0 && t->status.bytes[3] != 1) {
                    effect_emit_behind(r);
                    e->step = 1;
                    e->hit_target = t;
                }
            } else {
                effect_emit_behind(r);
            }

            if (!i)
                e->flags = ST_EFFECT_FREE;

            SPELL_SOUND(e);
            e->attack_delay = 7;
        } else {
            e->velocity.vy += e->state.b[0];
        }

        FADE_IN(e);
        break;
    case EFFECT_KIND_BLAZE:
    case EFFECT_KIND_UNHOLY_SPIRITS:
        e->rotation.vx = 0;
        e->rotation.vy += 128;
        if (e->step != 0) {
            if (kind == EFFECT_KIND_BLAZE)
                e->rotation.vz += 128;

            e->scale.vx += 128;
            e->scale.vy += 128;
            e->scale.vz += 128;
            REACH(e, e->scale.vx / 16);
            if (e->scale.vx >= 6144) {
                int hit;

                e->flags = ST_EFFECT_FREE;
                hit = effect_attack(e->reach, e->attack_height, 0);
                if (hit & 0x10)
                    effect_emit_behind(hit);
            }
        } else {
            r = effect_attack_move(e->reach, e->attack_height, 0);
            if (r != 0) {
                SPELL_SOUND(e);
                if (r & 0x10) {
                    Creature *t = HIT_ENTRY();

                    if (t->hp != 0 && t->status.bytes[3] != 1) {
                        effect_emit_behind(r);
                        if (e->life >= 32)
                            e->life = 32;

                        e->step = 1;
                        e->hit_target = t;
                        if (kind == EFFECT_KIND_BLAZE)
                            break;

                        if (kind == EFFECT_KIND_UNHOLY_SPIRITS)
                            break;

                        e->flags = ST_EFFECT_FREE;
                    } else {
                        e->flags = ST_EFFECT_FREE;
                    }
                } else {
                    effect_emit_behind(r);
                    e->flags = ST_EFFECT_FREE;
                }
            }
        }

        FADE_IN(e);
        break;
    case 0x2b:
        if (e->parent->flags != ST_EFFECT_FREE) {
            u8 frames[4] = { 0, 1, 2, 1 };

            e->state.b[0]++;
            if (e->state.b[0] >= 4)
                e->state.b[0] = 0;

            e->part = frames[e->state.b[0]] | 0x80;
            e->position = e->parent->position;
        } else {
            e->flags = ST_EFFECT_FREE;
        }

        if (e->life < 16)
            e->light = e->life * 256;

        break;
    case EFFECT_KIND_BOW_SHOT_0:
    case EFFECT_KIND_BOW_SHOT_1:
    case EFFECT_KIND_BOW_SHOT_2:
    case EFFECT_KIND_BOW_SHOT_3:
        r = effect_attack_move(e->reach, e->attack_height, 0);
        if (r != 0) {
            EMIT_LIVE(r);
            e->flags = ST_EFFECT_FREE;
        } else {
            e->velocity.vy += e->state.b[0];
            vector_to_angles_ratan2(e->velocity.vx, e->velocity.vy, e->velocity.vz, &e->rotation);
        }

        break;
    case 0x30:
    case 0x38:
        e->scale.vx += 96;
        e->scale.vy += 96;
        REACH(e, e->scale.vx * 896 / 4096);
        r = effect_attack_move(e->reach, e->attack_height, 32);
        if (r != 0) {
            if (r & 0x80) {
                effect_emit_behind(r);
                e->attack_delay = 3;
            } else if (r & 0xf) {
                e->flags = ST_EFFECT_FREE;
            }
        }

        break;
    case 0x66:
        e->part = (e->life % 3) | 0x80;
        e->scale.vx += 96;
        e->scale.vy += 96;
        REACH(e, e->scale.vx * 896 / 4096);
        r = effect_attack_move(e->reach, e->attack_height, 32);
        if (r != 0) {
            if (r & 0x80) {
                effect_emit_behind(r);
                e->attack_delay = 3;
            } else if (r & 0xf) {
                e->flags = ST_EFFECT_FREE;
            }
        }

        break;
    case 0x7d:
    case 0xa1:
        e->part = (e->life % 3) | 0x84;
        e->scale.vx += 96;
        e->scale.vy += 96;
        REACH(e, e->scale.vx * 896 / 4096);
        r = effect_attack_move(e->reach, e->attack_height, 32);
        if (r != 0) {
            if (r & 0x80) {
                effect_emit_behind(r);
                e->attack_delay = 3;
            } else if (r & 0xf) {
                e->flags = ST_EFFECT_FREE;
            }
        }

        break;
    case 0x31:
    case 0x32:
    case 0x33:
    case 0x34:
    case 0x36:
    case 0x37:
    case 0x39:
    case 0x3c:
    case 0x3f:
    case 0x42:
    case 0x43:
    case 0x45:
    case 0x49:
    case 0x4a:
    case 0x4b:
    case 0x4d:
    case 0x4f:
    case 0x51:
    case 0x60:
    case 0x6a:
    case 0x6b:
    case 0x6d:
    case 0x6e:
    case 0x6f:
    case 0x72:
    case 0x73:
    case 0x7b:
    case 0x7f:
    case 0x85:
    case 0x87:
    case 0x8f:
    case 0x90:
    case 0x92:
    case 0x94:
    case 0x98:
    case 0x99:
    case 0x9d:
    case 0x9f:
    case 0xa3:
    case 0xa5:
        e->scale.vx += 96;
        e->scale.vy += 96;
        REACH(e, e->scale.vx * 896 / 4096);
        r = effect_fire(e->reach, e->attack_height, e->state.b[0]);
        if (r != 0 && (r & 0x80)) {
            effect_emit_behind(r);
            e->attack_delay = 3;
        }

        FADE_IN(e);
        e->velocity.vy += 2;
        break;
    case 0xc8:
    case 0xd3:
    case 0xe4:
    case 0xee:
        e->rotation.vz = (e->rotation.vz - 32) & 0xfff;
        if (e->life == 8) {
            if (kind == 0xc8) {
                SPAWN_PAIR(e, 0x35, 0xc9);
            } else if (kind == 0xee) {
                SPAWN_PAIR(e, 0x8d, 0xef);
            } else if (kind == 0xe4) {
                SPAWN_PAIR(e, 0x82, 0xe5);
            } else if (kind == 0xd3) {
                SPAWN_PAIR(e, 0x53, 0xd4);
            }
        }

        if (e->life < 16) {
            e->scale.vx -= 64;
            e->scale.vy -= 64;
            e->scale.vz -= 64;
        } else {
            e->scale.vx += 64;
            e->scale.vy += 64;
            e->scale.vz += 64;
        }

        FADE_IN(e);
        break;
    case 0xc9:
    case 0xd4:
    case 0xe5:
    case 0xef:
        if (effect_attack_move(e->reach, e->attack_height, 128))
            e->flags = ST_EFFECT_FREE;

        FADE_IN(e);
        break;
    case 0x35:
    case 0x53:
    case 0x82:
    case 0x8d:
        e->scale.vz += 224;
        r = effect_attack_move(e->reach, e->attack_height, 32);
        HIT_ENDS(e, r);
        FADE_IN(e);
        break;
    case 0x3a:
        r = effect_attack_move(e->reach, e->attack_height, 128);
        HIT_ENDS(e, r);
        if (e->life < 32) {
            e->draw_flags = 13;
            e->light = e->life * 128;
        }

        e->velocity.vy += 2;
        break;
    case 0x3e:
    case 0x48:
    case 0x6c:
    case 0x71:
    case 0x7a:
    case 0x93:
        r = effect_attack_move(e->reach, e->attack_height, 128);
        if (r != 0) {
            if (r & 0x80)
                effect_emit_behind(r);

            for (i = 0; i < 4; i++) {
                SVECTOR dir;
                VECTOR pos;

                SPLASH(e, dir, pos);
                if (kind == 0x3e)
                    SPAWN(e, 0x3f, &pos, &dir, 1536, e->model - 16);
                else if (kind == 0x6c)
                    SPAWN(e, 0x6d, &pos, &dir, 1536, e->model - 16);
                else if (kind == 0x48)
                    SPAWN(e, 0x49, &pos, &dir, 1536, e->model - 16);
                else if (kind == 0x93)
                    SPAWN(e, 0x94, &pos, &dir, 1536, e->model - 16);
                else if (kind == 0x71)
                    SPAWN(e, 0x72, &pos, &dir, 1536, e->model - 16);
                else if (kind == 0x7a)
                    SPAWN(e, 0x7b, &pos, &dir, 1536, e->model - 16);
            }

            e->flags = ST_EFFECT_FREE;
        }

        if (e->life < 32) {
            e->draw_flags = 13;
            e->light = e->life * 128;
        }

        e->velocity.vy += 4;
        break;
    case 0x41:
        r = effect_attack_move(e->reach, e->attack_height, 0);
        if (r != 0) {
            if (r & 0x80)
                effect_emit_behind(r);

            for (r = 0; r < 2; r++) {
                SVECTOR dir;
                VECTOR pos;

                SPLASH(e, dir, pos);
                SPAWN(e, 0x42, &pos, &dir, 1536, e->model - 16);
            }

            e->flags = ST_EFFECT_FREE;
        }

        if (e->life % 5 == 0)
            for (r = 0; r < 1; r++) {
                SVECTOR dir;
                VECTOR pos;

                SPLASH(e, dir, pos);
                SPAWN(e, 0x42, &pos, &dir, 1536, e->model - 16);
            }

        if (e->life < 32) {
            e->draw_flags = 13;
            e->light = e->life * 128;
        }

        e->velocity.vy += 16;
        break;
    case 0xca:
    case 0xcd:
    case 0xd0:
    case 0xd8:
    case 0xdb:
    case 0xde:
    case 0xe1:
    case 0xe6:
    case 0xeb:
        e->rotation.vz = (e->rotation.vz - 128) & 0xfff;
        {
            Creature *owner = e->owner.entry;
            SVECTOR v;
            MATRIX m;
            SVECTOR rot;
            VECTOR vec;
            SVECTOR spare;

            if (e->state.h != -1) {
                if (kind == 0xca || kind == 0xe1 || kind == 0xd0 || kind == 0xe6 || kind == 0xdb ||
                        kind == 0xde) {
                    anim_get_vertex(owner->model_slot + 128, owner->anim, (s16)owner->anim_frame,
                            e->state.h, &v);
                } else if (kind == 0xcd || kind == 0xeb || kind == 0xd8) {
                    anim_set_node_vertex(owner->anim_slot.set, owner->model_slot + 128, e->state2.h,
                            e->state.h, &vec);
                    v.vx = vec.vx;
                    v.vy = vec.vy;
                    v.vz = vec.vz;
                }

                rot.vx = 0;
                rot.vy = -owner->rotation.vy;
                rot.vz = 0;
                RotMatrix(&rot, &m);
                ApplyMatrixSV(&m, &v, &v);
                e->position.vx = owner->position.vx + v.vx;
                e->position.vy = owner->position.vy + v.vy;
                e->position.vz = owner->position.vz + v.vz;
            } else {
                e->position.vx = owner->position.vx;
                e->position.vy = owner->position.vy;
                e->position.vz = owner->position.vz;
            }
        }
        if (e->life == 33) {
            if (kind == 0xca) {
                SPAWN_PAIR(e, 0xcb, 0x3d);
            } else if (kind == 0xeb) {
                SPAWN_PAIR(e, 0xec, 0x8a);
            } else if (kind == 0xcd) {
                SPAWN_PAIR(e, 0xce, 0x46);
            } else if (kind == 0xe1) {
                SPAWN_PAIR(e, 0xe2, 0x81);
            } else if (kind == 0xd0) {
                SPAWN_PAIR(e, 0xd1, 0x52);
            } else if (kind == 0xe6) {
                SPAWN_PAIR(e, 0xe7, 0x86);
            } else if (kind == 0xd8) {
                SPAWN_PAIR(e, 0xd9, 0x5a);
            } else if (kind == 0xdb) {
                SPAWN_PAIR(e, 0xdc, 0x64);
            } else if (kind == 0xde) {
                SPAWN_PAIR(e, 0xdf, 0x7e);
            }
        }

        if (e->life < 24) {
            e->scale.vx -= 64;
            e->scale.vy -= 64;
            e->scale.vz -= 64;
        } else {
            e->scale.vx += 64;
            e->scale.vy += 64;
            e->scale.vz += 64;
        }

        FADE_IN(e);
        break;
    case 0x3d:
    case 0x46:
    case 0x52:
    case 0x5a:
    case 0x64:
    case 0x86: {
        SVECTOR dir;
        VECTOR pos;
        Creature *entry;
        int len;
        int model;

        SCALE(e, rcos(e->life << 11) / 4);
        entry = e->owner.entry;
        e->state.h += 32;
        if (e->state.h >= -128)
            e->state.h = -128;

        len = (entry->position.vy - e->parent->position.vy) * rcos(e->state.h) / rsin(e->state.h);
        e->position.vx = e->parent->position.vx + len * rcos(e->parent->rotation.vy + 1024) / 4096;
        e->position.vz = e->parent->position.vz + len * rsin(e->parent->rotation.vy + 1024) / 4096;
        FADE_IN(e);
        r = effect_attack(1024, 0x80000400, 0);
        if (r != 0 && (r & 0x80))
            effect_emit_behind(r);

        model = e->model - 16;
        pos.vx = e->position.vx;
        pos.vy = e->position.vy;
        pos.vz = e->position.vz;
        dir.vx = 0;
        dir.vy = 0;
        dir.vz = 0;
        if (kind == 0x3d)
            SPAWN(e, 0xcc, &pos, &dir, 512, 256, 6, model, 3);
        else if (kind == 0x8a)
            SPAWN(e, 0xed, &pos, &dir, 512, 256, 6, model, 3);
        else if (kind == 0x46)
            SPAWN(e, 0xcf, &pos, &dir, 512, 256, 6, model, 3);
        else if (kind == 0x81)
            SPAWN(e, 0xe3, &pos, &dir, 512, 256, 6, model, 3);
        else if (kind == 0x52)
            SPAWN(e, 0xd2, &pos, &dir, 512, 256, 6, model, 3);
        else if (kind == 0x86)
            SPAWN(e, 0xe8, &pos, &dir, 512, 256, 6, model, 3);
        else if (kind == 0x5a)
            SPAWN(e, 0xda, &pos, &dir, 512, 256, 6, model, 3);
        else if (kind == 0x64)
            SPAWN(e, 0xdd, &pos, &dir, 512, 256, 6, model, 3);
        else if (kind == 0x7e)
            SPAWN(e, 0xe0, &pos, &dir, 512, 256, 6, model, 3);

        break;
    }
    case 0x7e:
    case 0x81:
    case 0x8a: {
        SVECTOR dir;
        VECTOR pos;
        int cosine;
        int sine;
        int top;
        int len;
        int model;

        SCALE(e, rcos(e->life << 11) / 4);
        e->state.h += 32;
        if (e->state.h >= -128)
            e->state.h = -128;

        cosine = rcos(e->state.h);
        sine = rsin(e->state.h);
        top = e->parent->position.vy - 1600;
        len = (viewer.position.vy - top) * cosine / sine;
        e->position.vx = e->parent->position.vx + len * rcos(e->parent->rotation.vy + 1024) / 4096;
        e->position.vz = e->parent->position.vz + len * rsin(e->parent->rotation.vy + 1024) / 4096;
        FADE_IN(e);
        r = effect_attack(1024, 0x80000400, 0);
        if (r != 0 && (r & 0x80))
            effect_emit_behind(r);

        model = e->model - 16;
        pos.vx = e->position.vx;
        pos.vy = e->position.vy;
        pos.vz = e->position.vz;
        dir.vx = 0;
        dir.vy = 0;
        dir.vz = 0;
        if (kind == 0x3d)
            SPAWN(e, 0xcc, &pos, &dir, 512, 256, 6, model, 3);
        else if (kind == 0x8a)
            SPAWN(e, 0xed, &pos, &dir, 512, 256, 6, model, 3);
        else if (kind == 0x46)
            SPAWN(e, 0xcf, &pos, &dir, 512, 256, 6, model, 3);
        else if (kind == 0x81)
            SPAWN(e, 0xe3, &pos, &dir, 512, 256, 6, model, 3);
        else if (kind == 0x52)
            SPAWN(e, 0xd2, &pos, &dir, 512, 256, 6, model, 3);
        else if (kind == 0x86)
            SPAWN(e, 0xe8, &pos, &dir, 512, 256, 6, model, 3);
        else if (kind == 0x5a)
            SPAWN(e, 0xda, &pos, &dir, 512, 256, 6, model, 3);
        else if (kind == 0x64)
            SPAWN(e, 0xdd, &pos, &dir, 512, 256, 6, model, 3);
        else if (kind == 0x7e)
            SPAWN(e, 0xe0, &pos, &dir, 512, 256, 6, model, 3);

        break;
    }
    case 0xcb:
    case 0xce:
    case 0xd1:
    case 0xd9:
    case 0xdc:
    case 0xe7: {
        Creature *entry;
        int cosine;
        int sine;
        int dy;
        int len;

        e->position.vx = e->parent->position.vx;
        e->position.vy = e->parent->position.vy;
        e->position.vz = e->parent->position.vz;
        entry = e->owner.entry;
        e->state.h += 32;
        if (e->state.h >= -128)
            e->state.h = -128;

        cosine = rcos(e->state.h);
        sine = rsin(e->state.h);
        dy = entry->position.vy - e->parent->position.vy;
        len = dy * cosine / sine;
        e->scale.vz = SquareRoot0(len * len + dy * dy);
        e->rotation.vx = -e->state.h;
        if (e->life < 8)
            e->light = e->life * 512;

        break;
    }
    case 0xdf:
    case 0xe2:
    case 0xec: {
        int cosine;
        int sine;
        int top;
        int dy;
        int len;

        e->position.vx = e->parent->position.vx;
        e->position.vy = e->parent->position.vy;
        e->position.vz = e->parent->position.vz;
        e->state.h += 32;
        if (e->state.h >= -128)
            e->state.h = -128;

        cosine = rcos(e->state.h);
        sine = rsin(e->state.h);
        top = e->parent->position.vy - 1600;
        dy = viewer.position.vy - top;
        len = dy * cosine / sine;
        e->scale.vz = SquareRoot0(len * len + dy * dy);
        e->rotation.vx = -e->state.h;
        if (e->life < 8)
            e->light = e->life * 512;

        break;
    }
    case 0xcc:
    case 0xcf:
    case 0xd2:
    case 0xda:
    case 0xdd:
    case 0xe0:
    case 0xe3:
    case 0xe8:
    case 0xed:
        BOLT_MOVE(e);
        break;
    case 0x47:
    case 0x9b: {
        s16 shake;

        e->scale.vx += 128;
        e->scale.vy += 128;
        REACH(e, e->scale.vx * 896 / 4096);
        effect_fire(e->reach, e->attack_height, e->state.b[0]);
        FADE_IN(e);
        e->velocity.vy += 2;
        if (e->attack_delay == 0 && e->life >= 48) {
            effect_emit_behind(128);
            e->attack_delay = 4;
        } else {
            e->attack_delay--;
        }

        shake = (rand() - 16384) >> ((64 - e->life) / 8 + 9);
        if (shake < -2 || shake > 2)
            viewer.shake_roll += shake;

        if (viewer.shake_roll > 2048 && viewer.shake_roll < 4032)
            viewer.shake_roll = 4032;

        if (viewer.shake_roll > 64 && viewer.shake_roll < 2048)
            viewer.shake_roll = 64;

        break;
    }
    case 0xf0:
        n = 2;
        goto drain;
    case 0xf1:
        n = 4;
        goto drain;
    case 0x9a:
    case 0xf2:
        n = 8;
drain:
        if (e->life < 16) {
            Creature *owner = e->owner.entry;

            owner->fade = e->life * 256;
            owner->status.bytes[2] |= 0xd;
        } else if (e->life <= 0) {
            Creature *owner = e->owner.entry;

            owner->fade = 0;
            if (owner->status.bytes[2] & 0x10)
                owner->status.bytes[2] &= 0xf7;
            else
                owner->status.bytes[2] &= 0xf2;
        }

        if (e->attack_delay != 0) {
            e->attack_delay--;
        } else {
            s16 left = viewer.mp;

            left -= n;
            if (left < 0)
                left = 0;

            viewer.mp = left;
        }

        break;
    case 0xf3:
        n = 2;
        goto wound;
    case 0xf4:
        n = 4;
        goto wound;
    case 0xf5:
        n = 8;
wound:
        if (e->life < 16) {
            Creature *owner = e->owner.entry;

            owner->fade = e->life * 256;
            owner->status.bytes[2] |= 0xd;
        }

        if (e->life <= 0) {
            Creature *owner = e->owner.entry;

            owner->fade = 0;
            if (owner->status.bytes[2] & 0x10)
                owner->status.bytes[2] &= 0xf7;
            else
                owner->status.bytes[2] &= 0xf2;
        }

        if (e->attack_delay != 0) {
            e->attack_delay--;
        } else {
            s16 left = viewer.hp;

            KF_PORT_HOOK(player_hurt, &n);
            left -= n;
            if (left <= 0) {
                left = 0;
                player_kill(0);
            }

            viewer.hp = left;
        }

        break;
    case 0x57:
    case 0x58:
    case 0x5c:
    case 0x61:
    case 0x62:
    case 0x63:
    case 0x67:
    case 0x68:
    case 0x74:
    case 0x8c:
    case 0x95:
    case 0x9c:
    case 0x9e:
        e->scale.vx += 96;
        e->scale.vy += 96;
        e->scale.vz += 96;
        REACH(e, e->scale.vx / 4);
        r = effect_attack_move(e->reach, e->attack_height, 256);
        HIT_ENDS(e, r);
        if (e->life % 5 == 0)
            for (r = 0; r < 1; r++) {
                SVECTOR dir;
                VECTOR pos;

                DEBRIS(e, dir, pos, rand() / 1024);
                SPAWN(e, 0xd7, &pos, &dir, 512, e->model - 16);
            }

        FADE_IN(e);
        break;
    case 0xd6:
        e->position.vx = e->parent->position.vx;
        e->position.vy = e->parent->position.vy;
        e->position.vz = e->parent->position.vz;
        e->scale.vx = e->parent->scale.vx;
        e->scale.vy = e->parent->scale.vy;
        e->scale.vz = e->parent->scale.vz;
        e->part = (e->life % 3) | 0x80;
        FADE_IN(e);
        if (e->parent->flags == ST_EFFECT_FREE)
            e->flags = ST_EFFECT_FREE;

        break;
    case 0xd7:
        e->scale.vx += 96;
        e->scale.vy += 96;
        effect_fire(e->reach, e->attack_height, e->state.b[0]);
        e->light = e->life * 256;
        e->velocity.vy += 2;
        break;
    case 0x56:
    case 0x5f:
    case 0x70:
        e->scale.vx += 96;
        e->scale.vy += 96;
        REACH(e, e->scale.vx * 896 / 4096);
        r = effect_attack_move(e->reach, e->attack_height, e->state.b[0]);
        if (r != 0) {
            if (r & 0x80) {
                effect_emit_behind(r);
                e->attack_delay = 3;
            }

            e->flags = ST_EFFECT_FREE;
        }

        if (e->life % 5 == 0)
            for (r = 0; r < 1; r++) {
                SVECTOR dir;
                VECTOR pos;

                DEBRIS(e, dir, pos, (s16)(rand() / 1024 + 48));
                SPAWN(e, 0xd5, &pos, &dir, 4096, e->model - 16);
            }

        FADE_IN(e);
        e->velocity.vy += 2;
        break;
    case 0xd5:
        e->scale.vx += 96;
        e->scale.vy += 96;
        effect_fire(e->reach, e->attack_height, e->state.b[0]);
        e->light = e->life * 256;
        e->velocity.vy -= 16;
        break;
    case 0x55:
    case 0x59:
    case 0x97:
        e->scale.vy = rcos((32 - e->life) << 6);
        e->scale.vx += 192;
        e->scale.vz += 192;
        REACH(e, e->scale.vx * 1536 / 4096);
        e->rotation.vy += 128;
        r = effect_fire(e->reach, e->attack_height, 0);
        if (r != 0) {
            if (r & 0x80) {
                effect_emit_behind(r);
                e->attack_delay = 3;
            }

            e->flags = ST_EFFECT_FREE;
        }

        FADE_IN(e);
        break;
    case 0x5d:
    case 0x65:
    case 0x75:
    case 0x77:
    case 0x78:
    case 0x79:
    case 0x80:
    case 0xa6:
        r = effect_attack_move(e->reach, e->attack_height, -256);
        HIT_ENDS(e, r);
        FADE_IN(e);
        break;
    case 0x7c:
    case 0x83:
    case 0x84:
    case 0x8e:
    case 0x91:
    case 0x96:
    case 0xa0:
    case 0xa7:
    case 0xa9:
        e->part = (e->life % 3) | 0x80;
        r = effect_attack_move(e->reach, e->attack_height, -256);
        HIT_ENDS(e, r);
        FADE_IN(e);
        break;
    case 0xe9: {
        int len;

        if (e->parent->flags == ST_EFFECT_FREE) {
            e->flags = ST_EFFECT_FREE;
            break;
        }

        len = e->parent->scale.vx * rcos(e->parent->rotation.vz) / 4096;
        x = len * rcos(e->parent->rotation.vy) / 4096;
        z = len * rsin(e->parent->rotation.vy) / 4096;
        y = rsin(e->parent->rotation.vz);
        e->position.vx = e->parent->position.vx + x;
        e->position.vy =
                e->parent->position.vy + e->parent->scale.vx * rsin(e->parent->rotation.vz) / 4096;
        e->position.vz = e->parent->position.vz + z;
        FADE_IN(e);
        break;
    }
    case 0xea: {
        int len;

        if (e->parent->flags == ST_EFFECT_FREE) {
            e->flags = ST_EFFECT_FREE;
            break;
        }

        len = e->parent->scale.vx * rcos(e->parent->rotation.vz + 2048) / 4096;
        x = len * rcos(e->parent->rotation.vy) / 4096;
        z = len * rsin(e->parent->rotation.vy) / 4096;
        y = rsin(e->parent->rotation.vz + 2048);
        e->position.vx = e->parent->position.vx + x;
        e->position.vy = e->parent->position.vy +
                         e->parent->scale.vx * rsin(e->parent->rotation.vz + 2048) / 4096;
        e->position.vz = e->parent->position.vz + z;
        FADE_IN(e);
        break;
    }
    case 0x40:
    case 0x5e:
    case 0x69:
    case 0x76:
    case 0x88:
    case 0x89:
    case 0x8b:
    case 0xa2:
    case 0xa4:
    case 0xa8: {
        int height;
        SVECTOR spare_dir;
        VECTOR spare_pos;

        if (kind != 0x5e)
            e->rotation.vy += rsin(64 - e->life);

        e->scale.vx += 128;
        e->scale.vy += 128;
        e->scale.vz += 128;
        e->reach = e->scale.vx / 2;
        height = e->scale.vy;
        height /= 2;
        e->attack_height = height;
        r = effect_attack(e->reach, height | 0x80000000, height / 2);
        if (r != 0 && (r & 0x80)) {
            effect_emit_behind(r);
            e->attack_delay = 3;
        }

        break;
    }
    default:
        break;
    }
}
