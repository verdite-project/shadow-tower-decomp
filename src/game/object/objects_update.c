/*
 * The per-frame table B pass: objects_update runs every area object by
 * its kind (doors, switches and the rest). Carries
 * object_sequence_push and the SOUND, START and SWAP_RECORDS macros.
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
#include <game/area/area.h>
#include <game/world/lighting.h>
#include <game/player/player.h>
#include <game/effect/effect.h>
#include <game/world/vis.h>
#include <game/creature/creature.h>
#include <game/object/object.h>
#include <game/input/pad.h>
#include <game/sound/sound.h>
#include <game/area/area_ids.h>

/* objects_update's switch table (a door's swing side). */

/* The (x, z) push a kind 224 entry gives the player while its entries rise:
 * written to the object push words vis_table_b.push_x/push_z, which
 * player_update_walk adds to the viewer's push (viewer.push_x/push_z). */
DATA(0x800881e0, 0x8, ".sbss")
static SVECTOR object_sequence_push;

/* Starts the entry's sound n (its record's sounds start at 208). */
#define SOUND(e, n) object_play_sound(e, (e)->type * 3 + (n))

/* The moving sound as the entry leaves its rest position. */
#define START(e, step)                                            \
    if ((e)->anim_frame == 0 && (e)->anim_frame + (step) * 4 > 0) \
    SOUND(e, 208)

/* Swaps the first bytes of the entry's two record ranges. */
#define SWAP_RECORDS(e)                                         \
    n = (e)->params.door.n_blocks;                              \
    while (n--) {                                               \
        u8 t = vis_records[(e)->params.door.block_b + n].part;  \
        vis_records[(e)->params.door.block_b + n].part =        \
                vis_records[(e)->params.door.block_a + n].part; \
        vis_records[(e)->params.door.block_a + n].part = t;     \
    }

/*
 * Updates every table B entry by its kind.
 */
ADDRESS(0x80050768, 0x212c)
void objects_update(void) {
    u16 dmg[9];
    u16 dmg2[9];
    AreaObject *e = vis_table_b.entries;
    AreaObjectType *rec;
    int i;
    int dx;
    int dy;
    int dz;
    int angle;
    int off;
    u16 n;

    for (i = OBJECT_ROOM; i != 0; e++, i--) {
        if (e->type == 0xffff) {
            continue;
        }

        vis_table_b.current = e;
        vis_table_b.current_type = rec = &vis_table_b.types[e->type];
        dx = e->position.vx - viewer.position.vx;
        dy = e->position.vy - viewer.position.vy;
        dz = e->position.vz - viewer.position.vz;
        if ((u_int)(dx + 0x8000) > 0x10000u || dy > 0x8000 || dy < -0x8000 || dz > 0x8000 ||
                dz < -0x8000) {
            e->player_dist_sq = 0x40000000;
            e->player_dist_xz = 0x8000;
        } else {
            e->player_dist_sq = dx * dx + dy * dy + dz * dz;
            e->player_dist_xz = SquareRoot0(dx * dx + dz * dz);
        }

        angle = (ratan2(dz, dx) - 1024) & 0xfff;
        e->player_heading = angle;
        off = ((u16)e->rotation.vy - angle) & 0xfff;
        e->player_bearing = off;
        if (off > 2048) {
            e->player_bearing = 4096 - off;
        }

        if (e->kind == OBJECT_KIND_NONE) {
            continue;
        }

        switch (e->kind) {
        case OBJECT_KIND_DOOR:
        case OBJECT_KIND_MODEL_DOOR: {
            int step = e->params.door.swing_step;
            short speed = step;

            speed *= 4;
            switch (e->state) {
            case DOOR_STATE_SHUT:
                if (e->kind == OBJECT_KIND_MODEL_DOOR) {
                    if (world_state.model_files[e->type + MODEL_SLOT_OBJECTS] == NULL) {
                        e->visibility = 0;
                    } else {
                        e->visibility = 2;
                    }
                }

                if (e->params.door.mode >= DOOR_MODE_AUTO &&
                        e->params.door.mode <= DOOR_MODE_AUTO_STAY_OPEN &&
                        e->player_dist_xz <= 8192) {
                    e->state = DOOR_STATE_OPENING;
                }

                break;
            case DOOR_STATE_OPENING:
                if (e->anim_frame == 0 && e->anim_frame + step * 4 > 0) {
                    SWAP_RECORDS(e);
                    if (e->kind == OBJECT_KIND_MODEL_DOOR) {
                        e->visibility = 1;
                    }

                    SOUND(e, 208);
                }

                if (speed + e->anim_frame >= 4095) {
                    e->anim_frame = 4095;
                    e->state = DOOR_STATE_OPEN;
                } else {
                    e->anim_frame = (e->anim_frame + speed) & 0xfff;
                }

                if (e->anim_frame < 3072 && speed + e->anim_frame >= 3072) {
                    SOUND(e, 210);
                }

                if (speed != 0 && e->anim_frame <= 2048 && e->player_dist_sq <= 2048) {
                    player_stop_motion();
                }

                if (e->player_dist_xz <= 2048 && e->anim_frame <= 2048) {
                    int push = 0;

                    switch (rec->push_side) {
                    case 0: {
                        short side = e->player_bearing;

                        if (side > -1024 && side < 1024) {
                            push = 1;
                        }

                        break;
                    }
                    case 1:
                        if (e->player_bearing > 0 && e->player_bearing < 2048) {
                            push = 1;
                        }

                        break;
                    case 2:
                        if (e->player_bearing > 1024 && e->player_bearing < 3072) {
                            push = 1;
                        }

                        break;
                    case 3:
                        if (e->player_bearing > 2048 && e->player_bearing < 4096) {
                            push = 1;
                        }

                        break;
                    case 5:
                        push = 1;
                        break;
                    case 4:
                        break;
                    }

                    if (speed != 0 && push) {
                        short away = e->player_heading;

                        player_stop_motion();
                        away -= 1024;
                        vis_table_b.push_x += rcos(away) / 32;
                        vis_table_b.push_z += rsin(away) / 32;
                    }
                }

                break;
            case DOOR_STATE_OPEN:
                if (e->params.door.mode == DOOR_MODE_STAY_OPEN ||
                        e->params.door.mode == DOOR_MODE_AUTO_STAY_OPEN) {
                    e->state = DOOR_STATE_HELD_OPEN;
                    break;
                }

                if (e->player_dist_xz < 8192) {
                    break;
                }

                if (!(e->params.door.mode & DOOR_MODE_REVERSE)) {
                    e->anim = e->params.door.mode == 0;
                    e->anim_frame = 0;
                }

                e->state = DOOR_STATE_CLOSING;
                SOUND(e, 208);
                break;
            case DOOR_STATE_CLOSING:
                if (e->params.door.mode & DOOR_MODE_REVERSE) {
                    if (step * 4 < e->anim_frame) {
                        e->anim_frame = (e->anim_frame - speed) & 0xfff;
                        break;
                    }

                    SWAP_RECORDS(e);
                } else {
                    if (e->anim_frame + step * 4 < 4095) {
                        e->anim_frame = (e->anim_frame + speed) & 0xfff;
                        break;
                    }

                    SWAP_RECORDS(e);
                    if (!(e->params.door.mode & DOOR_MODE_REVERSE)) {
                        e->anim = e->params.door.mode;
                    }
                }

                e->anim_frame = 0;
                e->state = DOOR_STATE_SHUT;
                SOUND(e, 209);
                break;
            case 7:
                if (e->kind == OBJECT_KIND_MODEL_DOOR) {
                    e->visibility = 2;
                }

                break;
            case 8:
                e->visibility = 1;
                START(e, step);
                if (speed + e->anim_frame < 4095) {
                    e->anim_frame = (e->anim_frame + speed) & 0xfff;
                } else {
                    e->visibility = 0;
                    e->anim_frame = 4095;
                    e->state = DOOR_STATE_HELD_OPEN;
                }

                break;
            case 11:
                break;
            case 12:
                START(e, step);
                e->anim_frame += speed;
                if (speed + e->anim_frame >= 4095) {
                    e->anim_frame = 4095;
                    e->visibility = 0;
                    e->state = DOOR_STATE_HELD_OPEN;
                }

                break;
            case DOOR_STATE_HELD_OPEN:
                e->anim_frame = 4095;
                break;
            }

            break;
        }
        case OBJECT_KIND_GATE:
        case OBJECT_KIND_ITEM_GATE: {
            int step = e->params.door.swing_step;
            short speed = step;

            speed *= 4;
            switch (e->state) {
            case DOOR_STATE_SHUT:
                if (e->kind == OBJECT_KIND_ITEM_GATE) {
                    ground_item_set_hidden(e->params.b[4], 0);
                }

                if (e->params.door.mode >= DOOR_MODE_AUTO &&
                        e->params.door.mode <= DOOR_MODE_AUTO_STAY_OPEN &&
                        e->player_dist_xz <= 8192) {
                    e->state = DOOR_STATE_OPENING;
                }

                break;
            case DOOR_STATE_OPENING:
                if (e->anim_frame == 0 && e->anim_frame + step * 4 > 0) {
                    SOUND(e, 208);
                    if (e->kind == OBJECT_KIND_ITEM_GATE) {
                        ground_item_set_hidden(e->params.b[4], 1);
                    }
                }

                if (e->anim_frame < 3072 && speed + e->anim_frame >= 3072) {
                    SOUND(e, 210);
                }

                if (speed + e->anim_frame < 4095) {
                    e->anim_frame = (e->anim_frame + speed) & 0xfff;
                } else {
                    e->anim_frame = 4095;
                    e->state = DOOR_STATE_OPEN;
                }

                break;
            case DOOR_STATE_OPEN:
                if (e->params.door.mode == DOOR_MODE_STAY_OPEN ||
                        e->params.door.mode == DOOR_MODE_AUTO_STAY_OPEN) {
                    e->state = DOOR_STATE_HELD_OPEN;
                    break;
                }

                if (e->player_dist_xz < 8192) {
                    break;
                }

                if (!(e->params.door.mode & DOOR_MODE_REVERSE)) {
                    e->anim = e->params.door.mode == 0;
                    e->anim_frame = 0;
                }

                e->state = DOOR_STATE_CLOSING;
                SOUND(e, 208);
                break;
            case DOOR_STATE_CLOSING:
                if (e->params.door.mode & DOOR_MODE_REVERSE) {
                    if (speed < e->anim_frame) {
                        e->anim_frame = (e->anim_frame - e->params.door.swing_step) & 0xfff;
                        break;
                    }
                } else {
                    if (speed + e->anim_frame < 4095) {
                        e->anim_frame = (e->anim_frame + speed) & 0xfff;
                        break;
                    }

                    e->anim = e->params.door.mode;
                }

                e->anim_frame = 0;
                e->state = DOOR_STATE_SHUT;
                break;
            case 4:
                START(e, step);
                e->anim_frame += speed;
                if (e->anim_frame >= 4095) {
                    e->anim_frame &= 0xfff;
                }

                break;
            case 5:
                if (world_state.tint_level < 54 || e->kind_data.part.h50 >= 600) {
                    e->state = 6;
                    e->kind_data.part.h50 = 0;
                    SOUND(e, 208);
                } else {
                    e->kind_data.part.h50++;
                }

                break;
            case 6:
                e->anim_frame += speed;
                if (e->anim_frame + step * 4 >= 4095) {
                    e->anim_frame = 0;
                    e->state = 5;
                }

                break;
            case 7:
                break;
            case 8:
                START(e, step);
                if (speed + e->anim_frame < 4095) {
                    e->anim_frame = (e->anim_frame + speed) & 0xfff;
                } else {
                    e->anim_frame = 4095;
                    e->state = DOOR_STATE_HELD_OPEN;
                }

                break;
            case 9:
                if ((rand() >> 12) == 0) {
                    if (e->kind_data.part.h50 % 20 == 0) {
                        e->state = 10;
                        e->visibility = 0;
                        e->kind_data.part.h50 = 0;
                        SOUND(e, 208);
                    }
                } else {
                    e->kind_data.part.h50++;
                }

                break;
            case 10:
                e->anim_frame += speed;
                if (e->anim_frame + step * 4 >= 4096) {
                    e->anim_frame = 0;
                    e->visibility = 0;
                    e->state = 9;
                }

                break;
            case 11:
                break;
            case 12:
                START(e, step);
                e->anim_frame += speed;
                if (speed + e->anim_frame >= 4095) {
                    e->anim_frame = 4095;
                    e->visibility = 0;
                    e->state = DOOR_STATE_HELD_OPEN;
                }

                break;
            case DOOR_STATE_HELD_OPEN:
                e->anim_frame = 4095;
                break;
            }

            break;
        }
        case OBJECT_KIND_GROUP_GATE: {
            int step = e->params.door.swing_step;
            short speed = step;
            AreaObject *o;
            int j;
            int group;

            speed *= 4;
            switch (e->state) {
            case DOOR_STATE_SHUT:
                break;
            case DOOR_STATE_OPENING:
                START(e, step);
                if (speed + e->anim_frame < 4095) {
                    e->anim_frame = (e->anim_frame + speed) & 0xfff;
                    break;
                }

                if (e->params.door.mode != 255 && e->params.door.mode != DOOR_MODE_STAY_OPEN) {
                    e->anim = 1;
                    e->anim_frame = 0;
                }

                e->state = DOOR_STATE_HELD_OPEN;
                if (e->params.b[3] == 255) {
                    break;
                }

                group = e->params.b[3];
                for (o = vis_table_b.entries, j = 0; j < OBJECT_ROOM; j++, o++) {
                    if ((o->kind == OBJECT_KIND_DOOR || o->kind == OBJECT_KIND_GATE) &&
                            o->params.door.lock == group) {
                        if (o->state == DOOR_STATE_SHUT) {
                            o->params.door.mode = DOOR_MODE_STAY_OPEN;
                            o->state = DOOR_STATE_OPENING;
                            o->anim = 0;
                            o->anim_frame = 0;
                        } else if (o->state == DOOR_STATE_HELD_OPEN) {
                            o->state = DOOR_STATE_CLOSING;
                            o->anim = 1;
                            o->anim_frame = 0;
                            SOUND(o, 208);
                        }
                    }
                }

                break;
            case DOOR_STATE_CLOSING:
                START(e, step);
                if (speed + e->anim_frame >= 4095) {
                    e->anim = 0;
                    e->anim_frame = 0;
                    e->state = DOOR_STATE_SHUT;
                    if (e->params.b[3] == 255) {
                        break;
                    }

                    group = e->params.b[3];
                    for (o = vis_table_b.entries, j = 0; j < OBJECT_ROOM; j++, o++) {
                        if (o->kind == OBJECT_KIND_DOOR && o->params.door.lock == group) {
                            if (o->state == DOOR_STATE_SHUT) {
                                o->params.door.mode = DOOR_MODE_STAY_OPEN;
                                o->state = DOOR_STATE_OPENING;
                                o->anim = 0;
                                o->anim_frame = 0;
                            } else if (o->state == DOOR_STATE_HELD_OPEN) {
                                o->params.door.mode = 0;
                                o->state = DOOR_STATE_CLOSING;
                                o->anim = 1;
                                o->anim_frame = 0;
                                SOUND(o, 208);
                            }
                        }
                    }
                } else {
                    e->anim_frame = (e->anim_frame + speed) & 0xfff;
                }

                break;
            }

            break;
        }
        case 2: {
            u_long a = (u_long)rand() >> 8;
            u_long b = (u_long)rand() >> 6;
            u_long c = (u_long)rand() >> 8;

            if (e->kind_data.b[0]) {
                e->kind_data.b[0]--;
            }

            if (e->state == 0) {
                if (e->player_dist_xz < 1024 && e->kind_data.b[0] == 0) {
                    memset(dmg, 0, sizeof(dmg));
                    dmg[3] = 100;
                    player_hit(dmg, 4096, 0, (long *)&e->position);
                    e->kind_data.b[0] = 20;
                }

                if (e->scale.vy > 4096) {
                    e->scale.vx = e->scale.vx - 512 - a;
                    e->scale.vz = e->scale.vz - 512 - c;
                } else {
                    e->scale.vx = a + (e->scale.vx + 512);
                    e->scale.vz = c + (e->scale.vz + 512);
                }

                e->scale.vy = b + (e->scale.vy + 1256);
                if (e->scale.vy > 8192) {
                    e->state = 1;
                }
            } else if (e->state == 1) {
                e->scale.vx = 0;
                e->scale.vy = 0;
                e->scale.vz = 0;
                e->state = 2;
            } else if (rand() < 2048 && e->kind_data.b[0] == 0) {
                e->state = 0;
            }

            break;
        }
        case 3:
            object_spawn_side_parts(e, (u16)(OBJECT_ROOM - i));
            break;
        case 4:
        case 8:
            if (e->params.b[0]) {
                e->params.b[0]--;
            }

            if (e->player_dist_xz < e->scale.vx / 4 && e->params.b[0] == 0) {
                if (e->kind == 4) {
                    memset(dmg, 0, sizeof(dmg));
                    dmg[3] = 180;
                    player_hit(dmg, 4096, 0, (long *)&e->position);
                    e->params.b[0] = 20;
                } else if (e->kind == 8) {
                    memset(dmg2, 0, sizeof(dmg2));
                    dmg2[6] = 135;
                    player_hit(dmg2, 4096, 5120, (long *)&e->position);
                    e->params.b[0] = 20;
                }
            }

            if (e->state >= 5) {
                e->position = vis_table_b.entries[e->kind_data.part.h50].position;
                e->position.vy -= 1280;
                e->scale.vx = e->scale.vy = e->scale.vz = 0;
                e->kind_data.part.motion[0] = rcos(e->rotation.vy - 1024) * 384 / 4096;
                e->kind_data.part.motion[1] = 0;
                e->kind_data.part.motion[2] = rsin(e->rotation.vy - 1024) * 384 / 4096;
                e->position.vx += e->kind_data.part.motion[0];
                e->position.vz += e->kind_data.part.motion[2];
                e->state = 0;
            } else if (e->state >= 3) {
                e->kind_data.part.motion[0] = e->state * (rcos(e->rotation.vy - 1024) << 7) / 4096;
                e->kind_data.part.motion[1] = e->state << 5;
                e->kind_data.part.motion[2] = e->state * (rsin(e->rotation.vy - 1024) << 7) / 4096;
                e->position.vx += e->kind_data.part.motion[0] - rand() / 256;
                e->position.vy += e->kind_data.part.motion[1] + rand() / 2048;
                e->position.vz += e->kind_data.part.motion[2] - rand() / 256;
                e->scale.vx += 1024;
                e->scale.vy += 1024;
                e->scale.vz += 1024;
                e->state++;
            } else {
                e->kind_data.part.motion[0] = e->state * (rcos(e->rotation.vy - 1024) << 7) / 4096;
                e->kind_data.part.motion[1] = e->state << 6;
                e->kind_data.part.motion[2] = e->state * (rsin(e->rotation.vy - 1024) << 7) / 4096;
                e->position.vx += e->kind_data.part.motion[0] + rand() / 256;
                e->position.vy += e->kind_data.part.motion[1] + rand() / 2048;
                e->position.vz += e->kind_data.part.motion[2] + rand() / 256;
                e->scale.vx += 1024;
                e->scale.vy += 1024;
                e->scale.vz += 1024;
                e->state++;
            }

            break;
        case 5:
            object_spawn_forward_parts(e, (u16)(OBJECT_ROOM - i));
            break;
        case 6:
            if (e->params.b[0]) {
                e->params.b[0]--;
            }

            if (e->player_dist_xz < e->scale.vx / 4 && e->params.b[0] == 0) {
                memset(dmg, 0, sizeof(dmg));
                dmg[3] = 100;
                player_hit(dmg, 4096, 0, (long *)&e->position);
                e->params.b[0] = 20;
            }

            if (e->state >= 5) {
                e->position = vis_table_b.entries[e->kind_data.part.h50].position;
                e->position.vx -= rcos(e->rotation.vy) * 1280 / 4096;
                e->position.vy -= 2000;
                e->position.vz -= rsin(e->rotation.vy) * 1280 / 4096;
                e->scale.vx = e->scale.vy = e->scale.vz = 0;
                e->kind_data.part.motion[0] = rcos(e->rotation.vy) * 384 / 4096;
                e->kind_data.part.motion[1] = 128;
                e->kind_data.part.motion[2] = rsin(e->rotation.vy) * 384 / 4096;
                e->position.vx += e->kind_data.part.motion[0];
                e->position.vz += e->kind_data.part.motion[2];
                e->state = 0;
            } else if (e->state >= 3) {
                e->kind_data.part.motion[0] = e->state * (rcos(e->rotation.vy) << 7) / 4096;
                e->kind_data.part.motion[1] = e->state << 6;
                e->kind_data.part.motion[2] = e->state * (rsin(e->rotation.vy) << 7) / 4096;
                e->position.vx += e->kind_data.part.motion[0] - rand() / 256;
                e->position.vy += e->kind_data.part.motion[1] + rand() / 2048;
                e->position.vz += e->kind_data.part.motion[2] - rand() / 256;
                e->scale.vx += 1024;
                e->scale.vy += 1024;
                e->scale.vz += 1024;
                e->state++;
            } else {
                e->kind_data.part.motion[0] = e->state * (rcos(e->rotation.vy) << 7) / 4096;
                e->kind_data.part.motion[1] = e->state << 7;
                e->kind_data.part.motion[2] = e->state * (rsin(e->rotation.vy) << 7) / 4096;
                e->position.vx += e->kind_data.part.motion[0] + rand() / 256;
                e->position.vy += e->kind_data.part.motion[1] + rand() / 2048;
                e->position.vz += e->kind_data.part.motion[2] + rand() / 256;
                e->scale.vx += 1024;
                e->scale.vy += 1024;
                e->scale.vz += 1024;
                e->state++;
            }

            break;
        case 7:
            object_spawn_side_parts_alt(e, (u16)(OBJECT_ROOM - i));
            break;
        case OBJECT_KIND_SEQUENCE: {
            Creature *a;
            int j;
            int rising;

            if (player_in_cell_rect(
                        e->position.vx >> 12, e->position.vz >> 12, 1, 1, e->position.vy) == 0 &&
                    area_state.loading == 0) {
                break;
            }

            if ((pad_state.held & pad_state.buttons[PAD_ACTION_EVENT]) &&
                    vis_table_a.object_sequence_state == 0 &&
                    (e->kind_data.words[0] & 0xffffff) != 0xffffff &&
                    (e->params.words[0] & 0xffffff) != 0xffffff) {
                vis_table_a.object_sequence_state = 1;
                player_stop_motion();
                pad_clear_input();
            }

            if (vis_table_a.object_sequence_state == 1) {
                a = &vis_table_a.entries[56];
                rising = 0;
                cd_wait_idle();
                viewer.motion_stopped = 1;
                for (j = 7; j != -1; a++, j--) {
                    a->anim_frame = 0;
                    if (a->spawn_chance != 255) {
                        sound_play_at(CREATURE_SOUNDS(a->model_slot), &a->position, 127,
                                (rand() * 5 >> 15) - 2);
                        a->anim_step = 128;
                        object_sequence_push.vx = rcos((s16)a->player_heading - 1024) / 256;
                        object_sequence_push.vz = rsin((s16)a->player_heading - 1024) / 256;
                        rising = 1;
                    }
                }

                if (rising) {
                    vis_table_a.object_sequence_state = 2;
                }
            }

            if (vis_table_a.object_sequence_state == 2) {
                a = &vis_table_a.entries[56];
                player_stop_motion();
                vis_table_b.push_x = object_sequence_push.vx;
                vis_table_b.push_z = object_sequence_push.vz;
                for (rising = 7; rising != -1; a++, rising--) {
                    if (a->spawn_chance != 255 && (s16)a->anim_frame + a->anim_step > 3584) {
                        a->anim_step = 0;
                        a->anim_frame = 4095;
                        vis_table_a.object_sequence_state = 3;
                        pad_clear_input();
                    }
                }

                break;
            }

            if (vis_table_a.object_sequence_state != 3) {
                if ((e->kind_data.words[0] & 0xffffff) != 0xffffff) {
                    break;
                }
            } else {
                object_sequence_push.vx = 0;
                object_sequence_push.vz = 0;
            }

            vis_table_a.object_sequence_state = 4;
            area_request_load(e->params.b[5], e->params.b[5], e->params.b[5], e->params.b[5],
                    e->params.b[5], (s8)e->kind_data.b[0], e->kind_data.sb[2], e->kind_data.sb[1],
                    (s8)e->params.b[3], (s8)e->params.b[7], (s8)e->params.b[4]);
            if ((e->params.words[0] & 0xffffff) != 0xffffff) {
                vis_table_b.push_x = -object_sequence_push.vx * 2;
                vis_table_b.push_z = -object_sequence_push.vz * 2;
                viewer.position.vx = e->position.vx - 2048;
                viewer.position.vy = e->position.vy - 1600;
                viewer.position.vz = e->position.vz - 2048;
                viewer.walk_velocity.vx = 0;
                viewer.walk_velocity.vz = 0;
            }

            if (e->params.b[6] != 255) {
                int yaw = e->params.b[6] << 10;

                viewer.view_rot.vy += yaw;
            }

            break;
        }
        case OBJECT_KIND_MESSAGE:
            break;
        case OBJECT_KIND_WARP:
        case OBJECT_KIND_WALK_IN_WARP: {
            AreaObject *o;
            int j;
            short turn;
            u8 x;
            u8 y;
            u8 z;
            u8 area;
            u8 lit;
            u8 lit2;

            if (player_in_centred_rect(
                        e->position.vx, e->position.vz, 3072, 3072, e->position.vy) == 0) {
                goto away;
            }

            turn = (viewer.rotation.vy - e->player_heading) & 0xfff;
            if (turn > 2048) {
                turn |= 0xf000;
            }

            if (!((pad_state.held & pad_state.buttons[PAD_ACTION_EVENT]) && turn > -400 &&
                        turn < 400) &&
                    e->kind != OBJECT_KIND_WALK_IN_WARP) {
                goto away;
            }

            if (e->kind_data.b[0]) {
                break;
            }

            viewer.warp_return.x = viewer.position.vx >> 12;
            viewer.warp_return.area = area_state.loaded_area;
            viewer.warp_return.y = viewer.position.vy >> 12;
            viewer.warp_return.z = viewer.position.vz >> 12;
            viewer.warp_return.dx = viewer.position.vx - (viewer.warp_return.x << 12);
            viewer.warp_return.dy = viewer.position.vy - (viewer.warp_return.y << 12);
            viewer.warp_return.dz = viewer.position.vz - (viewer.warp_return.z << 12);
            viewer.warp_return.yaw = e->rotation.vy + 2048;
            for (j = OBJECT_ROOM, o = vis_table_b.entries; j != 0; j--, o++) {
                if (o->kind == e->kind) {
                    o->kind_data.b[0] = 1;
                }
            }

            x = e->params.b[1] + 64;
            y = e->params.b[2] + 64;
            z = e->params.b[3] + 64;
            play_warp_sound();
            fade_run_frames(2, 0, 4096, 256);
            area = e->params.b[0];
            lit = area;
            lit2 = area;
            do {
                cd_wait_frame();
                area_load_update();
            } while (area_state.loading != 0);

            viewer.view_rot.vy = e->params.b[7] << 10;
            viewer.view_rot.vx = 0;
            if (area != area_state.loaded_area) {
                area_request_load(area, area, area, AREA_KEEP, AREA_KEEP, 127, 127, 127, 0, 0, 0);
            } else {
                area_request_load(
                        AREA_KEEP, AREA_KEEP, area, AREA_KEEP, AREA_KEEP, 127, 127, 127, 0, 0, 0);
                viewer.update_all_spawns = 1;
                creatures_bind_previous_zone();
                vis_table_a.zone_history[0] = vis_table_a.zone_history[1] =
                        vis_table_a.zone_history[2] = vis_table_a.zone_history[3] = 0xff;
                vis_table_a.prev_zone = 0xff;
            }

            viewer.state = VIEWER_STATE_NORMAL;
            viewer.shake_roll = 0;
            viewer.shake_yaw = 0;
            viewer.shake_pitch = 0;
            viewer.rotation = viewer.view_rot;
            viewer.position.vx = (x << 12) + ((s8)e->params.b[4] << 7);
            viewer.position.vz = (z << 12) + ((s8)e->params.b[6] << 7);
            viewer.position.vy = (y << 12) + ((s8)e->params.b[5] << 7) - 1600;
            viewer.submerged_acid = 0;
            viewer.submerged = 0;
            player_stop_motion();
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
            do {
                cd_wait_frame();
                area_load_update();
            } while (area_state.loading != 0);

            vis_lists.n_sources = 0;
            vis_collect_sources((VECTOR *)&viewer.position.vx, NULL, NULL);
            if (vis_lists.n_sources) {
                viewer.block_record = &vis_records[vis_lists.sources[0]];
            }

            creatures_update();
            fade_run_frames(2, 4096, 4096, 0);
            cd_wait_idle();
            play_warp_sound();
            fade_run_frames(2, 4096, 0, -256);
            if (area < 44) {
                area_request_load(
                        AREA_KEEP, AREA_KEEP, AREA_KEEP, lit2, lit, 127, 127, 127, 0, 0, 0);
            }

            lighting_clear_requests();
            break;
away:
            e->kind_data.b[0] = 0;
            break;
        }
        default:
            area_state.hooks->update_object();
            break;
        }
    }

    vis_table_b.current = NULL;
    vis_table_b.push_x /= 2;
    vis_table_b.push_y /= 2;
    vis_table_b.push_z /= 2;
    if (vis_table_b.push_x > -4 && vis_table_b.push_x < 4) {
        vis_table_b.push_x = 0;
    }

    if (vis_table_b.push_y > -4 && vis_table_b.push_y < 4) {
        vis_table_b.push_y = 0;
    }

    if (vis_table_b.push_z > -4 && vis_table_b.push_z < 4) {
        vis_table_b.push_z = 0;
    }
}
