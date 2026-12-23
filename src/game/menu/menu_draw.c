/*
 * The pause menu pages: main, use item, attribute points, area info, options
 * and button config. Each page restarts the frame, draws its text, numbers
 * and icons with the primitives of ui/text.c and ui/ui_draw.c, frames itself
 * with ui_draw_window and darkens the world behind it (PAGE_END).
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
#include <kf/lib/countof.h>

/* Blink phase of the area list page's arrows (0..31). */
DATA(0x80087f34, 0x4, ".sdata")
static s32 area_info_blink = 0;

/* Closes a page: its frame, the end of the frame and the darkened world. */
#define PAGE_END()                    \
    ui_draw_window(16, 36, 288, 192); \
    gfx_flip();                       \
    menu_draw_backdrop();             \
    gfx_draw_ot()

/* The pause menu's main page. */
ADDRESS(0x80029b74, 0x65c)
void menu_main_draw(void) {
    u16 label_x[8] = { 37, 47, 20, 20, 30, 41, 34, 37 };
    DVECTOR row[4] = { { 196, 94 }, { 274, 94 }, { 172, 104 }, { 298, 104 } };
    CVECTOR lit[4] = { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 128, 64, 0, 0 }, { 128, 64, 0, 0 } };
    CVECTOR dim[4] = { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 64, 128, 0 }, { 0, 64, 128, 0 } };
    MenuScratch *sp;
    int i;
    int kind;
    int n;

    KF_PORT_HOOK(menu_screen, PORT_MENU_MAIN);
    gfx_begin_frame();
    sp = MENU_SCRATCH;
    sp->style[0].r = 72;
    sp->style[0].g = 72;
    sp->style[0].b = 72;
    sp->style[2].r = 98;
    sp->style[2].g = 66;
    sp->style[2].b = 48;
    sp->style[2].cd = 57;
    sp->style[0].cd = 57;
    for (i = 0; i < 11; i++) {
        ui_draw_text(MESSAGE(i), 24, i * 16 + 48, &sp->style[0]);
    }

    if (viewer.status_flags & STATUS_POISON) {
        ui_draw_text(MESSAGE(MSG_STATUS_POISON), 106, 112, &sp->style[0]);
    } else if (viewer.status_flags & STATUS_PARALYZE) {
        ui_draw_text(MESSAGE(MSG_STATUS_PARALYZE), 93, 112, &sp->style[0]);
    } else if (viewer.status_flags & STATUS_DARK) {
        ui_draw_text(MESSAGE(MSG_STATUS_DARK), 119, 112, &sp->style[0]);
    } else if (viewer.status_flags & STATUS_SLOW) {
        ui_draw_text(MESSAGE(MSG_STATUS_SLOW), 119, 112, &sp->style[0]);
    } else if (viewer.status_flags & STATUS_CURSED) {
        ui_draw_text(MESSAGE(MSG_STATUS_CURSED), 106, 112, &sp->style[0]);
    } else {
        ui_draw_text(MESSAGE(MSG_STATUS_NORMAL), 106, 112, &sp->style[0]);
    }

    if (viewer.equipment[EQUIP_SLOT_LEFT_HAND] != EQUIP_NONE &&
            vis_table_c.types[viewer.equipment[EQUIP_SLOT_LEFT_HAND]].kind2 >= 9) {
        kind = vis_table_c.types[viewer.equipment[EQUIP_SLOT_LEFT_HAND]].kind2;
        n = 0;
        if (kind - 9 == 2) {
            n = 14;
        }

        ui_draw_text(MESSAGE(MSG_ELEMENTS - 9 + kind), 119 - n, 208, &sp->style[0]);
    } else {
        ui_draw_text(MESSAGE(MSG_ELEMENT_NONE), 119, 208, &sp->style[0]);
    }

    for (i = 0; i < ARRAY_COUNT(label_x); i++) {
        ui_draw_text(MESSAGE(MSG_PAUSE_ROWS + i), label_x[i] + 172, i * 16 + 90, &sp->style[2]);
    }

    ui_draw_number_fixed(viewer.hp | DIGITS(4), 78, 48, &sp->style[0]);
    i = 0;
    ui_draw_glyph(15, 106, 48, &sp->style[0]);
    ui_draw_number_fixed(viewer.max_hp | DIGITS(4), 120, 48, &sp->style[0]);
    ui_draw_number_fixed(viewer.mp | DIGITS(4), 78, 64, &sp->style[0]);
    ui_draw_glyph(15, 106, 64, &sp->style[0]);
    ui_draw_number_fixed(viewer.max_mp | DIGITS(4), 120, 64, &sp->style[0]);
    ui_draw_number_fixed(viewer.sp_total | DIGITS(4), 78, 80, &sp->style[0]);
    ui_draw_glyph(15, 106, 80, &sp->style[0]);
    ui_draw_number_fixed(4921 | DIGITS(4), 120, 80, &sp->style[0]);
    ui_draw_number_fixed(inventory.counts[266].count | DIGITS(3), 127, 96, &sp->style[0]);
    ui_draw_number_fixed(viewer.magic_attack_left | DIGITS(3), 127, 128, &sp->style[0]);
    ui_draw_number_fixed(viewer.magic_attack_right | DIGITS(3), 127, 144, &sp->style[0]);
    ui_draw_number_fixed(viewer.weapon_attack[0] | DIGITS(3), 127, 160, &sp->style[0]);
    ui_draw_number_fixed(viewer.weapon_attack[1] | DIGITS(3), 127, 176, &sp->style[0]);
    ui_draw_number_fixed(viewer.weapon_attack[2] | DIGITS(3), 127, 192, &sp->style[0]);
    sp->tex_pos.vx = 622;
    sp->tex_pos.vy = 416;
    sp->clut_pos.vx = 544;
    sp->clut_pos.vy = 511;
    sp->rect.x = 196;
    sp->rect.y = 54;
    sp->rect.w = 72;
    sp->rect.h = 24;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 1);
    for (; i < MENU_ROWS; i++) {
        if (i == (s16)sp->main_row) {
            ui_draw_gouraud_quad(row, lit, 1);
        } else {
            ui_draw_gouraud_quad(row, dim, 1);
        }

        row[0].vy += 16;
        row[1].vy += 16;
        row[2].vy += 16;
        row[3].vy += 16;
    }

    ui_add_draw_mode(0, 0, 0);
    PAGE_END();
}

/* A scrolling list page (five rows of icon, name and count). */
ADDRESS(0x8002a1d0, 0x3d4)
void menu_use_item_draw(void) {
    MenuScratch *sp = MENU_SCRATCH;
    int id = sp->state.page_list.entries[sp->scroll + sp->cursor];
    int entry;
    int rows;
    int i;
    int red, green;

    KF_PORT_HOOK(menu_focus, PORT_FOCUS_USE_ITEM, id);
    gfx_begin_frame();
    KF_PORT_HOOK(menu_screen, PORT_MENU_USE_ITEM);
    sp->style[0].r = sp->style[4].r = 72;
    sp->style[0].g = sp->style[4].g = 72;
    sp->style[0].b = sp->style[4].b = 72;
    sp->style[2].r = 98;
    sp->style[2].g = 66;
    sp->style[2].b = 48;
    sp->style[2].cd = 57;
    sp->style[0].cd = 57;
    sp->style[4].cd = 41;
    if (sp->blink_phase < 16) {
        sp->blink_level = 8 - sp->blink_phase;
    } else {
        sp->blink_level = sp->blink_phase - 24;
    }

    sp->cursor_rect.x = 23;
    sp->cursor_rect.w = 276;
    red = (u8)sp->blink_level * 4 + 96;
    sp->cursor_color.b = 0;
    green = (u8)sp->blink_level * 2 + 48;
    sp->cursor_rect.h = 26;
    sp->cursor_color.r = red;
    sp->cursor_color.g = green;
    sp->cursor_rect.y = sp->cursor * 26 + 69;
    ui_draw_rect_outline(&sp->cursor_rect, &sp->cursor_color, 257, 1);
    ui_add_draw_mode(1, 0, 0);
    sp->image_rect.x = 24;
    sp->image_rect.y = 70;
    sp->image_rect.w = 24;
    sp->image_rect.h = 24;
    rows = 5;
    if (sp->state.page_list.count < 6) {
        rows = sp->state.page_list.count;
    }

    sp->style[0].cd |= 0x80;
    if (sp->cursor < rows) {
        ui_draw_text(ITEM_DESCRIPTION(sp->state.page_list.messages, STAT_ITEM_NAMES, id), 32, 208,
                &sp->style[0]);
    }

    for (i = 0; i < rows; i++) {
        entry = sp->state.page_list.entries[sp->scroll + i];
        ui_draw_text(ITEM_NAME(sp->state.page_list.messages, STAT_ITEM_NAMES, entry), 54,
                i * 26 + 76, &sp->style[0]);
        ui_draw_number(inventory.counts[entry].count | DIGITS(2), 274, i * 26 + 76, &sp->style[4]);
        ui_draw_image(
                &sp->image_rect, &sp->state.page_list.icons[(sp->scroll + i) % 5], NULL, NULL, 16);
        sp->image_rect.y += 26;
    }

    sp->clut_pos.vx = 544;
    sp->clut_pos.vy = 511;
    sp->rect.x = 70;
    sp->rect.y = 44;
    sp->rect.w = 35;
    sp->rect.h = 16;
    sp->tex_pos.vx = 624;
    sp->tex_pos.vy = 448;
    sp->style[0].cd &= 0x7f;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
    sp->tex_pos.vx = 633;
    sp->rect.x = 32;
    sp->tex_pos.vy = 448;
    sp->rect.w = 30;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
    PAGE_END();
}

/* The attribute point screen: seven rows of two columns. */
ADDRESS(0x8002a5a4, 0x3b0)
void menu_attribute_points_draw(void) {
    MenuScratch *sp;
    CVECTOR *left, *left_num, *right, *right_num;
    int i;

    KF_PORT_HOOK(menu_screen, PORT_MENU_SOUL_POD);
    gfx_begin_frame();
    sp = MENU_SCRATCH;
    KF_PORT_HOOK(menu_focus, PORT_FOCUS_SOUL_POD, sp->state.stats.selected);
    sp->style[0].r = sp->style[4].r = 42;
    sp->style[0].g = sp->style[4].g = 42;
    sp->style[0].b = sp->style[4].b = 42;
    sp->style[2].r = sp->style[6].r = 98;
    sp->style[2].g = sp->style[6].g = 66;
    sp->style[2].b = sp->style[6].b = 48;
    sp->style[2].cd = 57;
    sp->style[0].cd = 57;
    sp->style[6].cd = 41;
    sp->style[4].cd = 41;
    sp->rect.y = 70;
    sp->rect.w = 10;
    sp->rect.h = 10;
    sp->tex_pos.vx = 597;
    sp->tex_pos.vy = 433;
    sp->clut_pos.vx = 544;
    sp->clut_pos.vy = 502;
    for (i = 0; i < 7; i++) {
        if (sp->state.stats.selected == i) {
            left = &sp->style[2];
            left_num = &sp->style[6];
        } else {
            left = &sp->style[0];
            left_num = &sp->style[4];
        }

        if (sp->state.stats.selected == i + 7) {
            right = &sp->style[2];
            right_num = &sp->style[6];
        } else {
            right = &sp->style[0];
            right_num = &sp->style[4];
        }

        ui_draw_text(MESSAGE(MSG_ATTR_STRENGTH + i), 46, i * 20 + 68, left);
        ui_draw_text(MESSAGE(MSG_ATTR_SPIRIT + i), 170, i * 20 + 68, right);
        ui_draw_number((sp->state.stats.base[0][i] + sp->state.stats.bonus[0][i]) | DIGITS(3), 108,
                i * 20 + 68, left_num);
        ui_draw_number((sp->state.stats.base[1][i] + sp->state.stats.bonus[1][i]) | DIGITS(3), 232,
                i * 20 + 68, right_num);
        sp->rect.x = 141;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, left, 3);
        sp->rect.x = 265;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, right, 3);
        sp->rect.y += 20;
    }

    sp->style[0].r = sp->style[4].r = 72;
    sp->style[0].g = sp->style[4].g = 72;
    sp->style[0].b = sp->style[4].b = 72;
    ui_draw_text(MESSAGE(MSG_REMAINING_SP), 56, 208, &sp->style[0]);
    ui_draw_number(sp->state.stats.value | DIGITS(2), 242, 208, &sp->style[4]);
    sp->clut_pos.vx = 544;
    sp->clut_pos.vy = 511;
    sp->rect.x = 70;
    sp->rect.y = 44;
    sp->rect.w = 76;
    sp->rect.h = 16;
    sp->tex_pos.vx = 621;
    sp->tex_pos.vy = 480;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
    sp->tex_pos.vx = 633;
    sp->tex_pos.vy = 448;
    sp->rect.x = 32;
    sp->rect.w = 30;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
    PAGE_END();
}

/* The area list page: visited areas and their completion, or the area summary. */
ADDRESS(0x8002a954, 0x994)
void menu_area_info_draw(void) {
    MenuScratch *sp = MENU_SCRATCH;
    u8 total[48] = {
        255,
        18,
        25,
        21,
        20,
        19,
        20,
        255,
        25,
        27,
        29,
        32,
        28,
        24,
        26,
        23,
        255,
        19,
        25,
        255,
        27,
        13,
        255,
        22,
        24,
        23,
        22,
        32,
        24,
        255,
        255,
        255,
        32,
        12,
        255,
        255,
        255,
        11,
        4,
        255,
        255,
        255,
        255,
        255,
        255,
        255,
        255,
        0,
    };
    CVECTOR arrow;
    RECT unused;
    RECT up = { 159, 130, 16, 8 };
    RECT next = { 296, 130, 16, 8 };
    RECT prev = { 23, 130, 16, 8 };
    RECT down = { 160, 130, 16, 8 };
    s16 name_x[42] = {
        0,
        42,
        35,
        42,
        35,
        28,
        21,
        21,
        42,
        21,
        35,
        35,
        14,
        14,
        28,
        0,
        35,
        42,
        0,
        35,
        28,
        0,
        28,
        42,
        21,
        42,
        7,
        42,
        0,
        0,
        0,
        35,
        21,
        0,
        0,
        0,
        35,
        42,
        0,
        42,
        0,
        0,
    };
    u32 time;
    int hours;
    int minutes;
    int i;
    int id;
    int level;

    KF_PORT_HOOK(menu_screen, PORT_MENU_AREA_INFO);
    gfx_begin_frame();
    if (area_info_blink < 16) {
        sp->blink_level = 8 - area_info_blink;
    } else {
        sp->blink_level = area_info_blink - 24;
    }

    sp->style[0].r = sp->style[4].r = 72;
    sp->style[0].g = sp->style[4].g = 72;
    sp->style[0].b = sp->style[4].b = 72;
    sp->style[2].r = sp->style[6].r = 98;
    sp->style[2].g = sp->style[6].g = 66;
    sp->style[2].b = sp->style[6].b = 48;
    sp->style[2].cd = 57;
    sp->style[0].cd = 57;
    sp->style[6].cd = 41;
    sp->style[4].cd = 41;
    sp->cursor_color.b = 0;
    sp->cursor_color.r = (u8)sp->blink_level * 4 + 96;
    sp->cursor_color.g = (u8)sp->blink_level * 4 + 48;
    if (area_info_list_shown != 0) {
        for (i = 0; i < ARRAY_COUNT(sp->state.map.ids); i++) {
            id = sp->state.map.ids[i];
            if (id >= 90) {
                if (id == 99) {
                    ui_draw_text(MESSAGE(MSG_WORLD_UNKNOWN), 53, i * 16 + 54, &sp->style[0]);
                } else if (id == sp->state.map.current) {
                    ui_draw_text(
                            MESSAGE(MSG_WORLD_NAMES - 90 + id), 53, i * 16 + 54, &sp->style[2]);
                } else {
                    ui_draw_text(
                            MESSAGE(MSG_WORLD_NAMES - 90 + id), 53, i * 16 + 54, &sp->style[0]);
                }
            } else if (id == 89) {
                ui_draw_text(MESSAGE(MSG_AREA_UNKNOWN), 67, i * 16 + 54, &sp->style[0]);
            } else if (id == area_state.area) {
                ui_draw_text(MESSAGE(MSG_AREA_NAMES + id), 67, i * 16 + 54, &sp->style[2]);
                ui_draw_number(game_progress.area_kills[sp->state.map.ids[i]] * 100 /
                                               total[sp->state.map.ids[i]] |
                                       DIGITS(3),
                        223, i * 16 + 54, &sp->style[6]);
                ui_draw_glyph(80, 256, i * 16 + 54, &sp->style[2]);
            } else {
                ui_draw_text(MESSAGE(MSG_AREA_NAMES + id), 67, i * 16 + 54, &sp->style[0]);
                ui_draw_number(game_progress.area_kills[sp->state.map.ids[i]] * 100 /
                                               total[sp->state.map.ids[i]] |
                                       DIGITS(3),
                        223, i * 16 + 54, &sp->style[4]);
                ui_draw_glyph(80, 256, i * 16 + 54, &sp->style[0]);
            }
        }
    } else {
        ui_draw_text(MESSAGE(MSG_AREA_INFO_LABELS), 72, 53, &sp->style[2]);
        for (i = 1; i < 5; i++) {
            ui_draw_text(MESSAGE(MSG_AREA_INFO_LABELS + i), 72, i * 30 + 63, &sp->style[2]);
        }

        if (sp->state.map.current != -1) {
            ui_draw_text(
                    MESSAGE(MSG_WORLD_NAMES - 90 + sp->state.map.current), 86, 66, &sp->style[0]);
            ui_draw_text(MESSAGE(MSG_AREA_NAMES + area_state.area), name_x[area_state.area] + 100,
                    79, &sp->style[0]);
        } else {
            ui_draw_text(MESSAGE(MSG_AREA_NAMES + area_state.area), 100, 73, &sp->style[0]);
        }

        ui_draw_number(viewer.cunes_found | DIGITS(3), 179, 107, &sp->style[4]);
        ui_draw_glyph(15, 213, 107, &sp->style[0]);
        ui_draw_number(99 | DIGITS(3), 221, 107, &sp->style[4]);
        ui_draw_number(viewer.items_found | DIGITS(3), 179, 138, &sp->style[4]);
        ui_draw_glyph(15, 213, 138, &sp->style[0]);
        ui_draw_number(265 | DIGITS(3), 221, 138, &sp->style[4]);
        ui_draw_number(viewer.creatures_killed | DIGITS(3), 179, 168, &sp->style[4]);
        ui_draw_glyph(15, 213, 168, &sp->style[0]);
        ui_draw_number(630 | DIGITS(3), 221, 168, &sp->style[4]);
        time = (u32)viewer.play_seconds / 60;
        minutes = time / 60;
        hours = minutes;
        minutes = time - hours * 60;
        ui_draw_number((u16)hours | DIGITS(2), 199, 198, &sp->style[4]);
        ui_draw_glyph(27, 224, 198, &sp->style[0]);
        ui_draw_number((u16)(minutes / 10) | DIGITS(1), 231, 198, &sp->style[4]);
        ui_draw_number((u16)(minutes % 10) | DIGITS(1), 241, 198, &sp->style[4]);
    }

    area_info_blink = (area_info_blink + 1) % 32;
    if (area_info_blink < 16) {
        level = 8 - (u16)area_info_blink;
    } else {
        level = (u16)area_info_blink - 24;
    }

    arrow.b = arrow.g = arrow.r = level * 4 + 96;
    if (area_info_list_shown != 0) {
        if (area_info_first_row != 0) {
            sp->rect.x = 160;
            sp->rect.y = 43;
            sp->rect.w = 16;
            sp->rect.h = 8;
            ui_draw_arrow(&sp->rect, &sp->cursor_color, 3072);
        }

        if (area_info_first_row != 25) {
            sp->rect.x = 160;
            sp->rect.y = 220;
            sp->rect.w = 16;
            sp->rect.h = 8;
            ui_draw_arrow(&sp->rect, &sp->cursor_color, 1024);
        }
    }

    sp->rect.x = 28;
    sp->rect.y = 48;
    sp->rect.w = 264;
    sp->rect.h = 168;
    sp->border_color.r = 80;
    sp->border_color.g = 88;
    sp->border_color.b = 96;
    if (area_info_list_shown != 0) {
        ui_draw_arrow(&prev, &sp->cursor_color, 2048);
    } else {
        ui_draw_arrow(&next, &sp->cursor_color, 0);
    }

    ui_add_draw_mode(1, 0, 0);
    ui_draw_rect_outline(&sp->rect, &sp->border_color, 257, 1);
    PAGE_END();
}

/*
 * The option page. `wash` is menu_draw_backdrop's {32, 32, 32}: GCC merged the
 * two constants.
 */
ADDRESS(0x8002b2e8, 0x564)
void menu_options_draw(void) {
    CVECTOR black = { 0 };
    CVECTOR shadow = { 24, 24, 24 };
    CVECTOR light = { 96, 96, 96 };
    CVECTOR wash = { 32, 32, 32 };
    DVECTOR row[4] = { { 48, 84 }, { 114, 84 }, { 32, 94 }, { 130, 94 } };
    CVECTOR lit[4] = { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 128, 64, 0, 0 }, { 128, 64, 0, 0 } };
    CVECTOR dim[4] = { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 64, 128, 0 }, { 0, 64, 128, 0 } };
    u16 label_x[6] = { 15, 12, 12, 19, 19, 5 };
    MenuScratch *sp;
    u8 *on;
    int i;
    int y;

    KF_PORT_HOOK(menu_screen, PORT_MENU_OPTIONS);
    gfx_begin_frame();
    y = 80;
    sp = MENU_SCRATCH;
    sp->style[0].r = 72;
    sp->style[0].g = 72;
    sp->style[0].b = 72;
    sp->style[2].r = 98;
    sp->style[2].g = 66;
    sp->style[2].b = 48;
    sp->style[3].r = 24;
    sp->style[3].g = 24;
    sp->style[3].b = 24;
    sp->style[3].cd = 57;
    sp->style[2].cd = 57;
    sp->style[0].cd = 57;
    sp->tex_pos.vx = 600;
    sp->tex_pos.vy = 416;
    sp->clut_pos.vx = 544;
    sp->clut_pos.vy = 511;
    sp->rect.y = 83;
    sp->rect.w = 5;
    sp->rect.h = 5;
    sp->rect.x = game_settings.sfx_volume * 83 / 63 + 180;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 0);
    sp->tex_pos.vx = 576;
    sp->rect.x = 176;
    sp->rect.y = 78;
    sp->rect.w = 96;
    sp->rect.h = 14;
    sp->tex_pos.vy = 416;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 1);
    for (i = 0; i < ARRAY_COUNT(label_x); y += 20, i++) {
        ui_draw_text(MESSAGE(MSG_OPTION_LABELS + i), label_x[i] + 32, y, &sp->style[2]);
    }

    for (on = &game_settings.walk_bob, i = 1; i < 5; on++, i++) {
        if (*on == 1) {
            ui_draw_text(MESSAGE(MSG_ON), 193, i * 20 + 80, &sp->style[2]);
            ui_draw_text(MESSAGE(MSG_OFF), 241, i * 20 + 80, &sp->style[3]);
        } else {
            ui_draw_text(MESSAGE(MSG_ON), 193, i * 20 + 80, &sp->style[3]);
            ui_draw_text(MESSAGE(MSG_OFF), 241, i * 20 + 80, &sp->style[2]);
        }
    }

    ui_draw_number_fixed(game_settings.sfx_volume | DIGITS(2), 280, 80, &sp->style[0]);
    ui_draw_text(MESSAGE(MSG_OPTION_HELP + sp->cursor), 64, 208, &sp->style[0]);
    sp->tex_pos.vx = 596;
    sp->tex_pos.vy = 448;
    sp->clut_pos.vx = 544;
    sp->clut_pos.vy = 511;
    sp->rect.x = 32;
    sp->rect.y = 44;
    sp->rect.w = 70;
    sp->rect.h = 16;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
    for (i = 0; i < 6; i++) {
        if (i == sp->cursor) {
            ui_draw_gouraud_quad(row, lit, 1);
        } else {
            ui_draw_gouraud_quad(row, dim, 1);
        }

        row[0].vy += 20;
        row[1].vy += 20;
        row[2].vy += 20;
        row[3].vy += 20;
    }

    ui_add_draw_mode(0, 0, 0);
    PAGE_END();
}

/*
 * A settings page: two columns of six labels (lit while their pad_state.buttons
 * bit is set in the page flags), twelve level gauges and two buttons
 * below them.
 * The button masks are read through a pointer set before each column's
 * loop (retail walks it; indexing the array directly keeps the label
 * positions from being strength-reduced).
 */
ADDRESS(0x8002b84c, 0x804)
void menu_button_config_draw(void) {
    DVECTOR row[4] = { { 48, 84 }, { 114, 84 }, { 32, 94 }, { 130, 94 } };
    CVECTOR lit[4] = { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 128, 64, 0, 0 }, { 128, 64, 0, 0 } };
    CVECTOR dim[4] = { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 64, 128, 0 }, { 0, 64, 128, 0 } };
    u16 label_x[14] = { 26, 36, 20, 16, 20, 16, 27, 20, 17, 20, 34, 16, 10, 37 };
    MenuScratch *sp;
    int i;
    u16 *mask;

    KF_PORT_HOOK(menu_screen, PORT_MENU_BUTTON_CONFIG);
    gfx_begin_frame();
    sp = MENU_SCRATCH;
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

    if (sp->scroll == 1) {
        sp->cursor_color.b = 0;
        lit[2].r += (u8)sp->blink_level * 8;
        lit[2].g += (u8)sp->blink_level * 4;
        lit[3].r += (u8)sp->blink_level * 8;
        lit[3].g += (u8)sp->blink_level * 4;
        sp->cursor_color.r = (u8)sp->blink_level * 4 + 96;
        sp->cursor_color.g = (u8)sp->blink_level * 2 + 48;
    } else {
        sp->cursor_color = sp->style[2];
    }

    mask = pad_state.buttons;
    for (i = 0; i < 6; i++) {
        if (mask[i] & sp->state.levels.flags) {
            ui_draw_text(
                    MESSAGE(MSG_BUTTON_FORWARD + i), label_x[i] + 32, i * 18 + 80, &sp->style[3]);
        } else {
            ui_draw_text(
                    MESSAGE(MSG_BUTTON_FORWARD + i), label_x[i] + 32, i * 18 + 80, &sp->style[2]);
        }
    }

    mask = &pad_state.buttons[PAD_ACTION_LOOK_UP];
    for (i = 0; i < 6; i++) {
        if (mask[i] & sp->state.levels.flags) {
            ui_draw_text(MESSAGE(MSG_BUTTON_LOOK_UP + i), label_x[i + 6] + 168, i * 18 + 80,
                    &sp->style[3]);
        } else {
            ui_draw_text(MESSAGE(MSG_BUTTON_LOOK_UP + i), label_x[i + 6] + 168, i * 18 + 80,
                    &sp->style[2]);
        }
    }

    sp->tex_pos.vy = 384;
    sp->clut_pos.vx = 544;
    for (i = 0; i < 12; i++) {
        sp->rect.x = i < 6 ? 138 : 274;
        sp->rect.y = i % 6 * 18 + 79;
        if (sp->state.levels.level[i] >= 8) {
            sp->tex_pos.vx = sp->state.levels.level[i] * 8 + 544;
            sp->rect.w = 32;
            sp->clut_pos.vy = 506;
            sp->rect.x -= 8;
        } else {
            sp->tex_pos.vx = sp->state.levels.level[i] * 4 + 576;
            sp->rect.w = 16;
            if (sp->state.levels.level[i] < 4) {
                sp->clut_pos.vy = 510 - sp->state.levels.level[i];
            } else {
                sp->clut_pos.vy = 506;
            }
        }

        sp->border_color.r = sp->border_color.g = sp->border_color.b =
                (u8)sp->blink_level * 4 - 128;
        if (i == sp->cursor && sp->scroll == 1) {
            ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, &sp->border_color, 0);
        } else {
            ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 0);
        }
    }

    sp->tex_pos.vx = 576;
    sp->tex_pos.vy = 432;
    sp->clut_pos.vx = 544;
    sp->clut_pos.vy = 511;
    sp->rect.x = 32;
    sp->rect.y = 44;
    sp->rect.w = 60;
    sp->rect.h = 16;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
    sp->tex_pos.vx = 590;
    sp->tex_pos.vy = 480;
    sp->clut_pos.vx = 544;
    sp->clut_pos.vy = 511;
    sp->rect.x = 96;
    sp->rect.y = 44;
    sp->rect.w = 120;
    sp->rect.h = 16;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
    ui_draw_text(MESSAGE(MSG_STANDARD_SET), label_x[12] + 48, 204, &sp->style[2]);
    ui_draw_text(MESSAGE(MSG_DONE), label_x[13] + 152, 204, &sp->style[2]);
    for (i = 0; i < 12; i++) {
        if (i == 6) {
            row[0].vx = 184;
            row[1].vx = 250;
            row[2].vx = 168;
            row[0].vy = row[1].vy = 84;
            row[3].vx = 266;
            row[2].vy = row[3].vy = 94;
        }

        if (i == sp->cursor) {
            ui_draw_gouraud_quad(row, lit, 1);
        } else {
            ui_draw_gouraud_quad(row, dim, 1);
        }

        row[0].vy += 18;
        row[1].vy += 18;
        row[2].vy += 18;
        row[3].vy += 18;
    }

    row[0].vx = 64;
    row[1].vx = 130;
    row[0].vy = row[1].vy = 208;
    row[2].vx = 48;
    row[3].vx = 146;
    row[2].vy = row[3].vy = 218;
    if (sp->cursor == 12) {
        ui_draw_gouraud_quad(row, lit, 1);
    } else {
        ui_draw_gouraud_quad(row, dim, 1);
    }

    ui_add_draw_mode(0, 0, 0);
    row[0].vx = 168;
    row[1].vx = 234;
    row[0].vy = row[1].vy = 208;
    row[2].vx = 152;
    row[3].vx = 250;
    row[2].vy = row[3].vy = 218;
    if (sp->cursor == 13) {
        ui_draw_gouraud_quad(row, lit, 1);
    } else {
        ui_draw_gouraud_quad(row, dim, 1);
    }

    ui_add_draw_mode(0, 0, 0);
    PAGE_END();
}
