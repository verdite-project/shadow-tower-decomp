/*
 * Spawning an effect. VS's form of ST.EXE's effect_spawn
 * (game/effect/effect_spawn.c): the same kinds from 0x30 up, owned by a
 * fighter and one of its attacks. SCALE and REACH, which effect_update.c uses
 * too, come from <game/effect/effect_local.h>.
 * Part of VS.EXE object vs.effect_spawn_run (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/abi.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <psyq/libc.h>
#include <game/effect/effect.h>
#include <versus/core/buffer.h>
#include <versus/effect/effect.h>
#include <game/effect/effect_local.h>

/* The object's constants, then its switch tables. */
RODATA(0x800118c4, 0x670)

/* A frame 0-2 of the model, at random. */
#define RANDOM_FRAME(frame)     \
    frame = rand() * 3 / 32768; \
    if (frame > 2)              \
    frame = 2

/*
 * Spawns an effect of kind `kind` for attack `attack` of fighter `n` at
 * `pos` moving by `dir` (either may be NULL); the arguments after `dir`
 * depend on the kind: mostly a scale, a rotation and a first delay.
 * Returns the effect, freed again for a kind without one, or NULL when
 * the pool is full.
 */
ADDRESS(0x80032404, 0xf38)
StEffect *effect_spawn(int n, u8 attack, u8 flags, u8 kind, VECTOR *pos, SVECTOR *dir, ...) {
    KF_VARARGS(args, dir);
    StEffect *e;
    VECTOR a;
    VECTOR b;
    u8 frame;
    e = effect_alloc();
    if (e != NULL) {
        e->flags = flags;
        e->kind = kind;
        if (pos != NULL) {
            e->position = *pos;
        }

        if (dir != NULL) {
            e->velocity = *dir;
        } else {
            e->velocity.vx = e->velocity.vy = e->velocity.vz = 0;
        }

        SCALE(e, 4096);
        e->draw_mode = 1;
        e->unk9 = 255;
        e->spawn_type = e->step = 0;
        e->rotation.vx = e->rotation.vy = e->rotation.vz = 0;
        e->anim_frame = 0;
        e->unk3 = 0;
        e->attack_delay = 0;
        e->light = 0;
        e->draw_flags = 0;
        e->life = -1;
        e->clut_base = 0;
        e->parent = NULL;
        e->owner.vs.fighter = n;
        e->owner.vs.attack_index = attack;
        switch (e->kind) {
        case 0x30:
        case 0x38:
            e->life = 96;
            e->part = 128;
            e->draw_flags = 7;
            e->unk9 = 51;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->rotation = *KF_VARARG_PTR(SVECTOR *, args, 2);
            REACH(e, e->scale.vx * 896 / 4096);
            e->attack_delay = KF_VARARG(args, 3);
            break;
        case 0x66:
            e->life = 96;
            e->part = 128;
            e->draw_flags = 5;
            e->unk9 = 51;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->rotation = *KF_VARARG_PTR(SVECTOR *, args, 2);
            REACH(e, e->scale.vx * 896 / 4096);
            e->attack_delay = KF_VARARG(args, 3);
            break;
        case 0x7d:
        case 0xa1:
            e->life = 96;
            e->part = 132;
            e->draw_flags = 5;
            e->unk9 = 51;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->rotation = *KF_VARARG_PTR(SVECTOR *, args, 2);
            REACH(e, e->scale.vx * 896 / 4096);
            e->attack_delay = KF_VARARG(args, 3);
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
        case 0x47:
        case 0x49:
        case 0x4a:
        case 0x4b:
        case 0x4d:
        case 0x4f:
        case 0x51:
        case 0x56:
        case 0x5f:
        case 0x60:
        case 0x6a:
        case 0x6b:
        case 0x6d:
        case 0x6e:
        case 0x6f:
        case 0x70:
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
        case 0x9b:
        case 0x9d:
        case 0x9f:
        case 0xa3:
        case 0xa5:
            e->draw_mode = 5;
            if (e->kind == 0x87) {
                e->life = 128;
            } else {
                e->life = 64;
            }

            RANDOM_FRAME(frame);
            if (e->kind == 0x60) {
                frame += 4;
            }

            if (e->kind == 0x99) {
                frame += 3;
            }

            if (e->kind == 0x79) {
                frame += 2;
            }

            if (e->kind == 0x85) {
                frame += 4;
            }

            if (e->kind == 0xa3) {
                frame += 2;
            }

            e->part = frame | 0x80;
            if (e->kind == 0x34 || e->kind == 0x8f || e->kind == 0x85 || e->kind == 0x4b ||
                    e->kind == 0x73) {
                e->draw_flags = 14;
            } else {
                e->draw_flags = 15;
            }

            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            REACH(e, e->scale.vx / 8);
            if (e->kind == 0x56 || e->kind == 0x5f || e->kind == 0x79 || e->kind == 0x70) {
                e->state.b[0] = (rand() >> 9) - 128;
            } else {
                e->state.b[0] = (rand() >> 11) + 16;
            }

            e->attack_delay = KF_VARARG(args, 2);
            break;
        case 0xc8:
        case 0xd3:
        case 0xe4:
        case 0xee:
            e->draw_mode = 1;
            e->life = 32;
            e->part = 130;
            e->draw_flags = 13;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->rotation = *KF_VARARG_PTR(SVECTOR *, args, 2);
            REACH(e, e->scale.vx / 8);
            e->attack_delay = 1;
            break;
        case 0xc9:
        case 0xd4:
        case 0xe5:
        case 0xef:
            e->draw_mode = 1;
            e->life = 96;
            e->part = 128;
            e->draw_flags = 13;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->rotation = *KF_VARARG_PTR(SVECTOR *, args, 2);
            REACH(e, e->scale.vx / 8);
            e->state.h = -896;
            e->parent = KF_VARARG_PTR(StEffect *, args, 3);
            e->attack_delay = 1;
            break;
        case 0x35:
        case 0x53:
        case 0x82:
        case 0x8d:
            e->draw_mode = 1;
            e->life = 96;
            e->part = 129;
            e->draw_flags = 13;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->rotation = *KF_VARARG_PTR(SVECTOR *, args, 2);
            REACH(e, e->scale.vx / 8);
            e->state.h = -896;
            e->parent = KF_VARARG_PTR(StEffect *, args, 3);
            e->attack_delay = 1;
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
            e->draw_mode = 1;
            e->life = 36;
            e->part = 130;
            e->draw_flags = 13;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->rotation = *KF_VARARG_PTR(SVECTOR *, args, 2);
            REACH(e, e->scale.vx / 8);
            e->attack_delay = 1;
            break;
        case 0x3d:
        case 0x46:
        case 0x52:
        case 0x5a:
        case 0x64:
        case 0x7e:
        case 0x81:
        case 0x86:
        case 0x8a:
            e->draw_mode = 5;
            e->life = 32;
            e->part = 128;
            e->draw_flags = 13;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->rotation = *KF_VARARG_PTR(SVECTOR *, args, 2);
            e->state.h = -896;
            REACH(e, e->scale.vx);
            e->parent = KF_VARARG_PTR(StEffect *, args, 3);
            if (e->kind == 0x7e || e->kind == 0x81) {
                e->position.vy = shared_buffer.fighter[e->owner.vs.fighter].data.height + 1600;
            } else {
                e->position.vy = shared_buffer.fighter[e->owner.vs.fighter].data.height;
            }

            e->rotation.vy = 0;
            e->velocity.vx = 0;
            e->velocity.vy = 0;
            e->velocity.vz = 0;
            e->attack_delay = 1;
            break;
        case 0xcb:
        case 0xce:
        case 0xd1:
        case 0xd9:
        case 0xdc:
        case 0xdf:
        case 0xe2:
        case 0xe7:
        case 0xec:
            e->draw_mode = 1;
            e->life = 32;
            e->part = 129;
            e->draw_flags = 13;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->rotation = *KF_VARARG_PTR(SVECTOR *, args, 2);
            REACH(e, e->scale.vx / 8);
            e->state.h = -896;
            e->parent = KF_VARARG_PTR(StEffect *, args, 3);
            e->attack_delay = 1;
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
            e->draw_mode = 5;
            e->draw_flags = KF_VARARG(args, 4) | 4;
            e->unk9 = 51;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->part = 131;
            e->state.h = KF_VARARG(args, 2);
            e->life = KF_VARARG(args, 3);
            e->attack_delay = 1;
            break;
        case 0x3a:
            e->draw_mode = 1;
            e->life = 32;
            e->part = 128;
            e->draw_flags = 0;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->rotation = *KF_VARARG_PTR(SVECTOR *, args, 2);
            REACH(e, e->scale.vx / 8);
            e->attack_delay = 1;
            break;
        case 0x3e:
        case 0x41:
        case 0x48:
        case 0x5e:
        case 0x6c:
        case 0x71:
        case 0x7a:
        case 0x89:
        case 0x93:
        case 0xa4:
            e->draw_mode = 1;
            e->life = 64;
            e->part = 131;
            if (e->kind == 0x5e) {
                e->part = 128;
            }

            if (e->kind == 0xa4) {
                e->part = 133;
            }

            e->draw_flags = 13;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->rotation = *KF_VARARG_PTR(SVECTOR *, args, 2);
            e->attack_delay = 1;
            REACH(e, e->scale.vx / 2);
            break;
        case 0xd5:
            e->draw_mode = 5;
            e->life = 16;
            RANDOM_FRAME(frame);
            e->part = (frame + 3) | 0x80;
            e->draw_flags = 15;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->state.b[0] = (rand() >> 11) + 16;
            e->attack_delay = 1;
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
            e->draw_mode = 1;
            e->life = 64;
            e->part = 131;
            e->draw_flags = 15;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            REACH(e, e->scale.vx * 1536 / 4096);
            effect_spawn(e->owner.vs.fighter, e->owner.vs.attack_index, e->flags, 0xd6,
                    &e->position, &e->velocity, e->scale.vx, e);
            e->attack_delay = 1;
            break;
        case 0xd6:
            e->draw_mode = 5;
            e->life = 64;
            e->part = 128;
            e->draw_flags = 15;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->parent = KF_VARARG_PTR(StEffect *, args, 2);
            e->attack_delay = 1;
            break;
        case 0xd7:
            e->draw_mode = 5;
            e->life = 16;
            RANDOM_FRAME(frame);
            e->part = frame | 0x80;
            e->draw_flags = 15;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->state.b[0] = (rand() >> 11) + 16;
            e->attack_delay = 1;
            break;
        case 0x55:
            e->draw_mode = 1;
            e->life = 64;
            e->part = 134;
            e->draw_flags = 15;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            REACH(e, e->scale.vx * 1536 / 4096);
            e->attack_delay = 1;
            break;
        case 0x59:
            e->draw_mode = 1;
            e->life = 64;
            e->part = 131;
            e->draw_flags = 15;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            REACH(e, e->scale.vx * 1536 / 4096);
            e->attack_delay = 1;
            break;
        case 0x97:
            e->draw_mode = 1;
            e->life = 64;
            e->part = 132;
            e->draw_flags = 15;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            REACH(e, e->scale.vx * 1536 / 4096);
            e->attack_delay = 1;
            break;
        case 0x65:
        case 0x75:
        case 0x77:
        case 0x80:
        case 0xa6:
            e->draw_mode = 5;
            e->life = 64;
            e->part = 128;
            e->draw_flags = 13;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->rotation = *KF_VARARG_PTR(SVECTOR *, args, 2);
            e->rotation.vx = 0;
            e->rotation.vy = 0;
            e->rotation.vz = 0;
            REACH(e, e->scale.vx / 8);
            e->attack_delay = 1;
            break;
        case 0x5d:
            e->draw_mode = 1;
            e->life = 64;
            e->part = 132;
            e->draw_flags = 0;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->rotation = *KF_VARARG_PTR(SVECTOR *, args, 2);
            REACH(e, e->scale.vx / 8);
            e->attack_delay = 1;
            break;
        case 0x69:
            e->draw_mode = 1;
            e->life = 64;
            e->part = 132;
            e->draw_flags = 13;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->rotation = *KF_VARARG_PTR(SVECTOR *, args, 2);
            e->attack_delay = 1;
            REACH(e, e->scale.vx / 2);
            break;
        case 0x76:
            e->draw_mode = 1;
            e->life = 64;
            e->part = 129;
            e->draw_flags = 13;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->rotation = *KF_VARARG_PTR(SVECTOR *, args, 2);
            e->attack_delay = 1;
            REACH(e, e->scale.vx / 2);
            break;
        case 0x40:
        case 0x88:
        case 0x8b:
        case 0xa2:
        case 0xa8:
            e->draw_mode = 1;
            e->life = 64;
            e->part = 128;
            if (e->kind == 0xa8) {
                e->part = 132;
            }

            if (e->kind == 0x40) {
                e->part = 132;
            }

            if (e->kind == 0x40) {
                e->draw_flags = 14;
            } else {
                e->draw_flags = 13;
            }

            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->rotation = *KF_VARARG_PTR(SVECTOR *, args, 2);
            e->attack_delay = 1;
            e->reach = e->scale.vx / 2;
            e->attack_height = e->scale.vy / 2;
            break;
        case 0x78:
        case 0x79:
            e->draw_mode = 1;
            e->life = 64;
            e->part = 128;
            e->draw_flags = 0;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->rotation = *KF_VARARG_PTR(SVECTOR *, args, 2);
            REACH(e, e->scale.vx / 8);
            e->attack_delay = 1;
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
            e->draw_mode = 1;
            e->life = 64;
            e->part = 128;
            e->draw_flags = 13;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->rotation = *KF_LOW_READ(KF_VARARG_PTR(SVECTOR *, args, 2));
            REACH(e, e->scale.vx);
            a.vx = e->position.vx + e->scale.vx * rcos(e->rotation.vz) / 4096;
            a.vy = e->position.vy + e->scale.vx * rsin(e->rotation.vz) / 4096;
            b.vx = e->position.vx + e->scale.vx * rcos(e->rotation.vz + 2048) / 4096;
            b.vy = e->position.vy + e->scale.vx * rsin(e->rotation.vz + 2048) / 4096;
            effect_spawn(e->owner.vs.fighter, e->owner.vs.attack_index, e->flags, 0xe9,
                    &e->position, &e->velocity, e->scale.vx, e);
            effect_spawn(e->owner.vs.fighter, e->owner.vs.attack_index, e->flags, 0xea,
                    &e->position, &e->velocity, e->scale.vx, e);
            e->attack_delay = 1;
            break;
        case 0xe9:
        case 0xea:
            e->draw_mode = 5;
            e->life = 64;
            e->part = 131;
            e->draw_flags = 13;
            e->light = 4096;
            SCALE(e, KF_VARARG(args, 1));
            e->parent = KF_VARARG_PTR(StEffect *, args, 2);
            e->attack_delay = 1;
            break;
        default:
            e->flags = ST_EFFECT_FREE;
            break;
        }
    }

    return e;
}
