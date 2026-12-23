/*
 * Drawing the equipment screen: the frame, the cursor, the item panel,
 * the slot list, the magic list, the backdrop and menu_equip_draw. Uses
 * EQ from <game/menu/equip_arrange_local.h>.
 * Part of ST.EXE object st.menu_equip_arrange (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <kf/lib/abi.h>
#include <kf/lib/port_magic.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/cd/archives.h>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <game/effect/effect.h>
#include <game/ui/text.h>
#include <game/menu/menu.h>
#include <game/world/vis.h>
#include <game/menu/equip.h>
#include <psyq/kernel.h>
#include <game/menu/equip_arrange_local.h>

/* The title image and frame; the screen is dimmed while unk2DC bit 0x1
 * is set (the slot list, and the item list over it). */
ADDRESS(0x800650dc, 0x114)
void menu_equip_draw_frame(void) {
    MENU_SCRATCH->rect.x = 32;
    MENU_SCRATCH->rect.y = 24;
    MENU_SCRATCH->rect.h = 16;
    MENU_SCRATCH->clut_pos.vx = 544;
    MENU_SCRATCH->clut_pos.vy = 511;
    MENU_SCRATCH->rect.w = 50;
    MENU_SCRATCH->tex_pos.vx = 576;
    MENU_SCRATCH->tex_pos.vy = 464;
    ui_draw_image(&MENU_SCRATCH->rect, &MENU_SCRATCH->tex_pos, &MENU_SCRATCH->clut_pos, NULL, 3);
    ui_draw_window(16, 16, 288, 208);
    if (MENU_SCRATCH->mode & EQUIP_MENU_SLOT_LIST) {
        RECT r = { 0, 0, 320, 240 };
        CVECTOR c = { 32, 32, 32, 0 };

        ui_fill_rect(&r, &c, 1);
        ui_add_draw_mode(2, 0, 0);
    }
}

/* The slot list's cursor bar. */
ADDRESS(0x800651f0, 0x80)
void menu_equip_draw_cursor(void) {
    MENU_SCRATCH->cursor_rect.w = 272;
    MENU_SCRATCH->cursor_rect.x = 24;
    MENU_SCRATCH->cursor_rect.h = 34;
    MENU_SCRATCH->cursor_rect.y = MENU_SCRATCH->cursor * 36 + 44;
    ui_draw_rect_outline(&MENU_SCRATCH->cursor_rect, &MENU_SCRATCH->cursor_color, 257, 1);
    ui_add_draw_mode(1, 0, 0);
}

/* The candidate list's panel: the arrows, the shown id's name, figures and
 * counts, and its image. */
ADDRESS(0x80065270, 0x500)
void menu_equip_draw_item_panel(void) {
    MenuScratch *sp = MENU_SCRATCH;
    s16 id;
    CVECTOR *label, *value;
    int y;
    int i;

    if (sp->state.list.count > 0) {
        RECT left = { 24, 100, 16, 8 };
        RECT right = { 160, 100, 16, 8 };

        ui_draw_arrow(&right, &sp->cursor_color, 0);
        ui_draw_arrow(&left, &sp->cursor_color, 2048);
        ui_add_draw_mode(1, 0, 0);
    }

    id = EQ.shown_id;
    KF_PORT_HOOK(menu_focus, PORT_FOCUS_EQUIP_ITEM, id);
    if (id != -1) {
        sp->style[0].cd |= 0x80;
        ui_draw_text(
                ITEM_NAME(sp->state.list.messages, STAT_ITEM_NAMES, id), 24, 176, &sp->style[0]);
        sp->style[0].cd &= 0x7f;
        if (vis_table_c.types[id].max_durability) {
            if (vis_table_c.types[id].durability < 4) {
                label = &sp->style[2];
                value = &sp->style[6];
            } else {
                label = &sp->style[0];
                value = &sp->style[4];
            }

            ui_draw_text(MESSAGE(MSG_DURABILITY), 48, 190, label);
            ui_draw_number(vis_table_c.types[id].durability | DIGITS(3), 104, 190, value);
            ui_draw_glyph(74, 136, 190, label);
            ui_draw_number(vis_table_c.types[id].max_durability | DIGITS(3), 148, 190, value);
        }
    }

    ui_draw_text(MESSAGE(MSG_ATTRIBUTE_COLUMNS), 165, 46, &sp->style[0]);
    y = 46;
    ui_draw_text(MESSAGE(MSG_ATTRIBUTE_COLUMNS), 165, y, &sp->style[0]);
    for (i = 0; i < 7; i++) {
        if (id == -1) {
            ui_draw_number_fixed(NUMBER_PLUS | DIGITS(3), 207, y, &sp->style[4]);
            ui_draw_number_fixed(NUMBER_PLUS | DIGITS(3), 273, y, &sp->style[4]);
        } else {
            ui_draw_number_fixed(vis_table_c.types[id].attributes[i] | NUMBER_PLUS | DIGITS(3), 207,
                    y, &sp->style[4]);
            ui_draw_number_fixed(vis_table_c.types[id].attributes[i + 7] | NUMBER_PLUS | DIGITS(3),
                    273, y, &sp->style[4]);
        }

        y += 14;
    }

    if (id != -1) {
        if (vis_table_c.types[id].weight) {
            menu_figure_whole = vis_table_c.types[id].weight * 100 / 454;
            menu_figure_tenths = vis_table_c.types[id].weight * 1000 / 454;
            ui_draw_text(MESSAGE(MSG_WEIGHT), 221, 156, &sp->style[0]);
            ui_draw_number_fixed(menu_figure_whole | DIGITS(3), 249, 156, &sp->style[4]);
            ui_draw_glyph(78, 269, 156, &sp->style[0]);
            ui_draw_number_fixed((u16)(menu_figure_tenths - menu_figure_whole * 10) | DIGITS(1),
                    275, 156, &sp->style[4]);
            ui_draw_glyph(108, 281, 156, &sp->style[0]);
        }

        sp->image_rect.x = 20;
        sp->image_rect.y = 40;
        sp->image_rect.w = 128;
        sp->image_rect.h = 128;
        sp->tex_pos.vx = 448;
        sp->tex_pos.vy = 256;
        ui_draw_image(&sp->image_rect, &sp->tex_pos, NULL, NULL, 16);
    } else {
        sp->image_rect.x = 28;
        sp->image_rect.y = 40;
        sp->image_rect.w = 128;
        sp->image_rect.h = 128;
        sp->tex_pos.vx = 448;
        sp->tex_pos.vy = 256;
        ui_draw_image(&sp->image_rect, &sp->tex_pos, NULL, NULL, 16);
    }
}

/* The slot list: the two load figures, then five slots with what each
 * holds and its figures. */
ADDRESS(0x80065770, 0x670)
void menu_equip_draw_slots(void) {
    MenuScratch *sp = MENU_SCRATCH;
    CVECTOR *label, *value;
    CVECTOR *label2, *value2;
    u16 cur;
    int row;
    int i, y, y2;

    KF_PORT_HOOK(menu_focus, PORT_FOCUS_EQUIP_SLOT, sp->scroll + sp->cursor);
    if (viewer.equip_weight > viewer.equip_weight_limit) {
        label = &sp->style[2];
        value = &sp->style[6];
    } else {
        label = &sp->style[0];
        value = &sp->style[4];
    }

    menu_figure_whole = viewer.equip_weight * 100 / 454;
    menu_figure_tenths = viewer.equip_weight * 1000 / 454;
    ui_draw_text(MESSAGE(MSG_EQUIP_WEIGHT), 113, 26, label);
    ui_draw_number(menu_figure_whole | DIGITS(3), 181, 26, value);
    ui_draw_glyph(78, 212, 26, label);
    ui_draw_number((u16)(menu_figure_tenths - menu_figure_whole * 10) | DIGITS(1), 217, 26, value);
    ui_draw_glyph(74, 230, 26, label);
    menu_figure_whole = viewer.equip_weight_limit * 100 / 454;
    menu_figure_tenths = viewer.equip_weight_limit * 1000 / 454;
    ui_draw_number(menu_figure_whole | DIGITS(3), 243, 26, value);
    ui_draw_glyph(78, 274, 26, label);
    ui_draw_number((u16)(menu_figure_tenths - menu_figure_whole * 10) | DIGITS(1), 279, 26, value);
    for (i = 0; i < 5; i++) {
        y = 48 + i * 36;
        y2 = 64 + i * 36;
        ui_draw_text(MESSAGE(sp->scroll + i + MSG_EQUIP_SLOT_NAMES), 28, y, &sp->style[0]);
        switch (sp->scroll + i) {
        case 0:
            cur = viewer.equipment[EQUIP_SLOT_HELMET];
            break;
        case 1:
            cur = viewer.equipment[EQUIP_SLOT_ARMOR];
            break;
        case 2:
            cur = viewer.equipment[EQUIP_SLOT_GLOVES];
            break;
        case 3:
            cur = viewer.equipment[EQUIP_SLOT_BOOTS];
            break;
        case 4:
            cur = viewer.equipment[EQUIP_SLOT_RIGHT_HAND];
            break;
        case 5:
            cur = viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE];
            break;
        case 6:
            cur = viewer.equipment[EQUIP_SLOT_LEFT_HAND];
            break;
        case 7:
            cur = viewer.equipment[EQUIP_SLOT_LEFT_RESERVE];
            break;
        case 8:
            cur = viewer.equipment[EQUIP_SLOT_RIGHT_BRACELET];
            break;
        case 9:
            cur = viewer.equipment[EQUIP_SLOT_LEFT_BRACELET];
            break;
        case 10:
            cur = viewer.equipment[EQUIP_SLOT_AMULET];
            break;
        case 11:
            cur = viewer.equipment[EQUIP_SLOT_RIGHT_RING];
            break;
        case 12:
            cur = viewer.equipment[EQUIP_SLOT_RIGHT_MAGIC];
            break;
        case 13:
            cur = viewer.equipment[EQUIP_SLOT_LEFT_RING];
            break;
        case 14:
            cur = viewer.equipment[EQUIP_SLOT_LEFT_MAGIC];
            break;
        default:
            cur = 0xffff;
            break;
        }

        row = sp->scroll + i;
        if (row == 12 || row == 14) {
            if (cur != 0xffff) {
                u8 entries[] = { 0, 1, 255, 2, 3, 255, 4, 5, 255, 6, 7, 255, 8, 9, 255, 10, 11,
                    255 };

                ui_draw_text(MAGIC_NAME(cur, MESSAGE(MSG_MAGIC_NAMES + entries[MAGIC_LIKE(cur)])),
                        92, y, &sp->style[0]);
            } else {
                ui_draw_text(MESSAGE(MSG_NO_SELECT), 92, y, &sp->style[0]);
            }
        } else if (cur != 0xffff) {
            sp->style[0].cd |= 0x80;
            sp->style[3].cd |= 0x80;
            ui_draw_text(
                    ITEM_NAME(sp->state.list.messages, STAT_ITEM_NAMES, cur), 92, y, &sp->style[0]);
            sp->style[0].cd &= 0x7f;
            sp->style[3].cd &= 0x7f;
        } else {
            ui_draw_text(MESSAGE(MSG_NO_EQUIP), 92, y, &sp->style[0]);
        }

        row = sp->scroll + i;
        if (row != 12 && row != 14 && cur != 0xffff && vis_table_c.types[cur].max_durability) {
            if (vis_table_c.types[cur].durability < 4) {
                label2 = &sp->style[2];
                value2 = &sp->style[6];
            } else {
                label2 = &sp->style[0];
                value2 = &sp->style[4];
            }

            ui_draw_text(MESSAGE(MSG_DURABILITY), 92, y2, label2);
            ui_draw_number(vis_table_c.types[cur].durability | DIGITS(3), 172, y2, value2);
            ui_draw_glyph(74, 204, y2, label2);
            ui_draw_number(vis_table_c.types[cur].max_durability | DIGITS(3), 220, y2, value2);
        }
    }
}

/* The magic sub-list: five entries with their names and effect figures. */
/* The text base is added as an integer after the offset, and the name table
 * pointer is assigned inside the loop: retail adds in that operand order
 * and keeps the table address in the loop. */
ADDRESS(0x80065de0, 0x160)
void menu_equip_draw_magic_list(void) {
    MenuScratch *sp = MENU_SCRATCH;
    int i = 0;
    EquipMagicList *list = &equip_magic_list;
    CVECTOR *label = &sp->style[0];
    u16 *offsets = menu_messages.offsets;
    KF_ADDR text = (KF_ADDR)menu_messages.text;
    int y, y2;
    u8 *names = NULL;

    KF_PORT_HOOK(menu_focus, PORT_FOCUS_EQUIP_MAGIC, list->entries[sp->scroll + sp->cursor]);
    y2 = 64;
    y = 48;
    for (; i < 5; i++) {
        if (*(list->entries + (sp->scroll + i)) != 255) {
            names = magic_name_messages;
            ui_draw_text(MAGIC_NAME(*(list->entries + (sp->scroll + i)),
                                 (u16 *)(offsets[MSG_MAGIC_NAMES +
                                                 names[MAGIC_LIKE(
                                                         *(list->entries + (sp->scroll + i)))]] +
                                         text)),
                    28, y, label);
            ui_draw_text((u16 *)(offsets[MSG_MP_USED] + text), 140, y2, label);
            ui_draw_number(effects.defs[*(list->entries + (sp->scroll + i))].mp_cost | DIGITS(3),
                    204, y2, &sp->style[4]);
            y2 += 36;
            y += 36;
        }
    }
}

/* As func_80065020, from 64 KiB into the packet area; menu_equip_draw calls it. */
ADDRESS(0x80065f40, 0xc4)
void menu_equip_draw_backdrop(void) {
    RECT r = { 0, 0, 320, 240 };
    CVECTOR c = { 32, 32, 32 };

    LoadImage(&world_state.draw[world_state.frame].clip,
            (u_long *)((u8 *)world_state.packets[1].end + 0x10000));
    ui_fill_rect(&r, &c, 1);
    ui_add_draw_mode(2, 0, 0);
}

/* Draws the screen: the text colours, the cursor blink and the active
 * list's panels. */
ADDRESS(0x80066004, 0x168)
void menu_equip_draw(void) {
    MenuScratch *sp;

    KF_PORT_HOOK(menu_screen, PORT_MENU_EQUIP);
    gfx_begin_frame();
    sp = MENU_SCRATCH;
    sp->style[3].r = sp->style[7].r = 96;
    sp->style[3].g = sp->style[7].g = sp->style[3].b = sp->style[7].b = 48;
    sp->style[0].b = sp->style[4].b = sp->style[0].g = sp->style[4].g = sp->style[0].r =
            sp->style[4].r = 96;
    sp->style[2].r = sp->style[6].r = 98;
    sp->style[2].g = sp->style[6].g = 66;
    sp->style[2].b = sp->style[6].b = 48;
    sp->style[0].cd = sp->style[2].cd = sp->style[3].cd = 57;
    sp->style[4].cd = sp->style[6].cd = sp->style[7].cd = 41;
    if (MENU_SCRATCH->blink_phase < 16) {
        sp->blink_level = 8 - MENU_SCRATCH->blink_phase;
    } else {
        sp->blink_level = MENU_SCRATCH->blink_phase - 24;
    }

    sp->cursor_color.b = 0;
    sp->cursor_color.r = (u8)sp->blink_level * 4 + 96;
    sp->cursor_color.g = (u8)sp->blink_level * 2 + 48;
    if (!(sp->mode & EQUIP_MENU_ITEM_LIST)) {
        menu_equip_draw_cursor();
    }

    if (sp->mode & EQUIP_MENU_ITEM_LIST) {
        menu_equip_draw_item_panel();
    } else if (sp->mode & EQUIP_MENU_SLOT_LIST) {
        menu_equip_draw_slots();
    } else {
        menu_equip_draw_magic_list();
    }

    menu_equip_draw_frame();
    gfx_flip();
    menu_equip_draw_backdrop();
    gfx_draw_ot();
}
