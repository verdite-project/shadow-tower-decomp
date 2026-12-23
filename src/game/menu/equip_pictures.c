/*
 * The equipment slot pictures: loading a slot's picture and the held
 * items', applying a slot change and restoring the slots.
 * Part of ST.EXE object st.menu (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/cd/cd.h>
#include <game/core/data.h>
#include <game/core/scratch.h>
#include <game/world/vis.h>
#include <game/menu/menu.h>
#include <game/player/player.h>
#include <game/menu/menu_main.h>
#include <game/player/stats.h>
#include <kf/lib/countof.h>
#include <kf/lib/port_magic.h>
#include <game/menu/menu_local.h>

RODATA(0x800128d0, 0xfb0)
SDATA(0x800880ac, 0x37)

/*
 * Loads and uploads the picture of equipment slot `slot` (none: its empty
 * picture); a two-handed weapon also copies its second half.
 */
ADDRESS(0x80059204, 0x3d0)
void equip_load_slot_picture(int slot) {
    DVECTOR pos[21] = {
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
    RECT rect;
    u16 *id = &viewer.equipment[slot];
    int part = -1;
    int none;
    int first;
    int file;
    u_long *image;
    u_long *data;

    cd_state.load_cursor = CD_BUFFER;
    switch (slot) {
    case 0:
    case 13:
        first = 7;
        none = 202;
        break;
    case 1:
    case 14:
        first = 8;
        none = 238;
        break;
    case 2:
    case 15:
        first = 4;
        none = 124;
        break;
    case 3:
        first = 1;
        none = 0;
        part = 0;
        break;
    case 4:
        first = 1;
        none = 0;
        part = 1;
        break;
    case 16:
        first = 6;
        none = 166;
        part = 0;
        break;
    case 17:
        first = 6;
        none = 166;
        part = 1;
        break;
    case 7:
        first = 9;
        none = 259;
        break;
    case 8:
        first = 2;
        none = 72;
        break;
    case 9:
        first = 3;
        none = 93;
        if (*id != 0xffff && vis_table_c.types[*id].category == 10) {
            part = 0;
        }

        break;
    case 10:
        first = 5;
        none = 145;
        break;
    case 5:
    case 11:
    case 18:
    case 19:
    case 20:
        first = 10;
        none = 275;
        break;
    case 6:
    case 12:
        first = 977;
        none = 976;
        break;
    default:
        return;
    }

    if (slot == 6 || slot == 12) {
        file = *id != 0xffff ? MAGIC_SLOT_FILE(*id, first) : none;
    } else {
        file = (*id != 0xffff ? ITEM_EQUIP_PICTURE(*id, first) : none) * 3 + 2;
    }

    cd_read_member(ARCHIVE_EQUIP, file, cd_state.load_cursor);
    image = cd_state.load_cursor;
    if (part != -1) {
        if (part == 1) {
            image = (u_long *)((u8 *)image + (image[0] + 4));
        }

        data = image + 1;
    } else {
        data = image;
    }

    tim_load_images_at(data, &pos[slot], NULL, 1);
    if (*id != 0xffff && WORN_CATEGORY(slot, *id) == 9) {
        if (slot == 3) {
            rect.x = pos[3].vx;
            rect.y = pos[3].vy;
            rect.w = 92;
            rect.h = 73;
            DrawSync(0);
            MoveImage(&rect, pos[16].vx, pos[16].vy);
        } else if (slot == 4) {
            rect.x = pos[4].vx;
            rect.y = pos[4].vy;
            rect.w = 56;
            rect.h = 28;
            DrawSync(0);
            MoveImage(&rect, pos[17].vx, pos[17].vy);
        }
    } else if (*id != 0xffff && WORN_CATEGORY(slot, *id) == 10) {
        image = (u_long *)((u8 *)image + (image[0] + 4));
        tim_load_images_at(image + 1, &pos[2], NULL, 1);
    }
}

/* Uploads the pictures of the five quick item slots, 24 lines apart. */
ADDRESS(0x800595d4, 0x188)
void equip_load_item_slot_pictures(void) {
    u32 ids[5];
    DVECTOR pos = { 896, 256 };
    RECT rect;
    int used;
    int i;
    int size;

    i = used = 0;
    ids[0] = viewer.equipment[EQUIP_SLOT_QUICK_1];
    ids[1] = viewer.equipment[EQUIP_SLOT_QUICK_2];
    ids[2] = viewer.equipment[EQUIP_SLOT_QUICK_3];
    ids[3] = viewer.equipment[EQUIP_SLOT_QUICK_4];
    ids[4] = viewer.equipment[EQUIP_SLOT_QUICK_5];
    cd_state.load_cursor = CD_BUFFER;
    for (i = 0; i < ARRAY_COUNT(ids); i++) {
        if (used + 2048 > 73728) {
            DrawSync(0);
            cd_state.load_cursor = CD_BUFFER;
            used = 0;
        }

        if (ids[i] != 0xffff) {
            size = cd_read_member(
                           ARCHIVE_ICON, ITEM_ICON(ids[i]) + 400, cd_state.load_cursor)
                   << 11;
            tim_load_images_at(cd_state.load_cursor, &pos, NULL, 1);
            used += size;
            cd_state.load_cursor = (u_long *)((u8 *)cd_state.load_cursor + size);
        } else {
            rect.x = pos.vx;
            rect.y = pos.vy;
            rect.w = rect.h = 24;
            ClearImage(&rect, 0, 0, 0);
        }

        pos.vy += 24;
    }
}

/*
 * Applies the two-handed rules after the selected slot changed (from the
 * slot copy at scratch +0x292 when `redraw` is 0): a two-handed weapon
 * empties the other hand's slots; with `redraw` 1 the changed pictures are
 * reloaded.
 */
ADDRESS(0x8005975c, 0x590)
void equip_apply_slot_change(int redraw) {
    MenuScratch *sp = MENU_SCRATCH;

    if (redraw == 0) {
        sp->saved_equipment = *MENU_SLOTS;
    }

    if (viewer.equipment[EQUIP_SLOT_ARMOR] != EQUIP_NONE &&
            vis_table_c.types[viewer.equipment[EQUIP_SLOT_ARMOR]].category == 10) {
        if (sp->cursor == 2 || sp->cursor == 16 || sp->cursor == 9 || sp->cursor == 10 ||
                sp->cursor == 11) {
            viewer.equipment[EQUIP_SLOT_GLOVES] = EQUIP_NONE;
            viewer.equipment[EQUIP_SLOT_ARMOR] = EQUIP_NONE;
            viewer.equipment[EQUIP_SLOT_BOOTS] = EQUIP_NONE;
            if (redraw == 1) {
                equip_load_slot_picture(2);
                equip_load_slot_picture(9);
                equip_load_slot_picture(10);
            }
        }
    }

    if (viewer.equipment[EQUIP_SLOT_RIGHT_HAND] != EQUIP_NONE &&
            vis_table_c.types[viewer.equipment[EQUIP_SLOT_RIGHT_HAND]].category == 9) {
        if (sp->cursor == 3 || sp->cursor == 17) {
            viewer.equipment[EQUIP_SLOT_RIGHT_HAND] = EQUIP_NONE;
            viewer.equipment[EQUIP_SLOT_LEFT_HAND] = EQUIP_NONE;
            if (redraw == 1) {
                equip_load_slot_picture(3);
                equip_load_slot_picture(16);
            }
        }
    }

    if (viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE] != EQUIP_NONE &&
            vis_table_c.types[viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE]].category == 9) {
        if (sp->cursor == 4 || sp->cursor == 18) {
            viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE] = EQUIP_NONE;
            viewer.equipment[EQUIP_SLOT_LEFT_RESERVE] = EQUIP_NONE;
            if (redraw == 1) {
                equip_load_slot_picture(4);
                equip_load_slot_picture(17);
            }
        }
    }

    if (sp->choice_id != -1) {
        if (vis_table_c.types[sp->choice_id].category == 10) {
            viewer.equipment[EQUIP_SLOT_GLOVES] = EQUIP_NONE;
            viewer.equipment[EQUIP_SLOT_BOOTS] = EQUIP_NONE;
            if (redraw == 1) {
                equip_load_slot_picture(2);
                equip_load_slot_picture(10);
            }
        }

        if (vis_table_c.types[sp->choice_id].category == 9) {
            if (sp->cursor == 3) {
                viewer.equipment[EQUIP_SLOT_LEFT_HAND] = EQUIP_NONE;
                if (redraw == 1) {
                    equip_load_slot_picture(16);
                }
            } else if (sp->cursor == 4) {
                viewer.equipment[EQUIP_SLOT_LEFT_RESERVE] = EQUIP_NONE;
                if (redraw == 1) {
                    equip_load_slot_picture(17);
                }
            }
        }
    }

    if (sp->cursor == 2 || sp->cursor == 16) {
        if (sp->choice_id == -1) {
            u16 *hand = &viewer.equipment[EQUIP_SLOT_GLOVES];

            *hand = 0xffff;
            hand[13] = 0xffff;
        } else {
            viewer.equipment[EQUIP_SLOT_GLOVES] = sp->choice_id;
        }

        if (redraw == 1) {
            equip_load_slot_picture(2);
        }
    } else if (sp->cursor < 10) {
        if (sp->choice_id == -1) {
            MENU_SLOTS->ids[sp->cursor] = 0xffff;
        } else {
            MENU_SLOTS->ids[sp->cursor] = sp->choice_id;
        }

        if (redraw == 1) {
            equip_load_slot_picture(sp->cursor);
        }
    } else {
        if (sp->choice_id == -1) {
            *(MENU_SLOTS->ids - 1 + sp->cursor) = 0xffff;
        } else {
            *(MENU_SLOTS->ids - 1 + sp->cursor) = sp->choice_id;
        }

        if (redraw == 1) {
            equip_load_slot_picture(sp->cursor - 1);
        }
    }

    if (sp->cursor != 0 && sp->cursor != 14) {
        return;
    }

    if (sp->cursor == 0) {
        viewer.equipment[EQUIP_SLOT_RIGHT_MAGIC] = EQUIP_NONE;
    } else {
        viewer.equipment[EQUIP_SLOT_LEFT_MAGIC] = EQUIP_NONE;
    }

    if (redraw == 1) {
        DrawSync(0);
        equip_load_slot_picture(sp->cursor == 0 ? 6 : 12);
    }
}

/* Restores the equipment slots from the scratch copy. */
ADDRESS(0x80059cec, 0xd4)
void equip_restore_slots(void) {
    *MENU_SLOTS = MENU_SCRATCH->saved_equipment;
}
