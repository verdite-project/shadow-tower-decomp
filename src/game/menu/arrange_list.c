/*
 * The arrange items screen in its list view (two four-column grids of
 * table C ids the player moves ids between): its CD image loads, opening,
 * the loop, closing and menu_arrange_list_run. Starts with cd_queue_busy,
 * a CD ring query retail links here. Defines GRID and RANGE_CLEAR; ST and
 * PAD come from <game/menu/equip_arrange_local.h>.
 * Part of ST.EXE object st.menu_equip_arrange (config/units.toml lists its sources).
 */
#include <kf/lib/abi.h>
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
#include <game/menu/menu.h>
#include <game/world/vis.h>
#include <game/sound/sound.h>
#include <psyq/kernel.h>
#include <psyq/libc.h>
#include <game/menu/arrange_list.h>
#include <game/input/pad.h>
#include <game/menu/menu_main.h>
#include <game/gfx/tim.h>
#include <game/player/player.h>
#include <kf/lib/countof.h>
#include <game/item/item_ids.h>
#include <game/menu/equip_arrange_local.h>

/* Nonzero while the CD request ring still holds a request. */
ADDRESS(0x8006616c, 0x5c)
s16 cd_queue_busy(void) {
    s16 busy;

    EnterCriticalSection();
    busy = 1;
    if (cd_state.current == cd_state.next_free) {
        busy = cd_state.current->kind != CD_REQUEST_NONE;
    }

    ExitCriticalSection();

    return busy;
}

/* The load callback: copies the loaded image to VRAM (640, 0). */
ADDRESS(0x800661c8, 0x44)
void menu_arrange_list_upload_image(void) {
    DVECTOR pos = { 640, 0 };

    tim_load_images_at(cd_file_buffer, &pos, NULL, 1);
    DrawSync(0);
}

ADDRESS(0x8006620c, 0x34)
void menu_arrange_list_queue_image(u16 archive, u16 member) {
    DVECTOR unused;

    cd_queue_read_member(archive, member, (u8 *)cd_file_buffer, menu_arrange_list_upload_image);
}

/*
 * Opens the screen: loads its message tables and images, then lists every
 * held table C id (except 266 and the selected viewer.equipment slots) into
 * the grid of its flag bit. Slots 6 and 12 are not filtered. Message files
 * use a length-prefixed cursor; raw TIM files use the load buffer directly.
 */
ADDRESS(0x80066240, 0x470)
void menu_arrange_list_open(void) {
    DVECTOR tex = { 896, 448 };
    DVECTOR clut = { 544, 502 };
    RECT unused;
    char name[] = "\\st\\itemcg\\icon1\\0000.tim";
    u_long *tim;
    MenuScratch *sp;
    int i;

    arrange_list_state.grid = 104;
    arrange_list_state.range_held = 0;
    arrange_list_state.range_anchor = arrange_list_state.range_end =
            arrange_list_state.range_start = -1;
    menu_show_loading_screen();
    MENU_SCRATCH->state.grid.messages = (MenuMessages *)mem_alloc(sizeof(MenuMessages));
    tim = cd_file_buffer;
    cd_read_member(ARCHIVE_STAT, STAT_SCREEN_MESSAGES, tim);
    copy_words(&menu_messages, (tim + 1), WORD_COUNT(MenuMessages));
    tim = (u_long *)((u8 *)tim + (*tim + sizeof(*tim)));
    tim_load_images_at(tim + 1, &MENU_SCRATCH->image_vram[0], &MENU_SCRATCH->image_vram[1], 1);
    tim = cd_file_buffer;
    cd_read_member(ARCHIVE_STAT, STAT_ITEM_NAMES_HIGH_RES, tim);
    sp = MENU_SCRATCH;
    copy_words(sp->state.grid.messages, (tim + 1), WORD_COUNT(MenuMessages));
    tim = (u_long *)((u8 *)tim + (*tim + sizeof(*tim)));
    tim_load_images_at(tim + 1, &sp->image_vram[2], &sp->image_vram[3], 1);
    cd_read_member(ARCHIVE_STAT, STAT_BACKGROUND, cd_file_buffer);
    tim_load_images_at(cd_file_buffer, &sp->image_vram[4], NULL, 1);
    DrawSync(0);
    cd_read_member(ARCHIVE_STAT, STAT_SCREEN_IMAGES, cd_file_buffer);
    tim_load_images_at(cd_file_buffer, &tex, &clut, 1);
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
        if (ITEM_ICON(i) != 255 && i < ITEM_LIMIT && i != ITEM_CUNES &&
                inventory.counts[i].count && i != viewer.equipment[EQUIP_SLOT_RIGHT_RING] &&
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

    sp->mode = 1;
    sp->cursor = 0;
    sp->state.grid.hand_row = 0;
    sp->state.grid.bag_row = 0;
    arrange_list_state.shown_id = -1;
    clear_vram();
    DrawSync(0);
    gfx_setup_640x240();
}

#define GRID (&sp->state.grid)

/* Resets the held range. */
#define RANGE_CLEAR()    \
    ST.range_held = 0;   \
    ST.range_start = -1; \
    ST.range_end = -1;   \
    ST.range_anchor = -1

/*
 * The screen loop: moves ids between the grids, compacts and scrolls them
 * and draws the frame, until cancel; then writes each listed id's grid back
 * to its flag bit.
 */
ADDRESS(0x800666b0, 0xed0)
void menu_arrange_list_loop(void) {
    MenuScratch *sp = MENU_SCRATCH;
    DVECTOR unused0;
    DVECTOR pos = { 640, 0 };
    char name1[] = "\\st\\itemcg\\icon1\\0000.tim";
    char name5[] = "\\st\\itemcg\\icon5\\0000.tim";
    DVECTOR unused1;
    s16 id;
    s16 n;
    s16 k;
    s16 idx;
    int i, j;
    int range;
    int hole;
    int found;
    int cur;
    int anchor;

    pad_clear_input();
    for (;;) {
        if (PAD.pressed & PAD_BUTTON_CIRCLE) {
            play_cancel_sound();
            PAD.pressed = 0;
            if (sp->mode & 0x8000) {
                sp->mode &= 0x7fff;
            } else if (sp->mode == 2) {
                sp->mode = 1;
            } else {
                break;
            }
        }

        if (PAD.pressed & PAD_BUTTON_CROSS) {
            play_confirm_sound();
            PAD.pressed = 0;
            if (sp->mode & 0x8000) {
                if (ST.grid == 104) {
                    if (!ST.range_held) {
                        ST.range_start = ST.range_end = GRID->hand_row + sp->cursor;
                    }

                    for (range = ST.range_start; range <= ST.range_end; range++) {
                        idx = range;
                        if (GRID->hand_ids[idx] != -1) {
                            k = GRID->bag_count;
                            for (hole = 0; hole < GRID->bag_count; hole++) {
                                if (GRID->bag_ids[hole] == -1) {
                                    k = hole;
                                    break;
                                }
                            }

                            GRID->bag_ids[k] = GRID->hand_ids[idx];
                            GRID->hand_ids[idx] = -1;
                            GRID->bag_count++;
                            GRID->hand_count--;
                        }
                    }
                } else {
                    if (!ST.range_held) {
                        ST.range_start = ST.range_end = GRID->bag_row + sp->cursor;
                    }

                    for (range = ST.range_start; range <= ST.range_end; range++) {
                        idx = range;
                        if (GRID->bag_ids[idx] != -1) {
                            k = GRID->hand_count;
                            for (hole = 0; hole < GRID->hand_count; hole++) {
                                if (GRID->hand_ids[hole] == -1) {
                                    k = hole;
                                    break;
                                }
                            }

                            GRID->hand_ids[k] = GRID->bag_ids[idx];
                            GRID->bag_ids[idx] = -1;
                            GRID->hand_count++;
                            GRID->bag_count--;
                        }
                    }
                }

                RANGE_CLEAR();
                sp->mode &= 0x7fff;
            } else {
                found = 0;
                if (!ST.range_held) {
                    if (ST.grid == 104) {
                        cur = GRID->hand_row;
                        found = GRID->hand_ids[cur + sp->cursor] == -1;
                    } else {
                        cur = GRID->bag_row;
                        if (GRID->bag_ids[cur + sp->cursor] == -1) {
                            found = 1;
                        }
                    }
                } else {
                    found = 1;
                    if (ST.grid == 104) {
                        for (i = ST.range_start; i <= ST.range_end; i++) {
                            if (GRID->hand_ids[i] != -1) {
                                found = 0;
                                break;
                            }
                        }
                    } else {
                        for (i = ST.range_start; i <= ST.range_end; i++) {
                            if (GRID->bag_ids[i] != -1) {
                                found = 0;
                                break;
                            }
                        }
                    }
                }

                if (!found) {
                    sp->mode |= 0x8000;
                }
            }
        }

        if (!(sp->mode & 0x8000)) {
            if (PAD.pressed & PAD_BUTTON_SELECT) {
                play_confirm_sound();
                PAD.pressed = 0;
                if (ST.grid == 104) {
                    for (i = 0; i < ITEM_LIMIT; i++) {
                        if (GRID->hand_ids[i] == -1) {
                            for (j = i; j < ITEM_LIMIT; j++) {
                                if (GRID->hand_ids[j] != -1) {
                                    GRID->hand_ids[i] = GRID->hand_ids[j];
                                    GRID->hand_ids[j] = -1;
                                    break;
                                }
                            }
                        }
                    }
                } else {
                    for (i = 0; i < ITEM_LIMIT; i++) {
                        if (GRID->bag_ids[i] == -1) {
                            for (j = i; j < ITEM_LIMIT; j++) {
                                if (GRID->bag_ids[j] != -1) {
                                    GRID->bag_ids[i] = GRID->bag_ids[j];
                                    GRID->bag_ids[j] = -1;
                                    break;
                                }
                            }
                        }
                    }
                }
            }

            if (PAD.pressed & PAD_BUTTON_SQUARE) {
                play_confirm_sound();
                PAD.pressed = 0;
                if (ST.range_held) {
                    RANGE_CLEAR();
                } else {
                    ST.range_held = 1;
                    if (ST.grid == 104) {
                        cur = GRID->hand_row + sp->cursor;
                    } else {
                        cur = GRID->bag_row + sp->cursor;
                    }

                    ST.range_anchor = ST.range_start = ST.range_end = cur;
                }
            }

            if (PAD.pressed & PAD_BUTTON_TRIANGLE) {
                play_confirm_sound();
                PAD.pressed = 0;
                if (sp->mode == 1) {
                    sp->mode = 2;
                } else if (sp->mode == 2) {
                    sp->mode = 1;
                }
            }

            if (PAD.pressed_repeat & PAD_BUTTON_RIGHT) {
                play_cursor_sound();
                PAD.pressed_repeat = 0;
                if (ST.grid == 104) {
                    ST.grid = 98;
                    RANGE_CLEAR();
                }
            }

            if (PAD.pressed_repeat & PAD_BUTTON_LEFT) {
                play_cursor_sound();
                PAD.pressed_repeat = 0;
                if (ST.grid == 98) {
                    ST.grid = 104;
                    RANGE_CLEAR();
                }
            }

            if (PAD.pressed_repeat & PAD_BUTTON_UP) {
                play_cursor_sound();
                if (PAD.held & PAD_BUTTON_SQUARE) {
                    if (ST.grid == 104) {
                        if (GRID->hand_row == 0) {
                            sp->cursor = 0;
                        }

                        GRID->hand_row -= 11;
                        if (GRID->hand_row < 0) {
                            GRID->hand_row = 0;
                        }
                    } else {
                        if (GRID->bag_row == 0) {
                            sp->cursor = 0;
                        }

                        GRID->bag_row -= 11;
                        if (GRID->bag_row < 0) {
                            GRID->bag_row = 0;
                        }
                    }
                } else if (sp->cursor > 0) {
                    sp->cursor--;
                } else if (ST.grid == 104) {
                    if (GRID->hand_row > 0) {
                        GRID->hand_row--;
                    }
                } else {
                    if (GRID->bag_row > 0) {
                        GRID->bag_row--;
                    }
                }

                PAD.pressed_repeat = 0;
            }

            if (PAD.pressed_repeat & PAD_BUTTON_DOWN) {
                play_cursor_sound();
                if (PAD.held & PAD_BUTTON_SQUARE) {
                    if (ST.grid == 104) {
                        if (GRID->hand_row == 303) {
                            sp->cursor = 10;
                        }

                        GRID->hand_row += 11;
                        if (GRID->hand_row >= 304) {
                            GRID->hand_row = 303;
                        }
                    } else {
                        if (GRID->bag_row == 303) {
                            sp->cursor = 10;
                        }

                        GRID->bag_row += 11;
                        if (GRID->bag_row >= 304) {
                            GRID->bag_row = 303;
                        }
                    }
                } else if (sp->cursor < 10) {
                    sp->cursor++;
                } else if (ST.grid == 104) {
                    if (GRID->hand_row < 303) {
                        GRID->hand_row++;
                    }
                } else {
                    if (GRID->bag_row < 303) {
                        GRID->bag_row++;
                    }
                }

                PAD.pressed_repeat = 0;
            }

            if ((sp->mode == 2 && ST.grid == 104) || sp->mode != 2) {
                if (PAD.pressed_repeat & PAD_BUTTON_L1) {
                    play_cursor_sound();
                    PAD.pressed_repeat = 0;
                    if (ST.grid == 104 && GRID->hand_row == 0) {
                        sp->cursor = 0;
                    }

                    GRID->hand_row -= 11;
                    if (GRID->hand_row < 0) {
                        GRID->hand_row = 0;
                    }
                }

                if (PAD.pressed_repeat & PAD_BUTTON_L2) {
                    play_cursor_sound();
                    PAD.pressed_repeat = 0;
                    if (ST.grid == 104 && GRID->hand_row == 303) {
                        sp->cursor = 10;
                    }

                    GRID->hand_row += 11;
                    if (GRID->hand_row >= 304) {
                        GRID->hand_row = 303;
                    }
                }
            }

            if ((sp->mode == 2 && ST.grid == 98) || sp->mode != 2) {
                if (PAD.pressed_repeat & PAD_BUTTON_R1) {
                    play_cursor_sound();
                    PAD.pressed_repeat = 0;
                    if (ST.grid == 98 && GRID->bag_row == 0) {
                        sp->cursor = 0;
                    }

                    GRID->bag_row -= 11;
                    if (GRID->bag_row < 0) {
                        GRID->bag_row = 0;
                    }
                }

                if (PAD.pressed_repeat & PAD_BUTTON_R2) {
                    play_cursor_sound();
                    PAD.pressed_repeat = 0;
                    if (ST.grid == 98 && GRID->bag_row == 303) {
                        sp->cursor = 10;
                    }

                    GRID->bag_row += 11;
                    if (GRID->bag_row >= 304) {
                        GRID->bag_row = 303;
                    }
                }
            }

            if (ST.range_held) {
                if (ST.grid == 104) {
                    cur = GRID->hand_row + sp->cursor;
                } else {
                    cur = GRID->bag_row + sp->cursor;
                }

                anchor = ST.range_anchor;
                if (anchor < cur) {
                    ST.range_start = anchor;
                    ST.range_end = cur;
                } else {
                    if (cur < anchor) {
                        ST.range_start = cur;
                    } else {
                        ST.range_start = anchor;
                    }

                    ST.range_end = anchor;
                }
            }

            if (sp->mode == 2 && !cd_queue_busy()) {
                if (ST.grid == 104) {
                    id = GRID->hand_ids[GRID->hand_row + sp->cursor];
                } else {
                    id = GRID->bag_ids[GRID->bag_row + sp->cursor];
                }

                if (ST.shown_id != id && id != -1) {
                    menu_arrange_list_queue_image(ARCHIVE_ICON, ITEM_ICON(id) + 200);
                    ST.shown_id = id;
                }
            }
        }

        frame_rate_update();
        menu_arrange_list_draw();
        sp->blink_phase = (sp->blink_phase + 1) % 32;
    }

    for (i = 0, n = GRID->hand_count; n;) {
        if (GRID->hand_ids[i] != -1) {
            inventory.counts[GRID->hand_ids[i]].in_bag = 0;
            n--;
        }

        i++;
    }

    for (i = 0, n = GRID->bag_count; n;) {
        if (GRID->bag_ids[i] != -1) {
            inventory.counts[GRID->bag_ids[i]].in_bag = 1;
            n--;
        }

        i++;
    }
}

/* Closes the screen once the CD ring is idle. */
ADDRESS(0x80067580, 0x74)
void menu_arrange_list_close(void) {
    MenuScratch *sp = MENU_SCRATCH;

    while (cd_queue_busy()) {
        KF_BUSY_WAIT();
    }

    menu_load_main_messages();
    mem_free(sp->state.grid.hand_ids);
    mem_free(sp->state.grid.bag_ids);
    mem_free(sp->state.grid.messages);
    menu_reload_assets();
    pad_clear_input();
}

ADDRESS(0x800675f4, 0x30)
void menu_arrange_list_run(void) {
    menu_arrange_list_open();
    menu_arrange_list_loop();
    menu_arrange_list_close();
}
