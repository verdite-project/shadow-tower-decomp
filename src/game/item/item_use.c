/*
 * ST.EXE: using an item (table C ids 266..313): status cures and boosts,
 * keys tried on the table B entries in reach, repairs, and the area's own
 * item handler (WIP module).
 */
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/core/data.h>
#include <game/sound/sound.h>
#include <game/menu/menu.h>
#include <game/player/player.h>
#include <game/item/item.h>
#include <game/world/vis.h>
#include <game/object/object.h>
#include <game/sound/sound_ids.h>
#include <game/area/area_ids.h>
#include <kf/lib/countof.h>

RODATA(0x8001274c, 0x108)

/* The use result: whether the item was used (1) or not (2), a member of
 * the save-game state block. */
#define USE_RESULT game_progress.item_use_result

/* Uses item `id` and leaves the use result. */
ADDRESS(0x80054a54, 0x848)
void item_use(int id) {
    VECTOR pos;
    int i;
    int points;

    pos = viewer.position;
    USE_RESULT = 2;
    pos.vy += 1600;
    switch (ITEM_LIKE(id)) {
    case ITEM_CUNES:
    case 267:
        break;
    case 268:
        if (!(viewer.status_flags & 0x30000)) {
            USE_RESULT = 1;
            viewer.timers.halves[5][1] = 3000;
            viewer.timers.halves[5][0] = 0;
            viewer.status_flags |= 0x10000;
        }

        break;
    case 269:
        if (!(viewer.status_flags & 0x30000)) {
            USE_RESULT = 1;
            viewer.timers.halves[5][1] = 18000;
            viewer.timers.halves[5][0] = 0;
            viewer.status_flags |= 0x20000;
        }

        break;
    case ITEM_SACRED_FEATHER:
        if (area_state.area != AREA_VOID && viewer.save_point.area != 0xff) {
            viewer.save_warp_request = 1;
            viewer.submerged_acid = 0;
            viewer.submerged = 0;
            USE_RESULT = 1;
            ((void (*)(int))area_state.hooks->item_used)(ITEM_LIKE(id));
        }

        break;
    case 272:
    case 273:
    case 274:
    case 275:
    case 276:
    case 277:
    case 278:
    case 279:
    case 280:
        i = 0;
        vis_lists.position = pos;
        vis_lists.radius = 1056;
        vis_lists.height = 1600;
        vis_lists.velocity.vx = 0;
        vis_lists.velocity.vy = 0;
        vis_lists.velocity.vz = 0;
        vis_lists.speed = 0;
        vis_lists.heading = 0;
        vis_lists.tests = 0;
        while ((i = object_find_usable(i, &vis_lists)) != -1) {
            switch (object_try_key(&vis_table_b.entries[i], ITEM_LIKE(id))) {
            case 0:
                USE_RESULT = 2;
                goto done;
            case 1:
                if (ITEM_LIKE(id) == 276) {
                    ((void (*)(int))area_state.hooks->item_used)(i | 0x4000);
                } else {
                    play_unlock_sound();
                }

                USE_RESULT = 1;
                if (ITEM_LIKE(id) == 276 || ITEM_LIKE(id) == 278) {
                    goto used;
                }

                goto done;
            case 3:
                play_cancel_sound();
                USE_RESULT = 1;
                goto done;
            }

            i++;
        }

        break;
    case 284:
        if (viewer.hp < viewer.max_hp) {
            viewer.hp = viewer.max_hp;
            USE_RESULT = 1;
            sound_play(SOUND_RECOVER, 128);
        }

        break;
    case 285:
        if (viewer.mp < viewer.max_mp) {
            viewer.mp = viewer.max_mp;
            USE_RESULT = 1;
            sound_play(SOUND_RECOVER, 128);
        }

        break;
    case 286:
        if (viewer.status_flags & STATUS_POISON) {
            viewer.timers.halves[0][1] = 0;
            viewer.timers.halves[0][0] = 0;
            viewer.status_flags &= ~STATUS_POISON;
            USE_RESULT = 1;
            sound_play(SOUND_RECOVER, 128);
        }

        break;
    case 287:
        if (viewer.status_flags & STATUS_PARALYZE) {
            viewer.timers.halves[1][1] = 0;
            viewer.timers.halves[1][0] = 0;
            viewer.status_flags &= ~STATUS_PARALYZE;
            USE_RESULT = 1;
            sound_play(SOUND_RECOVER, 128);
        }

        break;
    case ITEM_DIVINE_SYMBOL:
        if (viewer.status_flags & STATUS_CURSED) {
            viewer.timers.halves[4][1] = 0;
            viewer.timers.halves[4][0] = 0;
            viewer.status_flags &= ~STATUS_CURSED;
            USE_RESULT = 1;
            sound_play(SOUND_RECOVER, 128);
        }

        break;
    case 290:
        if (!(viewer.status_flags & STATUS_CREATURES_HALTED)) {
            viewer.timers.halves[6][1] = 300;
            viewer.timers.halves[6][0] = 0;
            viewer.status_flags |= STATUS_CREATURES_HALTED;
            USE_RESULT = 1;
        }

        break;
    case 291:
        if (!(viewer.status_flags & STATUS_FIRE_WARD)) {
            viewer.timers.halves[7][1] = 3000;
            viewer.timers.halves[7][0] = 0;
            viewer.status_flags |= STATUS_FIRE_WARD;
            USE_RESULT = 1;
        }

        break;
    case 292:
        if (!(viewer.status_flags & STATUS_POISON_WARD)) {
            viewer.timers.halves[8][1] = 600;
            viewer.timers.halves[8][0] = 0;
            viewer.status_flags |= STATUS_POISON_WARD;
            USE_RESULT = 1;
        }

        break;
    case 293:
        if (!(viewer.status_flags & STATUS_ATTACK_BOOST)) {
            viewer.timers.halves[9][1] = 300;
            viewer.timers.halves[9][0] = 0;
            viewer.status_flags |= STATUS_ATTACK_BOOST;
            USE_RESULT = 1;
        }

        break;
    case 294:
        if (!(viewer.status_flags & 0x400000)) {
            viewer.timers.halves[10][1] = 6000;
            viewer.timers.halves[10][0] = 0;
            viewer.status_flags |= 0x400000;
            USE_RESULT = 1;
        }

        break;
    case 295:
        if (!(viewer.status_flags & STATUS_ACID_WARD)) {
            viewer.timers.halves[11][1] = 3000;
            viewer.timers.halves[11][0] = 0;
            viewer.status_flags |= STATUS_ACID_WARD;
            USE_RESULT = 1;
        }

        break;
    case 296:
        if (!(viewer.status_flags & 0x800)) {
            viewer.timers.halves[12][1] = 6000;
            viewer.timers.halves[12][0] = 0;
            viewer.status_flags |= 0x800;
            USE_RESULT = 1;
        }

        break;
    case 302: {
        u16 *ids[12] = {
            &viewer.equipment[EQUIP_SLOT_RIGHT_RING],
            &viewer.equipment[EQUIP_SLOT_GLOVES],
            &viewer.equipment[EQUIP_SLOT_RIGHT_HAND],
            &viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE],
            &viewer.equipment[EQUIP_SLOT_HELMET],
            &viewer.equipment[EQUIP_SLOT_ARMOR],
            &viewer.equipment[EQUIP_SLOT_BOOTS],
            &viewer.equipment[EQUIP_SLOT_LEFT_RING],
            &viewer.equipment[EQUIP_SLOT_GLOVES_MIRROR],
            &viewer.equipment[EQUIP_SLOT_LEFT_HAND],
            &viewer.equipment[EQUIP_SLOT_LEFT_RESERVE],
            NULL,
        };
        u16 **p;
        ItemType *c;
        int n;
        int base;

        /* 10 to 30 percent of each item's maximum, by how full both bars are */
        base = viewer.mp * 10 / viewer.max_mp + 10;
        points = viewer.hp * 10 / viewer.max_hp + base;
        for (p = ids; *p != NULL; p++) {
            if (**p != 0xffff) {
                c = &vis_table_c.types[**p];
                n = c->max_durability * points / 100;
                if (n == 0) {
                    n = 1;
                }

                if (c->durability + n > c->max_durability) {
                    c->durability = c->max_durability;
                } else {
                    c->durability += n;
                }

                USE_RESULT = 1;
            }
        }

        player_update_durability_warning();
        break;
    }
    case 297:
    case 298:
    case 299:
    case 303:
    case 304:
        ((void (*)(int))area_state.hooks->item_used)(ITEM_LIKE(id));
        break;
    case 305:
        ((void (*)(int))area_state.hooks->item_used)(ITEM_LIKE(id));
        goto done;
    case 310:
        play_confirm_sound();
        USE_RESULT = menu_attribute_points_run(5);
        break;
    case 311:
        play_confirm_sound();
        USE_RESULT = menu_attribute_points_run(53);
        break;
    case 312:
        play_confirm_sound();
        USE_RESULT = menu_attribute_points_run(29);
        break;
    case 313:
        play_confirm_sound();
        USE_RESULT = menu_attribute_points_run(14);
        break;
    }

used:
    KF_PORT_HOOK(item_used, id, &USE_RESULT);
    if (USE_RESULT == 1) {
        item_take(id);
    }

done:
    player_stop_motion();
    {
        /* the quick-use slots drop an item used up */
        u16 *slots[5] = {
            &viewer.equipment[EQUIP_SLOT_QUICK_1],
            &viewer.equipment[EQUIP_SLOT_QUICK_2],
            &viewer.equipment[EQUIP_SLOT_QUICK_3],
            &viewer.equipment[EQUIP_SLOT_QUICK_4],
            &viewer.equipment[EQUIP_SLOT_QUICK_5],
        };
        int slot;

        for (slot = 0; slot < ARRAY_COUNT(slots); slot++) {
            if (*slots[slot] == id && !inventory.counts[*slots[slot]].count) {
                *slots[slot] = 0xffff;
            }
        }
    }
}
