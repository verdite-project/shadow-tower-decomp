/*
 * ST.EXE: new-game defaults and the per-area snapshots of the entry tables
 * in game_progress (WIP module, 0x800559bc..0x800562d4).
 */
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <game/core/memory.h>
#include <game/core/data.h>
#include <game/world/lighting.h>
#include <game/world/vis.h>
#include <game/menu/menu.h>
#include <game/save/save.h>
#include <kf/lib/countof.h>
#include <game/area/area_ids.h>

#define BIT(i) (1 << ((i) % 32))

/*
 * New-game defaults.
 *
 * The three flags whose masks take two instructions (bits 17, 16 and 15
 * of game_progress.event_flags2) are each cleared twice. The repeat leaves no instruction
 * (cse cannot fold it because the merged mask is not a valid operand,
 * combine can), but flow has already counted the mask's second use, and
 * that is what ranks those three masks ahead of 0x7fffffff in local-alloc
 * (retail: 0x7fffffff in t4, the others in t3, t2, t1).
 */
ADDRESS(0x800559bc, 0x338)
void save_reset_new_game(void) {
    u8 unused[128];

    fill_words(game_progress.talk_counts, 0, WORD_COUNT(game_progress.talk_counts));
    fill_words(&inventory, 0, WORD_COUNT(inventory) - 1);
    fill_words(game_progress.vs_items_lost, 0, WORD_COUNT(game_progress.vs_items_lost));
    game_progress.vs_lineup[0] = -1;
    game_progress.vs_lineup[1] = -1;
    game_progress.vs_lineup[2] = -1;
    lighting.area_mode[AREA_SHADOW_TOWER_START] = 0x11;
    lighting.area_mode[AREA_SHADOW_TOWER_FIRE_WATER] = 0x11;
    lighting.area_mode[AREA_SHADOW_TOWER_VOID_GATE] = 0x11;
    lighting.area_mode[AREA_SOLITARY_REGION] = 0x11;
    lighting.area_mode[AREA_HIDDEN_REGION] = 0x41;
    lighting.area_mode[AREA_CURSED_REGION] = 0x41;
    lighting.area_mode[AREA_FORGOTTEN_REGION] = 0x41;
    lighting.area_mode[AREA_ROTTING_CAVERN] = 0x41;
    lighting.area_mode[AREA_POISONOUS_CAVERN] = 0x41;
    lighting.area_mode[AREA_QUAKING_CAVERN] = 0x41;
    lighting.area_mode[AREA_STONE_CAVERN] = 0x41;
    lighting.area_mode[AREA_FALSE_PIT_CAVERN] = 0x41;
    lighting.area_mode[AREA_HOSTILE_ROCK_CAVERN] = 0x41;
    lighting.area_mode[AREA_PHOENIX_CAVE] = 0x22;
    lighting.area_mode[AREA_BURNING_CAVERN] = 0x22;
    lighting.area_mode[AREA_MOLTEN_CAVERN] = 0x22;
    lighting.area_mode[AREA_ASHEN_CAVERN] = 0x22;
    lighting.area_mode[AREA_IMPURE_POOL_AREA] = 0x41;
    lighting.area_mode[AREA_SUNKEN_RIVER_AREA] = 0x41;
    lighting.area_mode[AREA_WATERY_LABYRINTH_AREA] = 0x41;
    lighting.area_mode[AREA_WHITE_RAIN_AREA] = 0x11;
    lighting.area_mode[AREA_GLOOMY_DOMAIN] = 0x22;
    lighting.area_mode[AREA_BEWILDERMENT_DOMAIN] = 0x41;
    lighting.area_mode[AREA_WORSHIP_DOMAIN] = 0x41;
    lighting.area_mode[AREA_DREAM_DOMAIN] = 0x41;
    lighting.area_mode[AREA_FALSE_EYE_AREA] = 0x41;
    lighting.area_mode[AREA_SCREECHING_AREA] = 0x41;
    lighting.area_mode[AREA_DARK_CASTLE_LAYER] = 0x41;
    lighting.area_mode[AREA_UNDEAD_LAYER] = 0x41;
    lighting.area_mode[AREA_LINGERING_CURSE_LAYER] = 0x41;
    lighting.area_mode[AREA_GATE_OF_THE_DEAD] = 0x41;
    lighting.area_mode[AREA_VOID] = 0x11;
    lighting.area_mode[AREA_SHOP_BUY] = 0x11;
    lighting.area_mode[AREA_SHOP_HEALING_POTION] = 0x11;
    lighting.area_mode[AREA_SHOP_MAGIC_POTION] = 0x11;
    lighting.area_mode[AREA_SHOP_REPAIR] = 0x11;
    game_progress.warp_back_request = 0;
    inventory.shop_ids[0] = 268;
    inventory.shop_stock[0] = 3;
    inventory.shop_ids[1] = 270;
    inventory.shop_stock[1] = 5;
    inventory.shop_ids[2] = 313;
    inventory.shop_stock[2] = 1;
    inventory.shop_ids[3] = 312;
    inventory.shop_stock[3] = 1;
    inventory.shop_ids[4] = 275;
    inventory.shop_stock[4] = 1;
    inventory.shop_ids[5] = 284;
    inventory.shop_stock[5] = 30;
    inventory.shop_ids[6] = 285;
    inventory.shop_stock[6] = 20;
    inventory.shop_ids[7] = 286;
    inventory.shop_stock[7] = 10;
    inventory.shop_ids[8] = 302;
    inventory.shop_stock[8] = 2;
    inventory.shop_ids[9] = 18;
    inventory.shop_stock[9] = 1;
    game_progress.event_flags2.word &= ~0x60;
    game_progress.event_flags2.word &= ~0x18;
    game_progress.event_flags2.word &= ~0x6;
    game_progress.event_flags.word &= ~0x80000000;
    game_progress.event_flags2.word &= ~0x1;
    game_progress.event_flags.word &= 0x80000000;
    game_progress.event_flags2.word &= ~0x20000;
    game_progress.event_flags2.word &= ~0x20000;
    game_progress.event_flags2.word &= ~0x10000;
    game_progress.event_flags2.word &= ~0x10000;
    game_progress.event_flags2.word &= ~0x8000;
    game_progress.event_flags2.word &= ~0x8000;
    game_progress.event_flags2.word &= ~0x4000;
    game_progress.event_flags2.word &= ~0x2000;
    game_progress.event_flags2.word &= ~0x1000;
    game_progress.event_flags2.word &= ~0x800;
    game_progress.event_flags2.word &= ~0x400;
    game_progress.event_flags2.word &= ~0x200;
    game_progress.event_flags2.word &= ~0x100;
    game_progress.event_flags2.word &= ~0x80;
    inventory.shop_ids[10] = 28;
    inventory.shop_ids[11] = 88;
    inventory.shop_ids[12] = 243;
    inventory.shop_stock[10] = 1;
    inventory.shop_stock[11] = 1;
    inventory.shop_stock[12] = 1;
    inventory.shop_ids[13] = 133;
    inventory.shop_stock[13] = 1;
    fill_words(game_progress.ground_items_gone[0], 0, WORD_COUNT(game_progress.ground_items_gone));
    fill_words(game_progress.creatures_gone[0], 0, WORD_COUNT(game_progress.creatures_gone));
    fill_words(game_progress.objects_removed[0], 0, WORD_COUNT(game_progress.objects_removed));
    fill_words(game_progress.objects_unlocked[0], 0, WORD_COUNT(game_progress.objects_unlocked));
    fill_words(game_progress.objects_finished[0], 0, WORD_COUNT(game_progress.objects_finished));
    fill_words(game_progress.areas_visited, 0, WORD_COUNT(game_progress.areas_visited));
    fill_words(game_progress.creature_kind_bits[0], 0,
            WORD_COUNT(game_progress.creature_kind_bits[0]));
    fill_words(game_progress.creature_kind_bits[1], 0,
            WORD_COUNT(game_progress.creature_kind_bits[1]));
    fill_words(game_progress.area_kills, 0, WORD_COUNT(game_progress.area_kills));
    game_progress.save_id = -1;
}

/* Records area `area`'s entry states: live table A entries in state 3 or 5,
 * placed table C slots 0..31 in state 0, and per table B entry: free, lock
 * 0xff, state 0xff. */
ADDRESS(0x80055cf4, 0x2a8)
void area_save_snapshot(int area) {
    Creature *a = vis_table_a.entries;
    GroundItem *c = vis_table_c.entries;
    AreaObject *b = vis_table_b.entries;
    int i;
    int n;

    n = 2;
    for (i = 0; i < n; i++) {
        game_progress.creatures_gone[area][i] = 0;
    }

    for (i = 0; i < 64; i++, a++) {
        if (a->spawn_chance != 0xff &&
                (a->state == CREATURE_STATE_GONE || a->state == CREATURE_STATE_DYING)) {
            game_progress.creatures_gone[area][i / 32] |= BIT(i);
        }
    }

    n = 1;
    for (i = 0; i < n; i++) {
        game_progress.ground_items_gone[area][i] = 0;
    }

    for (i = 0; i < 32; i++, c++) {
        if (c->state == GROUND_ITEM_NONE) {
            game_progress.ground_items_gone[area][i / 32] |= BIT(i);
        }
    }

    n = 8;
    for (i = 0; i < n; i++) {
        game_progress.objects_removed[area][i] = 0;
        game_progress.objects_unlocked[area][i] = 0;
        game_progress.objects_finished[area][i] = 0;
    }

    for (i = 0; i < 240; i++, b++) {
        if (b->type == 0xffff) {
            game_progress.objects_removed[area][i / 32] |= BIT(i);
        } else {
            if (b->params.door.lock == DOOR_UNLOCKED) {
                game_progress.objects_unlocked[area][i / 32] |= BIT(i);
            }

            if (b->state == 0xff) {
                game_progress.objects_finished[area][i / 32] |= BIT(i);
            }
        }
    }

    KF_PORT_HOOK(area_kept, area);
}

/* Restores what area_save_snapshot recorded for area `area`. */
ADDRESS(0x80055f9c, 0x338)
void area_restore_snapshot(int area) {
    Creature *a = vis_table_a.entries;
    GroundItem *c = vis_table_c.entries;
    AreaObject *b = vis_table_b.entries;
    int i;
    u16 n;
    u8 t;

    for (i = 0; i < 64; i++, a++) {
        if (game_progress.creatures_gone[area][i / 32] & BIT(i)) {
            a->state = CREATURE_STATE_GONE;
        }
    }

    for (i = 0; i < 32; i++, c++) {
        if (game_progress.ground_items_gone[area][i / 32] & BIT(i)) {
            c->state = GROUND_ITEM_NONE;
        }
    }

    for (i = 0; i < 240; b++, i++) {
        if (game_progress.objects_removed[area][i / 32] & BIT(i)) {
            b->type = 0xffff;
        } else {
            switch (b->kind) {
            default:
                if (game_progress.objects_unlocked[area][i / 32] & BIT(i)) {
                    b->params.door.lock = DOOR_UNLOCKED;
                }

                if (game_progress.objects_finished[area][i / 32] & BIT(i)) {
                    b->state = 255;
                }

                break;
            case OBJECT_KIND_DOOR:
            case OBJECT_KIND_MODEL_DOOR:
                if (game_progress.objects_unlocked[area][i / 32] & BIT(i)) {
                    b->params.door.lock = DOOR_UNLOCKED;
                }

                if (game_progress.objects_finished[area][i / 32] & BIT(i)) {
                    n = b->params.door.n_blocks;
                    while (n--) {
                        t = vis_records[b->params.door.block_b + n].part;
                        vis_records[b->params.door.block_b + n].part =
                                vis_records[b->params.door.block_a + n].part;
                        vis_records[b->params.door.block_a + n].part = t;
                    }

                    if (b->type == 58) {
                        b->visibility = 2;
                    } else if (b->kind == OBJECT_KIND_MODEL_DOOR) {
                        b->visibility = 1;
                    }

                    b->state = 255;
                    b->anim_frame = 4095;
                }

                break;
            case OBJECT_KIND_GROUP_GATE:
                if (game_progress.objects_unlocked[area][i / 32] & BIT(i)) {
                    b->params.door.lock = DOOR_UNLOCKED;
                }

                if (game_progress.objects_finished[area][i / 32] & BIT(i)) {
                    b->state = 255;
                    b->anim_frame = 0;
                    b->anim = 1;
                }

                break;
            }
        }
    }

    vis_lists.floor_kinds_off &= ~0x20;
    vis_lists.floor_kinds_off &= ~0x10;
    vis_lists.floor_kinds_off &= ~0x8;
    vis_lists.floor_kinds_off &= ~0x4;
    vis_lists.floor_kinds_off &= ~0x2;
    vis_lists.floor_kinds_off &= ~0x1;

    KF_PORT_HOOK(area_restored, area);
}
