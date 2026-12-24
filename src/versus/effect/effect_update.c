/*
 * The per-kind effect update (one frame of the current effect, by kind), the
 * effect pool's clear and run, and the effects' model draw. VS's form of
 * ST.EXE's effect_update (game/effect/effect_update.c): the same kinds from
 * 0x30 up, hitting the owner's opponent instead of making ST's attack
 * requests.
 * Part of VS.EXE object vs.effect_spawn_run (config/units.toml lists its sources).
 */
#include <kf/lib/abi.h>
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/countof.h>
#include <kf/lib/types.h>
#include <LIBGTE.H>
#include <psyq/libc.h>
#include <game/effect/effect.h>
#include <versus/core/data.h>
#include <versus/core/buffer.h>
#include <versus/effect/effect.h>
#include <INLINE_C.H>
#include <GTEMAC.H>
#include <game/model/mesh.h>
#include <versus/core/scratch.h>
#include <versus/anim/anim.h>
#include <versus/fighter/fighter.h>
#include <versus/model/mesh.h>
#include <game/effect/effect_local.h>

/* Fades the effect in over its last 32 frames. */
#define FADE_IN(e)      \
    if ((e)->life < 32) \
    (e)->light = (e)->life * 128

/* The owner's attack hits its opponent. */
#define HIT(e) fighter_apply_attack_hit((e)->owner.vs.fighter, (e)->owner.vs.attack_index)

/* A hit, while the effect has hits left. */
#define HIT_COUNTED(e, reached)           \
    if ((reached) && (e)->attack_delay) { \
        HIT(e);                           \
        (e)->attack_delay--;              \
    }

/* A hit that ends the effect. */
#define HIT_ONCE(e, reached)         \
    if (reached) {                   \
        HIT(e);                      \
        (e)->flags = ST_EFFECT_FREE; \
    }

/* Spawns an effect of kind `kind` for the current effect's owner with the
 * remaining arguments. */
#define SPAWN(e, kind, args...) \
    effect_spawn((e)->owner.vs.fighter, (e)->owner.vs.attack_index, (e)->flags, kind, args)

/* The two effects a kind turns into, at its place. */
#define SPAWN_PAIR(e, first, second)                                                   \
    SPAWN(e, first, &(e)->position, &(e)->velocity, (e)->scale.vx, &(e)->rotation, e); \
    SPAWN(e, second, &(e)->position, &(e)->velocity, (e)->scale.vx, &(e)->rotation, e)

/*
 * Runs the current effect (vs_effects.cur) for one frame.
 *
 * `unused` stands for 32 bytes of locals that retail's frame has ahead of
 * the first block's and that nothing reads or writes (ST.EXE's
 * effect_update has the same 32); their real declarations are not known.
 * The block locals whose addresses are passed on keep their stack slots
 * for the rest of the function (their kinds' pairs sit side by side);
 * only the ring kinds' block gives its slots back.
 */
ADDRESS(0x800335e8, 0x1ce4)
void effect_update(void) {
    StEffect *e = vs_effects.cur;
    int kind = e->kind;
    VECTOR unused[2];
    StEffect *child;
    int i;
    int r;
    int x;
    int y;
    int z;
    s16 shake;

    switch (kind) {
    case 0x30:
    case 0x38:
        e->scale.vx += 96;
        e->scale.vy += 96;
        REACH(e, e->scale.vx * 896 / 4096);
        HIT_COUNTED(e, effect_attack_move(e->reach, e->attack_height, 32));
        break;
    case 0x66:
        e->part = (e->life % 3) | 0x80;
        e->scale.vx += 96;
        e->scale.vy += 96;
        REACH(e, e->scale.vx * 896 / 4096);
        HIT_COUNTED(e, effect_attack_move(e->reach, e->attack_height, 32));
        break;
    case 0x7d:
    case 0xa1:
        e->part = (e->life % 3) | 0x84;
        e->scale.vx += 96;
        e->scale.vy += 96;
        REACH(e, e->scale.vx * 896 / 4096);
        HIT_COUNTED(e, effect_attack_move(e->reach, e->attack_height, 32));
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
        HIT_COUNTED(e, effect_attack_move(e->reach, e->attack_height, 32));
        if (e->position.vy > 0)
            e->flags = ST_EFFECT_FREE;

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
                child = SPAWN(e, 0x35, &e->position, &e->velocity, e->scale.vx, &e->rotation, e);
                SPAWN(e, 0xc9, &e->position, &e->velocity, e->scale.vx, &e->rotation, child);
            } else if (kind == 0xee) {
                child = SPAWN(e, 0x82, &e->position, &e->velocity, e->scale.vx, &e->rotation, e);
                SPAWN(e, 0xe5, &e->position, &e->velocity, e->scale.vx, &e->rotation, child);
            } else if (kind == 0xe4) {
                child = SPAWN(e, 0x82, &e->position, &e->velocity, e->scale.vx, &e->rotation, e);
                SPAWN(e, 0xe5, &e->position, &e->velocity, e->scale.vx, &e->rotation, child);
            } else if (kind == 0xd3) {
                child = SPAWN(e, 0x53, &e->position, &e->velocity, e->scale.vx, &e->rotation, e);
                SPAWN(e, 0xd4, &e->position, &e->velocity, e->scale.vx, &e->rotation, child);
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
        effect_attack_move(e->reach, e->attack_height, 128);
        FADE_IN(e);
        if (e->parent->flags == ST_EFFECT_FREE)
            e->flags = ST_EFFECT_FREE;

        break;
    case 0x35:
    case 0x53:
    case 0x82:
    case 0x8d:
        e->scale.vz += 224;
        HIT_COUNTED(e, effect_attack_move(e->reach, e->attack_height, 32));
        if (e->position.vx < -30000 || e->position.vx > 30000 || e->position.vz > 30000 ||
                e->position.vz < -30000)
            e->flags = ST_EFFECT_FREE;

        FADE_IN(e);
        break;
    case 0x3a:
        HIT_COUNTED(e, effect_attack_move(e->reach, e->attack_height, 128));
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
        if (effect_attack_move(e->reach, e->attack_height, 128) || e->position.vy >= 0) {
            for (i = 0; i < 4; i++) {
                SVECTOR dir;
                VECTOR pos;

                dir.vx = 8 - rand() / 2024;
                dir.vy = -48 - rand() / 1024;
                dir.vz = 8 - rand() / 2024;
                pos.vx = e->position.vx - dir.vx;
                pos.vy = e->position.vy;
                pos.vz = e->position.vz - dir.vz;
                if (kind == 0x3e)
                    SPAWN(e, 0x3f, &pos, &dir, 1536, i & 1);
                else if (kind == 0x6c)
                    SPAWN(e, 0x6d, &pos, &dir, 1536, i & 1);
                else if (kind == 0x48)
                    SPAWN(e, 0x49, &pos, &dir, 1536, i & 1);
                else if (kind == 0x93)
                    SPAWN(e, 0x94, &pos, &dir, 1536, i & 1);
                else if (kind == 0x71)
                    SPAWN(e, 0x72, &pos, &dir, 1536, i & 1);
                else if (kind == 0x7a)
                    SPAWN(e, 0x7b, &pos, &dir, 1536, i & 1);
            }

            e->flags = ST_EFFECT_FREE;
        }

        if (e->life < 32) {
            e->draw_flags = 13;
            e->light = e->life * 128;
        }

        e->velocity.vy += 8;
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
            VsFighter *f = &shared_buffer.fighter[e->owner.vs.fighter];
            SVECTOR v;
            MATRIX m;
            SVECTOR rot;
            VECTOR vec;

            if (f->data.attacks[e->owner.vs.attack_index].offset_x == -32768) {
                if (f->model_kind == 2) {
                    anim_get_vertex(e->owner.vs.fighter, f->anim, f->anim_frame,
                            f->data.attacks[e->owner.vs.attack_index].offset_z, &v);
                } else {
                    anim_set_node_vertex(e->owner.vs.fighter,
                            f->data.attacks[e->owner.vs.attack_index].offset_y,
                            f->data.attacks[e->owner.vs.attack_index].offset_z, &vec);
                    v.vx = vec.vx;
                    v.vy = vec.vy;
                    v.vz = vec.vz;
                }

                rot.vx = 0;
                rot.vy = f->facing;
                rot.vz = 0;
                RotMatrix(&rot, &m);
                ApplyMatrixSV(&m, &v, &v);
                e->position.vx = f->position.vx + v.vx;
                e->position.vy = f->position.vy + v.vy;
                e->position.vz = f->position.vz + v.vz;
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
    case 0x7e:
    case 0x81:
    case 0x86:
    case 0x8a: {
        SVECTOR dir;
        VECTOR pos;
        int len;

        SCALE(e, rcos(e->life << 11) / 4);
        e->state.h += 32;
        if (e->state.h >= -128)
            e->state.h = -128;

        if (e->kind == 0x7e || e->kind == 0x81)
            len = (current_fighter->position.vy + current_fighter->data.origin_height -
                          e->parent->position.vy) *
                  rcos(e->state.h) / rsin(e->state.h);
        else
            len = (current_fighter->position.vy - e->parent->position.vy) * rcos(e->state.h) /
                  rsin(e->state.h);

        e->position.vx = e->parent->position.vx - len * rcos(e->parent->rotation.vy + 1024) / 4096;
        e->position.vz = e->parent->position.vz + len * rsin(e->parent->rotation.vy + 1024) / 4096;
        e->position.vy = 0;
        FADE_IN(e);
        HIT_COUNTED(e, effect_reaches_opponent(1024, 0x80000400));
        pos.vx = e->position.vx;
        pos.vy = e->position.vy;
        pos.vz = e->position.vz;
        dir.vx = 0;
        dir.vy = 0;
        dir.vz = 0;
        if (kind == 0x3d)
            SPAWN(e, 0xcc, &pos, &dir, 512, 256, 6, 3);
        else if (kind == 0x8a)
            SPAWN(e, 0xed, &pos, &dir, 512, 256, 6, 3);
        else if (kind == 0x46)
            SPAWN(e, 0xcf, &pos, &dir, 512, 256, 6, 3);
        else if (kind == 0x81)
            SPAWN(e, 0xe3, &pos, &dir, 512, 256, 6, 3);
        else if (kind == 0x52)
            SPAWN(e, 0xd2, &pos, &dir, 512, 256, 6, 3);
        else if (kind == 0x86)
            SPAWN(e, 0xe8, &pos, &dir, 512, 256, 6, 3);
        else if (kind == 0x5a)
            SPAWN(e, 0xda, &pos, &dir, 512, 256, 6, 3);
        else if (kind == 0x64)
            SPAWN(e, 0xdd, &pos, &dir, 512, 256, 6, 3);
        else if (kind == 0x7e)
            SPAWN(e, 0xe0, &pos, &dir, 512, 256, 6, 3);

        break;
    }
    case 0xcb:
    case 0xce:
    case 0xd1:
    case 0xd9:
    case 0xdc:
    case 0xdf:
    case 0xe2:
    case 0xe7:
    case 0xec:
        e->position.vx = e->parent->position.vx;
        e->position.vy = e->parent->position.vy;
        e->position.vz = e->parent->position.vz;
        e->state.h += 32;
        if (e->state.h >= -128)
            e->state.h = -128;

        {
            int dy;
            int len;

            if (e->kind == 0xdf || e->kind == 0xe2) {
                len = (current_fighter->position.vy + current_fighter->data.origin_height -
                              e->parent->position.vy) *
                      rcos(e->state.h) / rsin(e->state.h);
                dy = current_fighter->position.vy + current_fighter->data.origin_height -
                     e->parent->position.vy;
            } else {
                len = (current_fighter->position.vy - e->parent->position.vy) * rcos(e->state.h) /
                      rsin(e->state.h);
                dy = current_fighter->position.vy - e->parent->position.vy;
            }

            e->scale.vz = SquareRoot0(len * len + dy * dy);
        }
        e->rotation.vx = -e->state.h;
        if (e->life < 8)
            e->light = e->life * 512;

        break;
    case 0xcc:
    case 0xcf:
    case 0xd2:
    case 0xda:
    case 0xdd:
    case 0xe0:
    case 0xe3:
    case 0xe8:
    case 0xed:
        e->position.vx += e->velocity.vx;
        e->position.vy += e->velocity.vy;
        e->position.vz += e->velocity.vz;
        e->scale.vx += e->state.h;
        e->scale.vz = e->scale.vx;
        if (e->step < 3)
            e->scale.vy = e->scale.vx * 2;
        else
            e->scale.vy -= e->state.h;

        e->step++;
        break;
    case 0x47:
    case 0x9b:
        e->scale.vx += 128;
        e->scale.vy += 128;
        REACH(e, e->scale.vx * 896 / 4096);
        effect_attack_move(e->reach, e->attack_height, e->state.b[0]);
        FADE_IN(e);
        e->velocity.vy += 2;
        if (e->attack_delay == 0) {
            HIT(e);
            e->attack_delay = 32;
        } else {
            e->attack_delay--;
        }

        shake = (rand() - 16384) >> ((64 - e->life) / 8 + 9);
        if (shake < -2 || shake > 2)
            vs_gfx_state.camera_pos.vy += shake * 10;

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
        HIT_ONCE(e, effect_attack_move(e->reach, e->attack_height, 256));
        if (e->life % 5 == 0) {
            SVECTOR dir;
            VECTOR pos;

            dir.vx = e->velocity.vx / 4 - (s16)(rand() / 1024 - 16);
            dir.vy = e->velocity.vy / 4 - rand() / 1024;
            dir.vz = e->velocity.vz / 4 - (s16)(rand() / 1024 - 16);
            pos.vx = e->position.vx - dir.vx;
            pos.vy = e->position.vy;
            pos.vz = e->position.vz - dir.vz;
            SPAWN(e, 0xd7, &pos, &dir, 512);
        }

        FADE_IN(e);
        if (e->position.vy > 0)
            e->flags = ST_EFFECT_FREE;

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
        effect_attack_move(e->reach, e->attack_height, e->state.b[0]);
        e->light = e->life * 256;
        e->velocity.vy += 2;
        break;
    case 0x56:
    case 0x5f:
    case 0x70:
        e->scale.vx += 96;
        e->scale.vy += 96;
        REACH(e, e->scale.vx * 896 / 4096);
        HIT_COUNTED(e, effect_attack_move(e->reach, e->attack_height, e->state.b[0]));
        if (e->life % 5 == 0) {
            SVECTOR dir;
            VECTOR pos;

            dir.vx = e->velocity.vx / 4 - (s16)(rand() / 1024 - 16);
            dir.vy = e->velocity.vy / 4 - (s16)(rand() / 1024 + 48);
            dir.vz = e->velocity.vz / 4 - (s16)(rand() / 1024 - 16);
            pos.vx = e->position.vx - dir.vx;
            pos.vy = e->position.vy;
            pos.vz = e->position.vz - dir.vz;
            SPAWN(e, 0xd5, &pos, &dir, 4096);
        }

        FADE_IN(e);
        e->velocity.vy += 2;
        break;
    case 0xd5:
        e->scale.vx += 96;
        e->scale.vy += 96;
        effect_attack_move(e->reach, e->attack_height, e->state.b[0]);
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
        HIT_COUNTED(e, effect_attack_move(e->reach, e->attack_height, 0));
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
        HIT_ONCE(e, effect_attack_move(e->reach, e->attack_height, -256));
        FADE_IN(e);
        if (e->position.vy > 0)
            e->flags = ST_EFFECT_FREE;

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
        HIT_ONCE(e, effect_attack_move(e->reach, e->attack_height, -256));
        FADE_IN(e);
        break;
    case 0xe9:
        if (e->parent->flags == ST_EFFECT_FREE) {
            e->flags = ST_EFFECT_FREE;
            break;
        }

        r = e->parent->scale.vx * rcos(e->parent->rotation.vz) / 4096;
        x = r * rcos(e->parent->rotation.vy) / 4096;
        z = r * rsin(e->parent->rotation.vy) / 4096;
        y = rsin(e->parent->rotation.vz);
        e->position.vx = e->parent->position.vx + x;
        e->position.vy =
                e->parent->position.vy + e->parent->scale.vx * rsin(e->parent->rotation.vz) / 4096;
        e->position.vz = e->parent->position.vz + z;
        FADE_IN(e);
        break;
    case 0xea:
        if (e->parent->flags == ST_EFFECT_FREE) {
            e->flags = ST_EFFECT_FREE;
            break;
        }

        r = e->parent->scale.vx * rcos(e->parent->rotation.vz + 2048) / 4096;
        x = r * rcos(e->parent->rotation.vy) / 4096;
        z = r * rsin(e->parent->rotation.vy) / 4096;
        y = rsin(e->parent->rotation.vz + 2048);
        e->position.vx = e->parent->position.vx + x;
        e->position.vy = e->parent->position.vy +
                         e->parent->scale.vx * rsin(e->parent->rotation.vz + 2048) / 4096;
        e->position.vz = e->parent->position.vz + z;
        FADE_IN(e);
        break;
    case 0x40:
    case 0x5e:
    case 0x69:
    case 0x76:
    case 0x88:
    case 0x89:
    case 0x8b:
    case 0xa2:
    case 0xa4:
    case 0xa8:
        if (kind != 0x5e)
            e->rotation.vy += rsin(64 - e->life);

        e->scale.vx += 128;
        e->scale.vy += 128;
        e->scale.vz += 128;
        e->reach = e->scale.vx / 2;
        e->attack_height = e->scale.vx / 2;
        HIT_COUNTED(e, effect_reaches_opponent(e->reach, e->attack_height | 0x80000000));
        break;
    default:
        break;
    }
}

/*
 * Clearing and running the effect pool. VS's copies of
 * ST.EXE's src/game/effect/effect_run.c functions.
 */
ADDRESS(0x800352cc, 0x30)
void effects_clear(void) {
    StEffect *e = vs_effects.slots;
    u16 i;

    for (i = 0; i < ST_EFFECT_SLOTS; i++) {
        e->flags = ST_EFFECT_FREE;
        e++;
    }
}

/* Runs every live effect for one frame through the interpreter, freeing
 * those whose time is up. */
ADDRESS(0x800352fc, 0xd4)
void effects_run(void) {
    StEffect *e = vs_effects.slots;

    for (vs_effects.index = 0; vs_effects.index < ST_EFFECT_SLOTS; vs_effects.index++) {
        if (e->flags != ST_EFFECT_FREE) {
            vs_effects.cur = e;
            vs_effects.def =
                    KF_PAST_END_ADDRESS(vs_effects.defs, e->kind, ARRAY_COUNT(vs_effects.defs));
            if (--e->life == -1)
                e->flags = ST_EFFECT_FREE;
            else
                effect_update();
        }

        e++;
    }
}

/*
 * Drawing one effect model part and the effects' models.
 */
/* Projects the current part's vertices: RTPT in threes, the first group
 * ahead of the loop so each pass stores one group and starts the next, then
 * RTPS for the rest. */
#define PROJECT(sp, out, in, n)                                    \
    {                                                              \
        (sp)->vertex_count += (sp)->header->n_vertices;            \
        out = (MeshVertex *)(sp)->vertices;                        \
        in = (SVECTOR *)(sp)->local_vertices;                      \
        n = (sp)->header->n_vertices / 3;                          \
        if (n--) {                                                 \
            gte_ldv3c(in);                                         \
            gte_rtpt();                                            \
            in += 3;                                               \
            for (;;) {                                             \
                gte_stsxy3(&out[0].sxy, &out[1].sxy, &out[2].sxy); \
                gte_stsz3(&out[0].z, &out[1].z, &out[2].z);        \
                out += 3;                                          \
                if (!n--)                                          \
                    break;                                         \
                gte_ldv3c(in);                                     \
                in += 3;                                           \
                gte_rtpt();                                        \
            }                                                      \
        }                                                          \
        n = (sp)->header->n_vertices % 3;                          \
        while (n--) {                                              \
            gte_ldv0(in);                                          \
            gte_rtps();                                            \
            in++;                                                  \
            gte_stsxy(&out->sxy);                                  \
            gte_stsz(&out->z);                                     \
            out++;                                                 \
        }                                                          \
    }

ADDRESS(0x800353d0, 0x798)
void effect_draw_model_part(u8 *model, VECTOR *pos, SVECTOR *rot, SVECTOR *scale, MATRIX *view,
        u8 part, short light, u8 flags, int z) {
    VsScratchPad *sp = VS_SCRATCHPAD;
    SVECTOR rel;
    VECTOR s;
    MATRIX work0;
    MATRIX work1;
    VsLights lights = { { { 3000, -3700, -1500 }, { -2000, -3700, -3000 }, { 0, 1000, 0 } }, 0,
        { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, 0, { 200, 200, 200, 0 }, { -1, -1 } };
    MATRIX unit = { { { 4096, 0, 0 }, { 0, 4096, 0 }, { 0, 0, 4096 } }, { 0, 0, 0 } };
    long flag;
    MeshVertex *out;
    SVECTOR *in;
    int n;

    (void)flags;
    (void)z;
    sp->vertices = (u8 *)vs_gfx_state.projected_vertices;
    sp->unk48 = (u8 *)vs_gfx_state.projected_vertices;
    sp->vertex_count = vs_gfx_state.vertex_face_counts[0];
    sp->face_count = vs_gfx_state.vertex_face_counts[1];
    sp->prim_count = vs_gfx_state.prim_count;
    sp->prim_alloc_count = vs_gfx_state.prim_alloc_count;
    sp->prim = vs_gfx_state.packet->cur;
    sp->prim_end = vs_gfx_state.packet->end;
    gte_SetRotMatrix(&vs_gfx_state.view_matrix);
    SetTransMatrix(&vs_gfx_state.view_matrix);
    if (view) {
        rel.vx = pos->vx - vs_gfx_state.camera_pos.vx;
        rel.vy = pos->vy - vs_gfx_state.camera_pos.vy;
        rel.vz = pos->vz - vs_gfx_state.camera_pos.vz;
        gte_RotTrans(&rel, (VECTOR *)sp->matrix.t, &flag);
    } else {
        sp->matrix.t[0] = pos->vx;
        sp->matrix.t[1] = pos->vy;
        sp->matrix.t[2] = pos->vz;
    }

    RotMatrixYXZ(rot, &sp->matrix);
    gte_SetColorMatrix(&lights.lc);
    gte_SetLightMatrix(&lights.l);
    if (scale) {
        s.vx = scale->vx;
        s.vy = scale->vy;
        s.vz = scale->vz;
        ScaleMatrix(&sp->matrix, &s);
    }

    if (view) {
        gte_MulMatrix0(view, &sp->matrix, &sp->matrix);
    }

    gte_SetRotMatrix(&sp->matrix);
    SetTransMatrix(&sp->matrix);
    sp->model = model;
    sp->header = MODEL_PARTS(sp->model) + part;
    sp->local_vertices = sp->model + MODEL_HEADER_SIZE + sp->header->vertices;
    if (view) {
        PROJECT(sp, out, in, n);
    } else {
        PROJECT(sp, out, in, n);
    }

    KF_PORT_HOOK(vs_effect_part, pos);
    sp->rgb.r = light / 32;
    sp->rgb.g = light / 32;
    sp->rgb.b = light / 32;
    sp->rgb.cd = 0;
    mesh_draw_part_nccs(part);
    vs_gfx_state.packet->cur = sp->prim;
    vs_gfx_state.packet->end = sp->prim_end;
    vs_gfx_state.vertex_face_counts[0] = sp->vertex_count;
    vs_gfx_state.vertex_face_counts[1] = sp->face_count;
    vs_gfx_state.prim_count = sp->prim_count;
    vs_gfx_state.prim_alloc_count = sp->prim_alloc_count;
}

/* Draws every live effect with a model (VS's copy of ST.EXE's
 * world_draw_effects_placements, src/game/world/world_objects.c): kind 0
 * through the camera, kind 4 without a view. */
ADDRESS(0x80035b68, 0x204)
void effects_draw(void) {
    VsScratchPad *sp = VS_SCRATCHPAD;
    StEffect *o = vs_effects.slots;
    MATRIX unit = { { { ONE, 0, 0 }, { 0, ONE, 0 }, { 0, 0, ONE } } };
    int i;

    for (i = 127; i != -1; o++, i--) {
        if (o->flags == ST_EFFECT_FREE)
            continue;

        if ((o->draw_mode & 3) == 0)
            continue;

        sp->effect_pos = o->position;
        sp->clut_base = o->clut_base;
        switch (o->draw_mode & 0xc) {
        case 0:
            sp->near_z = 11;
            sp->far_z = 4103;
            sp->ot = vs_gfx_state.ot_cur - 7;
            effect_draw_model_part((u8 *)shared_buffer.fighter[o->owner.vs.fighter].effect_model,
                    &o->position, &o->rotation, &o->scale, &vs_gfx_state.view_matrix,
                    o->part & 0x7f, o->light, o->draw_flags, 0);
            break;
        case 4:
            sp->near_z = 11;
            sp->far_z = 4103;
            sp->ot = vs_gfx_state.ot_cur - 7;
            effect_draw_model_part((u8 *)shared_buffer.fighter[o->owner.vs.fighter].effect_model,
                    &o->position, &o->rotation, &o->scale, &unit, o->part & 0x7f, o->light,
                    o->draw_flags, 0);
            break;
        case 8:
        case 12:
            break;
        }
    }
}
