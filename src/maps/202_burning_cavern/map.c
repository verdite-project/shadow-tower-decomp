/*
 * FDAT_202.BIN: the map's handlers. Part of object fdat_202.main, after the
 * shared creature_scenes.c.
 */
#include <kf/lib/address.h>
#include <game/world/vis.h>
#include <game/area/area_ids.h>
#include <maps/fdat.h>
#include <game/world/lighting.h>
#include <game/menu/menu.h>
#include <maps/fdat_202.h>

/* Sets up the area by door 33: once it is open, retires every table B entry
 * of records 41, 43 and 148; the lighting of area 20 unless flag 18 is
 * set. */
ADDRESS(0x801ed4a0, 0xc0)
void map_restore_progress(void) {
    AreaObject *door = &vis_table_b.entries[33];
    AreaObject *b;
    int i;

    if (door->state == 0xff) {
        b = vis_table_b.entries;
        i = OBJECT_ROOM;
        while (i--) {
            if (b->type == 41 || b->type == 43 || b->type == 148) {
                b->kind = OBJECT_KIND_NONE;
            }

            b++;
        }

        fdat_801eda08 = 0xff;
        if (!game_progress.event_flags.bit.f18) {
            lighting.area_mode[AREA_BURNING_CAVERN] = 0x41;
        }
    } else {
        fdat_801eda08 = 0;
        if (!game_progress.event_flags.bit.f18) {
            lighting.area_mode[AREA_BURNING_CAVERN] = 0x22;
        }
    }
}

/*
 * Table B entry 33 (a switch) state 0xff turns the area's table B entries
 * off: kinds 41, 43 and 148 stop (148 also loses its scale), 175 is
 * unlinked; state 0 turns them back on. Without flag 18 the lighting of
 * area 20 follows.
 *
 * The kind-148 arm of the second loop stores its state twice. The repeat
 * leaves no instruction (reload's cse drops a store of a register into a
 * byte that already holds it), but it is a second use of the hoisted 2,
 * which is what puts 2, 5 and -1 in $a1, $a2 and $a3. Any place between
 * the first store and the flags gives the same bytes.
 */
ADDRESS(0x801ed560, 0x1b0)
void map_update_switch_objects(void) {
    AreaObject *sw = &vis_table_b.entries[33];
    int i;

    if (fdat_801eda08 == 0 && sw->state == 0xff) {
        AreaObject *b;

        for (i = OBJECT_ROOM - 1, b = vis_table_b.entries; i != -1; i--, b++) {
            if (b->type == 41 || b->type == 43 || b->type == 148) {
                b->kind = OBJECT_KIND_NONE;
                if (b->type == 148) {
                    b->scale.vx = 0;
                    b->scale.vy = 0;
                    b->scale.vz = 0;
                }
            } else if (b->type == 175) {
                b->kind = OBJECT_KIND_NONE;
                b->type = 0xffff;
            }
        }

        fdat_801eda08 = 0xff;
        if (!(game_progress.event_flags.word >> 18 & 1)) {
            lighting.area_mode[AREA_BURNING_CAVERN] = 0x41;
        }
    } else if (fdat_801eda08 == 0xff && sw->state == 0) {
        AreaObject *b;

        for (i = OBJECT_ROOM - 1, b = vis_table_b.entries; i != -1; i--, b++) {
            if (b->type == 41) {
                b->kind = 3;
            }

            if (b->type == 43) {
                b->kind = 5;
            }

            if (b->type == 148) {
                b->kind = 2;
                b->state = 0;
                b->scale.vx = 0;
                b->scale.vy = 0;
                b->scale.vz = 0;
                b->kind = 2;
                b->draw_flags = 5;
                b->flags |= 0x40;
                b->kind_data.b[0] = 0;
            }
        }

        fdat_801eda08 = 0;
        if (!(game_progress.event_flags.word >> 18 & 1)) {
            lighting.area_mode[AREA_BURNING_CAVERN] = 0x22;
        }
    }
}
