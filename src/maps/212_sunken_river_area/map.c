/*
 * FDAT_212.BIN: the map's handlers. Part of object fdat_212.main, after the
 * shared creature_scenes.c.
 */
#include <kf/lib/address.h>
#include <LIBGTE.H>
#include <game/anim/anim.h>
#include <game/world/vis.h>
#include <maps/fdat.h>
#include <game/menu/menu.h>
#include <game/model/model_load.h>
#include <maps/fdat_212.h>

/* Set once key item 276 unlocks table B entry 46, which carries
 * table C item 28. */
DATA(0x801edcd4, 0x4, ".bss")
static int fdat_801edcd4;
/* Set once key item 276 unlocks table B entry 2, which carries table C
 * item 29. */
DATA(0x801edcd8, 0x4, ".bss")
static int fdat_801edcd8;
/* The bridge (table B kind 151): 1 rising, 2 risen, 0xff down. */
DATA(0x801edcdc, 0x4, ".bss")
static int fdat_801edcdc;
/* Frames the bridge has risen. */
DATA(0x801edce0, 0x4, ".bss")
static int fdat_801edce0;

/* Sets up the area by the second flag word's bits 8 and 9: table C items
 * 28/29, the scene words and the bridge pieces (table B kind 151). */
ADDRESS(0x801ed4a0, 0xf4)
void map_restore_progress(void) {
    GroundItem *c28 = &vis_table_c.entries[28];
    AreaObject *b;
    int i;

    c28[1].state = GROUND_ITEM_HIDDEN;
    c28->state = GROUND_ITEM_HIDDEN;
    if (game_progress.event_flags2.bit.f8 == 1) {
        fdat_801edcd4 = 0xff;
    } else {
        fdat_801edcd4 = 0;
    }

    if (game_progress.event_flags2.bit.f9 == 1) {
        b = vis_table_b.entries;
        fdat_801edcd8 = 0xff;
        for (i = OBJECT_ROOM - 1; i != -1; i--) {
            if (b->type == 151) {
                b->visibility = 2;
            }

            b++;
        }

        fdat_801edcdc = 0xff;
        vis_lists.floor_kinds_off |= 0x20;
    } else {
        fdat_801edcd8 = 0;
        fdat_801edcdc = 0;
        vis_lists.floor_kinds_off &= ~0x20;
    }
}

/*
 * Runs the area: unlocking table B entries 46 and 2 starts them (each
 * carrying its table C item on node 0, vertex 35); once entry 2 and then
 * entry 3 are done the bridge rises 24 a frame for 151 frames.
 */
ADDRESS(0x801ed594, 0x2fc)
void map_update_events(void) {
    GroundItem *c28 = &vis_table_c.entries[28];
    GroundItem *c29 = &vis_table_c.entries[29];
    AreaObject *d46 = &vis_table_b.entries[46];
    AreaObject *d2 = &vis_table_b.entries[2];
    AreaObject *d3 = &vis_table_b.entries[3];
    AreaObject *b;
    VECTOR v1;
    VECTOR v2;
    int i;

    if (fdat_801edcd4 == 1) {
        map_slide_ground_item(0);
        fdat_801edcd4 = 2;
        d46->state = 1;
        d46->anim = 0;
        game_progress.event_flags2.word |= 0x100;
    } else if (fdat_801edcd4 == 2) {
        anim_set_node_vertex(d46->anim_slot.set, object_model_slot(d46->type), 0, 35, &v1);
        c28->position.vx = d46->position.vx + v1.vx;
        c28->position.vy = d46->position.vy + v1.vy;
        c28->position.vz = d46->position.vz + v1.vz - 18;
        if (d46->state == 0xff) {
            fdat_801edcd4 = 0xff;
        }
    }

    if (fdat_801edcd8 == 1) {
        map_slide_ground_item(1);
        fdat_801edcd8 = 2;
        d2->state = 1;
        d2->anim = 0;
        game_progress.event_flags2.word |= 0x200;
    } else if (fdat_801edcd8 == 2) {
        anim_set_node_vertex(d2->anim_slot.set, object_model_slot(d2->type), 0, 35, &v2);
        c29->position.vx = d2->position.vx + v2.vx;
        c29->position.vy = d2->position.vy + v2.vy;
        c29->position.vz = d2->position.vz + v2.vz - 18;
        if (d2->state == 0xff) {
            fdat_801edcd8 = 0xfe;
        }
    } else if (fdat_801edcd8 == 0xfe && d3->state == 0xff) {
        fdat_801edcdc = 1;
        fdat_801edce0 = 0;
        fdat_801edcd8 = 0xff;
    }

    if (fdat_801edcdc == 1) {
        AreaObject *rising_bridge = vis_table_b.entries;

        for (i = OBJECT_ROOM - 1; i != -1; i--) {
            if (rising_bridge->type == 151) {
                rising_bridge->position.vy += 24;
            }

            rising_bridge++;
        }

        if (++fdat_801edce0 >= 151) {
            fdat_801edcdc = 2;
        }
    } else if (fdat_801edcdc == 2) {
        b = vis_table_b.entries;
        for (i = OBJECT_ROOM - 1; i != -1; i--) {
            if (b->type == 151) {
                b->visibility = 2;
            }

            b++;
        }

        fdat_801edcdc = 0xff;
        vis_lists.floor_kinds_off |= 0x20;
    }
}

/* Records which of table B entries 46 and 2 key item 276
 * unlocked: item_use passes 0x4000 | the object's index. */
ADDRESS(0x801ed890, 0x4c)
void map_use_key_on_object(int event) {
    short id = event & ~0x4000;

    if (event & 0x4000) {
        if (id == 46) {
            fdat_801edcd4 = 1;
        } else if (id == 2) {
            fdat_801edcd8 = 1;
        }
    }
}
