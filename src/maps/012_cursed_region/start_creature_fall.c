/* FDAT_012.BIN: the entry's drop. */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <psyq/libc.h>
#include <game/world/vis.h>
#include <game/menu/menu.h>
#include <maps/fdat_012.h>

/*
 * Starts the entry's fall (animation 9) and, once its record's stream
 * counter is 4, adds table C item 266 at its place to the drop slots
 * 48..63 (the oldest drops out when all 16 are used).
 */
ADDRESS(0x801eda38, 0x1b4)
void map_start_creature_fall(Creature *e) {
    GroundItem *c;
    CreatureType *r;
    /* The four words of the position copy also carry the flag mask and
     * status byte before the copy, then item flags and distance after it. */
    long x;
    long y;
    long z;
    long pad;
    int i;

    pad = ~CREATURE_FLAG_TALKS;
    e->flags &= pad;
    e->command = 0x80;
    e->anim = 9;
    e->anim_step = 64;
    e->move_mode = 8;
    e->collision_tests &= ~0x80;
    z = 1;
    e->status.bytes[0] = z;
    e->status.bytes[3] = z;
    r = &vis_table_a.types[e->type];
    e->anim_frame = 0;
    e->vertical_speed = 0;
    if (game_progress.talk_counts[r->talk_id] != 4) {
        return;
    }

    if (vis_table_c.ground_item_counts[3] == 16) {
        c = &vis_table_c.entries[48];
        i = 15;
        while (i--) {
            c[0] = c[1];
            c++;
        }
    } else {
        c = &vis_table_c.entries[48 + vis_table_c.ground_item_counts[3]];
        vis_table_c.ground_item_counts[3]++;
    }

    c->item = ITEM_CUNES;
    c->block = e->block;
    c->anim_slot.slot = NULL;
    x = e->position.vx;
    y = e->position.vy;
    z = e->position.vz;
    pad = e->position.pad;
    c->position.vx = x;
    c->position.vy = y;
    c->position.vz = z;
    c->position.pad = pad;
    c->rotation = e->rotation;
    y = vis_table_c.types[266].flags;
    c->state = GROUND_ITEM_RESTING;
    c->prev_state = 2;
    c->area = 1;
    c->draw_flags = 0;
    c->item_flags = y;
    x = e->player_dist_xz;
    c->vertical_speed = 0;
    c->bounces = 0;
    c->player_dist_xz = x;
}
