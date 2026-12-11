/*
 * The area list page and the options page.
 * Part of ST.EXE object st.menu (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <kf/lib/offsetof.h>
#include <game/cd/cd.h>
#include <game/core/data.h>
#include <game/menu/menu.h>
#include <game/sound/sound.h>
#include <game/menu/menu_main.h>
#include <game/input/pad.h>
#include <kf/lib/countof.h>

/*
 * The area list page: marks the areas not yet visited (89) and the groups
 * with none visited (99), shows ten rows from the first row and scrolls
 * them while the list is shown (area_info_list_shown).
 */
ADDRESS(0x80060018, 0x31c)
void menu_area_info_run(void) {
    MenuScratch *sp = MENU_SCRATCH;
    s32 areas[35] = {
        90,
        4,
        5,
        1,
        6,
        91,
        11,
        27,
        12,
        28,
        15,
        33,
        92,
        3,
        20,
        24,
        18,
        93,
        10,
        21,
        32,
        37,
        94,
        9,
        8,
        13,
        38,
        95,
        2,
        17,
        96,
        25,
        26,
        14,
        23,
    };
    s32 *head;
    int seen;
    int moved;
    int i;

    head = NULL;
    pad_clear_input();
    seen = 0;
    sp->state.map.scroll = 0;
    sp->state.map.current = -1;
    for (i = 0; i < ARRAY_COUNT(areas); i++) {
        if (areas[i] >= 90) {
            if (head != NULL && !seen) {
                *head = 99;
            }

            head = &areas[i];
            seen = 0;
            continue;
        }

        if (game_progress.areas_visited[areas[i]] & 1) {
            seen = 1;
        } else {
            areas[i] = 89;
        }

        if (sp->state.map.current == -1 && areas[i] == area_state.area) {
            sp->state.map.current = *head;
        }
    }

    if (!seen) {
        *head = 99;
    }

    for (i = 0; i < ARRAY_COUNT(sp->state.map.ids); i++) {
        sp->state.map.ids[i] = areas[i];
    }

    for (;;) {
        moved = 0;
        if (pad_state.pressed & PAD_BUTTON_CIRCLE) {
            area_info_list_shown = 0;
            pad_state.pressed = 0;
            play_cancel_sound();
            break;
        }

        if (area_info_list_shown == 1) {
            if (pad_state.pressed_repeat & PAD_BUTTON_UP) {
                pad_state.pressed_repeat = 0;
                if (sp->state.map.scroll > 0) {
                    play_cursor_sound();
                    moved = 1;
                    sp->state.map.scroll--;
                }
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_DOWN) {
                pad_state.pressed_repeat = 0;
                if (sp->state.map.scroll < 25) {
                    play_cursor_sound();
                    moved = 1;
                    sp->state.map.scroll++;
                }
            }

            area_info_first_row = sp->state.map.scroll;
        } else {
            area_info_first_row = 0;
        }

        if (moved) {
            for (i = 0; i < ARRAY_COUNT(sp->state.map.ids); i++) {
                sp->state.map.ids[i] = areas[sp->state.map.scroll + i];
            }
        }

        KF_PORT_HOOK(menu_page_flip);
        if (pad_state.pressed_repeat & PAD_BUTTON_L1) {
            pad_state.pressed_repeat = 0;
            area_info_list_shown = 0;
        }

        if (pad_state.pressed_repeat & PAD_BUTTON_R1) {
            pad_state.pressed_repeat = 0;
            area_info_list_shown = 1;
        }

        frame_rate_update();
        menu_area_info_draw();
    }

    pad_clear_input();
}

/*
 * Page 1 (mode 1) edits the option bytes game_settings.sfx_volume (a 0..63
 * slider) and walk_bob..vibration (on/off), row 5 opens page 2. Page 2 lists the
 * twelve button masks (pad_state.buttons) as button numbers
 * (MenuState.levels); a row waits for the next button (scroll), row 12
 * restores the defaults, row 13 returns, and buttons used twice mark
 * levels.flags.
 */
ADDRESS(0x80060334, 0x878)
void menu_options_run(void) {
    MenuScratch *sp = MENU_SCRATCH;
    u16 *key;

    sp->cursor = 0;
    sp->mode = 1;
    pad_clear_input();
    while (1) {
        if (sp->mode == 1) {
            if (pad_state.pressed & PAD_BUTTON_CIRCLE) {
                play_cancel_sound();
                pad_state.pressed = 0;
                break;
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_UP) {
                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                if (sp->cursor == 0) {
                    sp->cursor = 5;
                } else {
                    sp->cursor--;
                }
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_DOWN) {
                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                if (sp->cursor == 5) {
                    sp->cursor = 0;
                } else {
                    sp->cursor++;
                }
            }

            if (pad_state.pressed & PAD_BUTTON_CROSS) {
                pad_state.pressed = 0;
                if (sp->cursor == 5) {
                    const u16 *decode = pad_state.buttons;
                    int i;

                    play_confirm_sound();
                    for (i = 0; i < ARRAY_COUNT(sp->state.levels.level); i++, decode++) {
                        if (*decode & 0x1000) {
                            sp->state.levels.level[i] = 0;
                        } else if (*decode & 0x2000) {
                            sp->state.levels.level[i] = 1;
                        } else if (*decode & 0x8000) {
                            sp->state.levels.level[i] = 2;
                        } else if (*decode & 0x4000) {
                            sp->state.levels.level[i] = 3;
                        } else if (*decode & 0x80) {
                            sp->state.levels.level[i] = 4;
                        } else if (*decode & 0x10) {
                            sp->state.levels.level[i] = 5;
                        } else if (*decode & 0x20) {
                            sp->state.levels.level[i] = 6;
                        } else if (*decode & 0x40) {
                            sp->state.levels.level[i] = 7;
                        } else if (*decode & 0x400) {
                            sp->state.levels.level[i] = 8;
                        } else if (*decode & 0x100) {
                            sp->state.levels.level[i] = 9;
                        } else if (*decode & 0x800) {
                            sp->state.levels.level[i] = 10;
                        } else if (*decode & 0x200) {
                            sp->state.levels.level[i] = 11;
                        }
                    }

                    sp->cursor = 0;
                    sp->mode = 2;
                    sp->scroll = 0;
                    sp->state.levels.flags = 0;
                }
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_RIGHT) {
                u8 *option = (u8 *)&game_settings + offsetof(GameSettings, sfx_volume);

                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                if (sp->cursor <= 0) {
                    if (option[sp->cursor] < 63) {
                        option[sp->cursor]++;
                    }
                } else if (sp->cursor < 5) {
                    option[sp->cursor] = 0;
                }
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_LEFT) {
                u8 *option = (u8 *)&game_settings + offsetof(GameSettings, sfx_volume);

                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                if (sp->cursor <= 0) {
                    if (option[sp->cursor] != 0) {
                        option[sp->cursor]--;
                    }
                } else if (sp->cursor < 5) {
                    option[sp->cursor] = 1;
                }
            }
        } else if (sp->scroll == 0) {
            if (pad_state.pressed & PAD_BUTTON_CIRCLE) {
                if (sp->state.levels.flags == 0) {
                    pad_update_action_mask();
                    play_confirm_sound();
                    pad_state.pressed = 0;
                    sp->mode = 1;
                    sp->cursor = 5;
                } else {
                    play_refuse_sound();
                    pad_state.pressed = 0;
                }
            }

            if (pad_state.pressed & PAD_BUTTON_CROSS) {
                pad_state.pressed = 0;
                if (sp->cursor < 12) {
                    play_confirm_sound();
                    sp->blink_phase = 0;
                    sp->scroll = 1;
                } else if (sp->cursor == 12) {
                    play_confirm_sound();
                    pad_set_default_buttons();
                    pad_update_action_mask();
                    sp->state.levels.level[0] = 5;
                    sp->state.levels.level[1] = 7;
                    sp->state.levels.level[2] = 4;
                    sp->state.levels.level[3] = 6;
                    sp->state.levels.level[4] = 8;
                    sp->state.levels.level[5] = 10;
                    sp->state.levels.level[6] = 9;
                    sp->state.levels.level[7] = 11;
                    sp->state.levels.level[9] = 2;
                    sp->state.levels.flags = 0;
                    sp->state.levels.level[8] = 0;
                    sp->state.levels.level[11] = 1;
                    sp->state.levels.level[10] = 3;
                } else if (sp->state.levels.flags == 0) {
                    pad_update_action_mask();
                    play_confirm_sound();
                    pad_state.pressed = 0;
                    sp->mode = 1;
                    sp->cursor = 5;
                } else {
                    play_refuse_sound();
                    pad_state.pressed = 0;
                }
            }

            if (pad_state.pressed & PAD_BUTTON_START) {
                play_cursor_sound();
                pad_state.pressed = 0;
                sp->cursor = 13;
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_UP) {
                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                if (sp->cursor == 0) {
                    sp->cursor = 12;
                } else if (sp->cursor == 6) {
                    sp->cursor = 13;
                } else if (sp->cursor == 12) {
                    sp->cursor = 5;
                } else if (sp->cursor == 13) {
                    sp->cursor = 11;
                } else {
                    sp->cursor--;
                }
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_DOWN) {
                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                if (sp->cursor == 12) {
                    sp->cursor = 0;
                } else if (sp->cursor == 5) {
                    sp->cursor = 12;
                } else if (sp->cursor == 11) {
                    sp->cursor = 13;
                } else if (sp->cursor == 13) {
                    sp->cursor = 6;
                } else {
                    sp->cursor++;
                }
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_RIGHT) {
                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                if (sp->cursor < 6) {
                    sp->cursor += 6;
                } else if (sp->cursor == 12) {
                    sp->cursor = 13;
                } else if (sp->cursor == 13) {
                    sp->cursor = 12;
                } else {
                    sp->cursor -= 6;
                }
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_LEFT) {
                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                if (sp->cursor < 7) {
                    sp->cursor += 6;
                } else if (sp->cursor == 12) {
                    sp->cursor = 13;
                } else if (sp->cursor == 13) {
                    sp->cursor = 12;
                } else {
                    sp->cursor -= 6;
                }
            }
        } else if (pad_state.pressed) {
            key = &pad_state.buttons[sp->cursor];
            if (pad_state.pressed & PAD_BUTTON_TRIANGLE) {
                sp->state.levels.level[sp->cursor] = 0;
                *key = 0x1000;
            } else if (pad_state.pressed & PAD_BUTTON_CIRCLE) {
                sp->state.levels.level[sp->cursor] = 1;
                *key = 0x2000;
            } else if (pad_state.pressed & PAD_BUTTON_SQUARE) {
                sp->state.levels.level[sp->cursor] = 2;
                *key = 0x8000;
            } else if (pad_state.pressed & PAD_BUTTON_CROSS) {
                sp->state.levels.level[sp->cursor] = 3;
                *key = 0x4000;
            } else if (pad_state.pressed & PAD_BUTTON_LEFT) {
                sp->state.levels.level[sp->cursor] = 4;
                *key = 0x80;
            } else if (pad_state.pressed & PAD_BUTTON_UP) {
                sp->state.levels.level[sp->cursor] = 5;
                *key = 0x10;
            } else if (pad_state.pressed & PAD_BUTTON_RIGHT) {
                sp->state.levels.level[sp->cursor] = 6;
                *key = 0x20;
            } else if (pad_state.pressed & PAD_BUTTON_DOWN) {
                sp->state.levels.level[sp->cursor] = 7;
                *key = 0x40;
            } else if (pad_state.pressed & PAD_BUTTON_L1) {
                sp->state.levels.level[sp->cursor] = 8;
                *key = 0x400;
            } else if (pad_state.pressed & PAD_BUTTON_L2) {
                sp->state.levels.level[sp->cursor] = 9;
                *key = 0x100;
            } else if (pad_state.pressed & PAD_BUTTON_R1) {
                sp->state.levels.level[sp->cursor] = 10;
                *key = 0x800;
            } else if (pad_state.pressed & PAD_BUTTON_R2) {
                sp->state.levels.level[sp->cursor] = 11;
                *key = 0x200;
            }

            {
                const u16 *scan = pad_state.buttons;
                int used = 15;
                int i;

                sp->state.levels.flags = 0;
                for (i = 0; i < 12; i++, scan++) {
                    if (*scan & used) {
                        sp->state.levels.flags |= *scan;
                    } else {
                        used |= *scan;
                    }
                }
            }
            pad_state.pressed = 0;
            pad_state.pressed_repeat = 0;
            sp->scroll = 0;
        }

        frame_rate_update();
        if (sp->mode == 2) {
            menu_button_config_draw();
        } else {
            menu_options_draw();
        }

        sp->blink_phase = (sp->blink_phase + 1) % 32;
    }

    pad_clear_input();
}
