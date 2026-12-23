/*
 * FDAT_152.BIN: the handlers retail links after the shared
 * creature_step_script.c. Object fdat_152.map_slide_ground_item, a
 * translation unit of its own.
 */
#include <kf/lib/address.h>
#include <psyq/libc.h>
#include <game/anim/anim.h>
#include <game/world/vis.h>
#include <game/world/world.h>
#include <maps/fdat_152.h>

/* Slides table C item 11 by 480 along x, 24 a frame while its model is
 * loaded. */
ADDRESS(0x801eda8c, 0xf8)
void map_slide_ground_item(void) {
    int step = 24;
    GroundItem *item = &vis_table_c.entries[11];
    ItemType *kind;
    int end;

    item->state = GROUND_ITEM_SCRIPTED;
    kind = &vis_table_c.types[item->item];
    end = item->position.vx + 480;
    item->depth_bias -= 2;
    for (;;) {
        StAnimFile *file;

        if (item->position.vx == end) {
            break;
        }

        anim_get_file(ITEM_MODEL(kind) + MODEL_SLOT_ITEMS, &file);
        if (file != NULL) {
            item->position.vx += step;
        }

        if (item->position.vx > end) {
            item->position.vx = end;
        }

        world_run_frame(NULL, NULL, 0);
    }

    item->depth_bias += 2;
}
