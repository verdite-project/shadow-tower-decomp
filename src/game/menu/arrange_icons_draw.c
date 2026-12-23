/*
 * The arrange screen: the hand and bag grids, the caption, the item details,
 * the button prompt and menu_arrange_icons_draw.
 * Part of ST.EXE object st.render (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/cd/archives.h>
#include <game/gfx/gfx.h>
#include <game/world/vis.h>
#include <game/menu/menu.h>
#include <game/ui/text.h>

/*
 * The id grid's left block: the cursor cell, scroll arrows and a position
 * bar, the header, and five rows of four cell images from the first row
 * shown, wrapping after twenty.
 */
ADDRESS(0x80030be4, 0x3bc)
void menu_arrange_icons_draw_hand(void) {
    RECT unused;
    CVECTOR light = { 96, 96, 96 };
    RECT up = { 26, 40, 24, 8 };
    RECT down = { 26, 188, 24, 8 };
    RECT bar = { 20, 47, 16, 3 };
    CVECTOR shade = { 40, 40, 48 };
    RECT edge;
    RECT unused2;
    MenuScratch *sp = MENU_SCRATCH;
    int step_x = 64;
    int step_y = 32;
    short column;
    int cell;
    int row, col;

    column = sp->cursor % 8;
    if (column < 4) {
        sp->cursor_rect.x = column * 64 + 50;
        sp->cursor_rect.y = sp->cursor / 8 * 32 + 35;
        sp->cursor_rect.w = 56;
        sp->cursor_rect.h = 28;
        ui_draw_rect_outline(&sp->cursor_rect, &sp->cursor_color, 513, 1);
    }

    if (sp->state.grid.hand_row > 0) {
        ui_draw_arrow(&up, &sp->cursor_color, 3072);
    }

    if (sp->state.grid.hand_row < 73) {
        ui_draw_arrow(&down, &sp->cursor_color, 1024);
    }

    bar.y = sp->state.grid.hand_row * 136 / 74 + 47;
    ui_fill_rect(&bar, &shade, 1);
    ui_add_draw_mode(1, 0, 0);
    edge.x = bar.x - 2;
    edge.y = bar.y - 1;
    edge.w = bar.w;
    edge.h = bar.h;
    ui_fill_rect(&edge, &shade, 1);
    ui_add_draw_mode(2, 0, 0);
    sp->rect.x = 60;
    sp->rect.y = 12;
    sp->rect.w = 196;
    sp->rect.h = 16;
    sp->tex_pos.vx = 896;
    sp->tex_pos.vy = 448;
    sp->clut_pos.vx = 544;
    sp->clut_pos.vy = 502;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
    cell = sp->state.grid.hand_row * 4 % 20;
    sp->image_rect.y = 35;
    sp->image_rect.w = 56;
    sp->image_rect.h = 28;
    for (row = 0; row < 5; row++) {
        sp->image_rect.x = 50;
        for (col = 0; col < 4; col++) {
            ui_draw_image(&sp->image_rect, &sp->state.grid.cell_tex[cell], NULL, NULL, 16);
            cell = (cell + 1) % 20;
            sp->image_rect.x += step_x;
        }

        sp->image_rect.y += step_y;
    }

    ui_draw_panel(10, 9, 296, 188);
}

/* The id grid's right block, as menu_arrange_icons_draw_hand for the second id table. */
ADDRESS(0x80030fa0, 0x3d8)
void menu_arrange_icons_draw_bag(void) {
    RECT unused;
    CVECTOR light = { 96, 96, 96 };
    RECT up = { 612, 40, 24, 8 };
    RECT down = { 612, 188, 24, 8 };
    RECT bar = { 606, 47, 16, 3 };
    CVECTOR shade = { 40, 40, 48 };
    RECT edge;
    RECT unused2;
    MenuScratch *sp = MENU_SCRATCH;
    int step_x = 64;
    int step_y = 32;
    short column;
    int cell;
    int row, col;

    column = sp->cursor % 8;
    if (column >= 4) {
        sp->cursor_rect.x = column * 64 + 82;
        sp->cursor_rect.y = sp->cursor / 8 * 32 + 35;
        sp->cursor_rect.w = 56;
        sp->cursor_rect.h = 28;
        ui_draw_rect_outline(&sp->cursor_rect, &sp->cursor_color, 513, 1);
    }

    if (sp->state.grid.bag_row > 0) {
        ui_draw_arrow(&up, &sp->cursor_color, 3072);
    }

    if (sp->state.grid.bag_row < 73) {
        ui_draw_arrow(&down, &sp->cursor_color, 1024);
    }

    bar.y = sp->state.grid.bag_row * 136 / 74 + 47;
    ui_fill_rect(&bar, &shade, 1);
    ui_add_draw_mode(1, 0, 0);
    edge.x = bar.x - 2;
    edge.y = bar.y - 1;
    edge.w = bar.w;
    edge.h = bar.h;
    ui_fill_rect(&edge, &shade, 1);
    ui_add_draw_mode(2, 0, 0);
    sp->rect.x = 384;
    sp->rect.y = 12;
    sp->rect.w = 196;
    sp->rect.h = 16;
    sp->tex_pos.vx = 896;
    sp->tex_pos.vy = 464;
    sp->clut_pos.vx = 544;
    sp->clut_pos.vy = 502;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
    cell = sp->state.grid.bag_row * 4 % 20;
    sp->image_rect.y = 35;
    sp->image_rect.w = 56;
    sp->image_rect.h = 28;
    for (row = 0; row < 5; row++) {
        sp->image_rect.x = 338;
        for (col = 0; col < 4; col++) {
            ui_draw_image(&sp->image_rect, &sp->state.grid.cell_tex[cell + 20], NULL, NULL, 16);
            cell = (cell + 1) % 20;
            sp->image_rect.x += step_x;
        }

        sp->image_rect.y += step_y;
    }

    ui_draw_panel(334, 9, 296, 188);
}

/*
 * The id grid's detail panels: the name and figures
 * of the id under the grid cursor, and its table C counts.
 */

ADDRESS(0x80031378, 0x2fc)
void menu_arrange_icons_draw_caption(void) {
    MenuScratch *sp = MENU_SCRATCH;
    int id;
    short column;

    column = sp->cursor % 8;
    if (column < 4) {
        id = sp->state.grid.hand_ids[(sp->state.grid.hand_row + sp->cursor / 8) * 4 + column];
    } else {
        id = sp->state.grid.bag_ids[(sp->state.grid.bag_row + sp->cursor / 8) * 4 + column - 4];
    }

    KF_PORT_HOOK(menu_focus, PORT_FOCUS_ARRANGE, id);
    sp->style[0].cd |= 0x80;
    if (id != -1) {
        ui_draw_text(ITEM_NAME(sp->state.grid.messages, STAT_ITEM_NAMES_HIGH_RES, id), 18, 202,
                &sp->style[0]);
    }

    sp->style[0].cd &= 0x7f;
    if (id != -1) {
        if (vis_table_c.types[id].max_durability) {
            ui_draw_text(MESSAGE(MSG_HI_DURABILITY), 74, 215, &sp->style[0]);
            ui_draw_number(vis_table_c.types[id].durability | DIGITS(3), 138, 215, &sp->style[4]);
            ui_draw_glyph(14, 174, 215, &sp->style[0]);
            ui_draw_number(
                    vis_table_c.types[id].max_durability | DIGITS(3), 190, 215, &sp->style[4]);
        }

        if (vis_table_c.types[id].weight) {
            ui_draw_text(MESSAGE(MSG_HI_WEIGHT), 250, 215, &sp->style[0]);
            menu_figure_whole = vis_table_c.types[id].weight * 100 / 454;
            menu_figure_tenths = vis_table_c.types[id].weight * 1000 / 454;
            ui_draw_number(menu_figure_whole | DIGITS(3), 300, 215, &sp->style[4]);
            ui_draw_glyph(18, 339, 215, &sp->style[0]);
            ui_draw_number((u16)(menu_figure_tenths - menu_figure_whole * 10) | DIGITS(1), 346, 215,
                    &sp->style[4]);
            ui_draw_glyph(53, 362, 215, &sp->style[0]);
        }
    }

    ui_draw_panel(10, 198, 620, 34);
}

/*
 * The id grid's detail panel: the panel sits on the side away from the
 * selected column, and lists the selected id's fourteen counts in columns
 * of four.
 */
ADDRESS(0x80031674, 0x334)
void menu_arrange_icons_draw_details(void) {
    MenuScratch *sp = MENU_SCRATCH;
    int text_y;
    int i;
    short x, y;
    int name_x;
    int count_x;
    short column;
    short index;
    short id;
    int none;
    u8 *count;
    int n, k, j;

    if ((short)(sp->cursor % 8) < 4) {
        x = 334;
        y = 9;
        text_y = 135;
        count_x = 342;
        sp->image_rect.x = x;
        sp->image_rect.y = y;
        sp->image_rect.w = 192;
        sp->image_rect.h = 124;
    } else {
        x = 10;
        y = 9;
        text_y = 135;
        count_x = 18;
        sp->image_rect.x = x;
        sp->image_rect.y = y;
        sp->image_rect.w = 192;
        sp->image_rect.h = 124;
    }

    none = 0;
    column = sp->cursor % 8;
    if (column < 4) {
        index = (sp->state.grid.hand_row + sp->cursor / 8) * 4;
        index += column;
        id = sp->state.grid.hand_ids[index];
        if (sp->state.grid.hand_ids[index] == -1) {
            none = 1;
        }
    } else {
        index = (sp->state.grid.bag_row + sp->cursor / 8) * 4 - 4;
        index += column;
        id = sp->state.grid.bag_ids[index];
        if (sp->state.grid.bag_ids[index] == -1) {
            none = 1;
        }
    }

    KF_PORT_HOOK(menu_focus, PORT_FOCUS_ARRANGE, (short)none ? -1 : id);
    /* The flag is tested as a short (retail copies it to a temporary first). */
    if (!(short)none) {
        sp->tex_pos.vx = 640;
        sp->tex_pos.vy = 0;
        ui_draw_image(&sp->image_rect, &sp->tex_pos, 0, 0, 16);
        sp->image_rect.w = 100;
        sp->tex_pos.vx = 832;
        sp->image_rect.x += 192;
        ui_draw_image(&sp->image_rect, &sp->tex_pos, 0, 0, 16);
        n = 0;
        k = 2;
        count = vis_table_c.types[id].attributes;
        for (i = 0, name_x = count_x; i < 4; i++) {
            int label_x;
            int value_x;

            for (j = 0, label_x = name_x, value_x = name_x + 42; j < 4; j++) {
                if (n == 14) {
                    goto done;
                }

                n++;
                if (*count) {
                    ui_draw_text(MESSAGE(MSG_HI_HAND + k), label_x, text_y + j * 15, &sp->style[0]);
                    ui_draw_number(*count | NUMBER_PLUS | DIGITS(3), value_x, text_y + j * 15,
                            &sp->style[4]);
                }

                count++;
                k++;
            }

            if (n == 14) {
                break;
            }

            name_x += 70;
        }
    }

done:
    ui_draw_panel(x, y, 296, 188);
}

/* A two-tile emblem with its caption in a framed panel. */
ADDRESS(0x800319a8, 0x144)
void menu_draw_button_prompt(void) {
    CVECTOR light = { 96, 96, 96 };
    CVECTOR grey = { 80, 80, 80 };
    MenuScratch *sp = MENU_SCRATCH;

    sp->tex_pos.vx = 896;
    sp->tex_pos.vy = 480;
    sp->clut_pos.vx = 544;
    sp->clut_pos.vy = 503;
    sp->image_rect.w = 32;
    sp->image_rect.h = 16;
    sp->image_rect.x = 353;
    sp->image_rect.y = 168;
    ui_draw_image(&sp->image_rect, &sp->tex_pos, &sp->clut_pos, NULL, 0);
    sp->tex_pos.vx = 904;
    sp->clut_pos.vy = 504;
    sp->image_rect.x = 232;
    sp->image_rect.y = 168;
    ui_draw_image(&sp->image_rect, &sp->tex_pos, &sp->clut_pos, NULL, 0);
    ui_draw_text(MESSAGE(MSG_HI_MOVE_PROMPT), 188, 150, &sp->style[0]);
    ui_draw_panel(168, 144, 319, 44);
}

/*
 * The id grid screen frame, a VRAM clear and a framed panel.
 */

/*
 * Draws the id grid: both column blocks while the 0x1 page bit is set,
 * otherwise the block under the cursor with its detail panel.
 */
ADDRESS(0x80031aec, 0x210)
void menu_arrange_icons_draw(void) {
    MenuScratch *sp = MENU_SCRATCH;
    RECT arrow = { 319, 110, 24, 16 };
    CVECTOR color = { 16, 48, 16, 0 };

    KF_PORT_HOOK(menu_screen, PORT_MENU_ARRANGE_ICONS);
    gfx_begin_frame();
    sp->style[0].r = sp->style[4].r = 96;
    sp->style[0].g = sp->style[4].g = 96;
    sp->style[0].b = sp->style[4].b = 96;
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
    if (sp->mode & 0x8000) {
        menu_draw_button_prompt();
    }

    ui_number_narrow = 1;
    if (sp->mode & 0x1) {
        menu_arrange_icons_draw_hand();
        menu_arrange_icons_draw_bag();
    } else {
        if ((short)(sp->cursor % 8) < 4) {
            menu_arrange_icons_draw_hand();
        } else {
            menu_arrange_icons_draw_bag();
        }

        menu_arrange_icons_draw_details();
    }

    ui_number_narrow = 0;
    if ((short)(sp->cursor % 8) < 4) {
        ui_draw_arrow(&arrow, &color, 0);
    } else {
        ui_draw_arrow(&arrow, &color, 2048);
    }

    ui_add_draw_mode(1, 0, 0);
    menu_arrange_icons_draw_caption();
    menu_draw_background();
    gfx_end_frame();
}
