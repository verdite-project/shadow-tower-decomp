/*
 * The versus setup screens. The versus setup screen's loop: loads the menu
 * tables, fonts and pictures, then runs the seven-line setup page (team,
 * memory card and save entries per player) and its confirm and cancel prompts;
 * returns 1 to start the match, 0 to leave. Then the lineup screen and the
 * team (creature select) screen: parked slots, picking up, swapping and
 * removing a slot, its loop and run. PAD, PRESSED and REPEAT, which
 * item_request.c uses too, come from <versus/menu/menu_local.h>.
 * Part of VS.EXE object vs.menu (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <kf/lib/countof.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <versus/core/data.h>
#include <versus/menu/menu.h>
#include <versus/core/main.h>
#include <versus/save/card.h>
#include <versus/core/pad.h>
#include <MALLOC.H>
#include <game/gfx/tim.h>
#include <game/sound/sound.h>
#include <versus/cd/cd.h>
#include <versus/anim/anim.h>
#include <versus/gfx/gfx.h>
#include <versus/menu/menu_local.h>

/* Whether each player's memory card holds a usable save, read and set
 * $gp-relative in this object (main reads them absolutely): these tentative
 * definitions merge into vs.sbss_save_loaded's, which a first-linked
 * object allocates at the end of the first .sbss run. */
u8 save_loaded_1p;
u8 save_loaded_2p;

/* The object's constants, then its switch table. */
RODATA(0x80011110, 0x6c)
/* The load's RECT initializer: 8 bytes, so .sdata under -G8. */
SDATA(0x8006323c, 0x8)
/* The card path pieces ("bu", "0:", "0:*", "*") and a two-byte SJIS digit:
 * short literals, so .sdata under -G8. */
SDATA(0x80063244, 0x13)

/* The CD state's reusable menu-file buffer. */
#define LOAD_BUFFER (vs_cd_state.load_buffer)

/* Both card entries run the same page transition with a literal port. */
#define CARD_PAGE(port)                 \
    sp->mode = 2;                       \
    sp->font_mode = MENU_FONT_LOW_RES;  \
    sp->show_backdrop = 0;              \
    card_screen_run(0, port);           \
    sp->font_mode = MENU_FONT_HIGH_RES; \
    sp->mode = 0

/* Likewise the team page and the save page of each player. */
#define TEAM_PAGE(player)               \
    sp->font_mode = MENU_FONT_HIGH_RES; \
    menu_creature_select_run(player);   \
    sp->mode = 0

#define SAVE_PAGE(player)                                 \
    if (saves[0].save_id == saves[1].save_id) {           \
        sp->mode = 9;                                     \
    } else if (item_request_any_available(player) == 0) { \
        sp->mode = 99;                                    \
    } else {                                              \
        sp->font_mode = MENU_FONT_HIGH_RES;               \
        menu_item_request_run(player);                    \
        sp->mode = 0;                                     \
    }

ADDRESS(0x80016f10, 0x98c)
int menu_vs_setup_run(void) {
    DVECTOR tex = { 896, 448 };
    DVECTOR clut = { 544, 502 };
    DVECTOR pos;
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    u_long *buf;
    u32 b;

    clear_vram();
    DrawSync(0);
    gfx_setup_640x240();
    sp->message_font_vram.vx = 960;
    sp->message_font_vram.vy = 256;
    sp->message_font_clut.vx = 560;
    sp->message_font_clut.vy = 495;
    sp->item_font_vram.vx = 896;
    sp->item_font_vram.vy = 256;
    sp->item_font_clut.vx = 560;
    sp->item_font_clut.vy = 496;
    sp->picture_vram.vx = 768;
    sp->picture_vram.vy = 256;
    pos.vx = 640;
    pos.vy = 124;
    {
        u_long *message = LOAD_BUFFER;

        cd_read_member(VS_ARCHIVE_STAT, STAT_ITEM_NAMES_HIGH_RES, message);
        copy_words(&vs_menu_messages[1], &message[1], WORD_COUNT(VsMessages));
        message = (u_long *)((message[0] + sizeof(*message)) + (u8 *)message);
        tim_load_images_at(message + 1, &sp->item_font_vram, &sp->item_font_clut);
        DrawSync(0);
        message = LOAD_BUFFER;
        cd_read_member(VS_ARCHIVE_STAT, 8, message);
        copy_words(&vs_menu_messages[0], &message[1], WORD_COUNT(VsMessages));
        message = (u_long *)((message[0] + sizeof(*message)) + (u8 *)message);
        tim_load_images_at(message + 1, &sp->message_font_vram, &sp->message_font_clut);
        DrawSync(0);
    }
    buf = LOAD_BUFFER;
    cd_read_member(VS_ARCHIVE_STAT, STAT_BACKGROUND, buf);
    tim_load_images_at(buf, &sp->picture_vram, NULL);
    DrawSync(0);
    cd_read_member(VS_ARCHIVE_STAT, STAT_SCREEN_IMAGES, buf);
    tim_load_images_at(buf, &tex, &clut);
    DrawSync(0);
    if (requested_items[0] != -1) {
        cd_read_member(VS_ARCHIVE_ICON, vis_table_c.types[requested_items[0]].icon, buf);
        tim_load_images_at(buf, &pos, NULL);
        DrawSync(0);
    }

    pos.vy += 28;
    if (requested_item_2p != -1) {
        cd_read_member(VS_ARCHIVE_ICON, vis_table_c.types[requested_item_2p].icon, buf);
        tim_load_images_at(buf, &pos, NULL);
        DrawSync(1);
    }

    sp->main_row = 0;
    sp->mode = 0;
    pad_clear_input();
    sp->font_mode = MENU_FONT_HIGH_RES;
    for (;;) {
        KF_PORT_HOOK(vs_setup_frame);
        if (sp->mode == 0) {
            if (PRESSED & PAD_BUTTON_CROSS) {
                switch (sp->main_row) {
                case 0:
                    if (requested_items[0] != -1) {
                        if (requested_item_2p != -1) {
                            goto start;
                        }

                        sp->mode = 4;
                    } else {
                        if (requested_item_2p == -1) {
                            goto start;
                        }

                        sp->mode = 3;
                    }

                    goto buzz;
start:
                    play_confirm_sound();
                    sp->mode = 1;
                    break;
                case 1:
                    if (!(vs_pad_state.pads[0].pressed & PAD_BUTTON_CROSS)) {
                        goto buzz;
                    }

                    play_confirm_sound();
                    vs_pad_state.pads[0].pressed = 0;
                    CARD_PAGE(0);
                    break;
                case 2:
                    if (vs_pad_state.pads[1].pressed & PAD_BUTTON_CROSS) {
                        play_confirm_sound();
                        vs_pad_state.pads[1].pressed = 0;
                        CARD_PAGE(1);
                        break;
                    }

                    goto buzz;
                case 3:
                    if (!(vs_pad_state.pads[0].pressed & PAD_BUTTON_CROSS) || !save_loaded_1p) {
                        goto buzz;
                    }

                    play_confirm_sound();
                    vs_pad_state.pads[0].pressed = 0;
                    TEAM_PAGE(0);
                    break;
                case 4:
                    if ((vs_pad_state.pads[1].pressed & PAD_BUTTON_CROSS) && save_loaded_2p) {
                        play_confirm_sound();
                        vs_pad_state.pads[1].pressed = 0;
                        TEAM_PAGE(1);
                        break;
                    }

                    goto buzz;
                case 5:
                    if (!(vs_pad_state.pads[0].pressed & PAD_BUTTON_CROSS) || !save_loaded_1p ||
                            !save_loaded_2p) {
                        goto buzz;
                    }

                    play_confirm_sound();
                    vs_pad_state.pads[0].pressed = 0;
                    SAVE_PAGE(0);
                    break;
                case 6:
                    if (!(vs_pad_state.pads[1].pressed & PAD_BUTTON_CROSS) || !save_loaded_1p ||
                            !save_loaded_2p) {
                        goto buzz;
                    }

                    play_confirm_sound();
                    vs_pad_state.pads[1].pressed = 0;
                    SAVE_PAGE(1);
                    break;
buzz:
                    play_refuse_sound();
                    break;
                }

                vs_pad_state.pads[0].pressed = 0;
                vs_pad_state.pads[1].pressed = 0;
            }

            if (REPEAT & PAD_BUTTON_UP) {
                play_cursor_sound();
                vs_pad_state.pads[0].pressed_repeat = 0;
                vs_pad_state.pads[1].pressed_repeat = 0;
                sp->main_row = (sp->main_row + 6) % 7;
            }

            if (REPEAT & PAD_BUTTON_DOWN) {
                play_cursor_sound();
                vs_pad_state.pads[0].pressed_repeat = 0;
                vs_pad_state.pads[1].pressed_repeat = 0;
                sp->main_row = (sp->main_row + 1) % 7;
            }

            if (PRESSED & PAD_BUTTON_CIRCLE) {
                play_cursor_sound();
                sp->mode = 6;
            }

            if (PRESSED & PAD_BUTTON_START) {
                sp->main_row = 0;
                if (requested_items[0] != -1) {
                    if (requested_item_2p != -1) {
                        goto ready;
                    }

                    sp->mode = 4;
                } else {
                    if (requested_item_2p == -1) {
                        goto ready;
                    }

                    sp->mode = 3;
                }

                play_refuse_sound();
                goto ready_done;
ready:
                play_confirm_sound();
                sp->mode = 1;
ready_done:
                PAD(0).pressed = 0;
                PAD(1).pressed = 0;
                goto next;
            }
        } else if (sp->mode == 1) {
            if (PRESSED & PAD_BUTTON_CROSS) {
                if (round_count == 1) {
                    if (lineups[0].slot[0] == -1 || lineups[1].slot[0] == -1) {
                        sp->mode = 2;
                    }
                } else if (lineups[0].slot[2] == -1 || lineups[1].slot[2] == -1) {
                    sp->mode = 2;
                }

                if (sp->mode == 1) {
                    if (requested_items[0] != -1 && requested_item_2p != -1) {
                        menu_vs_setup_draw(11);
                        menu_vs_setup_draw(11);
                        if (card_check_saves_changed()) {
                            sp->mode = 10;
                            play_refuse_sound();
                        }
                    }

                    if (sp->mode == 1) {
                        clear_vram();
                        DrawSync(0);
                        gfx_setup_320x240();
                        lineup_screen_show();

                        return 1;
                    }
                }
            }

            if (PRESSED & PAD_BUTTON_CIRCLE) {
                sp->mode = 0;
            }

            b = PRESSED;
            if (b & PAD_BUTTON_RIGHT) {
                round_count = 3;
            }

            if (b & PAD_BUTTON_LEFT) {
                round_count = 1;
            }
        } else if (sp->mode == 5 || sp->mode == 6) {
            if (PRESSED & PAD_BUTTON_CROSS) {
                if (sp->mode == 5) {
                    vs_pad_state.pads[0].pressed = 0;
                    vs_pad_state.pads[1].pressed = 0;

                    return 0;
                }

                sp->mode = 0;
            }

            if (PRESSED & PAD_BUTTON_CIRCLE) {
                sp->mode = 0;
            }

            if (PRESSED & PAD_BUTTON_RIGHT) {
                sp->mode = 6;
            }

            if (PRESSED & PAD_BUTTON_LEFT) {
                sp->mode = 5;
            }
        } else if (PRESSED & (PAD_BUTTON_CIRCLE | PAD_BUTTON_CROSS)) {
            sp->mode = 0;
        }

next:
        vs_pad_state.pads[0].pressed = 0;
        vs_pad_state.pads[1].pressed = 0;
        vs_pad_state.pads[0].pressed_repeat = 0;
        vs_pad_state.pads[1].pressed_repeat = 0;
        menu_vs_setup_draw(sp->mode);
        sp->blink_phase = (sp->blink_phase + 1) % 32;
    }
}

/*
 * The team screen's picture load: the title strips,
 * each team slot's picture and both players' fighter pictures go to VRAM
 * through the CD state's load buffer.
 */

ADDRESS(0x8001789c, 0x328)
void lineup_screen_show(void) {
    RECT base = { 0, 0, 640, 240 };
    DVECTOR pos;
    RECT r;
    RECT r2;
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    s32 *id;
    int n;
    int x;
    int slot;
    int i;
    u_long *buf;

    sp->state.creature_select.pos[0].vx = 640;
    sp->state.creature_select.pos[0].vy = 144;
    sp->state.creature_select.pos[1].vx = 640;
    sp->state.creature_select.pos[1].vy = 192;
    sp->state.creature_select.pos[2].vx = 736;
    sp->state.creature_select.pos[2].vy = 144;
    sp->state.creature_select.pos[3].vx = 736;
    sp->state.creature_select.pos[3].vy = 192;
    sp->state.creature_select.pos[4].vx = 832;
    sp->state.creature_select.pos[4].vy = 144;
    sp->state.creature_select.pos[5].vx = 832;
    sp->state.creature_select.pos[5].vy = 192;
    sp->state.creature_select.pos[6].vx = 928;
    sp->state.creature_select.pos[6].vy = 144;
    sp->state.creature_select.pos[7].vx = 928;
    sp->state.creature_select.pos[7].vy = 172;
    sp->state.creature_select.pos[8].vx = 928;
    sp->state.creature_select.pos[8].vy = 200;
    sp->state.creature_select.pos[15].vx = 640;
    sp->state.creature_select.pos[15].vy = 0;
    vs_cd_state.load_cursor = vs_cd_state.load_buffer;
    buf = vs_cd_state.load_cursor;
    for (n = 0, x = 320; n < 5; n++, x += 64) {
        cd_read_member(VS_ARCHIVE_VS_ETC, n + 31, buf);
        pos.vx = base.x + x;
        pos.vy = base.y;
        tim_load_images_at(buf, &pos, NULL);
        DrawSync(0);
    }

    id = lineups[0].slot;
    for (i = 0; i < 6; i++) {
        slot = *id++;
        if (slot == -1) {
            r2.x = sp->state.creature_select.pos[i].vx;
            r2.y = sp->state.creature_select.pos[i].vy;
            r2.w = 96;
            r2.h = 48;
            ClearImage(&r2, 0, 0, 0);
        } else {
            int size = cd_read_member(VS_ARCHIVE_CRT, slot, vs_cd_state.load_cursor) * 2048;

            tim_load_images_at(vs_cd_state.load_cursor, &sp->state.creature_select.pos[i], NULL);
            vs_cd_state.load_cursor = (u_long *)((u8 *)vs_cd_state.load_cursor + size);
        }
    }

    for (i = 0; i < 2; i++) {
        if (requested_items[i] == -1) {
            r.x = sp->state.creature_select.pos[6 + i].vx;
            r.y = sp->state.creature_select.pos[6 + i].vy;
            r.w = 56;
            r.h = 28;
            ClearImage(&r, 0, 0, 0);
        } else {
            int size = cd_read_member(VS_ARCHIVE_ICON, vis_table_c.types[requested_items[i]].icon,
                               vs_cd_state.load_cursor) *
                       2048;

            tim_load_images_at(
                    vs_cd_state.load_cursor, &sp->state.creature_select.pos[6 + i], NULL);
            vs_cd_state.load_cursor = (u_long *)((u8 *)vs_cd_state.load_cursor + size);
        }
    }

    r.x = sp->state.creature_select.pos[8].vx;
    r.y = sp->state.creature_select.pos[8].vy;
    r.w = 56;
    r.h = 28;
    ClearImage(&r, 10, 10, 10);
    DrawSync(0);
    lineup_screen_draw();
    lineup_screen_draw();
}

/*
 * Clears a VRAM block.
 */
/* Clears the 96 x 144 VRAM block at (832, 0) to black in three strips. */
ADDRESS(0x80017bc4, 0xc0)
void menu_creature_select_clear_parked(void) {
    RECT r;

    setRECT(&r, 832, 0, 96, 48);
    ClearImage(&r, 0, 0, 0);
    DrawSync(0);
    setRECT(&r, 832, 48, 96, 48);
    ClearImage(&r, 0, 0, 0);
    DrawSync(0);
    setRECT(&r, 832, 96, 96, 48);
    ClearImage(&r, 0, 0, 0);
    DrawSync(0);
}

/*
 * The team screen's three slot pictures: each slot's
 * 96x48 picture lives at its scratchpad VRAM position and is parked in
 * the column at x 832 while the team is edited.
 */
/* Parks the three slot pictures at x 832 and takes a copy of `player`'s
 * team into the edit record. */
ADDRESS(0x80017c84, 0x120)
void menu_creature_select_pick_up_slot(VsMenuScratch *sp, int player, VsLineupEdit *edit) {
    RECT r;

    r.x = sp->state.creature_select.pos[12].vx;
    r.y = sp->state.creature_select.pos[12].vy;
    r.w = 96;
    r.h = 48;
    MoveImage2(&r, 832, 0);
    DrawSync(0);
    r.x = sp->state.creature_select.pos[13].vx;
    r.y = sp->state.creature_select.pos[13].vy;
    r.w = 96;
    r.h = 48;
    MoveImage2(&r, 832, 48);
    DrawSync(0);
    r.x = sp->state.creature_select.pos[14].vx;
    r.y = sp->state.creature_select.pos[14].vy;
    r.w = 96;
    r.h = 48;
    MoveImage2(&r, 832, 96);
    DrawSync(0);
    edit->lineup.slot[0] = lineups[player].slot[0];
    edit->lineup.slot[1] = lineups[player].slot[1];
    edit->lineup.slot[2] = lineups[player].slot[2];
}

/* Stores the edit record as `player`'s team with the picked slot and the
 * cursor's slot swapped, and puts the pictures back swapped too. */
ADDRESS(0x80017da4, 0x244)
void menu_creature_select_swap_slots(VsMenuScratch *sp, int player, VsLineupEdit *edit) {
    RECT r;
    int picked = edit->held_slot;
    int cursor = ~sp->cursor;
    int dest_x, dest_y;

    lineups[player].slot[0] = edit->lineup.slot[0];
    lineups[player].slot[1] = edit->lineup.slot[1];
    lineups[player].slot[2] = edit->lineup.slot[2];
    lineups[player].slot[picked] = edit->lineup.slot[cursor];
    lineups[player].slot[cursor] = edit->lineup.slot[picked];
    r.x = 832;
    r.y = 0;
    r.w = 96;
    r.h = 48;
    MoveImage2(&r, sp->state.creature_select.pos[12].vx, sp->state.creature_select.pos[12].vy);
    DrawSync(0);
    r.x = 832;
    r.y = 48;
    r.w = 96;
    r.h = 48;
    MoveImage2(&r, sp->state.creature_select.pos[13].vx, sp->state.creature_select.pos[13].vy);
    DrawSync(0);
    r.x = 832;
    r.y = 96;
    r.w = 96;
    r.h = 48;
    MoveImage2(&r, sp->state.creature_select.pos[14].vx, sp->state.creature_select.pos[14].vy);
    DrawSync(0);
    r.x = sp->state.creature_select.pos[-sp->cursor + 11].vx;
    r.y = sp->state.creature_select.pos[-sp->cursor + 11].vy;
    dest_x = sp->state.creature_select.pos[edit->held_slot + 12].vx;
    dest_y = sp->state.creature_select.pos[edit->held_slot + 12].vy;
    r.w = 96;
    r.h = 48;
    MoveImage2(&r, dest_x, dest_y);
    DrawSync(0);
    switch (edit->held_slot) {
    case 0:
        r.x = 832;
        r.y = 0;
        break;
    case 1:
        r.x = 832;
        r.y = 48;
        break;
    case 2:
        r.x = 832;
        r.y = 96;
        break;
    }

    r.w = 96;
    r.h = 48;
    MoveImage2(&r, sp->state.creature_select.pos[-sp->cursor + 11].vx,
            sp->state.creature_select.pos[-sp->cursor + 11].vy);
    DrawSync(0);
}

/* Stores the edit record as `player`'s team without the picked slot: the
 * later slots and their pictures move up and the last picture is
 * cleared. */
ADDRESS(0x80017fe8, 0x258)
void menu_creature_select_remove_slot(VsMenuScratch *sp, int player, VsLineupEdit *edit) {
    RECT r;

    lineups[player].slot[0] = edit->lineup.slot[0];
    lineups[player].slot[1] = edit->lineup.slot[1];
    lineups[player].slot[2] = edit->lineup.slot[2];
    lineups[player].slot[edit->held_slot] = -1;
    if (lineups[player].slot[0] == -1) {
        r.x = 832;
        r.y = 48;
        r.w = 96;
        r.h = 48;
        MoveImage2(&r, sp->state.creature_select.pos[12].vx, sp->state.creature_select.pos[12].vy);
        DrawSync(0);
        r.x = 832;
        r.y = 96;
        r.w = 96;
        r.h = 48;
        MoveImage2(&r, sp->state.creature_select.pos[13].vx, sp->state.creature_select.pos[13].vy);
        DrawSync(0);
        lineups[player].slot[0] = lineups[player].slot[1];
        lineups[player].slot[1] = lineups[player].slot[2];
    } else if (lineups[player].slot[1] == -1) {
        r.x = 832;
        r.y = 0;
        r.w = 96;
        r.h = 48;
        MoveImage2(&r, sp->state.creature_select.pos[12].vx, sp->state.creature_select.pos[12].vy);
        DrawSync(0);
        r.x = 832;
        r.y = 96;
        r.w = 96;
        r.h = 48;
        MoveImage2(&r, sp->state.creature_select.pos[13].vx, sp->state.creature_select.pos[13].vy);
        DrawSync(0);
        lineups[player].slot[0] = lineups[player].slot[0];
        lineups[player].slot[1] = lineups[player].slot[2];
    } else if (lineups[player].slot[2] == -1) {
        r.x = 832;
        r.y = 0;
        r.w = 96;
        r.h = 48;
        MoveImage2(&r, sp->state.creature_select.pos[12].vx, sp->state.creature_select.pos[12].vy);
        DrawSync(0);
        r.x = 832;
        r.y = 48;
        r.w = 96;
        r.h = 48;
        MoveImage2(&r, sp->state.creature_select.pos[13].vx, sp->state.creature_select.pos[13].vy);
        DrawSync(0);
        lineups[player].slot[0] = lineups[player].slot[0];
        lineups[player].slot[1] = lineups[player].slot[1];
    }

    r.x = sp->state.creature_select.pos[14].vx;
    r.y = sp->state.creature_select.pos[14].vy;
    r.w = 96;
    r.h = 48;
    ClearImage2(&r, 0, 0, 0);
    DrawSync(0);
    lineups[player].slot[2] = -1;
}

/*
 * A single TIM upload, as one pass of tim_load_images_at.
 */
/* Uploads one TIM image (and its CLUT) to the given positions. */
ADDRESS(0x80018240, 0xac)
void tim_load_image_at(u_long *tim, DVECTOR *pos, DVECTOR *clut_pos) {
    u_long flags;
    u_long *cursor;
    u_long *clut;
    u_long *clut_data;
    u_long *image;
    u_long *image_data;

    cursor = tim;
    if (cursor[0] != 0x10) {
        return;
    }

    cursor += 2;
    flags = tim[1];
    if (flags & 8) {
        clut_data = tim + 5;
        clut = cursor;
        cursor = (u_long *)((u_char *)cursor + tim[2]);
    }

    image = cursor;
    image_data = image + 3;
    cursor = (u_long *)((u_char *)cursor + image[0]);
    if (flags & 8) {
        ((RECT *)(clut + 1))->x = clut_pos->vx;
        ((RECT *)(clut + 1))->y = clut_pos->vy;
        LoadImage((RECT *)(clut + 1), clut_data);
    }

    ((RECT *)(image + 1))->x = pos->vx;
    ((RECT *)(image + 1))->y = pos->vy;
    LoadImage((RECT *)(image + 1), image_data);
}

/*
 * The team screen's input loop: moves the cursor over
 * the team slots and the item grid, picks items into the team, swaps
 * slots, scrolls the grid (reloading the pictures that scroll in) and
 * opens the detail page, until the cancel button leaves.
 */

/* The detail page toggle: the attribute figures when nonzero (bss, unowned). */

#define HELD (vs_pad_state.pads[0].held | vs_pad_state.pads[1].held)

/* The team being edited: the three ids of `player`. */
#define TEAM (lineups[player].slot)

ADDRESS(0x800182ec, 0x998)
void menu_creature_select_loop(VsMenuScratch *sp, int player) {
    VsLineupEdit edit;
    int shown = -1;
    u_long *buf;
    int top;
    int col;
    int row;
    int pick;
    int idx;
    int slot;
    int id;
    int n;
    int size;
    int i;
    int j;
    int k;

    edit.holding = 0;
    for (;;) {
        if (player) {
            vs_pad_state.pads[0].pressed = 0;
            vs_pad_state.pads[0].pressed_repeat = 0;
            vs_pad_state.pads[0].held = 0;
        } else {
            vs_pad_state.pads[1].pressed = 0;
            vs_pad_state.pads[1].pressed_repeat = 0;
            vs_pad_state.pads[1].held = 0;
        }

        top = sp->scroll;
        KF_PORT_HOOK(vs_creature_frame, player, edit.holding);
        if (sp->mode == 1) {
            int cursor = sp->cursor;

            if (cursor < 0) {
                col = -1;
                row = ~cursor;
            } else {
                col = (s16)(cursor - (cursor >> 2) * 4);
                row = cursor >> 2;
            }

            if (PRESSED & PAD_BUTTON_CIRCLE) {
                if (!edit.holding) {
                    play_cancel_sound();

                    return;
                }

                play_cancel_sound();
                menu_creature_select_remove_slot(sp, player, &edit);
                edit.holding = 0;
                sp->holding = 0;
                menu_creature_select_clear_parked();
            }

            if (!edit.holding) {
                if (REPEAT & PAD_BUTTON_RIGHT) {
                    play_cursor_sound();
                    if (col < 0 && !edit.holding) {
                        sp->cursor = row << 2;
                    } else if (col < 3) {
                        sp->cursor++;
                    }
                }

                if (!edit.holding && (REPEAT & PAD_BUTTON_LEFT)) {
                    play_cursor_sound();
                    if (col > 0) {
                        sp->cursor--;
                    } else if (col == 0) {
                        sp->cursor = ~row;
                    }
                }
            }

            if (REPEAT & PAD_BUTTON_UP) {
                play_cursor_sound();
                if (edit.holding) {
                    if (row > 0) {
                        sp->cursor++;
                        menu_creature_select_swap_slots(sp, player, &edit);
                    }
                } else if (HELD & PAD_BUTTON_SQUARE) {
                    sp->scroll -= 3;
                    if (sp->scroll < 0) {
                        sp->scroll = 0;
                    }
                } else if (sp->cursor < 0) {
                    if (row > 0) {
                        sp->cursor++;
                    }
                } else if (row > 0) {
                    sp->cursor -= 4;
                } else if (sp->scroll > 0) {
                    sp->scroll--;
                }
            } else if (REPEAT & PAD_BUTTON_DOWN) {
                play_cursor_sound();
                if (edit.holding) {
                    if (row < 2 && TEAM[row + 1] != -1) {
                        sp->cursor--;
                        menu_creature_select_swap_slots(sp, player, &edit);
                    }
                } else if (HELD & PAD_BUTTON_SQUARE) {
                    if (sp->state.creature_select.rows > 2) {
                        sp->scroll += 3;
                        if (sp->scroll > sp->state.creature_select.rows - 2) {
                            sp->scroll = sp->state.creature_select.rows - 2;
                        }
                    }
                } else if (sp->cursor < 0) {
                    if (row < 2) {
                        sp->cursor--;
                    }
                } else if (sp->scroll + row < sp->state.creature_select.rows) {
                    if (row < 2) {
                        sp->cursor += 4;
                    } else if (sp->scroll <= sp->state.creature_select.rows - 3) {
                        sp->scroll++;
                    }
                }
            } else if (REPEAT & PAD_BUTTON_R1) {
                play_cursor_sound();
                sp->scroll -= 3;
                if (sp->scroll < 0) {
                    sp->scroll = 0;
                }
            } else if (REPEAT & PAD_BUTTON_R2) {
                play_cursor_sound();
                if (sp->state.creature_select.rows > 2) {
                    sp->scroll += 3;
                    if (sp->scroll > sp->state.creature_select.rows - 2) {
                        sp->scroll = sp->state.creature_select.rows - 2;
                    }
                }
            } else if (PRESSED & PAD_BUTTON_CROSS) {
                if (edit.holding) {
                    play_confirm_sound();
                    edit.holding = 0;
                    sp->holding = 0;
                    menu_creature_select_clear_parked();
                } else {
                    pick = sp->scroll * 4 + sp->cursor;
                    edit.holding = 1;
                    sp->holding = 1;
                    if (sp->cursor < 0) {
                        edit.held_slot = ~sp->cursor;
                        if (TEAM[edit.held_slot] != -1) {
                            play_confirm_sound();
                            menu_creature_select_pick_up_slot(sp, player, &edit);
                            goto scrolled;
                        }
                    } else if (TEAM[2] == -1) {
                        if (sp->state.creature_select.kinds[pick] == 0xff) {
                            play_refuse_sound();
                            edit.holding = 0;
                            sp->holding = 0;
                            goto scrolled;
                        }

                        for (i = 0; i < ARRAY_COUNT(TEAM); i++) {
                            if (TEAM[i] == sp->state.creature_select.kinds[pick]) {
                                break;
                            }
                        }

                        if (i == ARRAY_COUNT(TEAM)) {
                            for (i = 0; i < ARRAY_COUNT(TEAM); i++) {
                                if (TEAM[i] == -1) {
                                    RECT r;

                                    TEAM[i] = sp->state.creature_select.kinds[pick];
                                    r.x = sp->state.creature_select.pos[pick % 12].vx;
                                    r.y = sp->state.creature_select.pos[pick % 12].vy;
                                    r.w = 96;
                                    r.h = 48;
                                    MoveImage2(&r, sp->state.creature_select.pos[12 + i].vx,
                                            sp->state.creature_select.pos[12 + i].vy);
                                    DrawSync(0);
                                    break;
                                }
                            }

                            if (i != 3) {
                                play_confirm_sound();
                                sp->cursor = ~i;
                                edit.held_slot = i;
                                menu_creature_select_pick_up_slot(sp, player, &edit);
                                goto scrolled;
                            }
                        }
                    }

                    play_refuse_sound();
                    edit.holding = 0;
                    sp->holding = 0;
                }
            } else if ((PRESSED & PAD_BUTTON_TRIANGLE) && !edit.holding) {
                menu_second_page_shown = 0;
                play_confirm_sound();
                if (sp->cursor < 0) {
                    id = TEAM[-sp->cursor - 1];
                    if (id != -1) {
                        /* Retail only updates idx when a kind matches. */
                        for (k = 0; k < sp->state.creature_select.count; k++) {
                            if (id == sp->state.creature_select.kinds[k]) {
                                idx = k;
                                break;
                            }
                        }
                    } else {
                        idx = -1;
                    }
                } else {
                    idx = sp->scroll * 4 + sp->cursor;
                    id = sp->state.creature_select.kinds[idx];
                    for (k = 0; k < ARRAY_COUNT(TEAM); k++) {
                        if (id == TEAM[k]) {
                            idx = -1;
                            break;
                        }
                    }
                }

                if (idx < sp->state.creature_select.count && idx != -1) {
                    if (idx != shown) {
                        buf = vs_cd_state.load_buffer;
                        cd_read_member(
                                VS_ARCHIVE_CRT, sp->state.creature_select.kinds[idx] + 200, buf);
                        shown = idx;
                        tim_load_images_at(&buf[1], &sp->state.creature_select.pos[15], NULL);
                        {
                            DVECTOR tex = { 960, 446 };
                            DVECTOR clut = { 560, 497 };

                            buf = (u_long *)((buf[0] + sizeof(*buf)) + (u8 *)buf);
                            tim_load_image_at(buf + 1, &tex, &clut);
                        }
                    }

                    sp->mode = 2;
                }
            }

scrolled:
            if (sp->scroll != top) {
                if (top < sp->scroll) {
                    n = (sp->scroll - top) * 4;
                    slot = (top + 3) * 4;
                } else {
                    n = (top - sp->scroll) * 4;
                    slot = sp->scroll * 4;
                }

                vs_cd_state.load_cursor = vs_cd_state.load_buffer;
                for (j = 0; j < n; j++, slot++) {
                    if (slot < sp->state.creature_select.count) {
                        size = cd_read_member(VS_ARCHIVE_CRT, sp->state.creature_select.kinds[slot],
                                       vs_cd_state.load_cursor) *
                               2048;
                        tim_load_images_at(vs_cd_state.load_cursor,
                                &sp->state.creature_select.pos[slot % 12], NULL);
                        vs_cd_state.load_cursor = (u_long *)((u8 *)vs_cd_state.load_cursor + size);
                    }
                }

                DrawSync(0);
            }
        } else if (PRESSED & PAD_BUTTON_CIRCLE) {
            play_cancel_sound();
            sp->mode = 1;
        } else if (PRESSED & PAD_BUTTON_R1) {
            menu_second_page_shown = 1;
        } else if (PRESSED & PAD_BUTTON_L1) {
            menu_second_page_shown = 0;
        }

        vs_pad_state.pads[0].pressed = 0;
        vs_pad_state.pads[1].pressed = 0;
        vs_pad_state.pads[0].pressed_repeat = 0;
        vs_pad_state.pads[1].pressed_repeat = 0;
        menu_creature_select_draw(player);
        sp->blink_phase = (sp->blink_phase + 1) % 32;
    }
}

/*
 * The team screen: lays out the picture positions,
 * lists the fighters `player` owns, loads the message tables, fonts and
 * pictures, runs the screen (menu_creature_select_loop) and then reloads the menu
 * tables and both players' fighter pictures.
 */

ADDRESS(0x80018c84, 0x764)
void menu_creature_select_run(int player) {
    DVECTOR tex = { 896, 448 };
    DVECTOR clut = { 544, 502 };
    u8 unused[64];
    DVECTOR pos;
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    u_long *buf;
    u_long *tim;
    u32 *owned;
    int size;
    int n;
    int i;
    u32 mask;
    u32 word;

    sp->holding = 0;
    sp->state.creature_select.pos[0].vx = 640;
    sp->state.creature_select.pos[0].vy = 144;
    sp->state.creature_select.pos[1].vx = 640;
    sp->state.creature_select.pos[1].vy = 192;
    sp->state.creature_select.pos[2].vx = 736;
    sp->state.creature_select.pos[2].vy = 144;
    sp->state.creature_select.pos[3].vx = 736;
    sp->state.creature_select.pos[3].vy = 192;
    sp->state.creature_select.pos[4].vx = 832;
    sp->state.creature_select.pos[4].vy = 144;
    sp->state.creature_select.pos[5].vx = 928;
    sp->state.creature_select.pos[5].vy = 0;
    sp->state.creature_select.pos[6].vx = 928;
    sp->state.creature_select.pos[6].vy = 48;
    sp->state.creature_select.pos[7].vx = 928;
    sp->state.creature_select.pos[7].vy = 96;
    sp->state.creature_select.pos[8].vx = 928;
    sp->state.creature_select.pos[8].vy = 144;
    sp->state.creature_select.pos[9].vx = 928;
    sp->state.creature_select.pos[9].vy = 192;
    sp->state.creature_select.pos[10].vx = 640;
    sp->state.creature_select.pos[10].vy = 256;
    sp->state.creature_select.pos[11].vx = 640;
    sp->state.creature_select.pos[11].vy = 304;
    sp->state.creature_select.pos[12].vx = 640;
    sp->state.creature_select.pos[12].vy = 352;
    sp->state.creature_select.pos[13].vx = 640;
    sp->state.creature_select.pos[13].vy = 400;
    sp->state.creature_select.pos[14].vx = 640;
    sp->state.creature_select.pos[14].vy = 448;
    sp->state.creature_select.pos[15].vx = 640;
    sp->state.creature_select.pos[15].vy = 0;
    sp->state.creature_select.kinds = (u8 *)mem_alloc_main_ram(151);
    sp->state.creature_select.count = 0;
    for (i = 0; i < 151; i++) {
        sp->state.creature_select.kinds[i] = 0xff;
    }

    owned = saves[player].versus.creature_killed_bits;
    for (i = 0; i < 151; i++) {
        mask = 1;
        word = owned[i / 32];
        mask <<= i % 32;
        if ((word & mask) && i != 3 && i != 5 && i != 6 && i != 7 && i != 9 && i != 10 && i != 11 &&
                i != 19 && i != 25 && i != 26 && i != 33 && i != 38 && i != 42 && i != 54 &&
                i != 55 && i != 67 && i != 70 && i != 73 && i != 83 && i != 84 && i != 85 &&
                i != 86 && i != 89 && i != 90 && i != 91 && i != 92 && i != 106 && i != 108 &&
                i != 109 && i != 116 && i != 118 && i != 131 && i != 132 && i != 133 && i != 135 &&
                i != 140 && i != 142 && i != 150) {
            sp->state.creature_select.kinds[sp->state.creature_select.count++] = i;
        }
    }

    sp->state.creature_select.rows = sp->state.creature_select.count / 4;
    sp->state.creature_select.last = sp->state.creature_select.count % 4;
    if (sp->state.creature_select.last == 0) {
        sp->state.creature_select.last = 4;
        sp->state.creature_select.rows--;
    }

    sp->state.creature_select.entries = (CreatureBookEntry *)mem_alloc_main_ram(8192);
    cd_read_member(VS_ARCHIVE_CRT, 400, (u_long *)sp->state.creature_select.entries);
    buf = vs_cd_state.load_buffer;
    cd_read_member(VS_ARCHIVE_STAT, STAT_CREATURE_NAMES, buf);
    copy_words(&vs_menu_messages[1], &buf[1], WORD_COUNT(VsMessages));
    buf = (u_long *)((buf[0] + sizeof(*buf)) + (u8 *)buf);
    tim_load_images_at(buf + 1, &sp->item_font_vram, &sp->item_font_clut);
    DrawSync(0);
    buf = vs_cd_state.load_buffer;
    cd_read_member(VS_ARCHIVE_STAT, STAT_SCREEN_MESSAGES, buf);
    copy_words(&vs_menu_messages[0], &buf[1], WORD_COUNT(VsMessages));
    buf = (u_long *)((buf[0] + sizeof(*buf)) + (u8 *)buf);
    tim_load_images_at(buf + 1, &sp->message_font_vram, &sp->message_font_clut);
    DrawSync(0);
    cd_read_member(VS_ARCHIVE_STAT, STAT_SCREEN_IMAGES, vs_cd_state.load_buffer);
    tim_load_images_at(vs_cd_state.load_buffer, &tex, &clut);
    DrawSync(0);
    vs_cd_state.load_cursor = vs_cd_state.load_buffer;
    n = 12;
    if (sp->state.creature_select.count < 13) {
        n = sp->state.creature_select.count;
    }

    for (i = 0; i < n; i++) {
        size = cd_read_member(VS_ARCHIVE_CRT, sp->state.creature_select.kinds[i],
                       vs_cd_state.load_cursor) *
               2048;
        tim_load_images_at(vs_cd_state.load_cursor, &sp->state.creature_select.pos[i], NULL);
        vs_cd_state.load_cursor = (u_long *)((u8 *)vs_cd_state.load_cursor + size);
    }

    if (DrawSync(1) > 8) {
        DrawSync(0);
    }

    vs_cd_state.load_cursor = vs_cd_state.load_buffer;
    for (i = 0; i < ARRAY_COUNT(lineups[player].slot); i++) {
        if (lineups[player].slot[i] != -1) {
            size = cd_read_member(
                           VS_ARCHIVE_CRT, lineups[player].slot[i], vs_cd_state.load_cursor) *
                   2048;
            tim_load_images_at(
                    vs_cd_state.load_cursor, &sp->state.creature_select.pos[12 + i], NULL);
            vs_cd_state.load_cursor = (u_long *)((u8 *)vs_cd_state.load_cursor + size);
        }
    }

    clear_vram();
    DrawSync(0);
    sp->mode = 1;
    sp->cursor = 0;
    sp->scroll = 0;
    menu_creature_select_loop(sp, player);
    free(sp->state.creature_select.kinds);
    free(sp->state.creature_select.entries);
    pos.vx = 640;
    pos.vy = 124;
    vs_cd_state.load_cursor = buf = vs_cd_state.load_buffer;
    cd_read_member(VS_ARCHIVE_STAT, STAT_ITEM_NAMES_HIGH_RES, buf);
    copy_words(&vs_menu_messages[1], &buf[1], WORD_COUNT(VsMessages));
    tim = (u_long *)((u8 *)buf + vs_cd_state.load_buffer[0]);
    tim_load_images_at(tim + 2, &sp->item_font_vram, &sp->item_font_clut);
    DrawSync(0);
    cd_read_member(VS_ARCHIVE_STAT, 8, buf);
    copy_words(&vs_menu_messages[0], &buf[1], WORD_COUNT(VsMessages));
    tim = (u_long *)((u8 *)buf + vs_cd_state.load_buffer[0]);
    tim_load_images_at(tim + 2, &sp->message_font_vram, &sp->message_font_clut);
    DrawSync(0);
    cd_read_member(VS_ARCHIVE_STAT, STAT_SCREEN_IMAGES, buf);
    tim_load_images_at(buf, &tex, &clut);
    DrawSync(0);
    if (requested_items[0] != -1) {
        cd_read_member(VS_ARCHIVE_ICON, vis_table_c.types[requested_items[0]].icon, buf);
        tim_load_images_at(buf, &pos, NULL);
        DrawSync(0);
    }

    pos.vy += 28;
    if (requested_item_2p != -1) {
        cd_read_member(VS_ARCHIVE_ICON, vis_table_c.types[requested_item_2p].icon, buf);
        tim_load_images_at(buf, &pos, NULL);
        DrawSync(1);
    }

    sp->holding = 0;
}
