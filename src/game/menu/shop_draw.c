/*
 * The shop screens: the header tabs, the cursor, the buy, trade and repair
 * lists, the confirmation and shop_draw.
 * Part of ST.EXE object st.render (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/cd/archives.h>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <game/world/vis.h>
#include <game/menu/menu.h>
#include <game/ui/text.h>
#include <game/menu/menu_ids.h>

/*
 * The header tabs of the item list screens for page bits 0x1, 0x2, 0x4 and
 * 0x8, the window, and the darkened screen while bit 0x1 is set.
 */
ADDRESS(0x8002d1dc, 0x398)
void shop_draw_header(void) {
    MenuScratch *sp = MENU_SCRATCH;

    sp->rect.x = 34;
    sp->rect.y = 24;
    sp->rect.h = 16;
    sp->clut_pos.vx = 544;
    sp->clut_pos.vy = 511;
    if (sp->mode & SHOP_MODE_BUY) {
        sp->rect.w = 30;
        sp->tex_pos.vx = 631;
        sp->tex_pos.vy = 464;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
        sp->rect.w = 35;
        sp->tex_pos.vx = 624;
        sp->tex_pos.vy = 448;
        sp->rect.x += 37;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
    } else if (sp->mode & SHOP_MODE_TRADE_HEALING_POTION) {
        sp->rect.w = 90;
        sp->tex_pos.vx = 588;
        sp->tex_pos.vy = 464;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
        sp->rect.x = 153;
        sp->rect.w = 54;
        sp->tex_pos.vx = 617;
        sp->tex_pos.vy = 464;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
        sp->rect.x = 131;
        sp->rect.w = 20;
        sp->tex_pos.vx = 612;
        sp->tex_pos.vy = 464;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
    } else if (sp->mode & SHOP_MODE_TRADE_MAGIC_POTION) {
        sp->rect.w = 90;
        sp->tex_pos.vx = 588;
        sp->tex_pos.vy = 464;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
        sp->rect.x = 153;
        sp->rect.w = 54;
        sp->tex_pos.vx = 617;
        sp->tex_pos.vy = 464;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
        sp->rect.x = 130;
        sp->rect.w = 20;
        sp->tex_pos.vx = 591;
        sp->tex_pos.vy = 432;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
    } else if (sp->mode & SHOP_MODE_REPAIR) {
        sp->rect.w = 60;
        sp->tex_pos.vx = 576;
        sp->tex_pos.vy = 480;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
        sp->rect.w = 36;
        sp->tex_pos.vx = 624;
        sp->tex_pos.vy = 448;
        sp->rect.x += 63;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
    }

    ui_draw_window(16, 16, 288, 208);
    if (sp->mode & SHOP_MODE_BUY) {
        RECT screen = { 0, 0, 320, 240 };
        /* Four initializers: GCC keeps it apart from menu_draw_backdrop's {32, 32, 32}. */
        CVECTOR shade = { 32, 32, 32, 0 };

        ui_fill_rect(&screen, &shade, 1);
        ui_add_draw_mode(2, 0, 0);
    }
}

/*
 * The item list screens: a cursor bar, three list
 * layouts chosen by the page bits (with carried counts, with prices, plain),
 * the selected item's detail panel and the screen frame that picks them.
 */

/* The list rows shown at once. */
#define LIST_ROWS 5

#define LIST_TEXT(sp, id) ITEM_NAME((sp)->state.list.messages, STAT_ITEM_NAMES, id)

ADDRESS(0x8002d574, 0x98)
void shop_draw_cursor(void) {
    MenuScratch *sp = MENU_SCRATCH;
    int x;

    if (sp->mode & (SHOP_MODE_TRADE_HEALING_POTION | SHOP_MODE_TRADE_MAGIC_POTION)) {
        x = 54;
        sp->cursor_rect.w = 218;
    } else {
        x = 28;
        sp->cursor_rect.w = 272;
    }

    sp->cursor_rect.x = x - 4;
    sp->cursor_rect.h = 34;
    sp->cursor_rect.y = sp->cursor * 36 + 44;
    ui_draw_rect_outline(&sp->cursor_rect, &sp->cursor_color, 257, 1);
    ui_add_draw_mode(1, 0, 0);
}

ADDRESS(0x8002d60c, 0x2dc)
void shop_draw_buy_list(void) {
    MenuScratch *sp = MENU_SCRATCH;
    int rows;
    int i;
    int id;
    CVECTOR *text, *figure;

    rows = LIST_ROWS;
    if (sp->state.list.count < LIST_ROWS + 1) {
        rows = sp->state.list.count;
    }

    KF_PORT_HOOK(menu_focus, PORT_FOCUS_SHOP_BUY,
            rows > 0 ? inventory.shop_ids[sp->state.list.ids[sp->scroll + sp->cursor]] : -1);
    ui_draw_number(inventory.counts[ITEM_CUNES].count | DIGITS(3), 244, 27, &sp->style[6]);
    ui_draw_text(MESSAGE(MSG_SHOP_CUNES), 160, 27, &sp->style[2]);
    for (i = 0; i < rows; i++) {
        id = inventory.shop_ids[sp->state.list.ids[sp->scroll + i]];
        if (inventory.counts[ITEM_CUNES].count >= vis_table_c.types[id].price) {
            text = &sp->style[0];
            figure = &sp->style[4];
        } else {
            text = &sp->style[3];
            figure = &sp->style[7];
        }

        sp->style[0].cd |= 0x80;
        sp->style[3].cd |= 0x80;
        ui_draw_text(LIST_TEXT(sp, id), 28, i * 36 + 48, text);
        sp->style[0].cd &= 0x7f;
        sp->style[3].cd &= 0x7f;
        if (vis_table_c.types[id].max_durability) {
            ui_draw_text(MESSAGE(MSG_DURABILITY), 72, i * 36 + 62, text);
            ui_draw_number(vis_table_c.types[id].durability | DIGITS(3), 128, i * 36 + 62, figure);
            ui_draw_glyph(74, 160, i * 36 + 62, text);
            ui_draw_number(
                    vis_table_c.types[id].max_durability | DIGITS(3), 172, i * 36 + 62, figure);
        }

        ui_draw_number(vis_table_c.types[id].price | DIGITS(3), 244, i * 36 + 62, figure);
        ui_draw_text(MESSAGE(MSG_CUNES_SIGN), 216, i * 36 + 62, text);
    }
}

ADDRESS(0x8002d8e8, 0x1b8)
void shop_draw_trade_list(void) {
    MenuScratch *sp = MENU_SCRATCH;
    int rows;
    int i;
    int id;

    rows = LIST_ROWS;
    if (sp->state.list.count < LIST_ROWS + 1) {
        rows = sp->state.list.count;
    }

    KF_PORT_HOOK(menu_focus, PORT_FOCUS_SHOP_TRADE,
            rows > 0 ? sp->state.list.ids[sp->scroll + sp->cursor] : -1);
    for (i = 0; i < rows; i++) {
        id = sp->state.list.ids[sp->scroll + i];
        sp->style[0].cd |= 0x80;
        ui_draw_text(LIST_TEXT(sp, id), 54, i * 36 + 48, &sp->style[0]);
        sp->style[0].cd &= 0x7f;
        if (vis_table_c.types[id].max_durability) {
            ui_draw_text(MESSAGE(MSG_DURABILITY), 131, i * 36 + 62, &sp->style[0]);
            ui_draw_number(
                    vis_table_c.types[id].durability | DIGITS(3), 187, i * 36 + 62, &sp->style[4]);
            ui_draw_glyph(74, 219, i * 36 + 62, &sp->style[0]);
            ui_draw_number(vis_table_c.types[id].max_durability | DIGITS(3), 231, i * 36 + 62,
                    &sp->style[4]);
        }
    }
}

ADDRESS(0x8002daa0, 0x2d0)
void shop_draw_repair_list(void) {
    MenuScratch *sp = MENU_SCRATCH;
    int rows;
    int i;
    int id;
    int price;
    CVECTOR *text, *figure;

    ui_draw_number(viewer.hp | DIGITS(4), 244, 27, &sp->style[6]);
    ui_draw_text(MESSAGE(MSG_SHOP_HP_LEFT), 176, 27, &sp->style[2]);
    rows = LIST_ROWS;
    if (sp->state.list.count < LIST_ROWS + 1) {
        rows = sp->state.list.count;
    }

    KF_PORT_HOOK(menu_focus, PORT_FOCUS_SHOP_REPAIR,
            rows > 0 ? sp->state.list.ids[sp->scroll + sp->cursor] : -1);
    for (i = 0; i < rows; i++) {
        id = sp->state.list.ids[sp->scroll + i];
        price = vis_table_c.types[id].repair_price * 2 / 3 *
                (vis_table_c.types[id].max_durability - vis_table_c.types[id].durability);
        if (vis_table_c.types[id].durability == 0) {
            price *= 2;
        }

        if (price < viewer.hp) {
            text = &sp->style[0];
            figure = &sp->style[4];
        } else {
            text = &sp->style[3];
            figure = &sp->style[7];
        }

        sp->style[0].cd |= 0x80;
        sp->style[3].cd |= 0x80;
        ui_draw_text(LIST_TEXT(sp, id), 28, i * 36 + 48, text);
        sp->style[0].cd &= 0x7f;
        sp->style[3].cd &= 0x7f;
        if (vis_table_c.types[id].max_durability) {
            ui_draw_text(MESSAGE(MSG_DURABILITY), 77, i * 36 + 62, text);
            ui_draw_number(vis_table_c.types[id].durability | DIGITS(3), 133, i * 36 + 62, figure);
            ui_draw_glyph(74, 165, i * 36 + 62, text);
            ui_draw_number(
                    vis_table_c.types[id].max_durability | DIGITS(3), 177, i * 36 + 62, figure);
        }

        ui_draw_number((u16)price | DIGITS(4), 244, i * 36 + 62, figure);
    }
}

ADDRESS(0x8002dd70, 0x5a0)
void shop_draw_confirm(void) {
    MenuScratch *sp = MENU_SCRATCH;
    short id;
    int price;
    int i;
    int y;
    int flag;

    flag = sp->state.list.confirm_choice;
    if (flag == 0) {
        sp->rect.x = 167;
    } else {
        sp->rect.x = 105;
    }

    sp->rect.y = 206;
    sp->rect.w = 50;
    sp->rect.h = 16;
    ui_draw_rect_outline(&sp->rect, &sp->cursor_color, 257, 1);
    ui_add_draw_mode(1, 0, 0);
    if (sp->mode & SHOP_MODE_BUY) {
        id = inventory.shop_ids[sp->state.list.ids[sp->scroll + sp->cursor]];
        ui_draw_text(MESSAGE(MSG_SHOP_BUY), 120, 208, &sp->style[0]);
    } else if (sp->mode & SHOP_MODE_REPAIR) {
        id = sp->state.list.ids[sp->scroll + sp->cursor];
        ui_draw_text(MESSAGE(MSG_SHOP_REPAIR), 110, 208, &sp->style[0]);
    } else {
        id = sp->state.list.ids[sp->scroll + sp->cursor];
        ui_draw_text(MESSAGE(MSG_SHOP_TRADE), 113, 208, &sp->style[0]);
    }

    KF_PORT_HOOK(menu_focus, PORT_FOCUS_SHOP_CONFIRM, id);
    ui_draw_text(MESSAGE(MSG_SHOP_CANCEL), 172, 208, &sp->style[0]);
    sp->style[0].cd |= 0x80;
    ui_draw_text(LIST_TEXT(sp, id), 24, 176, &sp->style[0]);
    sp->style[0].cd &= 0x7f;
    if (vis_table_c.types[id].max_durability) {
        ui_draw_text(MESSAGE(MSG_DURABILITY), 48, 190, &sp->style[0]);
        ui_draw_number(vis_table_c.types[id].durability | DIGITS(3), 104, 190, &sp->style[4]);
        ui_draw_glyph(74, 136, 190, &sp->style[0]);
        ui_draw_number(vis_table_c.types[id].max_durability | DIGITS(3), 148, 190, &sp->style[4]);
    }

    if (sp->mode & SHOP_MODE_BUY) {
        ui_draw_number(vis_table_c.types[id].price | DIGITS(3), 244, 190, &sp->style[4]);
        ui_draw_text(MESSAGE(MSG_CUNES_SIGN), 216, 190, &sp->style[0]);
    } else if (sp->mode & SHOP_MODE_REPAIR) {
        price = vis_table_c.types[id].repair_price * 2 / 3 *
                (vis_table_c.types[id].max_durability - vis_table_c.types[id].durability);
        if (vis_table_c.types[id].durability == 0) {
            price *= 2;
        }

        ui_draw_number((u16)price | DIGITS(4), 244, 190, &sp->style[4]);
    }

    ui_draw_text(MESSAGE(MSG_ATTRIBUTE_COLUMNS), 165, 46, &sp->style[0]);
    y = 46;
    ui_draw_text(MESSAGE(MSG_ATTRIBUTE_COLUMNS), 165, y, &sp->style[0]);
    for (i = 0; i < 7; i++) {
        ui_draw_number_fixed(vis_table_c.types[id].attributes[i] | NUMBER_PLUS | DIGITS(3), 207, y,
                &sp->style[4]);
        ui_draw_number_fixed(vis_table_c.types[id].attributes[i + 7] | NUMBER_PLUS | DIGITS(3), 273,
                y, &sp->style[4]);
        y += 14;
    }

    if (vis_table_c.types[id].weight) {
        menu_figure_whole = vis_table_c.types[id].weight * 100 / 454;
        menu_figure_tenths = vis_table_c.types[id].weight * 1000 / 454;
        ui_draw_text(MESSAGE(MSG_WEIGHT), 220, 156, &sp->style[0]);
        ui_draw_number_fixed(menu_figure_whole | DIGITS(3), 248, 156, &sp->style[4]);
        ui_draw_glyph(78, 269, 156, &sp->style[0]);
        ui_draw_number_fixed((u16)(menu_figure_tenths - menu_figure_whole * 10) | DIGITS(1), 275,
                156, &sp->style[4]);
        ui_draw_glyph(108, 281, 156, &sp->style[0]);
    }

    sp->image_rect.x = 20;
    sp->image_rect.y = 40;
    sp->image_rect.w = 128;
    sp->image_rect.h = 128;
    sp->tex_pos.vx = 448;
    sp->tex_pos.vy = 256;
    ui_draw_image(&sp->image_rect, &sp->tex_pos, 0, 0, 16);
}

ADDRESS(0x8002e310, 0x180)
void shop_draw(void) {
    MenuScratch *sp = MENU_SCRATCH;

    KF_PORT_HOOK(menu_screen, PORT_MENU_SHOP);
    gfx_begin_frame();
    sp->style[3].r = sp->style[7].r = 96;
    sp->style[3].g = sp->style[7].g = sp->style[3].b = sp->style[7].b = 48;
    sp->style[0].b = sp->style[4].b = sp->style[0].g = sp->style[4].g = sp->style[0].r =
            sp->style[4].r = 96;
    sp->style[2].r = sp->style[6].r = 98;
    sp->style[2].g = sp->style[6].g = 66;
    sp->style[2].b = sp->style[6].b = 48;
    sp->style[0].cd = sp->style[2].cd = sp->style[3].cd = 57;
    sp->style[4].cd = sp->style[6].cd = sp->style[7].cd = 41;
    if (sp->blink_phase < 16) {
        sp->blink_level = 8 - sp->blink_phase;
    } else {
        sp->blink_level = sp->blink_phase - 24;
    }

    sp->cursor_color.b = 0;
    sp->cursor_color.r = (u8)sp->blink_level * 4 + 96;
    sp->cursor_color.g = (u8)sp->blink_level * 2 + 48;
    if (!(sp->mode & 0x8000)) {
        shop_draw_cursor();
    }

    if (sp->mode & 0x8000) {
        shop_draw_confirm();
    } else if (sp->mode & SHOP_MODE_BUY) {
        shop_draw_buy_list();
    } else if (sp->mode & SHOP_MODE_REPAIR) {
        shop_draw_repair_list();
    } else {
        shop_draw_trade_list();
    }

    shop_draw_header();
    gfx_flip();
    menu_draw_backdrop();
    gfx_draw_ot();
}
