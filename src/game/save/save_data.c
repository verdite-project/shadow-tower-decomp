/*
 * ST.EXE: the save-data image writer and reader and the area's per-frame
 * hook (WIP module, 0x800562d4..0x8005738c).
 */
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBETC.H>
#include <psyq/libc.h>
#include <game/core/memory.h>
#include <game/core/data.h>
#include <game/world/lighting.h>
#include <game/world/vis.h>
#include <game/menu/menu.h>
#include <game/save/save.h>
#include <game/area/area_ids.h>
#include <kf/lib/countof.h>
#include <game/item/item_ids.h>

#define BIT(i) (1 << ((i) % 32))

/* Fills the save image; `fresh` stores the start position and no area. */
ADDRESS(0x800562d4, 0x7cc)
void save_pack_data(StSaveData *save, int fresh) {
    int i;
    GroundItem *e32;
    GroundItem *e48;
    ItemType *r;

    if (fresh) {
        save->loaded_ids[0] = save->loaded_ids[1] = save->loaded_ids[2] = save->loaded_ids[3] =
                save->loaded_ids[4] = 0;
    } else {
        *(StBytes5 *)save->loaded_ids = ((StAreaBytes *)&area_state)->loaded_ids;
    }

    copy_words(save->creatures_gone, game_progress.creatures_gone[0],
            WORD_COUNT(save->creatures_gone));
    copy_words(save->ground_items_gone, game_progress.ground_items_gone[0],
            WORD_COUNT(save->ground_items_gone));
    copy_words(save->objects_removed, game_progress.objects_removed[0],
            WORD_COUNT(save->objects_removed));
    copy_words(save->objects_unlocked, game_progress.objects_unlocked[0],
            WORD_COUNT(save->objects_unlocked));
    copy_words(save->objects_finished, game_progress.objects_finished[0],
            WORD_COUNT(save->objects_finished));
    copy_words(&save->event_flags[0].word, &game_progress.event_flags.word,
            WORD_COUNT(save->event_flags));
    copy_words(save->talk_counts, game_progress.talk_counts, WORD_COUNT(save->talk_counts));
    copy_words(save->areas_visited, game_progress.areas_visited, WORD_COUNT(save->areas_visited));
    copy_words(save->creature_seen_bits, game_progress.creature_kind_bits[0],
            WORD_COUNT(save->creature_seen_bits));
    save->ground_item_counts[0] = vis_table_c.ground_item_counts[2];
    save->ground_item_counts[1] = vis_table_c.ground_item_counts[3];
    save->ground_item_counts[2] = vis_table_c.ground_item_counts[4];
    save->ground_item_counts[3] = vis_table_c.ground_item_counts[5];
    copy_words(save->collected_bits, vis_table_c.collected_bits, WORD_COUNT(save->collected_bits));
    e32 = &vis_table_c.entries[32];
    for (i = 0; i < 16; i++, e32++) {
        if (i < vis_table_c.ground_item_counts[2]) {
            save->ground_items[i].item = e32->item;
            save->ground_items[i].block = e32->block;
            save->ground_items[i].position[0] = e32->position.vx;
            save->ground_items[i].position[1] = e32->position.vy;
            save->ground_items[i].position[2] = e32->position.vz;
            save->ground_items[i].rotation[0] = e32->rotation.vx;
            save->ground_items[i].rotation[1] = e32->rotation.vy;
            save->ground_items[i].rotation[2] = e32->rotation.vz;
            save->ground_items[i].state = e32->state;
            save->ground_items[i].area = e32->area;
        }
    }

    e48 = &vis_table_c.entries[48];
    for (i = 0; i < 16; i++, e48++) {
        if (i < vis_table_c.ground_item_counts[3]) {
            save->ground_items[16 + i].item = e48->item;
            save->ground_items[16 + i].block = e48->block;
            save->ground_items[16 + i].position[0] = e48->position.vx;
            save->ground_items[16 + i].position[1] = e48->position.vy;
            save->ground_items[16 + i].position[2] = e48->position.vz;
            save->ground_items[16 + i].rotation[0] = e48->rotation.vx;
            save->ground_items[16 + i].rotation[1] = e48->rotation.vy;
            save->ground_items[16 + i].rotation[2] = e48->rotation.vz;
            save->ground_items[16 + i].state = e48->state;
            save->ground_items[16 + i].area = e48->area;
        }
    }

    save->status_flags = viewer.status_flags;
    save->play_seconds = viewer.play_seconds;
    save->hp = viewer.hp;
    save->mp = viewer.mp;
    save->sp_total = viewer.sp_total;
    save->creatures_killed = viewer.creatures_killed;
    save->unk1800 = viewer.unk26;
    save->cunes_found = viewer.cunes_found;
    save->items_found = viewer.items_found;
    save->unk1803 = viewer.unk32;
    copy_halfwords((u16 *)save->attributes, (u16 *)viewer.attributes, 14);
    copy_halfwords((u16 *)save->attribute_bonuses, (u16 *)viewer.attribute_bonuses, 14);
    copy_halfwords(save->base_attributes, viewer.base_attributes, 14);
    copy_words(save->save_point, &viewer.save_point, WORD_COUNT(save->save_point));
    save->status_timers[0][0] = viewer.timers.halves[0][0];
    save->status_timers[0][1] = viewer.timers.halves[0][1];
    save->status_timers[1][0] = viewer.timers.halves[1][0];
    save->status_timers[1][1] = viewer.timers.halves[1][1];
    save->status_timers[2][0] = viewer.timers.halves[2][0];
    save->status_timers[2][1] = viewer.timers.halves[2][1];
    save->status_timers[3][0] = viewer.timers.halves[3][0];
    save->status_timers[3][1] = viewer.timers.halves[3][1];
    save->status_timers[4][0] = viewer.timers.halves[4][0];
    save->status_timers[4][1] = viewer.timers.halves[4][1];
    save->status_timers[5][0] = viewer.timers.halves[5][0];
    save->status_timers[5][1] = viewer.timers.halves[5][1];
    save->status_timers[6][0] = viewer.timers.halves[6][0];
    save->status_timers[6][1] = viewer.timers.halves[6][1];
    save->status_timers[7][0] = viewer.timers.halves[7][0];
    save->status_timers[7][1] = viewer.timers.halves[7][1];
    save->status_timers[8][0] = viewer.timers.halves[8][0];
    save->status_timers[8][1] = viewer.timers.halves[8][1];
    save->status_timers[9][0] = viewer.timers.halves[9][0];
    save->status_timers[9][1] = viewer.timers.halves[9][1];
    save->status_timers[10][0] = viewer.timers.halves[10][0];
    save->status_timers[10][1] = viewer.timers.halves[10][1];
    save->status_timers[11][0] = viewer.timers.halves[11][0];
    save->status_timers[11][1] = viewer.timers.halves[11][1];
    save->status_timers[12][0] = viewer.timers.halves[12][0];
    save->status_timers[12][1] = viewer.timers.halves[12][1];
    save->wear[0] = viewer.shield_wear;
    save->wear[1] = viewer.armour_wear;
    save->wear[2] = viewer.weapon_wear;
    if (fresh) {
        save->position.vx = 249856;
        save->position.vy = 263616;
        save->position.vz = 258048;
        save->view_rot.vx = 0;
        save->view_rot.vy = 3072;
        save->view_rot.vz = 0;
    } else {
        save->position = *(VECTOR *)&viewer.position.vx;
        save->view_rot = viewer.view_rot;
    }

    save->settings[0] = game_settings.bgm_volume;
    save->settings[1] = game_settings.sfx_volume;
    save->settings[2] = game_settings.walk_bob;
    save->settings[3] = game_settings.show_status;
    save->settings[4] = game_settings.subtitles;
    save->settings[5] = game_settings.vibration;
    if (game_progress.save_id == -1) {
        /* A save id from the vsync counter (low half) and rand() (high). */
        ((u16 *)&game_progress.save_id)[0] = VSync(-1);
        ((u16 *)&game_progress.save_id)[1] = rand();
    }

    save->save_id = game_progress.save_id;
    copy_words(save->versus.creature_killed_bits, game_progress.creature_kind_bits[1],
            WORD_COUNT(save->versus.creature_killed_bits));
    copy_words(save->versus.items_lost, game_progress.vs_items_lost,
            WORD_COUNT(save->versus.items_lost));
    copy_words(
            save->versus.inventory_counts, &inventory, WORD_COUNT(save->versus.inventory_counts));
    copy_words(save->versus.placed_bits, vis_table_c.placed_bits,
            WORD_COUNT(save->versus.placed_bits));
    save->versus.equipment[EQUIP_SLOT_RIGHT_RING] = viewer.equipment[EQUIP_SLOT_RIGHT_RING];
    save->versus.equipment[EQUIP_SLOT_RIGHT_BRACELET] = viewer.equipment[EQUIP_SLOT_RIGHT_BRACELET];
    save->versus.equipment[EQUIP_SLOT_GLOVES] = viewer.equipment[EQUIP_SLOT_GLOVES];
    save->versus.equipment[EQUIP_SLOT_RIGHT_HAND] = viewer.equipment[EQUIP_SLOT_RIGHT_HAND];
    save->versus.equipment[EQUIP_SLOT_RIGHT_RESERVE] = viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE];
    save->versus.equipment[EQUIP_SLOT_QUICK_1] = viewer.equipment[EQUIP_SLOT_QUICK_1];
    save->versus.equipment[EQUIP_SLOT_RIGHT_MAGIC] = viewer.equipment[EQUIP_SLOT_RIGHT_MAGIC];
    save->versus.equipment[EQUIP_SLOT_AMULET] = viewer.equipment[EQUIP_SLOT_AMULET];
    save->versus.equipment[EQUIP_SLOT_HELMET] = viewer.equipment[EQUIP_SLOT_HELMET];
    save->versus.equipment[EQUIP_SLOT_ARMOR] = viewer.equipment[EQUIP_SLOT_ARMOR];
    save->versus.equipment[EQUIP_SLOT_BOOTS] = viewer.equipment[EQUIP_SLOT_BOOTS];
    save->versus.equipment[EQUIP_SLOT_QUICK_3] = viewer.equipment[EQUIP_SLOT_QUICK_3];
    save->versus.equipment[EQUIP_SLOT_LEFT_MAGIC] = viewer.equipment[EQUIP_SLOT_LEFT_MAGIC];
    save->versus.equipment[EQUIP_SLOT_LEFT_RING] = viewer.equipment[EQUIP_SLOT_LEFT_RING];
    save->versus.equipment[EQUIP_SLOT_LEFT_BRACELET] = viewer.equipment[EQUIP_SLOT_LEFT_BRACELET];
    save->versus.equipment[EQUIP_SLOT_GLOVES_MIRROR] = viewer.equipment[EQUIP_SLOT_GLOVES_MIRROR];
    save->versus.equipment[EQUIP_SLOT_LEFT_HAND] = viewer.equipment[EQUIP_SLOT_LEFT_HAND];
    save->versus.equipment[EQUIP_SLOT_LEFT_RESERVE] = viewer.equipment[EQUIP_SLOT_LEFT_RESERVE];
    save->versus.equipment[EQUIP_SLOT_QUICK_5] = viewer.equipment[EQUIP_SLOT_QUICK_5];
    save->versus.equipment[EQUIP_SLOT_QUICK_2] = viewer.equipment[EQUIP_SLOT_QUICK_2];
    save->versus.equipment[EQUIP_SLOT_QUICK_4] = viewer.equipment[EQUIP_SLOT_QUICK_4];
    save->versus.lineup[0] = game_progress.vs_lineup[0];
    save->versus.lineup[1] = game_progress.vs_lineup[1];
    save->versus.lineup[2] = game_progress.vs_lineup[2];
    r = vis_table_c.types;
    for (i = 0; i < ITEM_TYPES; i++, r++) {
        save->versus.item_durability[i] = r->durability;
    }

    copy_words(save->area_light_modes, lighting.area_mode, WORD_COUNT(save->area_light_modes));
    copy_halfwords(save->shop_ids, inventory.shop_ids, 14);
    *(StHalves7 *)save->shop_stock = *(StHalves7 *)inventory.shop_stock;
    copy_halfwords(save->buttons, pad_state.buttons, 12);
    KF_PORT_HOOK(save_packed, save);
}

/* Restores the state save_pack_data saved. */
ADDRESS(0x80056aa0, 0x8bc)
void save_unpack_data(StSaveData *save) {
    int i;
    int area;
    int bit;
    GroundItem *entry;
    ItemType *r;

    ((StAreaBytes *)&area_state)->loaded_ids = *(StBytes5 *)save->loaded_ids;
    copy_words(game_progress.creatures_gone[0], save->creatures_gone,
            WORD_COUNT(save->creatures_gone));
    copy_words(game_progress.ground_items_gone[0], save->ground_items_gone,
            WORD_COUNT(save->ground_items_gone));
    copy_words(game_progress.objects_removed[0], save->objects_removed,
            WORD_COUNT(save->objects_removed));
    copy_words(game_progress.objects_unlocked[0], save->objects_unlocked,
            WORD_COUNT(save->objects_unlocked));
    copy_words(game_progress.objects_finished[0], save->objects_finished,
            WORD_COUNT(save->objects_finished));
    copy_words(&game_progress.event_flags.word, &save->event_flags[0].word,
            WORD_COUNT(save->event_flags));
    copy_words(game_progress.talk_counts, save->talk_counts, WORD_COUNT(save->talk_counts));
    copy_words(game_progress.areas_visited, save->areas_visited, WORD_COUNT(save->areas_visited));
    copy_words(game_progress.creature_kind_bits[0], save->creature_seen_bits,
            WORD_COUNT(save->creature_seen_bits));
    for (area = 0; area < AREAS; area++) {
        game_progress.area_kills[area] = 0;
        for (i = 0; i < 64; i++) {
            if ((game_progress.creatures_gone[area][i / 32] & BIT(i)) && i < 48) {
                game_progress.area_kills[area]++;
            }
        }
    }

    vis_table_c.ground_item_counts[2] = save->ground_item_counts[0];
    vis_table_c.ground_item_counts[3] = save->ground_item_counts[1];
    vis_table_c.ground_item_counts[4] = save->ground_item_counts[2];
    vis_table_c.ground_item_counts[5] = save->ground_item_counts[3];
    copy_words(vis_table_c.collected_bits, save->collected_bits, WORD_COUNT(save->collected_bits));
    entry = &vis_table_c.entries[32];
    for (i = 0; i < 16; i++, entry++) {
        if (i < vis_table_c.ground_item_counts[2]) {
            entry->item = save->ground_items[i].item;
            entry->block = save->ground_items[i].block;
            entry->position.vx = save->ground_items[i].position[0];
            entry->position.vy = save->ground_items[i].position[1];
            entry->position.vz = save->ground_items[i].position[2];
            entry->rotation.vx = save->ground_items[i].rotation[0];
            entry->rotation.vy = save->ground_items[i].rotation[1];
            entry->rotation.vz = save->ground_items[i].rotation[2];
            entry->state = save->ground_items[i].state;
            entry->area = save->ground_items[i].area;
            r = &vis_table_c.types[entry->item];
            entry->anim_slot.slot = NULL;
            entry->item_flags = r->flags;
            entry->prev_state = 0;
            entry->draw_flags = 0;
            entry->bounces = 0;
            entry->vertical_speed = 0;
            entry->depth_bias = r->ground_depth_bias;
        } else {
            entry->item = 0xffff;
            entry->state = GROUND_ITEM_NONE;
        }
    }

    entry = &vis_table_c.entries[48];
    for (i = 0; i < 16; i++, entry++) {
        if (i < vis_table_c.ground_item_counts[3]) {
            entry->item = save->ground_items[16 + i].item;
            entry->block = save->ground_items[16 + i].block;
            entry->position.vx = save->ground_items[16 + i].position[0];
            entry->position.vy = save->ground_items[16 + i].position[1];
            entry->position.vz = save->ground_items[16 + i].position[2];
            entry->rotation.vx = save->ground_items[16 + i].rotation[0];
            entry->rotation.vy = save->ground_items[16 + i].rotation[1];
            entry->rotation.vz = save->ground_items[16 + i].rotation[2];
            entry->state = save->ground_items[16 + i].state;
            entry->area = save->ground_items[16 + i].area;
            r = &vis_table_c.types[entry->item];
            entry->anim_slot.slot = NULL;
            entry->item_flags = r->flags;
            entry->prev_state = 0;
            entry->draw_flags = 0;
            entry->bounces = 0;
            entry->vertical_speed = 0;
            entry->depth_bias = r->ground_depth_bias;
        } else {
            entry->item = 0xffff;
            entry->state = GROUND_ITEM_NONE;
        }
    }

    viewer.status_flags = save->status_flags;
    viewer.play_seconds = save->play_seconds;
    viewer.hp = save->hp;
    viewer.mp = save->mp;
    viewer.sp_total = save->sp_total;
    viewer.creatures_killed = save->creatures_killed;
    viewer.unk26 = save->unk1800;
    viewer.cunes_found = save->cunes_found;
    viewer.items_found = 0;
    for (bit = 0; bit < ITEM_CUNES; bit++) {
        if (vis_table_c.collected_bits[bit / 32] & BIT(bit)) {
            viewer.items_found++;
        }
    }

    viewer.unk32 = save->unk1803;
    copy_halfwords((u16 *)viewer.attributes, (u16 *)save->attributes, 14);
    copy_halfwords((u16 *)viewer.attribute_bonuses, (u16 *)save->attribute_bonuses, 14);
    copy_halfwords(viewer.base_attributes, save->base_attributes, 14);
    copy_words(&viewer.save_point, save->save_point, WORD_COUNT(save->save_point));
    viewer.timers.halves[0][0] = save->status_timers[0][0];
    viewer.timers.halves[0][1] = save->status_timers[0][1];
    viewer.timers.halves[1][0] = save->status_timers[1][0];
    viewer.timers.halves[1][1] = save->status_timers[1][1];
    viewer.timers.halves[2][0] = save->status_timers[2][0];
    viewer.timers.halves[2][1] = save->status_timers[2][1];
    viewer.timers.halves[3][0] = save->status_timers[3][0];
    viewer.timers.halves[3][1] = save->status_timers[3][1];
    viewer.timers.halves[4][0] = save->status_timers[4][0];
    viewer.timers.halves[4][1] = save->status_timers[4][1];
    viewer.timers.halves[5][0] = save->status_timers[5][0];
    viewer.timers.halves[5][1] = save->status_timers[5][1];
    viewer.timers.halves[6][0] = save->status_timers[6][0];
    viewer.timers.halves[6][1] = save->status_timers[6][1];
    viewer.timers.halves[7][0] = save->status_timers[7][0];
    viewer.timers.halves[7][1] = save->status_timers[7][1];
    viewer.timers.halves[8][0] = save->status_timers[8][0];
    viewer.timers.halves[8][1] = save->status_timers[8][1];
    viewer.timers.halves[9][0] = save->status_timers[9][0];
    viewer.timers.halves[9][1] = save->status_timers[9][1];
    viewer.timers.halves[10][0] = save->status_timers[10][0];
    viewer.timers.halves[10][1] = save->status_timers[10][1];
    viewer.timers.halves[11][0] = save->status_timers[11][0];
    viewer.timers.halves[11][1] = save->status_timers[11][1];
    viewer.timers.halves[12][0] = save->status_timers[12][0];
    viewer.timers.halves[12][1] = save->status_timers[12][1];
    viewer.shield_wear = save->wear[0];
    viewer.armour_wear = save->wear[1];
    viewer.weapon_wear = save->wear[2];
    viewer.position = save->position;
    viewer.view_rot = save->view_rot;
    game_settings.bgm_volume = save->settings[0];
    game_settings.sfx_volume = save->settings[1];
    game_settings.walk_bob = save->settings[2];
    game_settings.show_status = save->settings[3];
    game_settings.subtitles = save->settings[4];
    game_settings.vibration = save->settings[5];
    game_progress.save_id = save->save_id;
    copy_words(game_progress.creature_kind_bits[1], save->versus.creature_killed_bits,
            WORD_COUNT(save->versus.creature_killed_bits));
    copy_words(game_progress.vs_items_lost, save->versus.items_lost,
            WORD_COUNT(save->versus.items_lost));
    copy_words(
            &inventory, save->versus.inventory_counts, WORD_COUNT(save->versus.inventory_counts));
    copy_words(vis_table_c.placed_bits, save->versus.placed_bits,
            WORD_COUNT(save->versus.placed_bits));
    viewer.equipment[EQUIP_SLOT_RIGHT_RING] = save->versus.equipment[EQUIP_SLOT_RIGHT_RING];
    viewer.equipment[EQUIP_SLOT_RIGHT_BRACELET] = save->versus.equipment[EQUIP_SLOT_RIGHT_BRACELET];
    viewer.equipment[EQUIP_SLOT_GLOVES] = save->versus.equipment[EQUIP_SLOT_GLOVES];
    viewer.equipment[EQUIP_SLOT_RIGHT_HAND] = save->versus.equipment[EQUIP_SLOT_RIGHT_HAND];
    viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE] = save->versus.equipment[EQUIP_SLOT_RIGHT_RESERVE];
    viewer.equipment[EQUIP_SLOT_QUICK_1] = save->versus.equipment[EQUIP_SLOT_QUICK_1];
    viewer.equipment[EQUIP_SLOT_RIGHT_MAGIC] = save->versus.equipment[EQUIP_SLOT_RIGHT_MAGIC];
    viewer.equipment[EQUIP_SLOT_AMULET] = save->versus.equipment[EQUIP_SLOT_AMULET];
    viewer.equipment[EQUIP_SLOT_HELMET] = save->versus.equipment[EQUIP_SLOT_HELMET];
    viewer.equipment[EQUIP_SLOT_ARMOR] = save->versus.equipment[EQUIP_SLOT_ARMOR];
    viewer.equipment[EQUIP_SLOT_BOOTS] = save->versus.equipment[EQUIP_SLOT_BOOTS];
    viewer.equipment[EQUIP_SLOT_QUICK_3] = save->versus.equipment[EQUIP_SLOT_QUICK_3];
    viewer.equipment[EQUIP_SLOT_LEFT_MAGIC] = save->versus.equipment[EQUIP_SLOT_LEFT_MAGIC];
    viewer.equipment[EQUIP_SLOT_LEFT_RING] = save->versus.equipment[EQUIP_SLOT_LEFT_RING];
    viewer.equipment[EQUIP_SLOT_LEFT_BRACELET] = save->versus.equipment[EQUIP_SLOT_LEFT_BRACELET];
    viewer.equipment[EQUIP_SLOT_GLOVES_MIRROR] = save->versus.equipment[EQUIP_SLOT_GLOVES_MIRROR];
    viewer.equipment[EQUIP_SLOT_LEFT_HAND] = save->versus.equipment[EQUIP_SLOT_LEFT_HAND];
    viewer.equipment[EQUIP_SLOT_LEFT_RESERVE] = save->versus.equipment[EQUIP_SLOT_LEFT_RESERVE];
    viewer.equipment[EQUIP_SLOT_QUICK_5] = save->versus.equipment[EQUIP_SLOT_QUICK_5];
    viewer.equipment[EQUIP_SLOT_QUICK_2] = save->versus.equipment[EQUIP_SLOT_QUICK_2];
    viewer.equipment[EQUIP_SLOT_QUICK_4] = save->versus.equipment[EQUIP_SLOT_QUICK_4];
    game_progress.vs_lineup[0] = save->versus.lineup[0];
    game_progress.vs_lineup[1] = save->versus.lineup[1];
    game_progress.vs_lineup[2] = save->versus.lineup[2];
    r = vis_table_c.types;
    for (i = 0; i < ITEM_TYPES; i++, r++) {
        r->durability = save->versus.item_durability[i];
    }

    copy_words(lighting.area_mode, save->area_light_modes, WORD_COUNT(save->area_light_modes));
    copy_halfwords(inventory.shop_ids, save->shop_ids, 14);
    *(StHalves7 *)inventory.shop_stock = *(StHalves7 *)save->shop_stock;
    copy_halfwords(pad_state.buttons, save->buttons, 12);
    KF_PORT_HOOK(save_unpacked);
}

ADDRESS(0x8005735c, 0x30)
void area_run_frame_hook(void) {
    area_state.hooks->frame();
}
