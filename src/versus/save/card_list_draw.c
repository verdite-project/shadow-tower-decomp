/*
 * The memory card screen's drawing: the checking message, the port choice, the
 * format prompt and the file list (which reads text.c's clip statics).
 * Part of VS.EXE object vs.ui (config/units.toml lists its sources).
 */
#include <kf/lib/abi.h>
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <kf/lib/countof.h>
#include <LIBGPU.H>
#include <versus/core/data.h>
#include <versus/menu/menu.h>
#include <versus/save/card.h>
#include <game/area/area_ids.h>

ADDRESS(0x8001f960, 0x40)
void card_draw_checking(void) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;

    ui_draw_text(VS_MESSAGE(MSG_CARD_CHECKING), 32, 74, &sp->style[0]);
}

/*
 * Draws message 370 + port, the highlight bar over the choice mode
 * selects, clears the two seven-entry tables and draws four tiles of the
 * picture at (896, 512).
 */
ADDRESS(0x8001f9a0, 0x1f8)
void card_draw_port_choice(void) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    int i;

    ui_draw_text(VS_MESSAGE(MSG_CARD_INSERT_1P + sp->port), 50, 60, &sp->style[0]);
    sp->cursor_rect.x = 112;
    sp->cursor_rect.w = 100;
    sp->cursor_rect.h = 18;
    if (sp->mode == 2) {
        sp->cursor_rect.y = 140;
    } else {
        sp->cursor_rect.y = 164;
    }

    ui_draw_rect_outline(&sp->cursor_rect, &sp->cursor_color, 257, 1);
    ui_add_draw_mode(1, 0, 0);
    for (i = 0; i < ARRAY_COUNT(file_row_clipped); i++) {
        file_row_clipped[i] = 0;
        DAT_80117598[i] = 0;
    }

    sp->tex_pos.vx = 896;
    sp->tex_pos.vy = 512;
    sp->clut_pos.vx = 544;
    sp->clut_pos.vy = 511;
    sp->rect.x = 166;
    sp->rect.y = 142;
    sp->rect.w = 40;
    sp->rect.h = 16;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
    sp->rect.y = 166;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
    sp->tex_pos.vx = 906;
    sp->rect.x = 118;
    sp->rect.y = 141;
    sp->rect.w = 40;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
    sp->tex_pos.vx = 934;
    sp->rect.x = 118;
    sp->rect.y = 165;
    sp->rect.w = 40;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
}

ADDRESS(0x8001fb98, 0x114)
void card_draw_format_prompt(void) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;

    if (sp->state.menu.half[1] == 0) {
        ui_draw_text(VS_MESSAGE(MSG_CARD_UNFORMATTED), 32, 74, &sp->style[0]);
        if (sp->dialog_choice) {
            ui_draw_text(VS_MESSAGE(MSG_CARD_YES), 100, 160, &sp->style[1]);
            ui_draw_text(VS_MESSAGE(MSG_CARD_NO), 170, 160, &sp->style[0]);
        } else {
            ui_draw_text(VS_MESSAGE(MSG_CARD_YES), 100, 160, &sp->style[0]);
            ui_draw_text(VS_MESSAGE(MSG_CARD_NO), 170, 160, &sp->style[1]);
        }
    } else {
        ui_draw_text(VS_MESSAGE(MSG_CARD_FORMATTING), 32, 74, &sp->style[0]);
        ui_draw_text(VS_MESSAGE(MSG_CARD_DO_NOT_REMOVE), 40, 100, &sp->style[0]);
    }
}

/*
 * Draws the card file list: on the confirmation page (half[1] 1) the
 * save/load question with its two choices, then the scroll arrows, the
 * cursor bar and up to three rows (file number, the fighter of the save
 * and its won count), each framed; the clipped text advance of each row
 * goes to file_row_clipped.
 *
 * The three RECT locals are never used. The first is the one ST.EXE's copy
 * (card_draw_file_list, src/game/save/card_screen_draw.c) also keeps right
 * after its table; VS added the two arrow rectangles behind it.
 */
ADDRESS(0x8001fcac, 0x6d8)
void card_draw_file_list(void) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    s32 picture[48] = {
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
    RECT unused_left = { 25, 93, 16, 8 };
    RECT unused_right = { 294, 93, 16, 8 };
    VsCardFileEntry *file;
    int rows;
    int i;

    if (sp->state.menu.half[1] == 1) {
        int message;

        if (sp->mode & 0xff) {
            message = MSG_CARD_LOAD_PROMPT;
        } else {
            message = MSG_CARD_SAVE_PROMPT;
        }

        ui_draw_text(VS_MESSAGE(message), 68, 128, &sp->style[0]);
        sp->style[0].b = sp->style[0].g = sp->style[0].r = 24;
        if (sp->dialog_choice) {
            ui_draw_text(VS_MESSAGE(MSG_CARD_YES), 120, 150, &sp->style[1]);
            ui_draw_text(VS_MESSAGE(MSG_CARD_NO), 190, 150, &sp->style[0]);
        } else {
            ui_draw_text(VS_MESSAGE(MSG_CARD_YES), 120, 150, &sp->style[0]);
            ui_draw_text(VS_MESSAGE(MSG_CARD_NO), 190, 150, &sp->style[1]);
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
        sp->border_color.r = sp->border_color.g = sp->border_color.b = 64;
        sp->fill_color.r = sp->fill_color.g = sp->fill_color.b = 32;
        ui_fill_rect(&sp->inner_rect, &sp->fill_color, 1);
        ui_add_draw_mode(2, 0, 0);
        ui_fill_rect(&sp->rect, &sp->border_color, 0);
    }

    if (sp->row_count >= 4) {
        if (sp->first_row > 0) {
            sp->rect.x = 152;
            sp->rect.y = 68;
            sp->rect.w = 16;
            sp->rect.h = 8;
            ui_draw_arrow(&sp->rect, &sp->cursor_color, 3072);
            ui_add_draw_mode(1, 0, 0);
        }

        if (sp->first_row < sp->row_count - 3) {
            sp->rect.x = 152;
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
    ui_add_draw_mode(1, 0, 0);
    sp->cursor_rect.y = 74;
    rows = 3;
    if (sp->row_count < 3) {
        rows = sp->row_count;
    }

    for (i = 0; i < rows; i++) {
        if ((s16)sp->has_new_row == 1 && i + sp->first_row == sp->row_count - 1) {
            ui_draw_text(VS_MESSAGE(MSG_CARD_NEW_DATA), 64, sp->cursor_rect.y + 6, &sp->style[0]);
        } else {
            if (sp->mode & 0xff00) {
                ui_draw_number_fixed(0x2000000 | ((s16)save_source_rows[sp->port] + 1), 38,
                        sp->cursor_rect.y + 6, &sp->style[0]);
            } else {
                ui_draw_number_fixed(0x2000000 | (u16)(sp->first_row + i + 1), 38,
                        sp->cursor_rect.y + 6, &sp->style[0]);
            }

            ui_draw_text(VS_MESSAGE(MSG_CARD_SP), 218, sp->cursor_rect.y + 6, &sp->style[0]);
            text_scroll_mode = 1;
            text_clip_on = 0;
            text_clip_left = 0;
            text_clip_right = 280;
            file = &sp->card->files[i + sp->first_row];
            if (picture[KF_CARD_INDEX(file->area, AREAS, AREAS - 1)] == -1) {
                goto no_picture;
            }

            ui_draw_text(VS_MESSAGE(610 + picture[file->area]), 64, sp->cursor_rect.y + 6,
                    &sp->style[0]);
            file = &sp->card->files[i + sp->first_row];
            if (picture[file->area] != -1) {
                ui_draw_text(VS_MESSAGE(700 + file->area), text_clip_advance + 64,
                        sp->cursor_rect.y + 22, &sp->style[0]);
            } else {
no_picture:
                ui_draw_text(VS_MESSAGE(700 + KF_CARD_INDEX(sp->card->files[i + sp->first_row].area,
                                                      AREAS, MSG_CARD_CORRUPTED - 700)),
                        text_clip_advance + 64, sp->cursor_rect.y + 6, &sp->style[0]);
            }

            ui_draw_number_fixed(0x4000000 | sp->card->files[i + sp->first_row].sp_total, 248,
                    sp->cursor_rect.y + 6, &sp->style[0]);
        }

        file_row_clipped[i + sp->first_row] = text_clip_dropped;
        ui_draw_rect_outline(&sp->cursor_rect, &sp->border_color, 257, 1);
        sp->cursor_rect.y += 48;
    }

    ui_add_draw_mode(1, 0, 0);
}
