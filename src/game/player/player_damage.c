/*
 * Player damage: the screen shake, taking damage, hits and hits in a
 * radius. Carries the shake offsets and the three area overlay words this
 * object allocates (see the comment at the data).
 * Part of ST.EXE object st.player (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <kf/lib/abi.h>
#include <kf/lib/null.h>
#include <RAND.H>
#include <LIBGTE.H>
#include <psyq/libc.h>
#include <game/core/data.h>
#include <game/player/player.h>
#include <game/world/vis.h>
#include <game/input/pad.h>
#include <game/player/stats.h>
#include <game/math/math.h>
#include <game/sound/sound_ids.h>

/* The screen shake offsets player_update_shake adds to the view angles. */
DATA(0x800881d0, 0x4, ".sbss")
static short shake[2];
/*
 * The area module's overlay pointers (st.area_load sets both from
 * overlay_area_start) and the unreferenced word before them: retail allocates
 * the three as one small COMMON batch right after shake, in hash-bucket
 * order. They are this object's: another object's small data would start
 * eight-aligned, and st.area_load reads overlay_load_target with lui pairs, so it
 * does not request it (its tentative overlay_area_hooks merges into this one).
 */
DATA(0x800881d4, 0x4, ".sbss")
s32 DAT_800881d4;
DATA(0x800881d8, 0x4, ".sbss")
u8 *overlay_area_hooks;
DATA(0x800881dc, 0x4, ".sbss")
u8 *overlay_load_target[1];

/* Steps the screen shake started by player_take_damage. */
ADDRESS(0x8003d594, 0x1f4)
void player_update_shake(void) {
    if (viewer.shake_timer < 0) {
        return;
    }

    if (viewer.shake_timer % 3 == 0) {
        shake[0] = (rand() - 16384) >> ((30 - viewer.shake_timer) / 5 + 5);
        shake[1] = (rand() - 16384) >> ((30 - viewer.shake_timer) / 5 + 5);
    } else {
        shake[0] >>= 1;
        shake[1] >>= 1;
    }

    if (shake[0] < -2 || shake[0] > 2) {
        viewer.shake_pitch += shake[0];
    }

    if (shake[1] < -2 || shake[1] > 2) {
        viewer.shake_roll += shake[1];
    }

    if (viewer.shake_pitch > 2048 && viewer.shake_pitch < 4032) {
        viewer.shake_pitch = 4032;
    }

    if (viewer.shake_pitch > 64 && viewer.shake_pitch < 2048) {
        viewer.shake_pitch = 64;
    }

    if (viewer.shake_roll > 2048 && viewer.shake_roll < 4032) {
        viewer.shake_roll = 4032;
    }

    if (viewer.shake_roll > 64 && viewer.shake_roll < 2048) {
        viewer.shake_roll = 64;
    }

    viewer.shake_timer--;
}

/* Takes `damage` hit points, pushes the viewer away from `from` and starts
 * the red fade and the screen shake. */
ADDRESS(0x8003d788, 0x458)
void player_take_damage(int damage, int flags, long *from) {
    SVECTOR dir;
    SVECTOR push;
    int hp;
    int scaled;
    int reach;
    int amount;
    int random;
    int shake_amount;
    short time;

    KF_PORT_HOOK(player_hurt, &damage);
    if (viewer.state == VIEWER_STATE_DYING || damage == 0) {
        return;
    }

    player_wear_armour(damage, flags);
    hp = viewer.hp - damage;
    if (hp <= 0) {
        hp = 0;
    }

    viewer.hp = hp;
    PLAYER_CLAMP_HP();
    scaled = (damage << 12) / viewer.max_hp;
    if (scaled > 950) {
        scaled = 950;
    }

    reach = scaled >> 2;
    if (from) {
        vector_to_angles(viewer.position.vx - from[0], viewer.position.vy - from[1],
                viewer.position.vz - from[2], &dir);
        if (reach < 80) {
            reach = 80;
        }

        if (reach > 450) {
            reach = 450;
        }

        vector_from_angles(&dir, &push);
        vector_scale(reach, &push);
        if (push.vy > 200) {
            push.vy = 200;
        } else if (push.vy < -200) {
            push.vy = -200;
        }
    } else {
        push.vx = push.vy = push.vz = 0;
    }

    time = (1300 - (scaled >> 1)) >> 2;
    if (time < 71) {
        time = 70;
    }

    if (viewer.impact_resistance) {
        viewer.shake_timer = (damage * 5000 / viewer.max_hp + 500) / viewer.impact_resistance;
    } else {
        viewer.shake_timer = 30;
    }

    if (viewer.shake_timer < 0) {
        viewer.shake_timer = -1;
    }

    if (viewer.shake_timer > 30) {
        viewer.shake_timer = 30;
    }

    pad_vibrate(damage * 255 / viewer.max_hp);
    amount = damage * 255 / viewer.max_hp + 32;
    if (amount > 128) {
        amount = 128;
    }

    random = rand();
    shake_amount = amount - 16384;
    shake_amount += random;
    viewer.hand_rot_z = shake_amount >> 9;
    viewer.hand_rot_x += amount + (rand() >> 9);
    if (hp == 0) {
        player_kill(KF_PTR_INT(int, &push));
        viewer.red_fade = 3500;
        viewer.red_fade_step = time;
    } else if (from == NULL) {
        viewer.red_fade = 3500;
        viewer.red_fade_step = time;
    } else {
        switch ((dir.vy - viewer.rotation.vy + 256) >> 9 & 7) {
        case 0:
            dir.vx = -scaled;
            dir.vz = 0;
            break;
        case 1:
            dir.vx = -scaled;
            dir.vz = scaled;
            break;
        case 2:
            dir.vx = 0;
            dir.vz = scaled;
            break;
        case 3:
            dir.vx = scaled;
            dir.vz = scaled;
            break;
        case 4:
            dir.vx = scaled;
            dir.vz = 0;
            break;
        case 5:
            dir.vx = scaled;
            dir.vz = -scaled;
            break;
        case 6:
            dir.vx = 0;
            dir.vz = -scaled;
            break;
        case 7:
            dir.vx = -scaled;
            dir.vz = -scaled;
            break;
        }

        dir.vy = 0;
        player_enter_hurt_state(&push, &dir, time, damage);
    }
}

/*
 * Applies a hit: rolls the status effect against the viewer's resistance,
 * caps the status times, then turns the three physical and six elemental
 * damage values into hit points through the defence values.
 */
ADDRESS(0x8003dbe0, 0xa08)
void player_hit(u16 *damage, u16 scale, u16 effect, long *from) {
    u16 bonus[6];
    int physical;
    int elemental;
    u16 *defence;
    u16 *extra;
    int resist;
    int base;
    int limit300;
    int limit75;
    int limit600;
    int limit0;
    u16 attack;
    u16 magic;
    ItemType *shield;
    int k;
    int d;
    int v;
    int i;

    elemental = physical = 0;
    defence = viewer.element_defence;
    memset(bonus, 0, sizeof(bonus));
    extra = bonus;
    if (effect != 0) {
        switch (effect) {
        case STATUS_PARALYZE_1:
        case STATUS_PARALYZE_2:
        case STATUS_PARALYZE:
        case 32:
        case 64:
        case STATUS_DARK:
        case STATUS_SLOW:
        case STATUS_CURSED:
            resist = (u16)(viewer.physical_base / 20) + viewer.attributes[13] * 3 / 80 +
                     viewer.element_defence[5] * 60 / 255;
            if (101 - resist < rand() * 100 / 32768) {
                goto limits;
            }

            break;
        case STATUS_POISON:
            resist = (u16)(viewer.physical_base / 20) + viewer.attributes[12] * 3 / 80 +
                     viewer.element_defence[2] * 60 / 255;
            if (101 - resist < rand() * 100 / 32768) {
                goto limits;
            }

            break;
        }

        switch (effect) {
        case STATUS_SLOW:
            if (!(viewer.status_flags & STATUS_SLOW)) {
                viewer.timers.halves[3][1] = 300;
                viewer.timers.halves[3][0] = 0;
                viewer.status_flags |= STATUS_SLOW;
                player_compute_derived_stats(0);
                PLAYER_CLAMP_HP();
            } else {
                viewer.timers.halves[3][0] = 20;
                viewer.timers.halves[3][1] = 300;
            }

            break;
        case STATUS_PARALYZE_1:
        case STATUS_PARALYZE_2:
        case STATUS_PARALYZE:
            if (!(viewer.status_flags & STATUS_PARALYZE)) {
                viewer.timers.halves[1][1] = 75;
                viewer.timers.halves[1][0] = 0;
                viewer.status_flags |= STATUS_PARALYZE_1;
            } else if (viewer.status_flags & STATUS_PARALYZE_1) {
                viewer.timers.halves[1][1] = 75;
                viewer.timers.halves[1][0] = 0;
                viewer.status_flags |= STATUS_PARALYZE_2;
            } else {
                viewer.timers.halves[1][0] = 20;
                viewer.timers.halves[1][1] = 75;
            }

            break;
        case 32:
        case 64:
        case STATUS_DARK:
            if (!(viewer.status_flags & STATUS_DARK)) {
                viewer.timers.halves[2][1] = 600;
                viewer.timers.halves[2][0] = 0;
                viewer.status_flags |= STATUS_DARK;
            } else {
                viewer.timers.halves[2][0] = 20;
                viewer.timers.halves[2][1] = 600;
            }

            break;
        case 512:
            player_add_hp(-(rand() / 256));
            sound_play(9, 128);
            break;
        case STATUS_CURSED:
            if (!(viewer.status_flags & STATUS_CURSED)) {
                viewer.timers.halves[4][1] = 6000;
                viewer.timers.halves[4][0] = 0;
                viewer.status_flags |= STATUS_CURSED;
                player_compute_derived_stats(0);
                PLAYER_CLAMP_HP();
            } else {
                viewer.timers.halves[4][0] = 20;
                viewer.timers.halves[4][1] = 6000;
            }

            break;
        case STATUS_POISON_1:
        case STATUS_POISON_2:
        case STATUS_POISON_3:
        case STATUS_POISON:
            if (!(viewer.status_flags & STATUS_POISON_WARD)) {
                if (viewer.status_flags & STATUS_POISON) {
                    if (viewer.timers.halves[0][0] >= 220 && viewer.timers.halves[0][1] != 0) {
                        viewer.timers.halves[0][0] = 20;
                        viewer.timers.halves[0][1] = 600;
                        if (viewer.status_flags & STATUS_POISON_2) {
                            viewer.status_flags |= STATUS_POISON_3;
                        }

                        if (viewer.status_flags & STATUS_POISON_1) {
                            viewer.status_flags |= STATUS_POISON_2;
                        }
                    }
                } else {
                    viewer.timers.halves[0][1] = 600;
                    viewer.timers.halves[0][0] = 0;
                    viewer.status_flags |= STATUS_POISON_1;
                }
            }

            break;
        case STATUS_FLOOR_HIT:
            viewer.status_flags |= STATUS_FLOOR_HIT;
            if (viewer.frame_count % 40 == 0) {
                sound_play(SOUND_FLOOR_DAMAGE, 128);
            }

            viewer.yellow_fade = 3500;
            viewer.yellow_fade_step = 128;
            break;
        case 16384:
            viewer.shield_raised = 0;
            viewer.shield_lowering = 1;
            break;
        }

limits:
        limit300 = 300;
        limit75 = 75;
        limit600 = 600;
        base = (112 - viewer.status_recovery) * 50 / 59 + 50;
        limit300 = base * limit300 / 100;
        limit75 = base * limit75 / 100;
        limit600 = base * limit600 / 100;
        limit300 = limit300 * viewer.status_time_scale / 100;
        limit75 = limit75 * viewer.status_time_scale / 100;
        limit600 = limit600 * viewer.status_time_scale / 100;
        limit0 = limit600;
        if (limit300 < viewer.timers.halves[3][1]) {
            viewer.timers.halves[3][1] = limit300;
        }

        if (limit75 < viewer.timers.halves[1][1]) {
            viewer.timers.halves[1][1] = limit75;
        }

        if (limit600 < viewer.timers.halves[2][1]) {
            viewer.timers.halves[2][1] = limit600;
        }

        if (limit0 < viewer.timers.halves[0][1]) {
            viewer.timers.halves[0][1] = limit0;
        }
    }

    if (viewer.shield_raised != 0 && viewer.equipment[EQUIP_SLOT_LEFT_HAND] != EQUIP_NONE) {
        attack = viewer.armour_defence + viewer.shield_defence;
        shield = &vis_table_c.types[viewer.equipment[EQUIP_SLOT_LEFT_HAND]];
        magic = viewer.magic_defence + viewer.shield_magic_defence;
        if (shield->kind2 >= 9) {
            bonus[shield->kind2 - 9] = shield->amount2 >> 1;
        }
    } else {
        attack = viewer.armour_defence;
        magic = viewer.magic_defence;
    }

    k = attack ? attack : 1;
    for (i = 0; i < 3; i++, damage++) {
        if (*damage) {
            d = *damage;
            physical += d * 32500 / (k * (650 - d));
        }
    }

    for (i = 0; i < 6; i++, damage++, defence++, extra++) {
        if (*damage == 0) {
            continue;
        }

        d = *damage;
        if ((viewer.status_flags & STATUS_FIRE_WARD) && i == 0) {
            d >>= 2;
        }

        if ((viewer.status_flags & STATUS_ACID_WARD) && i == 3) {
            d >>= 2;
        }

        if ((viewer.status_flags & STATUS_POISON_WARD) && i == 2) {
            continue;
        }

        k = magic + *defence + *extra;
        if (k == 0) {
            k = 1;
        }

        v = d * 32500 / (k * (650 - d));
        if (i != 2 && v == 0) {
            v = 1;
        }

        elemental += v;
    }

    player_take_damage((physical + elemental) * scale >> 12, effect, from);
}

/* Hits the viewer with `damage` when it is within `range` of `pos`, scaled
 * down with the distance. */
ADDRESS(0x8003e5e8, 0x14c)
void player_hit_in_radius(u16 *damage, u16 effect, long *pos, int min, int range, int kind) {
    int d;

    if (kind == 0x8000) {
        d = vector_sphere_distance((VECTOR *)pos, range, (VECTOR *)&viewer.position.vx, 256, 1000);
    } else if (kind == 0x8001) {
        if (viewer.position.vy > pos[1]) {
            d = -9999999;
        } else {
            d = vector_sphere_distance(
                    (VECTOR *)pos, range, (VECTOR *)&viewer.position.vx, 256, 1000);
        }
    } else {
        d = player_distance_within(pos[0], pos[1], pos[2], range, kind);
        if (d == -1) {
            d = -9999999;
        }
    }

    if (d >= min) {
        player_hit(damage, 4096 - (d << 12) / range, effect, pos);
    }
}
