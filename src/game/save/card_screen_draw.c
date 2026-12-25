/*
 * The memory card screen: the page bodies (checking, port choice, format
 * prompt, file list, transfer, finished, message) and card_screen_draw,
 * which draws one per page bit inside its panel. menu_draw_background, used
 * by the other menu screens, sits among them. card_draw_file_list uses the
 * text clip window statics from ui/text.c.
 * Part of ST.EXE object st.render (config/units.toml lists its sources).
 */
#include <kf/lib/abi.h>
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <LIBGPU.H>
#include <game/area/area_ids.h>
#include <game/gfx/gfx.h>
#include <game/menu/menu.h>
#include <game/ui/text.h>
#include <game/save/card.h>
#include <kf/lib/countof.h>

ADDRESS(0x8002c050, 0x40)
void card_draw_checking(void) {
    MenuScratch *sp = MENU_SCRATCH;

    ui_draw_text(MESSAGE(MSG_CARD_CHECKING), 32, 74, &sp->style[0]);
}

ADDRESS(0x8002c090, 0x114)
void card_draw_port_choice(void) {
    MenuScratch *sp = MENU_SCRATCH;
    short i;

    sp->cursor_rect.x = 94;
    sp->cursor_rect.w = 138;
    sp->cursor_rect.h = 17;
    if (sp->port == 0) {
        sp->cursor_rect.y = 108;
    } else {
        sp->cursor_rect.y = 132;
    }

    ui_draw_rect_outline(&sp->cursor_rect, &sp->cursor_color, 257, 1);
    ui_add_draw_mode(1, 0, 0);
    for (i = 0; i < ARRAY_COUNT(file_row_clipped); i++) {
        file_row_clipped[i] = 0;
        DAT_800881f0[i] = 0;
    }

    ui_draw_text(MESSAGE(MSG_CARD_SLOT_1), 102, 110, &sp->style[0]);
    ui_draw_text(MESSAGE(MSG_CARD_SLOT_2), 102, 134, &sp->style[0]);
}

ADDRESS(0x8002c1a4, 0x114)
void card_draw_format_prompt(void) {
    MenuScratch *sp = MENU_SCRATCH;

    if (sp->state.half[1] == 0) {
        ui_draw_text(MESSAGE(MSG_CARD_UNFORMATTED), 32, 74, &sp->style[0]);
        if (sp->dialog_choice) {
            ui_draw_text(MESSAGE(MSG_CARD_YES), 121, 160, &sp->style[2]);
            ui_draw_text(MESSAGE(MSG_CARD_NO), 191, 160, &sp->style[0]);
        } else {
            ui_draw_text(MESSAGE(MSG_CARD_YES), 121, 160, &sp->style[0]);
            ui_draw_text(MESSAGE(MSG_CARD_NO), 191, 160, &sp->style[2]);
        }
    } else {
        ui_draw_text(MESSAGE(MSG_CARD_FORMATTING), 32, 74, &sp->style[0]);
        ui_draw_text(MESSAGE(MSG_CARD_DO_NOT_REMOVE), 40, 100, &sp->style[0]);
    }
}

/*
 * The record list page: a two-choice header while the first state half is
 * 1, scroll arrows, the cursor bar and three rows of record number, title,
 * kind name and figure. Each row's glyph overflow count goes to
 * file_row_clipped.
 */
ADDRESS(0x8002c2b8, 0x604)
void card_draw_file_list(void) {
    MenuScratch *sp = MENU_SCRATCH;
    int titles[48] = {
        -1,
        0,
        5,
        2,
        0,
        0,
        0,
        -1,
        4,
        4,
        3,
        1,
        1,
        4,
        6,
        1,
        -1,
        5,
        2,
        -1,
        2,
        3,
        -1,
        6,
        2,
        6,
        6,
        1,
        1,
        -1,
        -1,
        -1,
        3,
        1,
        -1,
        -1,
        -1,
        3,
        4,
        -1,
        -1,
        -1,
        -1,
        -1,
        -1,
        -1,
        -1,
        -1,
    };
    RECT unused;
    int id;
    int n, i;

    sp->border_color.r = sp->border_color.g = sp->border_color.b = 64;
    if (sp->state.half[1] == 1) {
        id = (sp->mode & 0xff) ? MSG_CARD_LOAD_PROMPT : MSG_CARD_SAVE_PROMPT;
        ui_draw_text(MESSAGE(id), 68, 128, &sp->style[0]);
        sp->style[0].b = sp->style[0].g = sp->style[0].r = 24;
        if (sp->dialog_choice) {
            ui_draw_text(MESSAGE(MSG_CARD_YES), 120, 150, &sp->style[2]);
            ui_draw_text(MESSAGE(MSG_CARD_NO), 190, 150, &sp->style[0]);
        } else {
            ui_draw_text(MESSAGE(MSG_CARD_YES), 120, 150, &sp->style[0]);
            ui_draw_text(MESSAGE(MSG_CARD_NO), 190, 150, &sp->style[2]);
        }

        sp->style[0].b = sp->style[0].g = sp->style[0].r = 72;
        sp->rect.x = 60;
        sp->rect.y = 120;
        sp->rect.w = 200;
        sp->rect.h = 50;
        sp->inner_rect.x = 61;
        sp->inner_rect.y = 121;
        sp->inner_rect.w = 198;
        sp->inner_rect.h = 48;
        sp->fill_color.r = sp->fill_color.g = sp->fill_color.b = 32;
        ui_fill_rect(&sp->inner_rect, &sp->fill_color, 1);
        ui_add_draw_mode(2, 0, 0);
        ui_fill_rect(&sp->rect, &sp->border_color, 0);
    }

    if (sp->row_count >= 4) {
        if (sp->first_row > 0) {
            sp->rect.x = 156;
            sp->rect.y = 68;
            sp->rect.w = 16;
            sp->rect.h = 8;
            ui_draw_arrow(&sp->rect, &sp->cursor_color, 3072);
            ui_add_draw_mode(1, 0, 0);
        }

        if (sp->first_row < sp->row_count - 3) {
            sp->rect.x = 156;
            sp->rect.y = 215;
            sp->rect.w = 16;
            sp->rect.h = 8;
            ui_draw_arrow(&sp->rect, &sp->cursor_color, 1024);
            ui_add_draw_mode(1, 0, 0);
        }
    }

    sp->cursor_rect.x = 32;
    sp->cursor_rect.w = 256;
    sp->cursor_rect.h = 40;
    sp->cursor_rect.y = sp->file_row * 48 + 74;
    ui_draw_rect_outline(&sp->cursor_rect, &sp->cursor_color, 257, 1);
    n = 3;
    ui_add_draw_mode(1, 0, 0);
    sp->cursor_rect.y = 74;
    if (sp->row_count < 3) {
        n = sp->row_count;
    }

    for (i = 0; i < n; i++) {
        if (sp->has_new_row == 1 && i + sp->first_row == sp->row_count - 1) {
            ui_draw_text(MESSAGE(MSG_CARD_NEW_DATA), 64, sp->cursor_rect.y + 6, &sp->style[0]);
        } else {
            ui_draw_number_fixed((u16)(sp->first_row + i + 1) | DIGITS(2), 38,
                    sp->cursor_rect.y + 6, &sp->style[0]);
            ui_draw_text(MESSAGE(MSG_CARD_SP), 218, sp->cursor_rect.y + 6, &sp->style[0]);
            text_scroll_mode = 1;
            text_clip_right = 280;
            text_clip_on = 0;
            text_clip_left = 0;
            if (titles[KF_CARD_INDEX(sp->card->files[i + sp->first_row].area, AREAS, AREAS - 1)] !=
                    -1) {
                ui_draw_text(
                        MESSAGE(MSG_WORLD_NAMES + titles[sp->card->files[i + sp->first_row].area]),
                        64, sp->cursor_rect.y + 6, &sp->style[0]);
            }

            if (titles[KF_CARD_INDEX(sp->card->files[i + sp->first_row].area, AREAS, AREAS - 1)] !=
                    -1) {
                ui_draw_text(MESSAGE(MSG_AREA_NAMES + sp->card->files[i + sp->first_row].area), 64,
                        sp->cursor_rect.y + 22, &sp->style[0]);
            } else {
                ui_draw_text(MESSAGE(MSG_AREA_NAMES +
                                     KF_CARD_INDEX(sp->card->files[i + sp->first_row].area, AREAS,
                                             MSG_CARD_CORRUPTED - MSG_AREA_NAMES)),
                        64, sp->cursor_rect.y + 6, &sp->style[0]);
            }

            ui_draw_number_fixed(sp->card->files[i + sp->first_row].sp_total | DIGITS(4), 248,
                    sp->cursor_rect.y + 6, &sp->style[0]);
        }

        KF_UNCHECKED_STORE(file_row_clipped, i + sp->first_row, ARRAY_COUNT(file_row_clipped)) =
                text_clip_dropped;
        ui_draw_rect_outline(&sp->cursor_rect, &sp->border_color, 257, 1);
        sp->cursor_rect.y += 48;
    }

    ui_add_draw_mode(1, 0, 0);
}

/*
 * The remaining menu page bodies, the page frame that dispatches
 * them by page bit, and three two-choice dialogs.
 */

ADDRESS(0x8002c8bc, 0x9c)
void card_draw_transfer(void) {
    MenuScratch *sp = MENU_SCRATCH;

    if (sp->mode & 0xff) {
        ui_draw_text(MESSAGE(MSG_CARD_LOADING), 32, 74, &sp->style[0]);
    } else {
        ui_draw_text(MESSAGE(MSG_CARD_SAVING), 32, 74, &sp->style[0]);
    }

    ui_draw_text(MESSAGE(MSG_CARD_DO_NOT_REMOVE), 40, 100, &sp->style[0]);
}

ADDRESS(0x8002c958, 0x40)
void card_draw_finished(void) {
    MenuScratch *sp = MENU_SCRATCH;

    ui_draw_text(MESSAGE(MSG_CARD_FINISHED), 32, 74, &sp->style[0]);
}

ADDRESS(0x8002c998, 0x50)
void card_draw_message(void) {
    MenuScratch *sp = MENU_SCRATCH;

    ui_draw_text(MESSAGE(sp->state.half[0]), 60, 114, &sp->style[0]);
}

ADDRESS(0x8002c9e8, 0x9c)
void menu_draw_background(void) {
    MenuScratch *sp = MENU_SCRATCH;
    int n;

    sp->image_rect.w = 128;
    sp->image_rect.h = 240;
    sp->tex_pos.vx = 768;
    sp->image_rect.y = 0;
    sp->image_rect.x = 0;
    sp->tex_pos.vy = 256;
    n = 5;
    while (n--) {
        ui_draw_image(&sp->image_rect, &sp->tex_pos, 0, 0, 16);
        sp->image_rect.x += 128;
    }
}

ADDRESS(0x8002ca84, 0x314)
void card_screen_draw(void) {
    MenuScratch *sp = MENU_SCRATCH;

    KF_PORT_HOOK(menu_screen, PORT_MENU_CARD);
    gfx_begin_frame();
    sp->style[0].b = sp->style[0].g = sp->style[0].r = 72;
    sp->style[2].r = 98;
    sp->style[2].g = 66;
    sp->style[2].b = 48;
    sp->style[3].r = 96;
    sp->style[3].b = sp->style[3].g = 32;
    sp->style[0].cd = sp->style[2].cd = sp->style[3].cd = 57;
    if (sp->blink_phase < 16) {
        sp->blink_level = 8 - sp->blink_phase;
    } else {
        sp->blink_level = sp->blink_phase - 24;
    }

    sp->tex_pos.vx = 576;
    sp->tex_pos.vy = 448;
    sp->clut_pos.vx = 544;
    sp->clut_pos.vy = 511;
    sp->rect.x = 81;
    sp->rect.y = 45;
    sp->rect.w = 40;
    sp->rect.h = 16;
    sp->cursor_color.b = 0;
    sp->cursor_color.r = (u8)sp->blink_level * 4 + 96;
    sp->cursor_color.g = (u8)sp->blink_level * 2 + 48;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, 0, 3);
    sp->rect.y = 44;
    if (sp->mode & 0xff) {
        sp->tex_pos.vx = 586;
    } else {
        sp->tex_pos.vx = 613;
    }

    sp->rect.x = 32;
    sp->rect.w = 40;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, 0, 3);
    switch (sp->mode) {
    case 0x2:
    case 0x200:
        card_draw_port_choice();
        break;
    case 0x4:
    case 0x400:
        card_draw_checking();
        break;
    case 0x8:
    case 0x800:
        card_draw_format_prompt();
        break;
    case 0x10:
    case 0x1000:
        card_draw_file_list();
        break;
    case 0x20:
    case 0x2000:
        card_draw_transfer();
        break;
    case 0x40:
    case 0x4000:
        card_draw_finished();
        break;
    case 0x80:
    case 0x8000:
        card_draw_message();
        break;
    }

    ui_draw_panel(16, 36, 288, 192);
    gfx_flip();
    if (sp->show_backdrop == 1) {
        menu_draw_backdrop();
    }

    gfx_draw_ot();
}
