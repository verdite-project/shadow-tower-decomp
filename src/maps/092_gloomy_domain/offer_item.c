/*
 * FDAT_092.BIN: the handlers retail links after the shared
 * creature_step_script.c. Object fdat_092.offer_item, a translation unit of
 * its own.
 */
#include <kf/lib/address.h>
#include <psyq/libc.h>
#include <game/gfx/gfx.h>
#include <game/anim/anim.h>
#include <game/core/data.h>
#include <game/world/vis.h>
#include <maps/fdat.h>
#include <game/item/item.h>
#include <game/world/world.h>
#include <maps/fdat_092.h>

/* Plays script 1 of table A entry 48 to its end. */
ADDRESS(0x801ede14, 0x90)
void map_play_creature_script(void) {
    Creature *e = &vis_table_a.entries[48];

    creature_start_script(e, 1);
    do {
        creature_update_script_sound(e);
        e->anim_frame += e->anim_step;
        if ((short)e->anim_frame >= 4096) {
            e->anim_frame = 0xfff;
        }

        world_run_frame(NULL, NULL, 0);
    } while ((short)e->anim_frame != 0xfff);
}

/*
 * Drops table C item 5 (kind 48) at the viewer once its model is loaded.
 */
ADDRESS(0x801edea4, 0xb0)
void map_offer_item_at_player(void) {
    StAnimFile *file;
    GroundItem *item = &vis_table_c.entries[5];
    ItemType *kind = &vis_table_c.types[48];

    item->position = viewer.position;
    item->state = GROUND_ITEM_RESTING;
    item->depth_bias -= 3;
    for (;;) {
        anim_get_file(ITEM_MODEL(kind) + MODEL_SLOT_ITEMS, &file);
        if (file != NULL) {
            break;
        }

        world_run_frame(NULL, NULL, 0);
    }

    ground_item_pick_up(item, 1);
}
