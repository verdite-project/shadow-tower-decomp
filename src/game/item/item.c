/*
 * ST.EXE: item counts and the examine action (WIP module,
 * 0x8005529c..0x80055990): count tests, taking and adding one, and what
 * the player's examine/use reaches at a position: a table C item, a table
 * A entry to talk to, or the table B objects in reach (doors, images,
 * transitions).
 */
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/core/data.h>
#include <game/cd/cd.h>
#include <game/world/lighting.h>
#include <game/world/vis.h>
#include <game/menu/menu.h>
#include <game/player/player.h>
#include <game/input/pad.h>
#include <game/save/save.h>
#include <game/item/item.h>
#include <game/math/math.h>
#include <game/menu/menu_main.h>
#include <game/creature/creature.h>
#include <game/ui/talk.h>
#include <game/object/object.h>
#include <game/sound/sound.h>
#include <game/save/card.h>
#include <game/sound/sound_ids.h>

ADDRESS(0x8005529c, 0x20)
int item_is_held(int id) {
    return inventory.counts[id].count != 0;
}

/* Takes one of item `id`; nonzero when there was none. */
ADDRESS(0x800552bc, 0x44)
int item_take(int id) {
    if (inventory.counts[id].count != 0) {
        inventory.counts[id].count--;

        return 0;
    }

    return 1;
}

/* Adds one of item `id`; nonzero when 99 are already held. */
ADDRESS(0x80055300, 0x74)
int item_add(int id) {
    if (inventory.counts[id].count < 99) {
        inventory.counts[id].count++;
        ((void (*)(int))area_state.hooks->item_added)(id);

        return 0;
    }

    return 1;
}

/* The examine action at `pos` facing `rot` (vx: yaw, vy: pitch). */
ADDRESS(0x80055374, 0x61c)
void player_examine(long *pos, SVECTOR *rot) {
    VECTOR p;
    CollisionRequest req;
    int i;
    int first_result;
    int up;
    int down;
    int kind;
    u16 r;
    int n;
    int d;
    GroundItem *c;
    Creature *a;
    AreaObject *b;
    AreaObjectType *def;

    p.vx = pos[0];
    p.vy = pos[1] + 1600;
    p.vz = pos[2];
    game_progress.item_use_result = 0;
    req.tests = 0;
    req.position = p;
    req.radius = 1056;
    req.velocity.vx = 0;
    req.velocity.vy = 0;
    req.velocity.vz = 0;
    req.speed = 0;
    req.height = 1600;
    req.heading = 0;
    i = ground_item_find_in_reach(&req, 1);
    first_result = i;
    if (i != -1) {
        c = &vis_table_c.entries[i];
        c->prev_state = c->state;
        c->state = GROUND_ITEM_PICKED_UP;

        return;
    }

    i = creature_find_in_reach(&req, 1);
    if (i != first_result) {
        a = &vis_table_a.entries[i];
        up = ratan2(a->position.vy - a->height - viewer.position.vy, a->player_dist_xz);
        down = ratan2(a->position.vy - (a->height >> 1) - viewer.position.vy, a->player_dist_xz);
        if (up > 2048) {
            up -= 2048;
        }

        if (down > 2048) {
            up -= 2048;
        }

        if (up > 96) {
            up = 96;
        }

        if (down < 160) {
            down = 160;
        }

        if (angle_is_after((short)down, rot->vx) && angle_is_after(rot->vx, (short)up)) {
            KF_PORT_SKIP(creature_examined, a);
            if (angle_within(rot->vy, a->rotation.vy, 512)) {
                creature_talk(a, 0, 0);
            }

            return;
        }
    }

    i = 0;
    req.radius = 256;
    vis_lists.position = p;
    vis_lists.radius = 256;
    vis_lists.height = 1600;
    vis_lists.velocity.vx = 0;
    vis_lists.velocity.vy = 0;
    vis_lists.velocity.vz = 0;
    vis_lists.speed = 0;
    vis_lists.heading = 0;
    vis_lists.tests = 0;
    for (; (i = object_find_usable(i, &vis_lists)) != -1; i++) {
        b = &vis_table_b.entries[i];
        def = &vis_table_b.types[b->type];
        KF_PORT_HOOK(examine_object, b);
        game_progress.item_use_result = 1;
        b->examined = 1;
        kind = def->kind;
        switch (kind) {
        case 254:
            if (b->state == 0) {
                b->state = 1;
            }

            break;
        /* An empty case above 226: retail's compare tree splits its four
         * upper cases at 226, which takes a fifth node on that side. */
        case OBJECT_KIND_NONE:
            break;
        case OBJECT_KIND_DOOR:
        case OBJECT_KIND_MODEL_DOOR:
        case OBJECT_KIND_GATE:
        case OBJECT_KIND_ITEM_GATE:
            if (b->params.door.lock == DOOR_LOCK_OPENS_FROM_FRONT) {
                r = (short)b->player_bearing > 2048 ? b->player_bearing - 4096 : b->player_bearing;
                /* The offset window wraps at the halfword boundary. */
                if ((u16)(r + 1023) < 2047) {
                    play_unlock_sound();
                    b->params.door.lock = DOOR_UNLOCKED;
                }
            } else if (b->params.door.lock == DOOR_LOCK_OPENS_FROM_BACK) {
                r = (short)b->player_bearing > 2048 ? b->player_bearing - 4096 : b->player_bearing;
                if ((u16)(r + 1024) >= 2049) {
                    play_unlock_sound();
                    b->params.door.lock = DOOR_UNLOCKED;
                }
            }

            if (b->params.door.lock == DOOR_UNLOCKED) {
                if (b->state == DOOR_STATE_SHUT) {
                    b->state = DOOR_STATE_OPENING;
                }

                if (b->state == 7) {
                    b->state = 8;
                }
            } else if (b->params.door.lock < 0xf0 || b->params.door.lock > 0xf3) {
                play_locked_sound();
            }

            break;
        case OBJECT_KIND_GROUP_GATE:
            if (b->params.door.lock == DOOR_UNLOCKED) {
                if (b->state == DOOR_STATE_SHUT) {
                    b->state = DOOR_STATE_OPENING;
                    b->anim = 0;
                }

                if (b->state == DOOR_STATE_HELD_OPEN &&
                        b->params.door.mode != DOOR_MODE_STAY_OPEN) {
                    b->state = DOOR_STATE_CLOSING;
                    b->anim = 1;
                }
            }

            break;
        case OBJECT_KIND_MESSAGE:
            d = (u16)(b->rotation.vy - b->player_heading) & 0xfff;
            if (d < 512 || d > 3584) {
                talk_show_message(b->params.b[0]);
            }

            break;
        case OBJECT_KIND_HEALING:
            viewer.hp = viewer.max_hp;
            sound_play(SOUND_RECOVER, 128);
            break;
        case OBJECT_KIND_SAVE_POINT:
            if (area_state.loading != 1 && area_state.entry_fade_start == -1) {
                lighting.paused = 1;
                cd_wait_idle();
                area_save_snapshot(area_state.loaded_area);
                play_confirm_sound();
                anim_free_all_for_menu();
                pad_clear_input();
                pad_vibrate(0);
                b = vis_table_b.entries;
                n = OBJECT_ROOM;
                while (n--) {
                    if (b->kind == OBJECT_KIND_SOUND && b->kind_data.snd.voice != -1) {
                        sound_stop(b->kind_data.snd.voice, b->params.snd.sound + 1108);
                        b->kind_data.snd.voice = -1;
                    }

                    b++;
                }

                card_screen_open(1, 1);
                card_screen_run(1);
                lighting.paused = 2;
                pad_clear_input();
                card_screen_close();
            }

            break;
        }
    }

    ((void (*)(VECTOR *, SVECTOR *))area_state.hooks->examine)(&p, rot);
}
