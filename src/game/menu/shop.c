/*
 * The shops: opening one (texture page, messages), restoring the texture
 * page, and shop_run, the buy, trade and repair lists. Drawn by shop_draw
 * (st.render).
 * Part of ST.EXE object st.menu (config/units.toml lists its sources).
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
#include <game/world/vis.h>
#include <game/menu/menu.h>
#include <game/sound/sound.h>
#include <game/menu/menu_main.h>
#include <game/input/pad.h>
#include <game/item/item_ids.h>
#include <game/menu/menu_ids.h>
#include <kf/lib/countof.h>

/*
 * Copies the texture page at 896,256 up to 896,0, then loads the menu
 * messages (CD archive 3 member 0) and their font image, and the message
 * copy and image of member 3.
 */
ADDRESS(0x8005f38c, 0x170)
void shop_open(void) {
    MenuScratch *sp = MENU_SCRATCH;
    RECT page = { 896, 256, 64, 256 };
    u8 *p;

    sp->image_vram[0].vx = 960;
    sp->image_vram[0].vy = 256;
    sp->image_vram[1].vx = 560;
    sp->image_vram[1].vy = 495;
    sp->image_vram[2].vx = 896;
    sp->image_vram[2].vy = 256;
    sp->image_vram[3].vx = 560;
    sp->image_vram[3].vy = 497;
    sp->state.block = (u32 *)mem_alloc(sizeof(MenuMessages));
    MoveImage(&page, 896, 0);
    cd_wait_idle();
    p = (u8 *)cd_file_buffer;
    cd_read_member(ARCHIVE_STAT, STAT_MESSAGES, (u_long *)p);
    copy_words(&menu_messages, (p + 4), WORD_COUNT(MenuMessages));
    p += *(u32 *)p + 4;
    tim_load_images_at((u_long *)(p + 4), &sp->image_vram[0], &sp->image_vram[1], 1);
    p = (u8 *)cd_file_buffer;
    cd_read_member(ARCHIVE_STAT, STAT_ITEM_NAMES, (u_long *)p);
    copy_words(sp->state.block, (p + 4), WORD_COUNT(MenuMessages));
    p += *(u32 *)p + 4;
    tim_load_images_at((u_long *)(p + 4), &sp->image_vram[2], &sp->image_vram[3], 1);
    menu_store_screen();
    pad_clear_input();
}

/* Copies the saved page back to 896,256. */
ADDRESS(0x8005f4fc, 0x50)
void shop_restore_texture_page(void) {
    RECT saved = { 896, 0, 64, 256 };

    MoveImage(&saved, 896, 256);
}

/*
 * The shop screens over the game (shop_open opens them): unk2DC bit 0
 * lists the shop's stock (inventory.shop_ids ids with stock left and
 * item_is_uncollected set), bits 1/2 the items held but not equipped to trade
 * for items 284/285, otherwise the damaged items held to repair for
 * viewer.hp. Bit 15 is the confirmation step.
 *
 * The trade test is written as two bit tests (fold merges them into one
 * word-wide read of unk2DC, which is retail's `lw`). The three removals
 * each close their own list gap and take the same exit, the buy only
 * when the stock runs out; jump2 merges the tails. The item's record is
 * indexed through vis_table_c each time, never through a pointer.
 */
ADDRESS(0x8005f54c, 0xacc)
void shop_run(void) {
    MenuScratch *sp = MENU_SCRATCH;
    DVECTOR pos = { 448, 256 };
    int shown;
    int done;
    int cost;
    int kind;
    int i;

    shop_open();
    sp->scroll = 0;
    sp->cursor = 0;
    if (sp->mode & SHOP_MODE_BUY) {
        sp->state.list.ids = (s16 *)mem_alloc(ARRAY_COUNT(inventory.shop_ids) * sizeof(s16));
        sp->state.list.count = 0;
        for (i = 0; i < ARRAY_COUNT(inventory.shop_ids); i++) {
            if (inventory.shop_stock[i] != 0 && item_is_uncollected(inventory.shop_ids[i]) != 0) {
                sp->state.list.ids[sp->state.list.count++] = i;
            }
        }
    } else if ((sp->mode & SHOP_MODE_TRADE_HEALING_POTION) ||
               (sp->mode & SHOP_MODE_TRADE_MAGIC_POTION)) {
        sp->state.list.ids = (s16 *)mem_alloc(ITEM_LIST_BYTES(530));
        sp->state.list.count = 0;
        for (i = 0; i < ITEM_GEAR_LIMIT; i++) {
            ITEM_GEAR_ONLY(i)
            if (inventory.counts[i].count != 0 && i != viewer.equipment[EQUIP_SLOT_RIGHT_RING] &&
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
                sp->state.list.ids[sp->state.list.count++] = i;
            }
        }
    } else {
        sp->state.list.ids = (s16 *)mem_alloc(ITEM_LIST_BYTES(530));
        sp->state.list.count = 0;
        for (i = 0; i < ITEM_GEAR_LIMIT; i++) {
            ITEM_GEAR_ONLY(i)
            if (inventory.counts[i].count != 0 &&
                    vis_table_c.types[i].max_durability != vis_table_c.types[i].durability) {
                sp->state.list.ids[sp->state.list.count++] = i;
            }
        }
    }

    shown = -1;
    for (;;) {
        if (sp->mode & 0x8000) {
            if (pad_state.pressed & PAD_BUTTON_CIRCLE) {
                play_cancel_sound();
                pad_state.pressed = 0;
                sp->mode &= ~0x8000;
            }

            if (pad_state.pressed & PAD_BUTTON_CROSS) {
                pad_state.pressed = 0;
                if ((s16)sp->state.list.confirm_choice == 1) {
                    done = 1;
                    if (sp->mode & SHOP_MODE_BUY) {
                        int id = inventory.shop_ids[sp->state.list.ids[sp->scroll + sp->cursor]];

                        if (inventory.counts[ITEM_CUNES].count < vis_table_c.types[id].price) {
                            done = 0;
                            play_refuse_sound();
                        } else {
                            inventory.counts[ITEM_CUNES].count -= vis_table_c.types[id].price;
                            inventory.counts[id].count++;
                            inventory.shop_stock[sp->state.list.ids[sp->scroll + sp->cursor]]--;
                            if (inventory.shop_stock[sp->state.list.ids[sp->scroll + sp->cursor]] ==
                                    0) {
                                for (i = sp->scroll + sp->cursor; i < sp->state.list.count - 1;
                                        i++) {
                                    sp->state.list.ids[i] = sp->state.list.ids[i + 1];
                                }

                                sp->state.list.count--;
                            }

                            play_confirm_sound();
                            sp->mode &= ~0x8000;
                        }
                    } else if ((sp->mode & SHOP_MODE_TRADE_HEALING_POTION) ||
                               (sp->mode & SHOP_MODE_TRADE_MAGIC_POTION)) {
                        int exchange = 285;
                        int j;

                        if (sp->mode & SHOP_MODE_TRADE_HEALING_POTION) {
                            exchange = 284;
                        }

                        inventory.counts[sp->state.list.ids[sp->scroll + sp->cursor]].count--;
                        inventory.counts[exchange].count++;
                        for (j = sp->scroll + sp->cursor; j < sp->state.list.count - 1; j++) {
                            sp->state.list.ids[j] = sp->state.list.ids[j + 1];
                        }

                        sp->state.list.count--;
                        play_confirm_sound();
                        sp->mode &= ~0x8000;
                    } else {
                        int id = sp->state.list.ids[sp->scroll + sp->cursor];
                        int j;

                        cost = vis_table_c.types[id].repair_price * 2 / 3 *
                               (vis_table_c.types[id].max_durability -
                                       vis_table_c.types[id].durability);
                        if (vis_table_c.types[id].durability == 0) {
                            cost *= 2;
                        }

                        if (cost < viewer.hp) {
                            viewer.hp -= cost;
                            vis_table_c.types[id].durability = vis_table_c.types[id].max_durability;
                            for (j = sp->scroll + sp->cursor; j < sp->state.list.count - 1; j++) {
                                sp->state.list.ids[j] = sp->state.list.ids[j + 1];
                            }

                            sp->state.list.count--;
                            play_confirm_sound();
                            sp->mode &= ~0x8000;
                        } else {
                            done = 0;
                            play_refuse_sound();
                        }
                    }

                    if (done && sp->scroll + 4 >= sp->state.list.count) {
                        if (sp->scroll > 0) {
                            sp->scroll--;
                        } else if (sp->cursor > 0) {
                            sp->cursor--;
                        }
                    }
                } else {
                    play_cancel_sound();
                    pad_state.pressed = 0;
                    sp->mode &= ~0x8000;
                }
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_LEFT) {
                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                sp->blink_phase = 0;
                sp->state.list.confirm_choice = 1;
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_RIGHT) {
                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                sp->blink_phase = 0;
                sp->state.list.confirm_choice = 0;
            }
        } else {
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
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_DOWN) {
                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                if (sp->cursor == 4) {
                    if (sp->scroll < sp->state.list.count - 5) {
                        sp->scroll++;
                    }
                } else {
                    sp->cursor++;
                }
            }

            if (pad_state.pressed & PAD_BUTTON_CROSS) {
                pad_state.pressed = 0;
                if (sp->scroll + sp->cursor >= sp->state.list.count) {
                    play_refuse_sound();
                } else {
                    if (sp->mode & SHOP_MODE_BUY) {
                        kind = ITEM_ICON(
                                inventory.shop_ids[sp->state.list.ids[sp->scroll + sp->cursor]]);
                    } else {
                        kind = ITEM_ICON(sp->state.list.ids[sp->scroll + sp->cursor]);
                    }

                    play_confirm_sound();
                    sp->state.list.confirm_choice = 1;
                    sp->mode |= 0x8000;
                    if (kind != shown) {
                        cd_read_member(ARCHIVE_ICON, kind + 600, cd_file_buffer);
                        tim_load_images_at(cd_file_buffer, &pos, NULL, 1);
                        shown = kind;
                    }
                }
            }
        }

        frame_rate_update();
        shop_draw();
        sp->blink_phase = (sp->blink_phase + 1) % 32;
    }

    shop_restore_texture_page();
    pad_clear_input();
    mem_free(sp->state.list.ids);
    mem_free(sp->state.block);
    menu_restore_screen();
}
