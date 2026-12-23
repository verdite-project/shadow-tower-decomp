/*
 * The equipment screen's logic: recalculating the figures, picking a slot,
 * an item for it and a magic, the screen loop and menu_equip_run; then
 * func_80065020 (unreferenced). Carries equip_saved_list_cursor and the
 * SLOT macro; EQ and PAD come from <game/menu/equip_arrange_local.h>.
 * Part of ST.EXE object st.menu_equip_arrange (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/core/memory.h>
#include <game/cd/cd.h>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <game/ui/text.h>
#include <game/menu/menu.h>
#include <game/world/vis.h>
#include <game/menu/equip.h>
#include <game/sound/sound.h>
#include <game/input/pad.h>
#include <game/player/stats.h>
#include <game/player/player.h>
#include <game/item/item_ids.h>
#include <kf/lib/countof.h>
#include <kf/lib/port_magic.h>
#include <kf/lib/port_hook.h>
#include <game/menu/equip_arrange_local.h>

RODATA(0x80013880, 0xf4)
SDATA(0x8008810c, 0x20)

/* The list's scroll top (sp->scroll) and cursor offset (sp->cursor), saved
 * while the magic sub-list is open. */
DATA(0x800881e8, 0x4, ".sbss")
static s16 equip_saved_list_cursor[2];

#define SLOT(k) (&viewer.equipment[k])

/* Runs player_compute_derived_stats(0) with the list state kept, then clamps
 * the two viewer figures it may have raised. */
ADDRESS(0x80063bdc, 0xd4)
void menu_equip_recalc_stats(void) {
    MenuMessages *messages = MENU_SCRATCH->state.list.messages;
    s16 *ids = MENU_SCRATCH->state.list.ids;
    s16 count = MENU_SCRATCH->state.list.count;
    u16 saved_choice = MENU_SCRATCH->state.list.confirm_choice;

    MENU_SCRATCH->hp_before = viewer.hp;
    MENU_SCRATCH->mp_before = viewer.mp;
    player_compute_derived_stats(0);
    if (viewer.max_hp < MENU_SCRATCH->hp_before) {
        viewer.hp = viewer.max_hp;
    }

    if (viewer.max_mp < MENU_SCRATCH->mp_before) {
        viewer.mp = viewer.max_mp;
    }

    MENU_SCRATCH->state.list.messages = messages;
    MENU_SCRATCH->state.list.ids = ids;
    MENU_SCRATCH->state.list.count = count;
    MENU_SCRATCH->state.list.confirm_choice = saved_choice;
}

/* The candidate list of one slot: pages through it, equips the shown id
 * (dropping the slots it excludes) or clears the slot, and loads the
 * shown id's image. */
ADDRESS(0x80063cb0, 0x638)
void menu_equip_pick_item(void) {
    MenuScratch *sp = MENU_SCRATCH;
    DVECTOR pos = { 448, 256 };

    if (PAD.pressed_repeat & PAD_BUTTON_RIGHT) {
        play_cursor_sound();
        if (EQ.list_index == sp->state.list.count - 1) {
            EQ.list_index = -1;
            EQ.shown_id = -1;
        } else {
            EQ.list_index++;
            EQ.shown_id = sp->state.list.ids[EQ.list_index];
        }

        EQ.input_hold = 1;
    } else if (PAD.pressed_repeat & PAD_BUTTON_LEFT) {
        play_cursor_sound();
        if (EQ.list_index == -1) {
            EQ.list_index = sp->state.list.count - 1;
        } else {
            EQ.list_index--;
        }

        if (EQ.list_index == -1) {
            EQ.shown_id = EQ.list_index;
        } else {
            EQ.shown_id = sp->state.list.ids[EQ.list_index];
        }

        EQ.input_hold = 1;
    } else if (PAD.pressed & PAD_BUTTON_CIRCLE) {
        play_cancel_sound();
        PAD.pressed = 0;
        sp->mode &= ~EQUIP_MENU_ITEM_LIST;
        mem_free(sp->state.list.ids);
    } else if (PAD.pressed & PAD_BUTTON_CROSS) {
        if (EQ.shown_id != -1) {
            if (EQ.slot != SLOT(EQUIP_SLOT_RIGHT_RING) && EQ.slot != SLOT(EQUIP_SLOT_LEFT_RING) &&
                    vis_table_c.types[EQ.shown_id].max_durability &&
                    !vis_table_c.types[EQ.shown_id].durability) {
                play_refuse_sound();
            } else {
                play_confirm_sound();
                PAD.pressed = 0;
                sp->mode &= ~EQUIP_MENU_ITEM_LIST;
                mem_free(sp->state.list.ids);
                if (EQ.slot == SLOT(EQUIP_SLOT_RIGHT_RING) &&
                        EQ.shown_id != viewer.equipment[EQUIP_SLOT_RIGHT_RING]) {
                    viewer.equipment[EQUIP_SLOT_RIGHT_MAGIC] = EQUIP_NONE;
                }

                if (EQ.slot == SLOT(EQUIP_SLOT_LEFT_RING) &&
                        EQ.shown_id != viewer.equipment[EQUIP_SLOT_LEFT_RING]) {
                    viewer.equipment[EQUIP_SLOT_LEFT_MAGIC] = EQUIP_NONE;
                }

                *EQ.slot = EQ.shown_id;
                if (EQ.slot == SLOT(EQUIP_SLOT_GLOVES)) {
                    viewer.equipment[EQUIP_SLOT_GLOVES_MIRROR] = EQ.shown_id;
                }

                if (EQ.slot == SLOT(EQUIP_SLOT_ARMOR) &&
                        viewer.equipment[EQUIP_SLOT_ARMOR] != EQUIP_NONE &&
                        vis_table_c.types[viewer.equipment[EQUIP_SLOT_ARMOR]].category == 10) {
                    viewer.equipment[EQUIP_SLOT_GLOVES] = EQUIP_NONE;
                    viewer.equipment[EQUIP_SLOT_BOOTS] = EQUIP_NONE;
                }

                if ((EQ.slot == SLOT(EQUIP_SLOT_BOOTS) || EQ.slot == SLOT(EQUIP_SLOT_GLOVES)) &&
                        viewer.equipment[EQUIP_SLOT_ARMOR] != EQUIP_NONE && *EQ.slot != 0xffff &&
                        vis_table_c.types[viewer.equipment[EQUIP_SLOT_ARMOR]].category == 10) {
                    viewer.equipment[EQUIP_SLOT_ARMOR] = EQUIP_NONE;
                }

                if (EQ.slot == SLOT(EQUIP_SLOT_RIGHT_HAND) &&
                        viewer.equipment[EQUIP_SLOT_RIGHT_HAND] != EQUIP_NONE &&
                        vis_table_c.types[viewer.equipment[EQUIP_SLOT_RIGHT_HAND]].category == 9) {
                    viewer.equipment[EQUIP_SLOT_LEFT_HAND] = EQUIP_NONE;
                }

                if (EQ.slot == SLOT(EQUIP_SLOT_RIGHT_RESERVE) &&
                        viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE] != EQUIP_NONE &&
                        vis_table_c.types[viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE]].category ==
                                9) {
                    viewer.equipment[EQUIP_SLOT_LEFT_RESERVE] = EQUIP_NONE;
                }

                if (EQ.slot == SLOT(EQUIP_SLOT_LEFT_HAND) &&
                        viewer.equipment[EQUIP_SLOT_RIGHT_HAND] != EQUIP_NONE &&
                        viewer.equipment[EQUIP_SLOT_LEFT_HAND] != EQUIP_NONE &&
                        vis_table_c.types[viewer.equipment[EQUIP_SLOT_RIGHT_HAND]].category == 9) {
                    viewer.equipment[EQUIP_SLOT_RIGHT_HAND] = EQUIP_NONE;
                }

                if (EQ.slot == SLOT(EQUIP_SLOT_LEFT_RESERVE) &&
                        viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE] != EQUIP_NONE &&
                        viewer.equipment[EQUIP_SLOT_LEFT_RESERVE] != EQUIP_NONE &&
                        vis_table_c.types[viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE]].category ==
                                9) {
                    viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE] = EQUIP_NONE;
                }
            }
        } else {
            play_confirm_sound();
            PAD.pressed = 0;
            sp->mode &= ~EQUIP_MENU_ITEM_LIST;
            mem_free(sp->state.list.ids);
            *EQ.slot = 0xffff;
            if (EQ.slot == SLOT(EQUIP_SLOT_RIGHT_RING)) {
                viewer.equipment[EQUIP_SLOT_RIGHT_MAGIC] = EQUIP_NONE;
            }

            if (EQ.slot == SLOT(EQUIP_SLOT_LEFT_RING)) {
                viewer.equipment[EQUIP_SLOT_LEFT_MAGIC] = EQUIP_NONE;
            }
        }

        menu_equip_recalc_stats();
        PAD.pressed = 0;
    }

    if (EQ.shown_id != EQ.loaded_id) {
        if (EQ.shown_id == -1) {
            cd_read_member(ARCHIVE_ICON, 801, cd_file_buffer);
        } else {
            cd_read_member(ARCHIVE_ICON, ITEM_ICON(EQ.shown_id) + 600, cd_file_buffer);
        }

        tim_load_images_at(cd_file_buffer, &pos, NULL, 1);
        EQ.loaded_id = EQ.shown_id;
    }
}

/*
 * The slot list: moves the cursor; on confirm lists the held ids that fit
 * the slot (or, for the two ring slots, opens the magic sub-list) and loads
 * the equipped id's image. Returns 1 on cancel.
 *
 * The list loop reaches the item records through a pointer to the table
 * set just before it, and every case of its switch tests the record's
 * kind and adds the id itself; jump2 merges the copies. Both matter to the
 * allocation only: the pointer keeps the table's address out of loop.c's
 * hoisting budget, and the written-out adds are what rank the scratchpad
 * ahead of `kind` and `cur` for the saved registers.
 */
ADDRESS(0x800642e8, 0x8c0)
int menu_equip_pick_slot(int *sel) {
    MenuScratch *sp = MENU_SCRATCH;
    DVECTOR pos = { 448, 256 };
    int kind;
    int cur;
    int i;
    ItemTable *table;

    if (PAD.pressed & PAD_BUTTON_CIRCLE) {
        play_cancel_sound();
        PAD.pressed = 0;

        return 1;
    }

    if (PAD.pressed_repeat & PAD_BUTTON_UP) {
        play_cursor_sound();
        PAD.pressed_repeat = 0;
        if (sp->cursor == 0) {
            if (sp->scroll > 0) {
                sp->scroll--;
            }
        } else {
            sp->cursor--;
        }
    } else if (PAD.pressed_repeat & PAD_BUTTON_DOWN) {
        play_cursor_sound();
        PAD.pressed_repeat = 0;
        if (sp->cursor == 4) {
            if (sp->scroll < 10) {
                sp->scroll++;
            }
        } else {
            sp->cursor++;
        }
    } else if (PAD.pressed_repeat & PAD_BUTTON_R1) {
        play_cursor_sound();
        PAD.pressed_repeat = 0;
        if (sp->scroll == 0) {
            sp->cursor = 0;
        } else if (sp->scroll >= 5) {
            sp->scroll -= 5;
        } else {
            sp->scroll = 0;
        }
    } else if (PAD.pressed_repeat & PAD_BUTTON_R2) {
        play_cursor_sound();
        PAD.pressed_repeat = 0;
        if (sp->scroll == 10) {
            sp->cursor = 4;
        } else if (sp->scroll < 6) {
            sp->scroll += 5;
        } else {
            sp->scroll = 10;
        }
    } else if (PAD.pressed & PAD_BUTTON_CROSS) {
        PAD.pressed = 0;
        switch (sp->scroll + sp->cursor) {
        case 0:
            kind = 0;
            cur = viewer.equipment[EQUIP_SLOT_HELMET];
            EQ.slot = SLOT(EQUIP_SLOT_HELMET);
            break;
        case 1:
            kind = 1;
            cur = viewer.equipment[EQUIP_SLOT_ARMOR];
            EQ.slot = SLOT(EQUIP_SLOT_ARMOR);
            break;
        case 2:
            kind = 2;
            cur = viewer.equipment[EQUIP_SLOT_GLOVES];
            EQ.slot = SLOT(EQUIP_SLOT_GLOVES);
            break;
        case 3:
            kind = 3;
            cur = viewer.equipment[EQUIP_SLOT_BOOTS];
            EQ.slot = SLOT(EQUIP_SLOT_BOOTS);
            break;
        case 4:
            kind = 6;
            cur = viewer.equipment[EQUIP_SLOT_RIGHT_HAND];
            EQ.slot = SLOT(EQUIP_SLOT_RIGHT_HAND);
            break;
        case 5:
            kind = 6;
            cur = viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE];
            EQ.slot = SLOT(EQUIP_SLOT_RIGHT_RESERVE);
            break;
        case 6:
            kind = 7;
            cur = viewer.equipment[EQUIP_SLOT_LEFT_HAND];
            EQ.slot = SLOT(EQUIP_SLOT_LEFT_HAND);
            break;
        case 7:
            kind = 7;
            cur = viewer.equipment[EQUIP_SLOT_LEFT_RESERVE];
            EQ.slot = SLOT(EQUIP_SLOT_LEFT_RESERVE);
            break;
        case 8:
            kind = 8;
            cur = viewer.equipment[EQUIP_SLOT_RIGHT_BRACELET];
            EQ.slot = SLOT(EQUIP_SLOT_RIGHT_BRACELET);
            break;
        case 9:
            kind = 8;
            cur = viewer.equipment[EQUIP_SLOT_LEFT_BRACELET];
            EQ.slot = SLOT(EQUIP_SLOT_LEFT_BRACELET);
            break;
        case 10:
            kind = 5;
            cur = viewer.equipment[EQUIP_SLOT_AMULET];
            EQ.slot = SLOT(EQUIP_SLOT_AMULET);
            break;
        case 11:
            kind = 4;
            cur = viewer.equipment[EQUIP_SLOT_RIGHT_RING];
            EQ.slot = SLOT(EQUIP_SLOT_RIGHT_RING);
            break;
        case 12:
            kind = -1;
            cur = viewer.equipment[EQUIP_SLOT_RIGHT_MAGIC];
            EQ.slot = SLOT(EQUIP_SLOT_RIGHT_MAGIC);
            break;
        case 13:
            kind = 4;
            cur = viewer.equipment[EQUIP_SLOT_LEFT_RING];
            EQ.slot = SLOT(EQUIP_SLOT_LEFT_RING);
            break;
        case 14:
            kind = -1;
            cur = viewer.equipment[EQUIP_SLOT_LEFT_MAGIC];
            EQ.slot = SLOT(EQUIP_SLOT_LEFT_MAGIC);
            break;
        default:
            cur = 0xffff;
            kind = -1;
            EQ.slot = NULL;
            break;
        }

        if (kind == -1) {
            if ((EQ.slot == SLOT(EQUIP_SLOT_RIGHT_MAGIC) &&
                        viewer.equipment[EQUIP_SLOT_RIGHT_RING] != EQUIP_NONE) ||
                    (EQ.slot == SLOT(EQUIP_SLOT_LEFT_MAGIC) &&
                            viewer.equipment[EQUIP_SLOT_LEFT_RING] != EQUIP_NONE)) {
                u8 entries[] = { 0, 1, 3, 4, 6, 7, 9, 10, 12, 13, 15, 16 };
                u32 *bits;

                if (EQ.slot == SLOT(EQUIP_SLOT_RIGHT_MAGIC)) {
                    bits = ITEM_RING_BITS(
                            equip_magic_list.bits, viewer.equipment[EQUIP_SLOT_RIGHT_RING]);
                } else {
                    bits = ITEM_RING_BITS(
                            equip_magic_list.bits, viewer.equipment[EQUIP_SLOT_LEFT_RING]);
                }

                equip_magic_list.count = 0;
                for (i = 0; i < ARRAY_COUNT(entries); i++) {
                    equip_magic_list.entries[i] = 255;
                }

                for (i = 0; i < ARRAY_COUNT(entries); i++) {
                    if (*bits & (1 << entries[i])) {
                        equip_magic_list.entries[equip_magic_list.count++] = entries[i];
                    }
                }

                KF_PORT_HOOK(magic_listed);
                if (equip_magic_list.count) {
                    play_confirm_sound();
                    sp->mode = (sp->mode | EQUIP_MENU_MAGIC_LIST) & ~EQUIP_MENU_SLOT_LIST;
                    equip_saved_list_cursor[0] = sp->scroll;
                    equip_saved_list_cursor[1] = sp->cursor;
                    sp->scroll = 0;
                    sp->cursor = 0;
                } else {
                    play_refuse_sound();
                }
            } else {
                play_refuse_sound();
            }

            return 0;
        }

        play_confirm_sound();
        sp->state.list.ids = (s16 *)mem_alloc(ITEM_LIST_BYTES(ITEM_CUNES * sizeof(s16)));
        sp->state.list.count = 0;
        table = &vis_table_c;
        for (i = 0; i < ITEM_GEAR_LIMIT; i++) {
            ITEM_GEAR_ONLY(i)
            if (!inventory.counts[i].count || inventory.counts[i].in_bag ||
                    table->types[i].category == 255) {
                continue;
            }

            switch (kind) {
            case 8:
                if (i == (EQ.slot == SLOT(EQUIP_SLOT_RIGHT_BRACELET)
                                         ? viewer.equipment[EQUIP_SLOT_LEFT_BRACELET]
                                         : viewer.equipment[EQUIP_SLOT_RIGHT_BRACELET])) {
                    continue;
                }

                if (table->types[i].category == kind) {
                    sp->state.list.ids[sp->state.list.count++] = i;
                }

                break;
            case 4:
                if (i == (EQ.slot == SLOT(EQUIP_SLOT_RIGHT_RING)
                                         ? viewer.equipment[EQUIP_SLOT_LEFT_RING]
                                         : viewer.equipment[EQUIP_SLOT_RIGHT_RING])) {
                    continue;
                }

                if (table->types[i].category == kind) {
                    sp->state.list.ids[sp->state.list.count++] = i;
                }

                break;
            case 6:
                if (EQ.slot == SLOT(EQUIP_SLOT_RIGHT_HAND) &&
                        i == viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE]) {
                    continue;
                }

                if (EQ.slot == SLOT(EQUIP_SLOT_RIGHT_RESERVE) &&
                        i == viewer.equipment[EQUIP_SLOT_RIGHT_HAND]) {
                    continue;
                }

                if (table->types[i].category == 6 || table->types[i].category == 9) {
                    sp->state.list.ids[sp->state.list.count++] = i;
                }

                break;
            case 1:
                if (table->types[i].category == 1 || table->types[i].category == 10) {
                    sp->state.list.ids[sp->state.list.count++] = i;
                }

                break;
            case 7:
                if (EQ.slot == SLOT(EQUIP_SLOT_LEFT_HAND) &&
                        i == viewer.equipment[EQUIP_SLOT_LEFT_RESERVE]) {
                    continue;
                }

                if (EQ.slot == SLOT(EQUIP_SLOT_LEFT_RESERVE) &&
                        i == viewer.equipment[EQUIP_SLOT_LEFT_HAND]) {
                    continue;
                }

                if (table->types[i].category == kind) {
                    sp->state.list.ids[sp->state.list.count++] = i;
                }

                break;
            default:
                if (table->types[i].category == kind) {
                    sp->state.list.ids[sp->state.list.count++] = i;
                }

                break;
            }
        }

        if (cur == 0xffff) {
            EQ.list_index = -1;
        } else {
            for (i = 0; i < sp->state.list.count; i++) {
                if (sp->state.list.ids[i] == cur) {
                    break;
                }
            }

            if (i == sp->state.list.count) {
                i = -1;
            }

            EQ.list_index = i;
        }

        if (cur != 0xffff) {
            i = ITEM_ICON(cur);
        } else {
            i = -1;
        }

        sp->mode |= EQUIP_MENU_ITEM_LIST;
        if (cur == 0xffff) {
            cd_read_member(ARCHIVE_ICON, 801, cd_file_buffer);
            EQ.shown_id = -1;
            EQ.loaded_id = -1;
        } else {
            cd_read_member(ARCHIVE_ICON, i + 600, cd_file_buffer);
            EQ.shown_id = cur;
            EQ.loaded_id = cur;
        }

        tim_load_images_at(cd_file_buffer, &pos, NULL, 1);
        *sel = cur;
    }

    return 0;
}

/* The magic sub-list: moves the cursor in its entries and equips one. */
ADDRESS(0x80064ba8, 0x33c)
void menu_equip_pick_magic(void) {
    MenuScratch *sp = MENU_SCRATCH;
    u8 entries[] = { 0, 1, 3, 4, 6, 7, 9, 10, 12, 13, 15, 16 };
    EquipMagicList *list;
    u32 *bits;

    if (PAD.pressed & PAD_BUTTON_CIRCLE) {
        play_cancel_sound();
        PAD.pressed = 0;
        sp->mode = (sp->mode & ~EQUIP_MENU_MAGIC_LIST) | EQUIP_MENU_SLOT_LIST;
        sp->scroll = equip_saved_list_cursor[0];
        sp->cursor = equip_saved_list_cursor[1];
    } else if (PAD.pressed_repeat & PAD_BUTTON_UP) {
        play_cursor_sound();
        PAD.pressed_repeat = 0;
        if (sp->cursor == 0) {
            if (sp->scroll > 0) {
                sp->scroll--;
            }
        } else {
            sp->cursor--;
        }
    } else if (PAD.pressed_repeat & PAD_BUTTON_DOWN) {
        play_cursor_sound();
        PAD.pressed_repeat = 0;
        if (sp->cursor == 4) {
            if (sp->scroll < equip_magic_list.count - 5) {
                sp->scroll++;
            }
        } else if (sp->scroll + sp->cursor < equip_magic_list.count - 1) {
            sp->cursor++;
        }
    } else if (PAD.pressed_repeat & PAD_BUTTON_R1) {
        play_cursor_sound();
        PAD.pressed_repeat = 0;
        if (sp->scroll == 0) {
            sp->cursor = 0;
        } else if (sp->scroll >= 5) {
            sp->scroll -= 5;
        } else {
            sp->scroll = 0;
        }
    } else if (PAD.pressed_repeat & PAD_BUTTON_R2) {
        play_cursor_sound();
        PAD.pressed_repeat = 0;
        if (sp->scroll + 5 >= equip_magic_list.count) {
            sp->cursor = equip_magic_list.count - sp->scroll - 1;
        } else if (sp->scroll + 5 < equip_magic_list.count - 5) {
            sp->scroll += 5;
        } else {
            sp->scroll = equip_magic_list.count - 5;
        }
    } else if (PAD.pressed & PAD_BUTTON_CROSS) {
        PAD.pressed = 0;
        if (EQ.slot == SLOT(EQUIP_SLOT_RIGHT_MAGIC)) {
            bits = ITEM_RING_BITS(equip_magic_list.bits, viewer.equipment[EQUIP_SLOT_RIGHT_RING]);
        } else {
            bits = ITEM_RING_BITS(equip_magic_list.bits, viewer.equipment[EQUIP_SLOT_LEFT_RING]);
        }

        list = &equip_magic_list;
        if (!MAGIC_IS_IN(bits, list->entries[sp->scroll + sp->cursor])) {
            play_refuse_sound();
        } else {
            play_confirm_sound();
            *EQ.slot = list->entries[sp->scroll + sp->cursor];
            sp->mode = (sp->mode & ~EQUIP_MENU_MAGIC_LIST) | EQUIP_MENU_SLOT_LIST;
            sp->scroll = equip_saved_list_cursor[0];
            sp->cursor = equip_saved_list_cursor[1];
            menu_equip_recalc_stats();
        }
    }
}

/* The screen loop: the active list until the slot list cancels. */
ADDRESS(0x80064ee4, 0x10c)
void menu_equip_loop(void) {
    MenuScratch *sp = MENU_SCRATCH;
    int sel;

    sp->scroll = 0;
    sp->cursor = 0;
    sel = -1;
    pad_clear_input();
    EQ.input_hold = 0;
    for (;;) {
        if (EQ.input_hold) {
            PAD.pressed_repeat = 0;
            EQ.input_hold--;
        }

        if (sp->mode & EQUIP_MENU_ITEM_LIST) {
            menu_equip_pick_item();
        } else if (sp->mode & EQUIP_MENU_SLOT_LIST) {
            if (menu_equip_pick_slot(&sel)) {
                break;
            }
        } else if (sp->mode & EQUIP_MENU_MAGIC_LIST) {
            menu_equip_pick_magic();
        }

        frame_rate_update();
        menu_equip_draw();
        sp->blink_phase = (sp->blink_phase + 1) % 32;
    }

    pad_clear_input();
}

ADDRESS(0x80064ff0, 0x30)
void menu_equip_run(void) {
    menu_equip_open();
    menu_equip_loop();
    menu_equip_close();
}

/* Unreferenced: copies the packet area to the current frame's clip and
 * dims the screen. */
ADDRESS(0x80065020, 0xbc)
void func_80065020(void) {
    RECT r = { 0, 0, 320, 240 };
    CVECTOR c = { 32, 32, 32 };

    LoadImage(&world_state.draw[world_state.frame].clip, world_state.packets[1].end);
    ui_fill_rect(&r, &c, 1);
    ui_add_draw_mode(2, 0, 0);
}
