/*
 * The creature book: the grid page (five cells per row, three rows shown,
 * the selected entry's number and name and the cell images), the entry page
 * and menu_creature_book_draw.
 * Part of ST.EXE object st.render (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <game/menu/menu.h>
#include <game/ui/text.h>
#include <game/player/player_ids.h>

/* The cells per grid row and the rows shown at once. */
#define STORE_COLUMNS 5
#define STORE_ROWS 3

ADDRESS(0x8002fe4c, 0x410)
void menu_creature_book_draw_grid(void) {
    MenuScratch *sp = MENU_SCRATCH;
    RECT up = { 320, 16, 32, 12 };
    RECT down = { 320, 208, 32, 12 };
    int index, kind;
    int row, col, cols;

    menu_second_page = 0;
    sp->cursor_rect.w = 96;
    sp->cursor_rect.h = 48;
    sp->cursor_rect.x = (short)(sp->cursor % STORE_COLUMNS) * 112 + 48;
    sp->cursor_rect.y = (short)(sp->cursor / STORE_COLUMNS) * 56 + 32;
    ui_draw_rect_outline(&sp->cursor_rect, &sp->cursor_color, 513, 1);
    ui_add_draw_mode(1, 0, 0);
    if (sp->scroll > 0) {
        ui_draw_arrow(&up, &sp->cursor_color, 3072);
    }

    if (sp->scroll <= sp->state.book.rows - 3) {
        ui_draw_arrow(&down, &sp->cursor_color, 1024);
    }

    ui_add_draw_mode(1, 0, 0);
    index = sp->scroll * STORE_COLUMNS + sp->cursor;
    kind = sp->state.book.kinds[index];
    ui_draw_number((u16)(index + 1) | DIGITS(3), 486, 214, &sp->style[4]);
    ui_draw_glyph(14, 531, 214, &sp->style[0]);
    ui_draw_number(BOOK_PAGES | DIGITS(3), 551, 214, &sp->style[4]);
    if (index < sp->state.book.count) {
        sp->style[0].cd |= 0x80;
        ui_draw_text(BOOK_NAME(sp->state.book.names, kind), 40, 214, &sp->style[0]);
        sp->style[0].cd &= 0x7f;
    }

    ui_draw_panel(32, 210, 576, 22);
    sp->image_rect.w = 96;
    sp->image_rect.h = 48;
    sp->image_rect.y = 32;
    index = sp->scroll * STORE_COLUMNS;
    for (row = 0; row < STORE_ROWS; row++) {
        if (sp->scroll + row == sp->state.book.rows) {
            cols = sp->state.book.last;
        } else {
            cols = STORE_COLUMNS;
        }

        sp->image_rect.x = 48;
        for (col = 0; col < cols; index++, col++) {
            if (index < sp->state.book.count) {
                ui_draw_rect_outline(&sp->image_rect, &sp->style[0], 513, 1);
                ui_draw_image(&sp->image_rect, &sp->state.book.cell_tex[index % 15], 0, 0, 16);
            }

            sp->image_rect.x += 112;
        }

        sp->image_rect.y += 56;
    }

    ui_add_draw_mode(0, 0, 0);
    ui_draw_panel(32, 24, 576, 176);
}

/*
 * The creature book's detail page: the kind's name and image, then either its
 * fourteen attribute figures (page toggle on) or its labels, weight, size,
 * paired figures and up to three trait names.
 */
ADDRESS(0x8003025c, 0x85c)
void menu_creature_book_draw_entry(void) {
    DVECTOR tex = { 960, 446 };
    DVECTOR clut = { 560, 498 };
    DVECTOR pos = { 34, 154 };
    RECT left = { 319, 119, 16, 8 };
    RECT right = { 621, 119, 16, 8 };
    MenuScratch *sp = MENU_SCRATCH;
    u16 kind_w[17] = { 113, 58, 36, 36, 58, 135, 168, 157, 69, 168, 80, 0, 58, 0, 69, 113, 0 };
    CreatureBookEntry *item;
    int kind;
    int i;

    kind = sp->state.book.kinds[sp->scroll * 5 + sp->cursor];
    item = BOOK_FIGURES(sp->state.book.entries, kind);
    KF_PORT_HOOK(menu_page_flip);
    KF_PORT_HOOK(menu_focus, PORT_FOCUS_BOOK_ENTRY, kind);
    if (pad_state.pressed & PAD_BUTTON_R1) {
        menu_second_page = 1;
    }

    if (pad_state.pressed & PAD_BUTTON_L1) {
        menu_second_page = 0;
    }

    pad_state.pressed = 0;
    if (menu_second_page == 0) {
        ui_draw_arrow(&right, &sp->cursor_color, 0);
    } else {
        ui_draw_arrow(&left, &sp->cursor_color, 2048);
    }

    ui_add_draw_mode(1, 0, 0);
    sp->style[0].cd |= 0x80;
    ui_draw_text(BOOK_NAME(sp->state.book.names, kind), 32, 16, &sp->style[0]);
    sp->style[0].cd &= 0x7f;
    ui_draw_cell_grid(&pos, &tex, &clut, &sp->style[0], 983045);
    KF_PORT_HOOK(book_text, kind, &sp->style[0]);
    if (menu_second_page) {
        for (i = 0; i < ATTRIBUTES; i++) {
            ui_draw_text(MESSAGE(MSG_HI_BOOK_ATTRIBUTES + i), 336, i * 15 + 16, &sp->style[0]);
            ui_draw_number((u16)item->attributes[i] | DIGITS(2), 582, i * 15 + 16, &sp->style[4]);
        }
    } else {
        for (i = 0; i < 10; i++) {
            ui_draw_text(MESSAGE(MSG_HI_BOOK_LABELS + i), 336, i * 15 + 16, &sp->style[0]);
        }

        if (item->category < 17) {
            ui_draw_text(MESSAGE(MSG_HI_CREATURE_TYPES + item->category),
                    606 - kind_w[item->category], 16, &sp->style[0]);
        }

        ui_draw_number(item->hp | DIGITS(4), 558, 31, &sp->style[4]);
        ui_draw_number(item->sp_gain | DIGITS(2), 582, 46, &sp->style[4]);
        menu_figure_whole = item->height * 10 / 3048;
        ui_draw_number(menu_figure_whole | DIGITS(3), 522, 61, &sp->style[4]);
        ui_draw_glyph(55, 559, 61, &sp->style[4]);
        ui_draw_number((u16)((u16)(item->height * 10 - menu_figure_whole * 3048) / 254) | DIGITS(2),
                570, 61, &sp->style[4]);
        ui_draw_glyph(54, 595, 61, &sp->style[4]);
        menu_figure_whole = item->weight * 100 / 454;
        menu_figure_tenths = item->weight * 1000 / 454;
        ui_draw_number(menu_figure_whole | DIGITS(4), 522, 76, &sp->style[4]);
        ui_draw_glyph(18, 574, 76, &sp->style[4]);
        ui_draw_number((u16)(menu_figure_tenths - menu_figure_whole * 10) | DIGITS(1), 582, 76,
                &sp->style[4]);
        ui_draw_glyph(53, 594, 76, &sp->style[4]);
        if (item->pairs[0][1]) {
            ui_draw_number((u16)item->pairs[0][1] | DIGITS(3), 522, 91, &sp->style[4]);
            ui_draw_glyph(15, 558, 91, &sp->style[4]);
        }

        ui_draw_number((u16)item->pairs[0][0] | DIGITS(3), 570, 91, &sp->style[4]);
        if (item->pairs[1][1]) {
            ui_draw_number((u16)item->pairs[1][1] | DIGITS(3), 522, 106, &sp->style[4]);
            ui_draw_glyph(15, 558, 106, &sp->style[4]);
        }

        ui_draw_number((u16)item->pairs[1][0] | DIGITS(3), 570, 106, &sp->style[4]);
        if (item->pairs[2][1]) {
            ui_draw_number((u16)item->pairs[2][1] | DIGITS(3), 522, 121, &sp->style[4]);
            ui_draw_glyph(15, 558, 121, &sp->style[4]);
        }

        ui_draw_number((u16)item->pairs[2][0] | DIGITS(3), 570, 121, &sp->style[4]);
        if (item->pairs[3][1]) {
            ui_draw_number((u16)item->pairs[3][1] | DIGITS(3), 522, 136, &sp->style[4]);
            ui_draw_glyph(15, 558, 136, &sp->style[4]);
        }

        ui_draw_number((u16)item->pairs[3][0] | DIGITS(3), 570, 136, &sp->style[4]);
        if (item->abilities & 0xf) {
            ui_draw_text(
                    MESSAGE(MSG_HI_ABILITIES + (item->abilities & 0xf)), 336, 181, &sp->style[0]);
        }

        if (item->abilities >> 8 & 0xf) {
            ui_draw_text(MESSAGE(MSG_HI_ABILITIES + (item->abilities >> 8 & 0xf)), 336, 196,
                    &sp->style[0]);
        }

        if (item->abilities >> 16 & 0xf) {
            ui_draw_text(MESSAGE(MSG_HI_ABILITIES + (item->abilities >> 16 & 0xf)), 336, 211,
                    &sp->style[0]);
        }
    }

    sp->image_rect.x = 55;
    sp->image_rect.y = 32;
    sp->image_rect.w = 230;
    sp->image_rect.h = 115;
    ui_draw_rect_outline(&sp->image_rect, &sp->style[0], 513, 1);
    ui_add_draw_mode(0, 0, 0);
    ui_draw_image(&sp->image_rect, &sp->state.book.image, NULL, NULL, 16);
    ui_draw_panel(24, 12, 292, 216);
    ui_draw_panel(324, 12, 292, 216);
}

/*
 * The creature book's frame: colours, cursor blink,
 * then the grid page or the page menu_creature_book_draw_entry draws.
 */

ADDRESS(0x80030ab8, 0x12c)
void menu_creature_book_draw(void) {
    MenuScratch *sp = MENU_SCRATCH;
    RECT unused;
    RECT left = { 314, 119, 16, 8 };
    RECT right = { 625, 119, 16, 8 };

    KF_PORT_HOOK(menu_screen, PORT_MENU_CREATURE_BOOK);
    gfx_begin_frame();
    sp->style[0].r = sp->style[4].r = 80;
    sp->style[0].g = sp->style[4].g = 80;
    sp->style[0].b = sp->style[4].b = 80;
    sp->style[0].cd = 73;
    sp->style[4].cd = 49;
    if (sp->blink_phase < 16) {
        sp->blink_level = 8 - sp->blink_phase;
    } else {
        sp->blink_level = sp->blink_phase - 24;
    }

    sp->cursor_color.b = 0;
    sp->cursor_color.r = (u8)sp->blink_level * 4 + 96;
    sp->cursor_color.g = (u8)sp->blink_level * 2 + 48;
    if (sp->mode == 2) {
        menu_creature_book_draw_entry();
    } else {
        menu_creature_book_draw_grid();
    }

    menu_draw_background();
    gfx_end_frame();
}
