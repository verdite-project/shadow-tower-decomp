/*
 * The attribute points screen and the item use page.
 * Part of ST.EXE object st.menu (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGPU.H>
#include <game/core/memory.h>
#include <game/cd/cd.h>
#include <game/core/data.h>
#include <game/world/vis.h>
#include <game/menu/menu.h>
#include <game/sound/sound.h>
#include <game/menu/menu_main.h>
#include <game/input/pad.h>
#include <game/item/item.h>
#include <kf/lib/countof.h>
#include <game/item/item_ids.h>
#include <game/player/player_ids.h>
#include <game/menu/menu_local.h>

/*
 * Lets the player spend points on the fourteen attributes (two columns of
 * seven, none above 999), then adds them to viewer.base_attributes and the total in
 * viewer.sp_total. Returns 0 when cancelled, else 1.
 */
ADDRESS(0x8005e924, 0x2ec)
int menu_attribute_points_run(int points) {
    MenuScratch *sp = MENU_SCRATCH;
    int result;
    int i;

    sp->state.stats.value = points;
    sp->state.stats.selected = 0;
    for (i = 0; i < ATTRIBUTES; i++) {
        sp->state.stats.base[0][i] = viewer.base_attributes[i];
        sp->state.stats.bonus[0][i] = 0;
    }

    pad_clear_input();
    do {
        if (pad_state.pressed & PAD_BUTTON_CIRCLE) {
            pad_state.pressed = 0;
            play_cancel_sound();
            result = 0;
            goto done;
        }

        if (pad_state.pressed_repeat & PAD_BUTTON_UP) {
            pad_state.pressed_repeat = 0;
            play_cursor_sound();
            if (sp->state.stats.selected % 7 == 0) {
                sp->state.stats.selected += 6;
            } else {
                sp->state.stats.selected--;
            }
        }

        if (pad_state.pressed_repeat & PAD_BUTTON_DOWN) {
            pad_state.pressed_repeat = 0;
            play_cursor_sound();
            if (sp->state.stats.selected % 7 == 6) {
                sp->state.stats.selected -= 6;
            } else {
                sp->state.stats.selected++;
            }
        }

        if (pad_state.pressed_repeat & (PAD_BUTTON_RIGHT | PAD_BUTTON_LEFT)) {
            pad_state.pressed_repeat = 0;
            play_cursor_sound();
            if (sp->state.stats.selected < 7) {
                sp->state.stats.selected += 7;
            } else {
                sp->state.stats.selected -= 7;
            }
        }

        if (pad_state.pressed_repeat & PAD_BUTTON_CROSS) {
            pad_state.pressed_repeat = 0;
            if (sp->state.stats.value > 0) {
                if (sp->state.stats.base[0][sp->state.stats.selected] +
                                sp->state.stats.bonus[0][sp->state.stats.selected] <
                        999) {
                    if (sp->state.stats.value >= 2) {
                        play_confirm_sound();
                    }

                    sp->state.stats.bonus[0][sp->state.stats.selected]++;
                    sp->state.stats.value--;
                } else {
                    play_refuse_sound();
                }
            }
        }

        frame_rate_update();
        menu_attribute_points_draw();
    } while (sp->state.stats.value > 0);

    menu_attribute_points_draw();
    for (i = 0; i < ATTRIBUTES; i++) {
        viewer.base_attributes[i] += sp->state.stats.bonus[0][i];
        viewer.sp_total += sp->state.stats.bonus[0][i];
    }

    result = 1;
done:
    pad_clear_input();

    return result;
}

/*
 * The item use page: lists the usable items held (table C ids 268..313
 * of kind 20 or 30), five rows with their icons, and uses the confirmed
 * one (item_use). Returns the use result (game_progress.item_use_result), 0 when
 * cancelled; items from 310 and item 288 recompute the viewer's figures.
 */
ADDRESS(0x8005ec10, 0x77c)
int menu_use_item_run(void) {
    MenuScratch *sp = MENU_SCRATCH;
    int result = 0;
    u8 icons[48] = {
        0x00,
        0xff,
        0x01,
        0x02,
        0x03,
        0xff,
        0x04,
        0x05,
        0x06,
        0x07,
        0x08,
        0x09,
        0x0a,
        0x0b,
        0x0c,
        0xff,
        0xff,
        0xff,
        0x0d,
        0x0e,
        0x0f,
        0x10,
        0x11,
        0xff,
        0x12,
        0x13,
        0x14,
        0x15,
        0x16,
        0x17,
        0x18,
        0x19,
        0x1a,
        0x1b,
        0x1c,
        0x1d,
        0x1e,
        0x1f,
        0x20,
        0x21,
        0xff,
        0xff,
        0xff,
        0xff,
        0x22,
        0x22,
        0x22,
        0x22,
    };
    RECT rect;
    RECT row;
    u8 *image;
    u_long *p;
    int reload;
    int first;
    int from;
    int to;
    int n;
    int i;
    int k;
    s16 id;

    sp->state.page_list.icons[0].vx = 896;
    sp->state.page_list.icons[0].vy = 440;
    sp->state.page_list.icons[1].vx = 920;
    sp->state.page_list.icons[1].vy = 440;
    sp->state.page_list.icons[2].vx = 896;
    sp->state.page_list.icons[2].vy = 464;
    sp->state.page_list.icons[3].vx = 920;
    sp->state.page_list.icons[3].vy = 464;
    sp->state.page_list.icons[4].vx = 896;
    sp->state.page_list.icons[4].vy = 488;
    sp->state.block = (u32 *)mem_alloc(sizeof(MenuMessages));
    image = (u8 *)CD_BUFFER;
    cd_read_member(ARCHIVE_STAT, STAT_ITEM_NAMES, (u_long *)image);
    copy_words(sp->state.block, (image + 4), WORD_COUNT(MenuMessages));
    image += *(u32 *)image + 4;
    tim_load_images_at((u_long *)(image + 4), &sp->image_vram[2], &sp->image_vram[3], 1);
    cd_state.load_cursor = CD_BUFFER;
    cd_read_member(ARCHIVE_ICON, 800, cd_state.load_cursor);
    sp->state.page_list.entries = (s16 *)mem_alloc(ITEM_LIST_BYTES(92));
    sp->state.page_list.count = 0;
    for (i = 268; i < ITEM_LIMIT; i++) {
        if ((vis_table_c.types[i].category == 20 || vis_table_c.types[i].category == 30) &&
                inventory.counts[i].count != 0 && inventory.counts[i].in_bag == 0) {
            sp->state.page_list.entries[sp->state.page_list.count++] = i;
        }
    }

    KF_PORT_HOOK(use_item_listed, sp->state.page_list.entries, sp->state.page_list.count);

    n = 5;
    if (sp->state.page_list.count < 5) {
        n = sp->state.page_list.count;
    }

    for (i = 0; i < n; i++) {
        k = ITEM_USE_ICON(sp->state.page_list.entries[i], icons);
        p = CD_BUFFER;
        while (k--) {
            p = (u_long *)((u8 *)p + (*p + 4));
        }

        rect.x = sp->state.page_list.icons[i].vx;
        rect.y = sp->state.page_list.icons[i].vy;
        rect.w = rect.h = 24;
        KF_PORT_HOOK(use_item_picture, sp->state.page_list.entries[i], &p);
        LoadImage(&rect, p + 6);
    }

    sp->scroll = 0;
    sp->cursor = 0;
    pad_clear_input();
    reload = 0;
    for (;;) {
        first = sp->scroll;
        if (pad_state.pressed & PAD_BUTTON_CROSS) {
            pad_state.pressed = 0;
            if (sp->scroll + sp->cursor < sp->state.page_list.count) {
                item_use(sp->state.page_list.entries[sp->scroll + sp->cursor]);
            } else {
                game_progress.item_use_result = 2;
            }

            if (game_progress.item_use_result == 1) {
                play_confirm_sound();
            } else if (game_progress.item_use_result == 2) {
                play_refuse_sound();
            } else {
                play_cancel_sound();
            }

            if (game_progress.item_use_result != 2) {
                result = game_progress.item_use_result;
                if (game_progress.item_use_result == 1) {
                    id = sp->state.page_list.entries[sp->scroll + sp->cursor];
                    if (ITEM_LIKE(id) >= 310 || ITEM_LIKE(id) == ITEM_DIVINE_SYMBOL) {
                        reload = 1;
                    }
                }

                break;
            }
        }

        if (pad_state.pressed & PAD_BUTTON_CIRCLE) {
            play_cancel_sound();
            pad_state.pressed = 0;
            break;
        }

        if (pad_state.pressed_repeat & PAD_BUTTON_UP) {
            play_cursor_sound();
            pad_state.pressed_repeat = 0;
            if (sp->cursor == 0) {
                if (sp->scroll > 0) {
                    sp->scroll--;
                }
            } else {
                sp->cursor--;
            }

            sp->blink_phase = 0;
        }

        if (pad_state.pressed_repeat & PAD_BUTTON_DOWN) {
            play_cursor_sound();
            pad_state.pressed_repeat = 0;
            if (sp->cursor == 4) {
                if (sp->scroll < sp->state.page_list.count - 5) {
                    sp->scroll++;
                }
            } else {
                sp->cursor++;
            }

            sp->blink_phase = 0;
        }

        if (pad_state.pressed_repeat & PAD_BUTTON_RIGHT) {
            play_cursor_sound();
            pad_state.pressed_repeat = 0;
            sp->scroll += 5;
            if (sp->scroll > sp->state.page_list.count - 5) {
                if (sp->state.page_list.count < 5) {
                    sp->scroll = 0;
                } else {
                    sp->scroll = sp->state.page_list.count - 5;
                }
            }

            sp->blink_phase = 0;
        }

        if (pad_state.pressed_repeat & PAD_BUTTON_LEFT) {
            play_cursor_sound();
            pad_state.pressed_repeat = 0;
            sp->scroll -= 5;
            if (sp->scroll < 0) {
                sp->scroll = 0;
            }

            sp->blink_phase = 0;
        }

        if (sp->scroll != first) {
            if (first < sp->scroll) {
                from = first + 5;
                to = sp->scroll + 5;
            } else {
                from = sp->scroll;
                to = first;
            }

            for (i = from; i < to; i++) {
                k = ITEM_USE_ICON(sp->state.page_list.entries[i], icons);
                p = CD_BUFFER;
                while (k--) {
                    p = (u_long *)((u8 *)p + (*p + 4));
                }

                row.x = sp->state.page_list.icons[i % 5].vx;
                row.y = sp->state.page_list.icons[i % 5].vy;
                row.w = row.h = 24;
                KF_PORT_HOOK(use_item_picture, sp->state.page_list.entries[i], &p);
                LoadImage(&row, p + 6);
            }
        }

        frame_rate_update();
        menu_use_item_draw();
        sp->blink_phase = (sp->blink_phase + 1) % 32;
    }

    pad_clear_input();
    mem_free(sp->state.block);
    mem_free(sp->state.page_list.entries);
    if (reload) {
        player_compute_derived_stats(0);
    }

    {
        u8 *restore = (u8 *)CD_BUFFER;

        cd_read_member(ARCHIVE_STAT, 9, (u_long *)restore);
        tim_load_images_at((u_long *)(restore + 4), NULL, NULL, 0);
        restore += *(u32 *)restore + 4;
        tim_load_images_at((u_long *)(restore + 4), NULL, NULL, 0);
    }

    return result;
}
