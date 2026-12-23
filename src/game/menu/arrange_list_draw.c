/*
 * Drawing the arrange list screen: the detail panel of the id under the
 * cursor, the grids and menu_arrange_list_draw. Ends with
 * debug_pan_display, an unreferenced debug tool retail links here (with
 * its RAW_BUTTONS macro). Uses ST from <game/menu/equip_arrange_local.h>.
 * ST.EXE object st.arrange_list_draw.
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/cd/archives.h>
#include <game/core/memory.h>
#include <game/gfx/gfx.h>
#include <game/ui/text.h>
#include <game/menu/menu.h>
#include <game/world/vis.h>
#include <game/save/card.h>
#include <psyq/kernel.h>
#include <LIBETC.H>
#include <LIBSN.H>
#include <game/menu/arrange_list.h>
#include <game/input/pad.h>
#include <game/input/pad_buttons.h>
#include <kf/lib/countof.h>
#include <game/menu/equip_arrange_local.h>

SDATA(0x8008812c, 0x5c)

/*
 * The detail panel of the id under the cursor: its image (when the CD is
 * idle), its fourteen table C counts and its two figures.
 */
ADDRESS(0x80067624, 0x5c8)
void menu_arrange_list_draw_details(void) {
    MenuScratch *sp = MENU_SCRATCH;
    int text_x, text_y;
    s16 id;
    int i;
    s16 x, y;
    s16 selected;
    short none;
    int n, k;
    int j;
    u8 *count;
    CVECTOR *label, *value;
    u8 whole, tenths;

    if (ST.grid == 104) {
        x = 334;
        y = 9;
        text_x = 342;
        text_y = 135;
        sp->image_rect.w = 192;
        sp->image_rect.x = x;
        sp->image_rect.h = 124;
        sp->image_rect.y = y;
    } else {
        x = 10;
        y = 9;
        text_x = 18;
        text_y = 135;
        sp->image_rect.w = 192;
        sp->image_rect.x = x;
        sp->image_rect.h = 124;
        sp->image_rect.y = y;
    }

    none = 0;
    if (ST.grid == 104) {
        selected = sp->state.grid.hand_row + sp->cursor;
        none = sp->state.grid.hand_ids[selected] == -1;
        id = sp->state.grid.hand_ids[selected];
    } else {
        selected = sp->state.grid.bag_row + sp->cursor;
        id = sp->state.grid.bag_ids[selected];
        if (sp->state.grid.bag_ids[selected] == -1) {
            none = 1;
        }
    }

    KF_PORT_HOOK(menu_focus, PORT_FOCUS_ARRANGE, none ? -1 : id);
    if (!none) {
        if (!cd_queue_busy()) {
            sp->tex_pos.vx = 640;
            sp->tex_pos.vy = 0;
            ui_draw_image(&sp->image_rect, &sp->tex_pos, NULL, NULL, 16);
            sp->image_rect.w = 100;
            sp->tex_pos.vx = 832;
            sp->image_rect.x += 192;
            ui_draw_image(&sp->image_rect, &sp->tex_pos, NULL, NULL, 16);
        }

        n = 0;
        k = 2;
        count = vis_table_c.types[id].attributes;
        ui_number_narrow = 1;
        for (i = 0; i < 4; i++) {
            for (j = 0; j < 4; j++) {
                if (n == 14) {
                    goto done;
                }

                n++;
                if (*count) {
                    ui_draw_text(MESSAGE(MSG_HI_HAND + k), text_x - 4 + i * 72, text_y + j * 15,
                            &sp->style[0]);
                    ui_draw_number(*count | NUMBER_PLUS | DIGITS(3), text_x + i * 72 + 40,
                            text_y + j * 15, &sp->style[4]);
                }

                count++;
                k++;
            }

            if (n == 14) {
                break;
            }
        }

done:
        ui_number_narrow = 0;
        text_y += 60;
        if (vis_table_c.types[id].max_durability) {
            if (vis_table_c.types[id].durability < 4) {
                label = &sp->style[2];
                value = &sp->style[6];
            } else {
                label = &sp->style[0];
                value = &sp->style[4];
            }

            ui_draw_text(MESSAGE(MSG_HI_DURABILITY), text_x, text_y, label);
            ui_draw_number(
                    vis_table_c.types[id].durability | DIGITS(3), text_x + 70, text_y, value);
            ui_draw_glyph(14, text_x + 106, text_y, label);
            ui_draw_number(
                    vis_table_c.types[id].max_durability | DIGITS(3), text_x + 122, text_y, value);
        }

        text_y += 15;
        if (vis_table_c.types[id].weight) {
            whole = vis_table_c.types[id].weight * 100 / 454;
            tenths = vis_table_c.types[id].weight * 1000 / 454 - whole * 10;
            ui_draw_text(MESSAGE(MSG_HI_WEIGHT), text_x, text_y, &sp->style[0]);
            ui_draw_number(whole | DIGITS(3), text_x + 70, text_y, &sp->style[4]);
            ui_draw_glyph(18, text_x + 109, text_y, &sp->style[0]);
            ui_draw_number(tenths | DIGITS(1), text_x + 116, text_y, &sp->style[4]);
            ui_draw_glyph(53, text_x + 132, text_y, &sp->style[0]);
        }
    }

    ui_draw_panel(x, y, 296, 222);
}

/*
 * Draws one grid (104 or 98): the cursor bar, the scroll arrows and bar, the
 * header image and eleven rows of names, the held range highlighted.
 */
ADDRESS(0x80067bec, 0x66c)
void menu_arrange_list_draw_list(u8 grid) {
    MenuScratch *sp = MENU_SCRATCH;
    RECT unused5;
    CVECTOR unused0 = { 96, 96, 96 };
    RECT bar;
    RECT unused1;
    RECT unused2;
    RECT unused3 = { 314, 119, 16, 8 };
    RECT unused4 = { 625, 119, 16, 8 };
    RECT up0 = { 26, 28, 24, 8 };
    RECT down0 = { 26, 216, 24, 8 };
    RECT knob0 = { 16, 35, 10, 3 };
    RECT up1 = { 612, 28, 24, 8 };
    RECT down1 = { 612, 216, 24, 8 };
    RECT knob1 = { 611, 35, 10, 3 };
    CVECTOR knob = { 40, 40, 48 };
    int i;
    int idx;
    s16 id;
    CVECTOR *color;
    int x, y;
    int row;

    if (ST.grid == 104) {
        sp->cursor_rect.x = 26;
        sp->cursor_rect.y = sp->cursor * 16 + 33;
    } else {
        sp->cursor_rect.x = 340;
        sp->cursor_rect.y = sp->cursor * 16 + 33;
    }

    sp->cursor_rect.w = 270;
    sp->cursor_rect.h = 15;
    ui_draw_rect_outline(&sp->cursor_rect, &sp->cursor_color, 513, 1);
    if (grid == 104) {
        if (sp->state.grid.hand_row > 0) {
            ui_draw_arrow(&up0, &sp->cursor_color, 3072);
        }

        if (sp->state.grid.hand_row < 303) {
            ui_draw_arrow(&down0, &sp->cursor_color, 1024);
        }
    } else {
        if (sp->state.grid.bag_row > 0) {
            ui_draw_arrow(&up1, &sp->cursor_color, 3072);
        }

        if (sp->state.grid.bag_row < 303) {
            ui_draw_arrow(&down1, &sp->cursor_color, 1024);
        }
    }

    if (grid == 104) {
        knob0.y = sp->state.grid.hand_row * 173 / 303 + 35;
        ui_fill_rect(&knob0, &knob, 1);
        ui_add_draw_mode(1, 0, 0);
        bar.x = knob0.x - 2;
        bar.y = knob0.y - 1;
        bar.w = knob0.w;
        bar.h = knob0.h;
    } else {
        knob1.y = sp->state.grid.bag_row * 173 / 303 + 35;
        ui_fill_rect(&knob1, &knob, 1);
        ui_add_draw_mode(1, 0, 0);
        bar.x = knob1.x - 2;
        bar.y = knob1.y - 1;
        bar.w = knob1.w;
        bar.h = knob1.h;
    }

    ui_fill_rect(&bar, &knob, 1);
    ui_add_draw_mode(2, 0, 0);
    if (grid == 104) {
        sp->rect.x = 60;
        sp->rect.y = 12;
        sp->rect.w = 196;
        sp->rect.h = 16;
        sp->tex_pos.vx = 896;
        sp->tex_pos.vy = 448;
        sp->clut_pos.vx = 544;
        sp->clut_pos.vy = 502;
    } else {
        sp->rect.x = 384;
        sp->rect.y = 12;
        sp->rect.w = 196;
        sp->rect.h = 16;
        sp->tex_pos.vx = 896;
        sp->tex_pos.vy = 464;
        sp->clut_pos.vx = 544;
        sp->clut_pos.vy = 502;
    }

    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
    {
        CVECTOR held = { 0, 128, 128, 201 };
        CVECTOR empty = { 0, 96, 96, 201 };
        RECT box;

        if (grid == 104) {
            x = 28;
            y = 35;
        } else {
            x = 342;
            y = 35;
        }

        sp->style[0].cd |= 0x80;
        for (i = 0; i < 11; i++) {
            if (grid == 104) {
                row = sp->state.grid.hand_row + i;
                id = sp->state.grid.hand_ids[row];
                idx = row;
            } else {
                row = sp->state.grid.bag_row + i;
                id = sp->state.grid.bag_ids[row];
                idx = row;
            }

            color = &sp->style[0];
            if (grid == ST.grid && ST.range_held && idx >= ST.range_start && idx <= ST.range_end) {
                color = &held;
                if (id == -1) {
                    box.x = x;
                    box.y = y + i * 16;
                    box.w = 266;
                    box.h = 12;
                    ui_fill_rect(&box, &empty, 0);
                }
            } else {
                color = &sp->style[0];
            }

            if (id != -1) {
                ui_draw_text(ITEM_NAME(sp->state.grid.messages, STAT_ITEM_NAMES_HIGH_RES, id), x,
                        y + i * 16, color);
            }
        }

        sp->style[0].cd &= 0x7f;
    }
    if (grid == 104) {
        ui_draw_panel(10, 9, 296, 222);
    } else {
        ui_draw_panel(334, 9, 296, 222);
    }
}

/* Draws the screen: the text colours, the cursor blink, one grid with its
 * detail panel or both grids, and the arrow toward the current grid. */
ADDRESS(0x80068258, 0x1e8)
void menu_arrange_list_draw(void) {
    RECT arrow = { 319, 110, 24, 16 };
    CVECTOR color = { 16, 48, 16, 0 };
    MenuScratch *sp;

    KF_PORT_HOOK(menu_screen, PORT_MENU_ARRANGE_LIST);
    gfx_begin_frame();
    sp = MENU_SCRATCH;
    sp->style[3].r = sp->style[7].r = 96;
    sp->style[3].g = sp->style[7].g = sp->style[3].b = sp->style[7].b = 48;
    sp->style[0].b = sp->style[4].b = sp->style[0].g = sp->style[4].g = sp->style[0].r =
            sp->style[4].r = 96;
    sp->style[2].r = sp->style[6].r = 98;
    sp->style[2].g = sp->style[6].g = 66;
    sp->style[2].b = sp->style[6].b = 48;
    sp->style[0].cd = sp->style[2].cd = sp->style[3].cd = 73;
    sp->style[4].cd = sp->style[6].cd = sp->style[7].cd = 49;
    if (MENU_SCRATCH->blink_phase < 16) {
        sp->blink_level = 8 - MENU_SCRATCH->blink_phase;
    } else {
        sp->blink_level = MENU_SCRATCH->blink_phase - 24;
    }

    sp->cursor_color.b = 0;
    sp->cursor_color.r = (u8)sp->blink_level * 4 + 96;
    sp->cursor_color.g = (u8)sp->blink_level * 2 + 48;
    if (sp->mode & 0x8000) {
        menu_draw_button_prompt();
    }

    if (sp->mode & 0x1) {
        KF_PORT_HOOK(menu_focus, PORT_FOCUS_ARRANGE,
                ST.grid == 104 ? sp->state.grid.hand_ids[sp->state.grid.hand_row + sp->cursor]
                               : sp->state.grid.bag_ids[sp->state.grid.bag_row + sp->cursor]);
        menu_arrange_list_draw_list(104);
        menu_arrange_list_draw_list(98);
    } else {
        menu_arrange_list_draw_list(ST.grid == 104 ? 104 : 98);
        menu_arrange_list_draw_details();
    }

    if (ST.grid == 104) {
        ui_draw_arrow(&arrow, &color, 0);
    } else {
        ui_draw_arrow(&arrow, &color, 2048);
    }

    ui_add_draw_mode(1, 0, 0);
    menu_draw_background();
    gfx_end_frame();
}

/* The pad's button word (active low) read as one volatile halfword at its
 * own address; retail forms that address directly in each load. */
#define RAW_BUTTONS (*(volatile s16 *)&pad_buffers.buttons)

/*
 * Unreferenced debug tool: shows the other frame buffer and moves the
 * display area with the face buttons (triangle, cross, square, circle as
 * up, down, left, right; raw pad bits, active low) until START is pressed,
 * polling the host debugger each frame; then restores it.
 */
ADDRESS(0x80068440, 0x214)
void debug_pan_display(void) {
    RECT saved;
    DISPENV *disp;
    DRAWENV *draw;
    int bits;

    world_state.draw[0].isbg = 0;
    world_state.draw[1].isbg = 0;
    world_state.frame = world_state.frame == 0;
    DrawSync(0);
    VSync(0);
    PutDispEnv(&world_state.disp[world_state.frame]);
    PutDrawEnv(&world_state.draw[world_state.frame]);
    disp = &world_state.disp[world_state.frame];
    draw = &world_state.draw[world_state.frame];
    copy_words(&saved, &disp->disp, WORD_COUNT(RECT));
    while (!(RAW_BUTTONS & PAD_BUTTON_START))
        ;

    for (;;) {
        bits = ~RAW_BUTTONS;
        if (bits & 0x2000) {
            disp->disp.x += 4;
        }

        if (bits & 0x8000) {
            disp->disp.x -= 4;
        }

        if (bits & 0x1000) {
            disp->disp.y -= 4;
        }

        if (bits & 0x4000) {
            disp->disp.y += 4;
        }

        if (bits & 0x8) {
            break;
        }

        disp->disp.x &= 0x3ff;
        disp->disp.y &= 0x1ff;
        VSync(0);
        PutDispEnv(disp);
        PutDrawEnv(draw);
        pollhost();
    }

    while (!(RAW_BUTTONS & PAD_BUTTON_START))
        ;

    copy_words(&disp->disp, &saved, WORD_COUNT(RECT));
    world_state.draw[0].isbg = 1;
    world_state.draw[1].isbg = 1;
}
