/*
 * The arrange items page in its icon view (the storage grids and the
 * hands), menu_arrange_icons_run, with its own cursor macros. Drawn by
 * menu_arrange_icons_draw (st.render).
 * Part of ST.EXE object st.menu (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <psyq/libc.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/core/memory.h>
#include <game/cd/cd.h>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <game/world/vis.h>
#include <game/menu/menu.h>
#include <game/sound/sound.h>
#include <game/menu/menu_main.h>
#include <game/input/pad.h>
#include <game/gfx/tim.h>
#include <kf/lib/countof.h>
#include <game/item/item_ids.h>
#include <game/menu/menu_local.h>

/* The storage page's cursor: eight columns (four per grid) by five rows. */
#define CURSOR_COL ((s16)(sp->cursor % 8))
#define CURSOR_ROW (sp->cursor / 8)

/*
 * The arrange items icon view: the items carried (ids0) and stored (ids1, the
 * count flag bit) as two four-column grids of five rows; confirming a cell
 * twice moves its item to the first free entry of the other list. Leaving
 * writes the flag bits back.
 */
ADDRESS(0x8005d25c, 0x16c8)
void menu_arrange_icons_run(void) {
    MenuScratch *sp = MENU_SCRATCH;
    RECT clear;
    DVECTOR picture = { 640, 0 };
    char name0[] = "\\st\\itemcg\\icon1\\0000.tim";
    char name1[] = "\\st\\itemcg\\icon5\\0000.tim";
    DVECTOR image = { 896, 448 };
    DVECTOR clut = { 544, 502 };
    RECT move;
    s16 r0;
    s16 r1;
    s16 shown;
    s16 n;
    s16 id;
    s16 idx;
    s16 k;
    u_long *p;
    int used;
    int total;
    int i;
    int hole;
    int empty;

    menu_show_loading_screen();
    sp->state.grid.messages = (MenuMessages *)mem_alloc(sizeof(MenuMessages));
    p = cd_file_buffer;
    cd_read_member(ARCHIVE_STAT, STAT_SCREEN_MESSAGES, p);
    copy_words(&menu_messages, (p + 1), WORD_COUNT(MenuMessages));
    p = (u_long *)((u8 *)p + (*p + 4));
    tim_load_images_at(p + 1, &sp->image_vram[0], &sp->image_vram[1], 1);
    p = cd_file_buffer;
    cd_read_member(ARCHIVE_STAT, STAT_ITEM_NAMES_HIGH_RES, p);
    copy_words(sp->state.grid.messages, (p + 1), WORD_COUNT(MenuMessages));
    p = (u_long *)((u8 *)p + (*p + 4));
    tim_load_images_at(p + 1, &sp->image_vram[2], &sp->image_vram[3], 1);
    cd_read_member(ARCHIVE_STAT, STAT_BACKGROUND, cd_file_buffer);
    tim_load_images_at(cd_file_buffer, &sp->image_vram[4], NULL, 1);
    DrawSync(0);
    cd_read_member(ARCHIVE_STAT, STAT_SCREEN_IMAGES, cd_file_buffer);
    tim_load_images_at(cd_file_buffer, &image, &clut, 1);
    DrawSync(0);
    sp->state.grid.hand_count = 0;
    sp->state.grid.bag_count = 0;
    sp->state.grid.hand_ids = (s16 *)mem_alloc(ITEM_LIST_BYTES(ITEM_TYPES * sizeof(s16)));
    sp->state.grid.bag_ids = (s16 *)mem_alloc(ITEM_LIST_BYTES(ITEM_TYPES * sizeof(s16)));
    if (sp->state.grid.hand_ids == NULL || sp->state.grid.bag_ids == NULL) {
        exit(1);
    }

    fill_words(sp->state.grid.hand_ids, -1, (ITEM_LIMIT + 1) / 2);
    fill_words(sp->state.grid.bag_ids, -1, (ITEM_LIMIT + 1) / 2);
    sp->state.grid.hand_count = 0;
    sp->state.grid.bag_count = 0;
    for (i = 0; i < ITEM_LIMIT; i++) {
        if (ITEM_ICON(i) != 0xff && i < ITEM_LIMIT && i != ITEM_CUNES &&
                inventory.counts[i].count != 0 && i != viewer.equipment[EQUIP_SLOT_RIGHT_RING] &&
                i != viewer.equipment[EQUIP_SLOT_RIGHT_BRACELET] &&
                i != viewer.equipment[EQUIP_SLOT_GLOVES] &&
                i != viewer.equipment[EQUIP_SLOT_RIGHT_HAND] &&
                i != viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE] &&
                i != viewer.equipment[EQUIP_SLOT_QUICK_1] &&
                i != viewer.equipment[EQUIP_SLOT_AMULET] &&
                i != viewer.equipment[EQUIP_SLOT_HELMET] &&
                i != viewer.equipment[EQUIP_SLOT_ARMOR] &&
                i != viewer.equipment[EQUIP_SLOT_BOOTS] &&
                i != viewer.equipment[EQUIP_SLOT_QUICK_3] &&
                i != viewer.equipment[EQUIP_SLOT_LEFT_RING] &&
                i != viewer.equipment[EQUIP_SLOT_LEFT_BRACELET] &&
                i != viewer.equipment[EQUIP_SLOT_GLOVES_MIRROR] &&
                i != viewer.equipment[EQUIP_SLOT_LEFT_HAND] &&
                i != viewer.equipment[EQUIP_SLOT_LEFT_RESERVE] &&
                i != viewer.equipment[EQUIP_SLOT_QUICK_5] &&
                i != viewer.equipment[EQUIP_SLOT_QUICK_2] &&
                i != viewer.equipment[EQUIP_SLOT_QUICK_4]) {
            if (!inventory.counts[i].in_bag) {
                sp->state.grid.hand_ids[sp->state.grid.hand_count++] = i;
            } else {
                sp->state.grid.bag_ids[sp->state.grid.bag_count++] = i;
            }
        }
    }

    sp->state.grid.cell_tex = (DVECTOR *)mem_alloc(40 * sizeof(DVECTOR));
    if (sp->state.grid.cell_tex == NULL) {
        exit(1);
    }

    for (i = 0; i < 20; i++) {
        sp->state.grid.cell_tex[i].vx = i / 4 * 56 + 640;
        sp->state.grid.cell_tex[i].vy = i % 4 * 28 + 124;
    }

    for (i = 20; i < 29; i++) {
        sp->state.grid.cell_tex[i].vx = 960;
        sp->state.grid.cell_tex[i].vy = (i - 20) * 28;
    }

    for (i = 29; i < 40; i++) {
        sp->state.grid.cell_tex[i].vx = (i - 29) / 9 * 56 + 640;
        sp->state.grid.cell_tex[i].vy = (i - 29) % 9 * 28 + 256;
    }

    i = 0;
    total = 0;
    clear.w = 56;
    clear.h = 28;
    cd_state.load_cursor = CD_BUFFER;
    for (n = 40; n--; i++) {
        int size;

        if (total + 4096 > 73728) {
            DrawSync(0);
            cd_state.load_cursor = CD_BUFFER;
            total = 0;
        }

        if (i < 20 && i < sp->state.grid.hand_count) {
            size = cd_read_member(ARCHIVE_ICON, ITEM_ICON(sp->state.grid.hand_ids[i]),
                           cd_state.load_cursor)
                   << 11;
            tim_load_images_at(cd_state.load_cursor, &sp->state.grid.cell_tex[i], NULL, 1);
            total += size;
            cd_state.load_cursor = (u_long *)((u8 *)cd_state.load_cursor + size);
        } else if (i >= 20 && i - 20 < sp->state.grid.bag_count) {
            size = cd_read_member(ARCHIVE_ICON,
                           ITEM_ICON(sp->state.grid.bag_ids[i - 20]),
                           cd_state.load_cursor)
                   << 11;
            tim_load_images_at(cd_state.load_cursor, &sp->state.grid.cell_tex[i], NULL, 1);
            total += size;
            cd_state.load_cursor = (u_long *)((u8 *)cd_state.load_cursor + size);
        } else {
            clear.x = sp->state.grid.cell_tex[i].vx;
            clear.y = sp->state.grid.cell_tex[i].vy;
            ClearImage(&clear, 0, 0, 0);
        }
    }

    shown = -1;
    sp->cursor = 0;
    sp->state.grid.hand_row = 0;
    sp->state.grid.bag_row = 0;
    sp->mode = 1;
    clear_vram();
    DrawSync(0);
    gfx_setup_640x240();
    pad_clear_input();
    for (;;) {
        r0 = sp->state.grid.hand_row;
        r1 = sp->state.grid.bag_row;
        if (pad_state.pressed & PAD_BUTTON_CIRCLE) {
            play_cancel_sound();
            pad_state.pressed = 0;
            if (sp->mode & 0x8000) {
                sp->mode &= 0x7fff;
            } else if (sp->mode == 2) {
                sp->mode = 1;
            } else {
                break;
            }
        }

        if (pad_state.pressed & PAD_BUTTON_CROSS) {
            play_confirm_sound();
            pad_state.pressed = 0;
            if (sp->mode & 0x8000) {
                if (CURSOR_COL < 4) {
                    idx = CURSOR_ROW * 4 + CURSOR_COL + sp->state.grid.hand_row * 4;
                    k = sp->state.grid.bag_count;
                    for (hole = 0; hole < sp->state.grid.bag_count; hole++) {
                        if (sp->state.grid.bag_ids[hole] == -1) {
                            k = hole;
                            break;
                        }
                    }

                    sp->state.grid.bag_ids[k] = sp->state.grid.hand_ids[idx];
                    sp->state.grid.hand_ids[idx] = -1;
                    idx %= 20;
                    move.x = sp->state.grid.cell_tex[idx].vx;
                    move.y = sp->state.grid.cell_tex[idx].vy;
                    move.w = 56;
                    move.h = 28;
                    if (k >= sp->state.grid.bag_row * 4 && k < sp->state.grid.bag_row * 4 + 20) {
                        k %= 20;
                        MoveImage(&move, sp->state.grid.cell_tex[k + 20].vx,
                                sp->state.grid.cell_tex[k + 20].vy);
                    }

                    ClearImage(&move, 0, 0, 0);
                    sp->state.grid.bag_count++;
                    sp->state.grid.hand_count--;
                } else {
                    idx = CURSOR_ROW * 4 + CURSOR_COL + (sp->state.grid.bag_row * 4 - 4);
                    k = sp->state.grid.hand_count;
                    for (hole = 0; hole < sp->state.grid.hand_count; hole++) {
                        if (sp->state.grid.hand_ids[hole] == -1) {
                            k = hole;
                            break;
                        }
                    }

                    sp->state.grid.hand_ids[k] = sp->state.grid.bag_ids[idx];
                    sp->state.grid.bag_ids[idx] = -1;
                    idx %= 20;
                    move.x = sp->state.grid.cell_tex[idx + 20].vx;
                    move.y = sp->state.grid.cell_tex[idx + 20].vy;
                    move.w = 56;
                    move.h = 28;
                    if (k >= sp->state.grid.hand_row * 4 && k < sp->state.grid.hand_row * 4 + 20) {
                        k %= 20;
                        MoveImage(&move, sp->state.grid.cell_tex[k].vx,
                                sp->state.grid.cell_tex[k].vy);
                    }

                    ClearImage(&move, 0, 0, 0);
                    sp->state.grid.hand_count++;
                    sp->state.grid.bag_count--;
                }

                sp->mode &= 0x7fff;
            } else {
                empty = 0;
                if (CURSOR_COL < 4) {
                    int cell = (sp->state.grid.hand_row + CURSOR_ROW) * 4;

                    if (sp->state.grid.hand_ids[cell + CURSOR_COL] == -1) {
                        empty = 1;
                    }
                } else {
                    int cell = (sp->state.grid.bag_row + CURSOR_ROW) * 4 - 4;

                    if (sp->state.grid.bag_ids[cell + CURSOR_COL] == -1) {
                        empty = 1;
                    }
                }

                if (!empty) {
                    sp->mode |= 0x8000;
                }
            }
        }

        if (!(sp->mode & 0x8000)) {
            if (pad_state.pressed & PAD_BUTTON_TRIANGLE) {
                play_confirm_sound();
                pad_state.pressed = 0;
                if (sp->mode == 1) {
                    sp->mode = 2;
                } else if (sp->mode == 2) {
                    sp->mode = 1;
                }
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_RIGHT) {
                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                if (sp->cursor % 8 != 7) {
                    sp->cursor++;
                }
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_LEFT) {
                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                if (sp->cursor & 7) {
                    sp->cursor--;
                }
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_UP) {
                play_cursor_sound();
                if (pad_state.held & PAD_BUTTON_SQUARE) {
                    if (CURSOR_COL < 4) {
                        sp->state.grid.hand_row -= 5;
                        if (sp->state.grid.hand_row < 0) {
                            sp->state.grid.hand_row = 0;
                        }
                    } else {
                        sp->state.grid.bag_row -= 5;
                        if (sp->state.grid.bag_row < 0) {
                            sp->state.grid.bag_row = 0;
                        }
                    }
                } else if (sp->cursor >= 8) {
                    sp->cursor -= 8;
                } else if (CURSOR_COL < 4) {
                    if (sp->state.grid.hand_row > 0) {
                        sp->state.grid.hand_row--;
                    }
                } else if (sp->state.grid.bag_row > 0) {
                    sp->state.grid.bag_row--;
                }

                pad_state.pressed_repeat = 0;
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_DOWN) {
                play_cursor_sound();
                if (pad_state.held & PAD_BUTTON_SQUARE) {
                    if (CURSOR_COL < 4) {
                        sp->state.grid.hand_row += 5;
                        if (sp->state.grid.hand_row > 73) {
                            sp->state.grid.hand_row = 73;
                        }
                    } else {
                        sp->state.grid.bag_row += 5;
                        if (sp->state.grid.bag_row > 73) {
                            sp->state.grid.bag_row = 73;
                        }
                    }
                } else if (sp->cursor < 32) {
                    sp->cursor += 8;
                } else if (CURSOR_COL < 4) {
                    if (sp->state.grid.hand_row < 73) {
                        sp->state.grid.hand_row++;
                    }
                } else if (sp->state.grid.bag_row < 73) {
                    sp->state.grid.bag_row++;
                }

                pad_state.pressed_repeat = 0;
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_L1) {
                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                sp->state.grid.hand_row -= 5;
                if (sp->state.grid.hand_row < 0) {
                    sp->state.grid.hand_row = 0;
                }
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_L2) {
                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                sp->state.grid.hand_row += 5;
                if (sp->state.grid.hand_row > 73) {
                    sp->state.grid.hand_row = 73;
                }
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_R1) {
                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                sp->state.grid.bag_row -= 5;
                if (sp->state.grid.bag_row < 0) {
                    sp->state.grid.bag_row = 0;
                }
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_R2) {
                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                sp->state.grid.bag_row += 5;
                if (sp->state.grid.bag_row > 73) {
                    sp->state.grid.bag_row = 73;
                }
            }

            if (sp->mode == 2) {
                if (CURSOR_COL < 4) {
                    id = sp->state.grid.hand_ids[sp->state.grid.hand_row * 4 +
                                                 (CURSOR_ROW * 4 + CURSOR_COL)];
                } else {
                    id = sp->state.grid.bag_ids[sp->state.grid.bag_row * 4 +
                                                (CURSOR_ROW * 4 + CURSOR_COL) - 4];
                }

                if (shown != id && id != -1) {
                    cd_read_member(ARCHIVE_ICON, ITEM_ICON(id) + 200, cd_file_buffer);
                    tim_load_images_at(cd_file_buffer, &picture, NULL, 1);
                    shown = id;
                }
            }

            if (sp->state.grid.hand_row != r0) {
                if (r0 < sp->state.grid.hand_row) {
                    n = (sp->state.grid.hand_row - r0) * 4;
                    i = sp->state.grid.hand_row * 4 + 20 - n;
                } else {
                    n = (r0 - sp->state.grid.hand_row) * 4;
                    i = sp->state.grid.hand_row * 4;
                }

                used = 0;
                clear.w = 56;
                clear.h = 28;
                cd_state.load_cursor = CD_BUFFER;
                while (n--) {
                    if (used + 4096 > 73728) {
                        DrawSync(0);
                        cd_state.load_cursor = CD_BUFFER;
                        used = 0;
                    }

                    if (sp->state.grid.hand_ids[i] != -1) {
                        int size = cd_read_member(ARCHIVE_ICON,
                                           ITEM_ICON(sp->state.grid.hand_ids[i]),
                                           cd_state.load_cursor)
                                   << 11;

                        tim_load_images_at(
                                cd_state.load_cursor, &sp->state.grid.cell_tex[i % 20], NULL, 1);
                        used += size;
                        cd_state.load_cursor = (u_long *)((u8 *)cd_state.load_cursor + size);
                    } else {
                        clear.x = sp->state.grid.cell_tex[i % 20].vx;
                        clear.y = sp->state.grid.cell_tex[i % 20].vy;
                        ClearImage(&clear, 0, 0, 0);
                    }

                    i++;
                }
            }

            if (sp->state.grid.bag_row != r1) {
                if (r1 < sp->state.grid.bag_row) {
                    n = (sp->state.grid.bag_row - r1) * 4;
                    i = sp->state.grid.bag_row * 4 + 20 - n;
                } else {
                    n = (r1 - sp->state.grid.bag_row) * 4;
                    i = sp->state.grid.bag_row * 4;
                }

                used = 0;
                clear.w = 56;
                clear.h = 28;
                cd_state.load_cursor = CD_BUFFER;
                while (n--) {
                    if (used + 4096 > 73728) {
                        DrawSync(0);
                        cd_state.load_cursor = CD_BUFFER;
                        used = 0;
                    }

                    if (sp->state.grid.bag_ids[i] != -1) {
                        int size = cd_read_member(ARCHIVE_ICON,
                                           ITEM_ICON(sp->state.grid.bag_ids[i]),
                                           cd_state.load_cursor)
                                   << 11;

                        tim_load_images_at(cd_state.load_cursor,
                                &sp->state.grid.cell_tex[i % 20 + 20], NULL, 1);
                        used += size;
                        cd_state.load_cursor = (u_long *)((u8 *)cd_state.load_cursor + size);
                    } else {
                        clear.x = sp->state.grid.cell_tex[i % 20 + 20].vx;
                        clear.y = sp->state.grid.cell_tex[i % 20 + 20].vy;
                        ClearImage(&clear, 0, 0, 0);
                    }

                    i++;
                }
            }
        }

        frame_rate_update();
        menu_arrange_icons_draw();
        sp->blink_phase = (sp->blink_phase + 1) % 32;
    }

    for (i = 0, n = sp->state.grid.hand_count; n;) {
        if (sp->state.grid.hand_ids[i] != -1) {
            inventory.counts[sp->state.grid.hand_ids[i]].in_bag = 0;
            n--;
        }

        i++;
    }

    for (i = 0, n = sp->state.grid.bag_count; n;) {
        if (sp->state.grid.bag_ids[i] != -1) {
            inventory.counts[sp->state.grid.bag_ids[i]].in_bag = 1;
            n--;
        }

        i++;
    }

    menu_load_main_messages();
    mem_free(sp->state.grid.hand_ids);
    mem_free(sp->state.grid.bag_ids);
    mem_free(sp->state.grid.cell_tex);
    mem_free(sp->state.grid.messages);
    menu_reload_assets();
    pad_clear_input();
}

#undef CURSOR_COL
#undef CURSOR_ROW
