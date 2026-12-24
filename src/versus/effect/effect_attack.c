/*
 * A fighter's attack: the effects each attack kind spawns from the fighter's
 * facing, or the direct hit. VS's form of ST.EXE's effect_spawn_attack
 * (game/effect/effect_attack.c).
 * Part of VS.EXE object vs.fighter_control (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <versus/core/data.h>
#include <versus/core/buffer.h>
#include <versus/effect/effect.h>
#include <game/creature/creature.h>
#include <versus/fighter/fighter.h>

/* The object's switch tables (this file's and fighter_control.c's). */
RODATA(0x80011588, 0x33c)

/* The attack's origin: its offset turned by the fighter's facing. */
#define ORIGIN(o)                                                         \
    s = rsin(f->facing - 2048);                                           \
    c = rcos(f->facing - 2048);                                           \
    (o).vx = f->position.vx + (a->offset_x * c + a->offset_z * s) / 4096; \
    (o).vy = f->position.vy + a->offset_y;                                \
    (o).vz = f->position.vz + (a->offset_z * c - a->offset_x * s) / 4096

/* The attack's index among the fighter's attacks. */
#define INDEX() ((u8)(a - data->attacks))

/* Fighter n attacks with attack record a. */
ADDRESS(0x8002f334, 0x12ec)
void effect_spawn_attack(int n, VsAttack *a) {
    VECTOR p;
    SVECTOR dir;
    VECTOR q;
    SVECTOR step;
    VsFighter *f;
    VsFighterData *data;
    int s;
    int c;
    int i;

    f = &shared_buffer.fighter[n];
    data = &f->data;
    switch ((s16)a->effect) {
    case 0x30:
    case 0x38:
    case 0x66:
    case 0x7d:
    case 0xa1:
        ORIGIN(p);
        step.vx = rsin(f->facing - 2048) / 16;
        step.vz = rcos(f->facing - 2048) / 16;
        for (i = 0; i < 3; i++) {
            dir.vx = step.vx * (256 + i * 64) / 256;
            dir.vy = 0;
            dir.vz = step.vz * (256 + i * 64) / 256;
            effect_spawn(n, INDEX(), 0x81, a->effect, &p, &dir, 256, (SVECTOR *)&f->rot_x, i == 2);
        }

        break;
    case 0x3a:
        ORIGIN(q);
        step.vx = rsin(f->facing - 2048) / 16;
        step.vz = rcos(f->facing - 2048) / 16;
        for (i = 0; i < 3; i++) {
            dir.vx = step.vx * (512 + i * 128) / 512;
            dir.vy = 0;
            dir.vz = step.vz * (512 + i * 128) / 512;
            effect_jitter_offset(&dir, &p, &q);
            effect_spawn(n, INDEX(), 0x81, a->effect, &p, &dir, 4096, (SVECTOR *)&f->rot_x);
        }

        break;
    case 0x3e:
    case 0x48:
    case 0x5e:
    case 0x6c:
    case 0x71:
    case 0x7a:
    case 0x89:
    case 0x93:
        ORIGIN(q);
        dir.vx = rsin(f->facing - 2048) / 16;
        dir.vy = 0;
        dir.vz = rcos(f->facing - 2048) / 16;
        effect_jitter_offset(&dir, &p, &q);
        effect_spawn(n, INDEX(), 0x81, a->effect, &p, &dir, 512, (SVECTOR *)&f->rot_x);
        break;
    case 0x57:
    case 0x61:
    case 0x68:
    case 0x74:
        ORIGIN(p);
        dir.vx = rsin(f->facing - 2048) * 384 / 4096;
        if ((s16)a->effect == 0x74) {
            dir.vy = 200;
        } else {
            dir.vy = 0;
        }

        dir.vz = rcos(f->facing - 2048) * 384 / 4096;
        effect_spawn(n, INDEX(), 0x81, a->effect, &p, &dir, 1024);
        break;
    case 0x40:
    case 0x5d:
    case 0x65:
    case 0x69:
    case 0x75:
    case 0x76:
    case 0x77:
    case 0x78:
    case 0x79:
    case 0x80:
    case 0x88:
    case 0x8b:
    case 0xa2:
    case 0xa4:
    case 0xa6:
    case 0xa8:
        ORIGIN(p);
        dir.vx = rsin(f->facing - 2048) * 384 / 4096;
        if ((s16)a->effect == 0xa6) {
            dir.vy = 200;
        } else {
            dir.vy = 0;
        }

        dir.vz = rcos(f->facing - 2048) * 384 / 4096;
        effect_spawn(n, INDEX(), 0x81, a->effect, &p, &dir, 4096, (SVECTOR *)&f->rot_x);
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
        ORIGIN(p);
        dir.vx = rsin(f->facing - 2048) * 384 / 4096;
        dir.vy = 0;
        dir.vz = rcos(f->facing - 2048) * 384 / 4096;
        effect_spawn(n, INDEX(), 0x81, a->effect, &p, &dir, 512, (SVECTOR *)1);
        break;
    case 0x58:
    case 0x5c:
    case 0x62:
    case 0x63:
    case 0x67:
    case 0x8c:
    case 0x95:
    case 0x9c:
    case 0x9e:
        ORIGIN(p);
        dir.vx = rsin(f->facing - 2048) / 8;
        dir.vy = 0;
        dir.vz = rcos(f->facing - 2048) / 8;
        effect_spawn(n, INDEX(), 0x81, a->effect, &p, &dir, 512);
        break;
    case 0x56:
    case 0x5f:
    case 0x70:
        ORIGIN(q);
        dir.vx = rsin(f->facing - 2048) / 8;
        dir.vy = 0;
        dir.vz = rcos(f->facing - 2048) / 8;
        for (i = 0; i < 4; i++) {
            effect_jitter_offset(&dir, &p, &q);
            effect_spawn(n, INDEX(), 0x81, a->effect, &q, &dir, 1024, 1);
        }

        break;
    case 0x55:
    case 0x59:
    case 0x97:
        ORIGIN(p);
        dir.vx = rsin(f->facing - 2048) / 16;
        dir.vy = 0;
        dir.vz = rcos(f->facing - 2048) / 16;
        effect_spawn(n, INDEX(), 0x81, a->effect, &p, &dir, 512);
        break;
    case 0x31:
    case 0x32:
    case 0x6a:
        ORIGIN(q);
        for (i = 0; i < 4; i++) {
            effect_random_offset(&dir, &p, &q, -data->height, -48);
            effect_spawn(n, INDEX(), 0x81, a->effect, &p, &dir, 1536, i & 1);
        }

        break;
    case 0x47:
    case 0x6b:
    case 0x9b:
    case 0xa3:
        ORIGIN(q);
        for (i = 0; i < 4; i++) {
            effect_random_offset(&dir, &p, &q, 0, -48);
            effect_spawn(n, INDEX(), 0x81, a->effect, &p, &dir, 1536, i & 1);
        }

        break;
    case 0x33:
    case 0x34:
    case 0x36:
    case 0x37:
    case 0x39:
    case 0x3c:
    case 0x43:
    case 0x45:
    case 0x4a:
    case 0x4b:
    case 0x4d:
    case 0x4f:
    case 0x51:
    case 0x60:
    case 0x6e:
    case 0x6f:
    case 0x73:
    case 0x7f:
    case 0x85:
    case 0x87:
    case 0x8f:
    case 0x90:
    case 0x92:
    case 0x98:
    case 0x99:
    case 0x9d:
    case 0x9f:
    case 0xa5:
        ORIGIN(q);
        dir.vx = rsin(f->facing - 2048) / 64;
        dir.vy = 0;
        dir.vz = rcos(f->facing - 2048) / 64;
        for (i = 0; i < 4; i++) {
            effect_jitter_offset(&dir, &p, &q);
            effect_spawn(n, INDEX(), 0x81, a->effect, &p, &dir, 1024, i & 1);
        }

        break;
    case 0xc8:
    case 0xca:
    case 0xcd:
    case 0xd0:
    case 0xd3:
    case 0xd8:
    case 0xdb:
    case 0xde:
    case 0xe1:
    case 0xe4:
    case 0xe6:
    case 0xeb:
    case 0xee:
        ORIGIN(p);
        dir.vx = rsin(f->facing - 2048) * 768 / 4096;
        dir.vy = 0;
        dir.vz = rcos(f->facing - 2048) * 768 / 4096;
        effect_spawn(n, INDEX(), 0x81, a->effect, &p, &dir, 2048, (SVECTOR *)&f->rot_x);
        break;
    case 0x3b:
    case 0x44:
    case 0x4c:
    case 0x4e:
    case 0x50:
    case 0x54:
    case 0x5b:
    case 0x9a:
    case 0xf0:
    case 0xf1:
    case 0xf2:
    case 0xf3:
    case 0xf4:
    case 0xf5:
    case 0xf6:
        fighter_apply_attack_hit(n, INDEX());
        break;
    }
}
