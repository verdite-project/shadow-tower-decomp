/*
 * The creature book page: the grid of the kinds met, with their pictures,
 * and the detail page of one. Drawn by menu_creature_book_draw
 * (st.render).
 * Part of ST.EXE object st.menu (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/core/memory.h>
#include <game/cd/cd.h>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <game/menu/menu.h>
#include <game/sound/sound.h>
#include <game/menu/menu_main.h>
#include <game/input/pad.h>
#include <game/gfx/tim.h>
#include <kf/lib/countof.h>
#include <game/menu/menu_local.h>

/*
 * The creature book: lists the kinds set in game_progress.creature_kind_bits[0] five to a row,
 * three rows shown with their pictures, and shows the detail page of the
 * confirmed one (menu_creature_book_draw draws the page).
 *
 * The detail load is skipped for the id in `shown`, which starts as -1
 * and is never updated here (shop_run's shop screens keep theirs
 * current): a call-crossing variable with no saved register left, so
 * retail rematerialises the -1 in the reload register at the test.
 */
ADDRESS(0x8005c7fc, 0xa60)
void menu_creature_book_run(void) {
    MenuScratch *sp = MENU_SCRATCH;
    DVECTOR image = { 896, 448 };
    DVECTOR clut = { 544, 502 };
    DVECTOR detail = { 960, 446 };
    DVECTOR detail_clut = { 560, 498 };
    u8 unused[64];
    u32 *bits;
    u32 bit;
    u_long *p;
    int col;
    int row;
    int first;
    int shown = -1;
    int used;
    int n;
    int i;

    menu_show_loading_screen();
    sp->state.book.names = (MenuMessages *)mem_alloc(sizeof(MenuMessages));
    sp->state.book.entries = (CreatureBookEntry *)mem_alloc(151 * sizeof(CreatureBookEntry));
    sp->state.book.cell_tex[0].vx = 640;
    sp->state.book.cell_tex[0].vy = 144;
    sp->state.book.cell_tex[1].vx = 640;
    sp->state.book.cell_tex[1].vy = 192;
    sp->state.book.cell_tex[2].vx = 736;
    sp->state.book.cell_tex[2].vy = 144;
    sp->state.book.cell_tex[3].vx = 736;
    sp->state.book.cell_tex[3].vy = 192;
    sp->state.book.cell_tex[4].vx = 832;
    sp->state.book.cell_tex[4].vy = 144;
    sp->state.book.cell_tex[5].vx = 928;
    sp->state.book.cell_tex[5].vy = 0;
    sp->state.book.cell_tex[6].vx = 928;
    sp->state.book.cell_tex[6].vy = 48;
    sp->state.book.cell_tex[7].vx = 928;
    sp->state.book.cell_tex[7].vy = 96;
    sp->state.book.cell_tex[8].vx = 928;
    sp->state.book.cell_tex[8].vy = 144;
    sp->state.book.cell_tex[9].vx = 928;
    sp->state.book.cell_tex[9].vy = 192;
    sp->state.book.cell_tex[10].vx = 640;
    sp->state.book.cell_tex[10].vy = 256;
    sp->state.book.cell_tex[11].vx = 640;
    sp->state.book.cell_tex[11].vy = 304;
    sp->state.book.cell_tex[12].vx = 640;
    sp->state.book.cell_tex[12].vy = 352;
    sp->state.book.cell_tex[13].vx = 640;
    sp->state.book.cell_tex[13].vy = 400;
    sp->state.book.cell_tex[14].vx = 640;
    sp->state.book.cell_tex[14].vy = 448;
    sp->state.book.image.vx = 640;
    sp->state.book.image.vy = 0;
    sp->state.book.kinds = (BookKind *)mem_alloc(BOOK_ROOM * sizeof(BookKind));
    sp->state.book.count = 0;
    n = 0;
    bits = game_progress.creature_kind_bits[0];
    bit = 1;
    for (i = 0; i < 151; i++) {
        if (n == 32) {
            n = 0;
            bit = 1;
            bits++;
        }

        if (*bits & bit) {
            sp->state.book.kinds[sp->state.book.count++] = i;
        }

        bit <<= 1;
        n++;
    }

    KF_PORT_HOOK(book_listed, sp->state.book.kinds, &sp->state.book.count);

    sp->state.book.rows = sp->state.book.count / 5;
    sp->state.book.last = sp->state.book.count % 5;
    sp->scroll = sp->state.book.rows - 2;
    if (sp->scroll < 0) {
        sp->scroll = 0;
    }

    p = CD_BUFFER;
    cd_read_member(ARCHIVE_STAT, STAT_SCREEN_MESSAGES, p);
    copy_words(&menu_messages, (p + 1), WORD_COUNT(MenuMessages));
    p = (u_long *)((u8 *)p + (*p + 4));
    tim_load_images_at(p + 1, &sp->image_vram[0], &sp->image_vram[1], 1);
    p = CD_BUFFER;
    cd_read_member(ARCHIVE_STAT, STAT_CREATURE_NAMES, p);
    copy_words(sp->state.book.names, (p + 1), WORD_COUNT(MenuMessages));
    p = (u_long *)((u8 *)p + (*p + 4));
    tim_load_images_at(p + 1, &sp->image_vram[2], &sp->image_vram[3], 1);
    cd_read_member(ARCHIVE_STAT, STAT_BACKGROUND, CD_BUFFER);
    tim_load_images_at(CD_BUFFER, &sp->image_vram[4], NULL, 1);
    DrawSync(0);
    cd_read_member(ARCHIVE_STAT, STAT_SCREEN_IMAGES, CD_BUFFER);
    tim_load_images_at(CD_BUFFER, &image, &clut, 1);
    DrawSync(0);
    cd_read_member(ARCHIVE_CRT, 400, CD_BUFFER);
    copy_words(sp->state.book.entries, CD_BUFFER, 151 * WORD_COUNT(CreatureBookEntry));
    cd_state.load_cursor = CD_BUFFER;
    n = 15;
    if (sp->state.book.count < 16) {
        n = sp->state.book.count;
    }

    used = 0;
    for (i = 0; i < n; i++) {
        int k = sp->scroll * 5 + i;

        if (k < sp->state.book.count) {
            if (used + 10240 > 73728) {
                DrawSync(0);
                cd_state.load_cursor = CD_BUFFER;
                used = 0;
            }

            {
                int size =
                        cd_read_member(ARCHIVE_CRT, BOOK_CELL(sp->state.book.kinds[k]),
                                cd_state.load_cursor)
                        << 11;

                tim_load_images_at(cd_state.load_cursor, &sp->state.book.cell_tex[k % 15], NULL, 1);
                used += size;
                cd_state.load_cursor = (u_long *)((u8 *)cd_state.load_cursor + size);
            }
        }
    }

    clear_vram();
    DrawSync(0);
    gfx_setup_640x240();
    sp->mode = 1;
    sp->cursor = 0;
    pad_clear_input();
    for (;;) {
        first = sp->scroll;
        if (sp->mode == 1) {
            col = (s16)(sp->cursor % 5);
            row = (s16)(sp->cursor / 5);
            if (pad_state.pressed & PAD_BUTTON_CIRCLE) {
                play_cancel_sound();
                pad_state.pressed = 0;
                break;
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_RIGHT) {
                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                if (col < 4) {
                    sp->cursor++;
                }
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_LEFT) {
                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                if (col != 0) {
                    sp->cursor--;
                }
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_UP) {
                play_cursor_sound();
                if (pad_state.held & PAD_BUTTON_SQUARE) {
                    sp->scroll -= 3;
                    if (sp->scroll < 0) {
                        sp->scroll = 0;
                    }
                } else if (row > 0) {
                    sp->cursor -= 5;
                } else if (sp->scroll > 0) {
                    sp->scroll--;
                }

                pad_state.pressed_repeat = 0;
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_DOWN) {
                play_cursor_sound();
                if (pad_state.held & PAD_BUTTON_SQUARE) {
                    if (sp->state.book.rows > 2) {
                        sp->scroll += 3;
                        if (sp->scroll > sp->state.book.rows - 2) {
                            sp->scroll = sp->state.book.rows - 2;
                        }
                    }
                } else if (sp->scroll + row < sp->state.book.rows) {
                    if (row < 2) {
                        sp->cursor += 5;
                    } else if (sp->scroll <= sp->state.book.rows - 3) {
                        sp->scroll++;
                    }
                }

                pad_state.pressed_repeat = 0;
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_R1) {
                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                sp->scroll -= 3;
                if (sp->scroll < 0) {
                    sp->scroll = 0;
                }
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_R2) {
                play_cursor_sound();
                pad_state.pressed_repeat = 0;
                if (sp->state.book.rows > 2) {
                    sp->scroll += 3;
                    if (sp->scroll > sp->state.book.rows - 2) {
                        sp->scroll = sp->state.book.rows - 2;
                    }
                }
            }

            if (pad_state.pressed & (PAD_BUTTON_TRIANGLE | PAD_BUTTON_CROSS)) {
                int k;

                play_confirm_sound();
                pad_state.pressed = 0;
                k = sp->scroll * 5 + sp->cursor;
                if (k < sp->state.book.count) {
                    if (k != shown) {
                        u_long *file = CD_BUFFER;

                        cd_read_member(ARCHIVE_CRT, BOOK_PAGE(sp->state.book.kinds[k]), file);
                        tim_load_images_at(file + 1, &sp->state.book.image, NULL, 1);
                        file = (u_long *)((u8 *)file + (*file + 4));
                        tim_load_images_at(file + 1, &detail, &detail_clut, 1);
                    }

                    sp->mode = 2;
                }
            }

            if (sp->scroll != first) {
                int count;
                int k;

                if (first < sp->scroll) {
                    count = (sp->scroll - first) * 5;
                    k = (first + 3) * 5;
                } else {
                    count = (first - sp->scroll) * 5;
                    k = sp->scroll * 5;
                }

                cd_state.load_cursor = CD_BUFFER;
                used = 0;
                for (i = 0; i < count; i++, k++) {
                    if (k < sp->state.book.count) {
                        if (used + 10240 > 73728) {
                            DrawSync(0);
                            cd_state.load_cursor = CD_BUFFER;
                            used = 0;
                        }

                        {
                            int size = cd_read_member(ARCHIVE_CRT, BOOK_CELL(sp->state.book.kinds[k]),
                                               cd_state.load_cursor)
                                       << 11;

                            tim_load_images_at(cd_state.load_cursor,
                                    &sp->state.book.cell_tex[k % 15], NULL, 1);
                            used += size;
                            cd_state.load_cursor = (u_long *)((u8 *)cd_state.load_cursor + size);
                        }
                    }
                }
            }
        } else if (pad_state.pressed & PAD_BUTTON_CIRCLE) {
            play_cancel_sound();
            pad_state.pressed = 0;
            sp->mode = 1;
        }

        frame_rate_update();
        menu_creature_book_draw();
        sp->blink_phase = (sp->blink_phase + 1) % 32;
    }

    mem_free(sp->state.book.names);
    mem_free(sp->state.book.kinds);
    mem_free(sp->state.book.entries);
    menu_load_main_messages();
    menu_reload_assets();
    pad_clear_input();
}
