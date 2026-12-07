/*
 * The pause menu's entry and page loop: storing and restoring the screen,
 * loading the menu messages and the loading screen, reloading the assets
 * after the menu, opening and closing a menu screen (card_screen_open and
 * card_screen_close), and menu_main_run. Drawn by menu_main_draw
 * (st.render).
 * ST.EXE object st.menu_main.
 */
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/core/memory.h>
#include <game/cd/cd.h>
#include <game/core/data.h>
#include <game/core/scratch.h>
#include <game/world/vis.h>
#include <game/menu/menu.h>
#include <game/area/area.h>
#include <game/player/player.h>
#include <game/sound/sound.h>
#include <game/menu/menu_main.h>
#include <game/player/stats.h>
#include <game/save/card.h>
#include <game/input/pad.h>
#include <game/world/world.h>
#include <game/ui/loading_screen.h>
#include <game/menu/arrange_list.h>
#include <game/menu/equip.h>
#include <kf/lib/countof.h>

SDATA(0x800880a4, 0x8)

ADDRESS(0x80058c04, 0x20)
void menu_store_screen(void) {
    gfx_store_screen();
}

ADDRESS(0x80058c24, 0x28)
void menu_restore_screen(void) {
    equip_load_item_slot_pictures();
    gfx_restore_buffers();
}

/* Loads member 0 of archive 3: the menu messages, then the menu image. */
ADDRESS(0x80058c4c, 0x7c)
void menu_load_main_messages(void) {
    u_long *image;

    image = cd_file_buffer;
    cd_read_member(ARCHIVE_STAT, STAT_MESSAGES, image);
    copy_words(&menu_messages, (image + 1), WORD_COUNT(MenuMessages));
    image = (u_long *)((u8 *)image + (cd_file_buffer[0] + 4));
    tim_load_images_at(image + 1, &MENU_SCRATCH->image_vram[0], &MENU_SCRATCH->image_vram[1], 1);
}

ADDRESS(0x80058cc8, 0x68)
void menu_show_loading_screen(void) {
    RECT rect = { 576, 384, 64, 16 };
    DVECTOR size = { 576, 480 };

    KF_PORT_HOOK(menu_load);
    ResetGraph(1);
    loading_screen_show();
    loading_screen_end();
}

/* Reloads the menu and the viewer's equipment models after the menu. */
ADDRESS(0x80058d30, 0x94)
void menu_reload_assets(void) {
    KF_PORT_HOOK(menu_load);
    loading_screen_show();
    menu_load_main_messages();
    area_reload_images();
    player_load_equipment_model(viewer.equipment[EQUIP_SLOT_RIGHT_HAND], 0, 1);
    player_load_equipment_model(viewer.equipment[EQUIP_SLOT_LEFT_HAND], 1, 1);
    player_load_equipment_model(viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE], 2, 1);
    player_load_equipment_model(viewer.equipment[EQUIP_SLOT_LEFT_RESERVE], 3, 1);
    player_load_magic(viewer.equipment[EQUIP_SLOT_RIGHT_MAGIC], 0);
    player_load_magic(viewer.equipment[EQUIP_SLOT_LEFT_MAGIC], 1);
    loading_screen_end();
}

/* Opens a menu screen: the VRAM positions, the menu loads and the HUD. */
ADDRESS(0x80058dc4, 0x110)
void card_screen_open(int arg0, int arg1) {
    MenuScratch *sp = MENU_SCRATCH;
    u_long *image;

    (void)arg1;
    sp->image_vram[0].vx = 960;
    sp->image_vram[0].vy = 256;
    sp->image_vram[1].vx = 560;
    sp->image_vram[1].vy = 495;
    sp->image_vram[2].vx = 896;
    sp->image_vram[2].vy = 256;
    sp->image_vram[3].vx = 560;
    sp->image_vram[3].vy = 497;
    sp->image_vram[4].vx = 768;
    sp->image_vram[4].vy = 256;
    cd_wait_idle();
    image = cd_file_buffer;
    cd_read_member(ARCHIVE_STAT, STAT_MESSAGES, image);
    copy_words(&menu_messages, (image + 1), WORD_COUNT(MenuMessages));
    image = (u_long *)((u8 *)image + (cd_file_buffer[0] + 4));
    tim_load_images_at(image + 1, &sp->image_vram[0], &sp->image_vram[1], 1);
    menu_store_screen();
    sp->font_mode = MENU_FONT_LOW_RES;
    sp->save_fresh = 0;
    if (arg0) {
        sp->mode = 256;
    } else {
        sp->mode = 1;
    }

    DrawSync(0);
}

ADDRESS(0x80058ed4, 0x20)
void card_screen_close(void) {
    menu_restore_screen();
}

/* The pause menu: runs the selected page until one closes the menu. */
ADDRESS(0x80058ef4, 0x310)
void menu_main_run(void) {
    MenuScratch *sp = MENU_SCRATCH;
    u_long *image;

    sp->image_vram[0].vx = 960;
    sp->image_vram[0].vy = 256;
    sp->image_vram[1].vx = 560;
    sp->image_vram[1].vy = 495;
    sp->image_vram[2].vx = 896;
    sp->image_vram[2].vy = 256;
    sp->image_vram[3].vx = 560;
    sp->image_vram[3].vy = 497;
    sp->image_vram[4].vx = 768;
    sp->image_vram[4].vy = 256;
    cd_wait_idle();
    image = cd_file_buffer;
    cd_read_member(ARCHIVE_STAT, STAT_MESSAGES, image);
    copy_words(&menu_messages, (image + 1), WORD_COUNT(MenuMessages));
    image = (u_long *)((u8 *)image + (cd_file_buffer[0] + 4));
    tim_load_images_at(image + 1, &sp->image_vram[0], &sp->image_vram[1], 1);
    menu_store_screen();
    sp->main_row = MENU_ROW_USE_ITEM;
    pad_clear_input();
    DrawSync(0);
    for (;;) {
        if (pad_state.pressed & PAD_BUTTON_CIRCLE) {
            play_cancel_sound();
            pad_state.pressed = 0;
            break;
        }

        if (pad_state.pressed & PAD_BUTTON_TRIANGLE) {
            play_confirm_sound();
            pad_state.pressed = 0;
            sp->font_mode = MENU_FONT_LOW_RES;
            menu_area_info_run();
        }

        if (pad_state.pressed & PAD_BUTTON_CROSS) {
            play_confirm_sound();
            pad_state.pressed = 0;
            if ((s16)sp->main_row == MENU_ROW_USE_ITEM) {
                sp->font_mode = MENU_FONT_LOW_RES;
                if (menu_use_item_run() == 1) {
                    break;
                }
            } else if ((s16)sp->main_row == MENU_ROW_EQUIP) {
                sp->font_mode = MENU_FONT_LOW_RES;
                menu_equip_run();
            } else if ((s16)sp->main_row == MENU_ROW_ARRANGE_ITEMS) {
                viewer.free_anims_after_menu = 1;
                sp->font_mode = MENU_FONT_HIGH_RES;
                if (pad_state.held & PAD_BUTTON_R1) {
                    menu_arrange_icons_run();
                } else {
                    menu_arrange_list_run();
                }
            } else if ((s16)sp->main_row == MENU_ROW_CREATURE_BOOK) {
                viewer.free_anims_after_menu = 1;
                sp->font_mode = MENU_FONT_HIGH_RES;
                menu_creature_book_run();
            } else if ((s16)sp->main_row == MENU_ROW_EQUIP_INFO) {
                viewer.free_anims_after_menu = 1;
                sp->font_mode = MENU_FONT_HIGH_RES;
                menu_equip_info_run();
            } else if ((s16)sp->main_row == MENU_ROW_OPTIONS) {
                sp->font_mode = MENU_FONT_LOW_RES;
                menu_options_run();
            } else if ((s16)sp->main_row == MENU_ROW_LOAD_DATA) {
                sp->mode = 1;
                sp->font_mode = MENU_FONT_LOW_RES;
                sp->show_backdrop = 1;
                if (card_screen_run(1) == 1) {
                    break;
                }
            } else if ((s16)sp->main_row == MENU_ROW_END_GAME) {
                sp->font_mode = MENU_FONT_LOW_RES;
                if (menu_end_game_run() == 1) {
                    break;
                }
            }
        }

        if (pad_state.pressed_repeat & PAD_BUTTON_DOWN) {
            play_cursor_sound();
            pad_state.pressed_repeat = 0;
            sp->main_row++;
            if ((s16)sp->main_row >= MENU_ROWS) {
                sp->main_row = MENU_ROW_USE_ITEM;
            }
        }

        if (pad_state.pressed_repeat & PAD_BUTTON_UP) {
            play_cursor_sound();
            pad_state.pressed_repeat = 0;
            sp->main_row--;
            if ((s16)sp->main_row < 0) {
                sp->main_row = MENU_ROW_END_GAME;
            }
        }

        sp->font_mode = MENU_FONT_LOW_RES;
        frame_rate_update();
        menu_main_draw();
    }

    pad_clear_input();
    menu_restore_screen();
}
