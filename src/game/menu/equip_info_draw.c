/*
 * The status screens: the two window frames, the equipment slot grid, the
 * attribute table with its bars, the figure page, and the item and magic
 * pages. ui_draw_cell_grid, a general cell grid drawer, sits among them.
 * Uses NEW_PRIM from <game/ui/prim_local.h>.
 * Part of ST.EXE object st.render (config/units.toml lists its sources).
 */
#include <kf/lib/abi.h>
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <kf/lib/port_magic.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/cd/archives.h>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <game/world/vis.h>
#include <game/menu/menu.h>
#include <game/ui/text.h>
#include <game/ui/prim_local.h>

/* Attribute rows. */
#define STATUS_ROWS 14

ADDRESS(0x8002e490, 0x40)
void menu_equip_info_draw_panels(void) {
    ui_draw_panel(8, 8, 300, 224);
    ui_draw_panel(308, 8, 324, 224);
}

/*
 * Draws the equipment slots from their VRAM images, highlights the slot
 * under the cursor and, while +0x2c6 is 1, prints each equipped item's
 * +0x28 figure with a shadow.
 */
ADDRESS(0x8002e4d0, 0x47c)
void menu_equip_info_draw_slots(void) {
    MenuScratch *sp;
    RECT rects[EQUIP_SLOTS] = {
        { 14, 11, 56, 28 },
        { 14, 40, 56, 28 },
        { 14, 69, 56, 28 },
        { 14, 98, 92, 73 },
        { 14, 172, 56, 28 },
        { 14, 201, 56, 28 },
        { 72, 15, 48, 24 },
        { 130, 11, 56, 28 },
        { 130, 40, 56, 28 },
        { 108, 69, 100, 65 },
        { 108, 135, 100, 65 },
        { 130, 201, 56, 28 },
        { 196, 15, 48, 24 },
        { 246, 11, 56, 28 },
        { 246, 40, 56, 28 },
        { 246, 69, 56, 28 },
        { 210, 98, 92, 73 },
        { 246, 172, 56, 28 },
        { 246, 201, 56, 28 },
        { 72, 201, 56, 28 },
        { 188, 201, 56, 28 },
    };
    DVECTOR tex[EQUIP_SLOTS] = {
        { 740, 152 },
        { 796, 152 },
        { 852, 152 },
        { 932, 0 },
        { 908, 152 },
        { 964, 152 },
        { 740, 124 },
        { 740, 180 },
        { 796, 180 },
        { 640, 124 },
        { 640, 189 },
        { 852, 180 },
        { 788, 124 },
        { 908, 180 },
        { 964, 180 },
        { 852, 152 },
        { 932, 73 },
        { 796, 208 },
        { 852, 208 },
        { 908, 208 },
        { 964, 208 },
    };
    DVECTOR clut = { 0, 511 };
    CVECTOR unused = { 0 };
    RECT unused2;
    int i, slot, mode;
    u16 *equip;

    sp = MENU_SCRATCH;
    if (sp->cursor < 10) {
        slot = sp->cursor;
    } else {
        slot = sp->cursor - 1;
    }

    sp->cursor_rect.x = rects[slot].x - 2;
    sp->cursor_rect.y = rects[slot].y - 1;
    sp->cursor_rect.w = rects[slot].w + 4;
    sp->cursor_rect.h = rects[slot].h + 2;
    ui_draw_rect_outline(&sp->cursor_rect, &sp->cursor_color, 513, 1);
    ui_add_draw_mode(1, 0, 0);
    sp->style[7].r = 192;
    sp->style[7].g = 158;
    sp->style[7].b = 96;
    sp->style[7].cd = 48;
    equip = viewer.equipment;
    for (i = 0; i < EQUIP_SLOTS; equip++, i++) {
        if (i == 2) {
            mode = 48;
        } else if ((i == 3 && KF_PAST_END_RECORD(vis_table_c.types,
                                      viewer.equipment[EQUIP_SLOT_LEFT_HAND], ITEM_LIMIT)
                                              .category == 9) ||
                   (i == 4 && KF_PAST_END_RECORD(vis_table_c.types,
                                      viewer.equipment[EQUIP_SLOT_LEFT_RESERVE], ITEM_LIMIT)
                                              .category == 9)) {
            mode = 48;
        } else {
            mode = 16;
        }

        if (i != 6 && i != 12 && sp->show_item_values == 1 && *equip != 0xffff &&
                vis_table_c.types[*equip].max_durability) {
            sp->style[7].r = 200;
            sp->style[7].g = 164;
            sp->style[7].b = 96;
            ui_draw_number(vis_table_c.types[*equip].durability | DIGITS(2), rects[i].x + 8,
                    rects[i].y + 4, &sp->style[7]);
            sp->style[7].g = sp->style[7].r = 8;
            sp->style[7].b = 0;
            ui_draw_number(vis_table_c.types[*equip].durability | DIGITS(2), rects[i].x + 9,
                    rects[i].y + 5, &sp->style[7]);
        }

        ui_draw_image(&rects[i], &tex[i], &clut, 0, mode);
    }
}

/*
 * The attribute table: names, current values (with the change a candidate
 * item would make on page 2) and bars scaled to +0x2c4.
 */
ADDRESS(0x8002e94c, 0x44c)
void menu_equip_info_draw_attributes(void) {
    MenuScratch *sp = MENU_SCRATCH;
    CVECTOR bright = { 128, 128, 32, 0 };
    CVECTOR dark = { 0 };
    RECT unused;
    RECT bar;
    short xoff[STATUS_ROWS] = { 0 };
    int i;
    u8 *count;
    s16 *figure;

    sp->style[2].r = 40;
    sp->style[3].r = 120;
    sp->style[2].g = 120;
    sp->style[3].g = 60;
    sp->style[2].b = 40;
    sp->style[3].b = 40;
    sp->style[3].cd = 73;
    sp->style[2].cd = 73;
    sp->style[6].r = 40;
    sp->style[7].r = 120;
    sp->style[6].g = 120;
    sp->style[7].g = 60;
    sp->style[6].b = 40;
    sp->style[7].b = 40;
    sp->style[7].cd = 49;
    sp->style[6].cd = 49;
    if (sp->mode == 1) {
        sp->value_style = sp->increase_style = sp->decrease_style = &sp->style[0];
    } else {
        sp->value_style = &sp->style[0];
        sp->increase_style = &sp->style[2];
        sp->decrease_style = &sp->style[3];
    }

    for (i = 0; i < STATUS_ROWS; i++) {
        ui_draw_text(MESSAGE(MSG_HI_ATTRIBUTES + i), xoff[i] + 316, i * 15 + 16, sp->value_style);
    }

    if (sp->mode == 1) {
        sp->value_style = sp->increase_style = sp->decrease_style = &sp->style[4];
    } else {
        sp->value_style = &sp->style[4];
        sp->increase_style = &sp->style[6];
        sp->decrease_style = &sp->style[7];
    }

    if (sp->mode == 2 && sp->show_item_values) {
        if (sp->choice_index != -1) {
            count = vis_table_c.types[sp->choice_id].attributes;
            for (i = 0; i < STATUS_ROWS; count++, i++) {
                ui_draw_number(*count | NUMBER_PLUS | DIGITS(3), 590, i * 15 + 16, sp->value_style);
            }
        }

        return;
    }

    figure = viewer.attributes;
    for (i = 0; i < STATUS_ROWS; figure++, i++) {
        if (sp->mode == 2) {
            if (sp->bonus_changes[i] > 0) {
                ui_draw_number(
                        sp->attributes_clamped[i] | DIGITS(3), 590, i * 15 + 16, sp->value_style);
                ui_draw_glyph(19, 544, i * 15 + 16, sp->increase_style);
                ui_draw_number(
                        sp->bonus_changes[i] | DIGITS(3), 508, i * 15 + 16, sp->increase_style);
            } else if (sp->bonus_changes[i] < 0) {
                ui_draw_number(
                        sp->attributes_clamped[i] | DIGITS(3), 590, i * 15 + 16, sp->value_style);
                ui_draw_glyph(20, 544, i * 15 + 16, sp->decrease_style);
                ui_draw_number(
                        -sp->bonus_changes[i] | DIGITS(3), 508, i * 15 + 16, sp->decrease_style);
            } else {
                ui_draw_number(
                        sp->attributes_clamped[i] | DIGITS(3), 590, i * 15 + 16, sp->value_style);
            }
        } else if (*figure < 0) {
            ui_draw_number(DIGITS(3), 590, i * 15 + 16, sp->value_style);
        } else {
            ui_draw_number((u16)*figure | DIGITS(3), 590, i * 15 + 16, sp->value_style);
        }
    }

    bar.h = 4;
    for (i = 0; i < STATUS_ROWS; i++) {
        bar.w = sp->attributes_clamped[i] * 50 / sp->bar_scale;
        if (bar.w > 100) {
            bar.w = 100;
        }

        bar.y = i * 15 + 27;
        bar.x = 626 - bar.w;
        ui_fill_rect_gradient(&bar, &bright, &dark, 1);
    }

    ui_add_draw_mode(1, 832, 256);
}

/* The figure page, the cell grid drawer and the item and magic pages. */

/* Unreferenced: eight zero bytes before the figure page's constants. */
DATA(0x80087f68, 0x8, ".sdata")
static s32 DAT_80087f68[2] __attribute__((unused)) = { 0, 0 };

/*
 * The figure page: two current/maximum pairs coloured by how low the
 * current value is, the other figures and two weights in tenths.
 */
ADDRESS(0x8002ed98, 0x460)
void menu_equip_info_draw_stats(void) {
    MenuScratch *sp = MENU_SCRATCH;
    s16 *p;
    int i;
    s16 w;

    sp->style[6].r = 96;
    sp->style[7].r = 96;
    sp->style[6].g = 48;
    sp->style[7].g = 96;
    sp->style[6].b = 48;
    sp->style[7].b = 32;
    sp->style[7].cd = 49;
    sp->style[6].cd = 49;
    KF_PORT_HOOK(menu_focus, PORT_FOCUS_STATUS, 0);
    for (i = 0; i < STATUS_ROWS; i++) {
        ui_draw_text(MESSAGE(i), 316, i * 15 + 16, &sp->style[0]);
    }

    p = (s16 *)&viewer;
    for (i = 0; i < 2; i++) {
        if (p[1] < p[0] / 2) {
            sp->value_style = &sp->style[7];
        } else if (p[1] < (short)(p[0] / 5)) {
            sp->value_style = &sp->style[6];
        } else {
            sp->value_style = &sp->style[4];
        }

        ui_draw_number((u16)*p++ | DIGITS(5), 566, i * 15 + 16, sp->value_style);
        ui_draw_glyph(14, 554, i * 15 + 16, sp->value_style);
        ui_draw_number((u16)*p++ | DIGITS(5), 494, i * 15 + 16, sp->value_style);
    }

    p++;
    ui_draw_number((u16)*p++ | DIGITS(3), 542, 46, &sp->style[4]);
    ui_draw_glyph(15, 578, 46, &sp->style[4]);
    ui_draw_number((u16)*p++ | DIGITS(3), 590, 46, &sp->style[4]);
    for (i = 3; i < 13; i++) {
        ui_draw_number((u16)*p++ | DIGITS(3), 590, i * 15 + 16, &sp->style[4]);
    }

    if ((short)(p[0] / 10) > (short)(p[1] / 10)) {
        sp->value_style = &sp->style[6];
    } else {
        sp->value_style = &sp->style[4];
    }

    w = *p++;
    menu_figure_whole = w * 100 / 454;
    menu_figure_tenths = w * 1000 / 454;
    ui_draw_number(menu_figure_whole | DIGITS(3), 494, 211, sp->value_style);
    ui_draw_glyph(18, 534, 211, sp->value_style);
    ui_draw_number((u16)(menu_figure_tenths - menu_figure_whole * 10) | DIGITS(1), 542, 211,
            sp->value_style);
    ui_draw_glyph(14, 554, 211, sp->value_style);
    w = *p;
    menu_figure_whole = w * 100 / 454;
    menu_figure_tenths = w * 1000 / 454;
    ui_draw_number(menu_figure_whole | DIGITS(3), 566, 211, sp->value_style);
    ui_draw_glyph(18, 606, 211, sp->value_style);
    ui_draw_number((u16)(menu_figure_tenths - menu_figure_whole * 10) | DIGITS(1), 614, 211,
            sp->value_style);
}

/*
 * Draws a 25 x 5 grid of 10 x 10 texture cells from tex at pos, 11 pixels
 * apart horizontally and 12 vertically, semi-transparent in color.
 */
ADDRESS(0x8002f1f8, 0x2a0)
void ui_draw_cell_grid(DVECTOR *pos, DVECTOR *tex, DVECTOR *clut, CVECTOR *color, int arg4) {
    int row, col;
    int cols, rows; /* cells across and down */
    int w, h; /* a cell on screen */
    int tw, th; /* a cell in the texture */
    int dx, dy; /* cell pitch on screen */
    int u0, v0;
    int u, v;
    StPacketBuffer *buf;
    POLY_FT4 *p;
    CVECTOR c;

    (void)arg4;
    cols = 25;
    rows = 5;
    w = 10;
    h = 10;
    tw = 10;
    th = 10;
    dx = 11;
    dy = 12;
    u0 = (short)(tex->vx % 64) * 4;
    v0 = (short)(tex->vy % 256);
    for (row = 0; row < rows; row++) {
        for (col = 0; col < cols; col++) {
            u = u0 + col * tw;
            v = v0 + row * th;
            NEW_PRIM(buf, p, POLY_FT4);
            setUV4(p, u, v, u + tw, v, u, v + th, u + tw, v + th);
            p->x0 = p->x2 = pos->vx + col * dx;
            p->x1 = p->x3 = pos->vx + col * dx + w;
            p->y0 = p->y1 = pos->vy + row * dy;
            p->y2 = p->y3 = pos->vy + row * dy + h;
            c = *color;
            setRGB0(p, c.r, c.g, c.b);
            p->tpage = GetTPage(0, color->cd & 3, tex->vx, tex->vy);
            p->clut = GetClut(clut->vx, clut->vy);
            setPolyFT4(p);
            setSemiTrans(p, 1);
            addPrim(world_state.ot_cur, p);
        }
    }
}

/* The item page: its arrows, panels, name, cell grid, weight and figures. */
ADDRESS(0x8002f498, 0x4e4)
void menu_equip_info_draw_item(void) {
    MenuScratch *sp = MENU_SCRATCH;
    DVECTOR pos = { 20, 152 };
    RECT up = { 16, 72, 16, 8 };
    RECT down = { 300, 72, 16, 8 };

    sp->style[2].r = sp->style[6].r = 96;
    sp->style[2].b = sp->style[6].b = 48;
    sp->style[2].g = sp->style[6].g = 48;
    sp->style[2].cd = 73;
    sp->style[6].cd = 49;
    ui_draw_arrow(&down, &sp->cursor_color, 0);
    ui_draw_arrow(&up, &sp->cursor_color, 2048);
    ui_add_draw_mode(1, 0, 0);
    sp->image_rect.x = 12;
    sp->image_rect.y = 10;
    sp->image_rect.w = 192;
    sp->image_rect.h = 124;
    sp->tex_pos.vx = 640;
    sp->tex_pos.vy = 0;
    ui_draw_image(&sp->image_rect, &sp->tex_pos, 0, 0, 16);
    sp->image_rect.x = 204;
    sp->image_rect.w = 100;
    sp->tex_pos.vx = 832;
    ui_draw_image(&sp->image_rect, &sp->tex_pos, 0, 0, 16);
    KF_PORT_HOOK(menu_focus, PORT_FOCUS_EQUIP_INFO_ITEM, sp->choice_index == -1 ? -1 : sp->choice_id);
    if (sp->choice_index == -1) {
        return;
    }

    sp->style[0].cd |= 0x80;
    ui_draw_text(ITEM_NAME(sp->item_messages, STAT_ITEM_NAMES_HIGH_RES, sp->choice_id), 14, 136,
            &sp->style[0]);
    sp->style[0].cd &= 0x7f;
    ui_draw_cell_grid(&pos, &sp->state.vram[0], &sp->state.vram[1], &sp->style[0], 983044);
    KF_PORT_HOOK(equip_info_words, sp->choice_id);
    if (vis_table_c.types[sp->choice_id].weight) {
        menu_figure_whole = vis_table_c.types[sp->choice_id].weight * 100 / 454;
        menu_figure_tenths = vis_table_c.types[sp->choice_id].weight * 1000 / 454;
        ui_draw_text(MESSAGE(MSG_HI_WEIGHT), 188, 217, &sp->style[0]);
        ui_draw_number(menu_figure_whole | DIGITS(3), 224, 217, &sp->style[4]);
        ui_draw_glyph(18, 264, 217, &sp->style[0]);
        ui_draw_number((u16)(menu_figure_tenths - menu_figure_whole * 10) | DIGITS(1), 272, 217,
                &sp->style[4]);
        ui_draw_glyph(53, 287, 217, &sp->style[0]);
    }

    if (vis_table_c.types[sp->choice_id].max_durability) {
        ui_draw_text(MESSAGE(MSG_HI_DURABILITY), 16, 216, &sp->style[0]);
        if (vis_table_c.types[sp->choice_id].durability < 4) {
            ui_draw_number(vis_table_c.types[sp->choice_id].durability | DIGITS(3), 80, 217,
                    &sp->style[6]);
            ui_draw_glyph(14, 120, 217, &sp->style[2]);
            ui_draw_number(vis_table_c.types[sp->choice_id].max_durability | DIGITS(3), 136, 217,
                    &sp->style[6]);
        } else {
            ui_draw_number(vis_table_c.types[sp->choice_id].durability | DIGITS(3), 80, 217,
                    &sp->style[4]);
            ui_draw_glyph(14, 120, 217, &sp->style[0]);
            ui_draw_number(vis_table_c.types[sp->choice_id].max_durability | DIGITS(3), 136, 217,
                    &sp->style[4]);
        }
    }
}

/* The cell page: its name and grid, the cursor and the cells not yet set. */
ADDRESS(0x8002f97c, 0x2d0)
void menu_equip_info_draw_magic(void) {
    MenuScratch *sp = MENU_SCRATCH;
    CVECTOR grey = { 64, 64, 64, 0 };
    DVECTOR pos = { 20, 152 };
    int row, col, bit;

    KF_PORT_HOOK(menu_focus, PORT_FOCUS_RING_MAGIC, MAGIC_IN_CELL(sp->choice_index));
    sp->style[0].cd |= 0x80;
    ui_draw_text(
            MAGIC_NAME_WIDE(MAGIC_IN_CELL(sp->choice_index),
                    (u16 *)(sp->item_messages->text +
                            sp->item_messages
                                    ->offsets[512 + MAGIC_LIKE(MAGIC_IN_CELL(sp->choice_index))])),
            14, 136, &sp->style[0]);
    sp->style[0].cd &= 0x7f;
    ui_draw_cell_grid(&pos, &sp->state.vram[0], &sp->state.vram[1], &sp->style[0], 983044);
    KF_PORT_HOOK(magic_words, MAGIC_IN_CELL(sp->choice_index));
    sp->cursor_rect.w = 48;
    sp->cursor_rect.h = 24;
    sp->cursor_rect.x = (short)(sp->choice_index / 3) * 49 + 11;
    sp->cursor_rect.y = (short)(sp->choice_index % 3) * 25 + 12;
    ui_draw_rect_outline(&sp->cursor_rect, &grey, 513, 0);
    sp->cursor_rect.x += 2;
    sp->cursor_rect.y += 1;
    sp->cursor_rect.w -= 4;
    sp->cursor_rect.h -= 2;
    ui_fill_rect(&sp->cursor_rect, &grey, 1);
    ui_add_draw_mode(1, 0, 0);
    sp->image_rect.w = 48;
    sp->image_rect.h = 24;
    sp->image_rect.y = 12;
    sp->tex_pos.vy = 0;
    for (row = 0; row < 2; row++) {
        CVECTOR dim = { 64, 64, 64, 0 };

        sp->image_rect.x = 11;
        sp->tex_pos.vx = 640;
        for (col = 0, bit = row; col < 6; bit += 3, col++) {
            if (!MAGIC_CELL_IS_LIT(sp->ring_magic, bit)) {
                ui_fill_rect(&sp->image_rect, &dim, 1);
                ui_add_draw_mode(2, 0, 0);
            }

            ui_draw_image(&sp->image_rect, &sp->tex_pos, 0, 0, 16);
            sp->image_rect.x += 49;
            sp->tex_pos.vx += 48;
        }

        sp->image_rect.y += 25;
        sp->tex_pos.vy += 24;
    }

    ui_add_draw_mode(1, 0, 0);
}

/*
 * The status screen frame.
 */

/* Unreferenced: four zero bytes before the status frame's constants. */
DATA(0x80087f84, 0x4, ".sdata")
static s32 DAT_80087f84 __attribute__((unused)) = 0;

/* The status screen frame: page toggles, colours, arrows and pages. */
ADDRESS(0x8002fc4c, 0x200)
void menu_equip_info_draw(void) {
    MenuScratch *sp = MENU_SCRATCH;
    RECT unused[2];
    RECT left = { 310, 119, 16, 8 };
    RECT right = { 630, 119, 16, 8 };

    KF_PORT_HOOK(menu_screen, PORT_MENU_EQUIP_INFO);
    gfx_begin_frame();
    if (pad_state.pressed & PAD_BUTTON_R1) {
        menu_second_page = 1;
    } else if (pad_state.pressed & PAD_BUTTON_L1) {
        menu_second_page = 0;
    }

    pad_state.pressed = 0;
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
    if (menu_page_arrow_shown) {
        if (menu_second_page == 0) {
            ui_draw_arrow(&right, &sp->cursor_color, 0);
        } else {
            ui_draw_arrow(&left, &sp->cursor_color, 2048);
        }
    }

    if (sp->mode == 2) {
        if (sp->list_kind != 10) {
            menu_equip_info_draw_item();
        } else {
            menu_equip_info_draw_magic();
        }
    } else {
        menu_equip_info_draw_slots();
    }

    if (menu_second_page == 0) {
        menu_equip_info_draw_stats();
    } else {
        menu_equip_info_draw_attributes();
    }

    menu_equip_info_draw_panels();
    menu_draw_background();
    gfx_end_frame();
}
