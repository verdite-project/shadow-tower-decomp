/*
 * FDAT_212.BIN: the handlers retail links after the shared
 * creature_step_script.c. Object fdat_212.slide_ground_item, a translation
 * unit of its own.
 */
#include <kf/lib/address.h>
#include <psyq/libc.h>
#include <game/gfx/gfx.h>
#include <game/anim/anim.h>
#include <game/sound/sound.h>
#include <game/core/data.h>
#include <game/world/vis.h>
#include <game/model/model_load.h>
#include <game/world/world.h>
#include <maps/fdat_212.h>

/* Slides table C item 28 (`which` 0) or 29 512 along z (horizontal),
 * 24 a frame while its model is loaded. */
ADDRESS(0x801edbd0, 0x104)
void map_slide_ground_item(int which) {
    int step = 24;
    GroundItem *item;
    ItemType *kind;
    int end;

    if (which == 0) {
        item = &vis_table_c.entries[28];
    } else {
        item = &vis_table_c.entries[29];
    }

    item->state = GROUND_ITEM_SCRIPTED;
    kind = &vis_table_c.types[item->item];
    end = item->position.vz + 512;
    item->depth_bias -= 12;
    for (;;) {
        StAnimFile *file;

        if (item->position.vz == end) {
            break;
        }

        anim_get_file(ITEM_MODEL(kind) + MODEL_SLOT_ITEMS, &file);
        if (file != NULL) {
            item->position.vz += step;
        }

        if (item->position.vz > end) {
            item->position.vz = end;
        }

        world_run_frame(NULL, NULL, 0);
    }

    play_unlock_sound();
}
