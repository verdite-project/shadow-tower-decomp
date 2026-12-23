/*
 * FDAT_472.BIN: the map's handlers. Part of object fdat_472.main, after the
 * shared map_enter_shop.c.
 */
#include <kf/lib/address.h>
#include <psyq/libc.h>
#include <game/cd/cd.h>
#include <game/gfx/gfx.h>
#include <game/core/data.h>
#include <game/sound/xa.h>
#include <game/world/vis.h>
#include <maps/fdat.h>
#include <LIBSND.H>
#include <game/menu/menu.h>
#include <game/player/player.h>
#include <game/ui/talk.h>

/*
 * Once: picks the shopkeeper's line by the items the viewer holds: the least
 * (two thirds of the base) x (wear) over the worn ones against the
 * viewer's figure, none worn, then the second flag word's bits 5-6 and a
 * random draw.
 */
ADDRESS(0x801ed454, 0x228)
void map_pick_shopkeeper_line(void) {
    Creature *e = vis_table_a.current;
    CreatureType *r = &vis_table_a.types[e->type];
    int least;
    int none;
    int i;
    int n;

    if (fdat_801ed8c4 != 0) {
        return;
    }

    fdat_801ed8c4 = 1;
    least = 0xffff;
    none = 1;
    for (i = 0; i < ITEM_GEAR_LIMIT; i++) {
        ITEM_GEAR_ONLY(i)
        if (inventory.counts[i].count != 0 &&
                vis_table_c.types[i].max_durability != vis_table_c.types[i].durability) {
            n = vis_table_c.types[i].repair_price * 2 / 3 *
                (vis_table_c.types[i].max_durability - vis_table_c.types[i].durability);
            if (n < least) {
                least = n;
            }

            if (vis_table_c.types[i].max_durability != vis_table_c.types[i].durability) {
                none = 0;
            }
        }
    }

    if (least != 0xffff && least >= viewer.hp) {
        fdat_801ed8cc = 1;
        creature_start_script(e, 1);
    } else if (none) {
        fdat_801ed8cc = 2;
        creature_start_script(e, 2);
    } else if ((game_progress.event_flags2.word >> 5 & 3) == 0) {
        fdat_801ed8cc = 0;
        creature_start_script(e, 0);
        game_progress.event_flags2.word = (game_progress.event_flags2.word & ~0x60) | 0x20;
    } else if ((short)rand() < 4096) {
        fdat_801ed8cc = 3;
        creature_start_script(e, 3);
    } else {
        fdat_801ed8cc = 4;
        creature_start_script(e, 4);
        fdat_801ed8c4 = 4;
    }

    if (fdat_801ed8cc != 4) {
        cd_wait_idle();
        talk_load_image(r->talk_id * 6 + fdat_801ed8cc, 1);
    }
}

/*
 * The shopkeeper entry's handler: steps the visit stages in fdat_801ed8c4
 * (1 waiting for half the animation, 2 streaming, 3 stream done, 4 menu,
 * 5 done) by the XA stream state in the world block.
 */
ADDRESS(0x801ed67c, 0x248)
void map_run_shop_visit(void) {
    Creature *e = vis_table_a.current;
    CreatureType *r = vis_table_a.current_type;
    MenuScratch *menu = MENU_SCRATCH;

    e->status.bytes[2] &= 0xf2;
    e->fade = -1;
    if (e->anim_slot.slot == NULL) {
        return;
    }

    if (fdat_801ed8c4 == 2 && xa_stream_finished()) {
        if (world_state.talk_overlay_state == 3) {
            xa_stop_stream();
            world_state.talk_frame = 0;
            world_state.talk_overlay_state = 4;
        }
    }

    if (world_state.talk_overlay_state == 5) {
        fdat_801ed8c4 = 3;
        world_state.talk_overlay_state = 0;
    }

    e->anim_frame += e->anim_step;
    if ((short)e->anim_frame >= 4096) {
        e->anim_frame = 0;
        if (fdat_801ed8c4 == 2 && (fdat_801ed8cc == 0 || fdat_801ed8cc == 2)) {
            creature_start_script(e, 4);
        }
    }

    if (fdat_801ed8c4 == 1) {
        int ending = fdat_801ed8cc;

        if (ending != 0 || (short)e->anim_frame >= 1536) {
            viewer.unk1E4 = 0;
            xa_start_stream(r->talk_id, ending);
            SsSetSerialVol(0, 64, 64);
            world_state.talk_overlay_state = 2;
            world_state.talk_overlay_mode = 1;
            world_state.talk_frame = 0;
            fdat_801ed8c4 = 2;
            player_enter_frozen_state();
        }
    } else if (fdat_801ed8c4 == 3) {
        if (fdat_801ed8cc == 2) {
            fdat_801ed8c4 = 5;
        } else {
            fdat_801ed8c4 = 4;
        }
    } else if (fdat_801ed8c4 == 4) {
        pad_state.pressed = 0;
        menu->mode = SHOP_MODE_REPAIR;
        menu->font_mode = MENU_FONT_LOW_RES;
        shop_run();
        fdat_801ed8c4 = 5;
    } else if (fdat_801ed8c4 == 5) {
        game_progress.warp_back_request = 1;
    }
}
