/*
 * The equip info page, menu_equip_info_run. Starts with
 * fade_screen_to_black, a stray retail links here. Drawn by
 * menu_equip_info_draw (st.render).
 * Part of ST.EXE object st.menu (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <LIBETC.H>
#include <game/core/memory.h>
#include <game/cd/cd.h>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <game/model/mesh.h>
#include <game/world/vis.h>
#include <game/menu/menu.h>
#include <game/sound/sound.h>
#include <game/menu/menu_main.h>
#include <game/input/pad.h>
#include <game/gfx/tim.h>
#include <kf/lib/countof.h>
#include <kf/lib/port_magic.h>
#include <game/item/item_ids.h>
#include <game/player/player_ids.h>
#include <game/menu/menu_local.h>

/*
 * Fades the screen to black over sixteen frames: each frame subtracts
 * 16 from the display through a translucent quad without clearing.
 */
ADDRESS(0x8005aa80, 0x280)
void fade_screen_to_black(void) {
    POLY_F4 poly;
    DR_MODE mode;
    RECT clear = { 0, 0, 320, 480 };
    u_long ot[1];
    int n;

    n = 16;
    while (n--) {
        world_state.draw[0].isbg = 0;
        world_state.draw[1].isbg = 0;
        world_state.draw[1].dfe = 1;
        world_state.draw[0].dfe = 1;
        world_state.draw[1].isbg = 0;
        world_state.draw[0].isbg = 0;
        PutDrawEnv(&world_state.draw[world_state.frame]);
        PutDrawEnv(&world_state.draw[1 - world_state.frame]);
        ClearOTagR(ot, 1);
        setcode(&poly, 0x28);
        setSemiTrans(&poly, 1);
        /* The quad is linked while it is filled in: its tag word first, the
         * OT entry between the last corner's x and y (retail's store and
         * load order pins both there). */
        poly.tag = (ot[0] & 0xffffff) | (5 << 24);
        poly.x0 = 0;
        poly.y0 = 0;
        poly.x1 = world_state.draw[1 - world_state.frame].clip.w;
        poly.y1 = 0;
        poly.x2 = 0;
        poly.y2 = world_state.draw[1 - world_state.frame].clip.h;
        poly.x3 = world_state.draw[1 - world_state.frame].clip.w;
        mesh_set_ot(ot, &poly);
        poly.y3 = world_state.draw[1 - world_state.frame].clip.h;
        poly.r0 = poly.g0 = poly.b0 = 16;
        SetDrawMode(&mode, 0, 0, GetTPage(0, 2, 640, 0), NULL);
        addPrim(ot, &mode);
        VSync(0);
        DrawOTag(ot);
    }

    world_state.draw[0].isbg = 1;
    world_state.draw[1].isbg = 1;
}

/*
 * The equip info page: sorts the table C ids held into one list per kind,
 * draws the slot pictures, then lets the player pick a slot (mode 1)
 * and an item for it from its list (list_kind; 10 is the
 * magic grid), recomputing the figures as the choice changes.
 *
 * Shapes retail's code fixes: the archive is reached through one pointer
 * (`arc`), the file cursor advances by (*p + 4), `base` and `offset` are
 * ints (the zero in `base` is what reload copies for every zero argument
 * of the first block), the kind sort reads the kind from the table each
 * time and its last arm goes through a list and a count pointer, the
 * held id is read by pointer arithmetic on viewer.equipment, each list case
 * sets the kind after its call and the two file numbers in its own
 * order, and the navigation cases follow the cursor's path. Each loop
 * family has its own counter (i, k, the preview's j), and the picked
 * index its own int (sel, at). The grid's down step tests the row
 * against 1, as retail does.
 */
ADDRESS(0x8005ad00, 0x1afc)
void menu_equip_info_run(void) {
    MenuScratch *sp = MENU_SCRATCH;
    DVECTOR picture = { 640, 0 };
    RECT unused[4];
    DVECTOR image = { 896, 448 };
    DVECTOR clut = { 544, 502 };
    DVECTOR unused2;
    CdlLOC loc;
    u_long *p;
    StArchive *arc;
    int base;
    int offset;
    int file;
    int debounce;
    int prev;
    int row;
    u16 cur;
    int n;
    int i;
    int k;
    int held;
    int sel;

    KF_PORT_HOOK(menu_load);
    base = 0;
    offset = 0;
    arc = &cd_state.archives[ARCHIVE_STAT];
    cd_loc_add_sectors(&arc->file.pos, arc->sectors[1], &loc);
    CdControl(CdlSetloc, (u_char *)&loc, NULL);
    ResetGraph(1);
    fade_screen_to_black();
    sp->item_messages = (MenuMessages *)mem_alloc(sizeof(MenuMessages));
    sp->ring_magic_bits = (u32 *)mem_alloc(144);
    p = CD_BUFFER;
    cd_read_member(ARCHIVE_STAT, STAT_SCREEN_MESSAGES, p);
    copy_words(&menu_messages, (p + 1), WORD_COUNT(MenuMessages));
    p = (u_long *)((u8 *)p + (*p + 4));
    tim_load_images_at(p + 1, &sp->image_vram[0], &sp->image_vram[1], 1);
    p = (u_long *)((u8 *)p + (*p + 4));
    copy_words(sp->ring_magic_bits, (p + 1), 36);
    p = CD_BUFFER;
    cd_read_member(ARCHIVE_STAT, STAT_ITEM_NAMES_HIGH_RES, p);
    copy_words(sp->item_messages, (p + 1), WORD_COUNT(MenuMessages));
    p = (u_long *)((u8 *)p + (*p + 4));
    tim_load_images_at(p + 1, &sp->image_vram[2], &sp->image_vram[3], 1);
    cd_read_member(ARCHIVE_STAT, STAT_BACKGROUND, CD_BUFFER);
    tim_load_images_at(CD_BUFFER, &sp->image_vram[4], NULL, 1);
    DrawSync(0);
    cd_read_member(ARCHIVE_STAT, STAT_SCREEN_IMAGES, CD_BUFFER);
    tim_load_images_at(CD_BUFFER, &image, &clut, 1);
    DrawSync(0);
    sp->state.vram[0].vx = 640;
    sp->state.vram[0].vy = 256;
    sp->state.vram[1].vx = 560;
    sp->state.vram[1].vy = 498;
    sp->category_lists[0] = (s16 *)mem_alloc(ITEM_LIST_BYTES(40));
    sp->category_lists[1] = (s16 *)mem_alloc(ITEM_LIST_BYTES(60));
    sp->category_lists[2] = (s16 *)mem_alloc(ITEM_LIST_BYTES(40));
    sp->category_lists[3] = (s16 *)mem_alloc(ITEM_LIST_BYTES(40));
    sp->category_lists[4] = (s16 *)mem_alloc(ITEM_LIST_BYTES(70));
    sp->category_lists[5] = (s16 *)mem_alloc(ITEM_LIST_BYTES(30));
    sp->category_lists[6] = (s16 *)mem_alloc(ITEM_LIST_BYTES(140));
    sp->category_lists[7] = (s16 *)mem_alloc(ITEM_LIST_BYTES(70));
    sp->category_lists[8] = (s16 *)mem_alloc(ITEM_LIST_BYTES(40));
    sp->category_lists[9] = (s16 *)mem_alloc(ITEM_LIST_BYTES(92));
    sp->choices = (s16 *)mem_alloc(ITEM_LIST_BYTES(140));
    sp->category_counts[0] = sp->category_counts[1] = sp->category_counts[2] =
            sp->category_counts[3] = sp->category_counts[4] = sp->category_counts[5] =
                    sp->category_counts[6] = sp->category_counts[7] = sp->category_counts[8] =
                            sp->category_counts[9] = 0;
    for (i = 0; i < ITEM_LIMIT; i++) {
        if (inventory.counts[i].count == 0 || inventory.counts[i].in_bag) {
            continue;
        }

        if (vis_table_c.types[i].category == 0xff) {
            continue;
        }

        if (vis_table_c.types[i].category == 9) {
            sp->category_lists[6][sp->category_counts[6]++] = i;
        } else if (vis_table_c.types[i].category == 10) {
            sp->category_lists[1][sp->category_counts[1]++] = i;
        } else if (vis_table_c.types[i].category == 20 || vis_table_c.types[i].category == 30) {
            if (ITEM_LIKE(i) == ITEM_CUNES || ITEM_LIKE(i) == 310 || ITEM_LIKE(i) == 311 ||
                    ITEM_LIKE(i) == 312 || ITEM_LIKE(i) == 313) {
                continue;
            }

            sp->category_lists[9][sp->category_counts[9]++] = i;
        } else {
            {
                s16 *list = sp->category_lists[vis_table_c.types[i].category];
                s16 *len = &sp->category_counts[vis_table_c.types[i].category];

                list[(*len)++] = i;
            }
        }
    }

    clear_vram();
    DrawSync(0);
    gfx_setup_640x240();
    sp->bar_scale = -1;
    for (i = 0; i < ATTRIBUTES; i++) {
        if (sp->bar_scale < viewer.attributes[i]) {
            sp->bar_scale = viewer.attributes[i];
        }
    }

    prev = 0;
    sp->mode = 1;
    sp->show_item_values = 0;
    sp->cursor = 0;
    debounce = 0;
    sp->hp_before = viewer.hp;
    sp->mp_before = viewer.mp;
    player_compute_derived_stats(0);
    pad_clear_input();
    menu_second_page = 0;
    {
        RECT clear = { 640, 0, 384, 256 };
        int slots[20] = { 3, 4, 8, 9, 2, 10, 16, 17, 0, 13, 1, 14, 7, 5, 11, 18, 19, 20, 6, 12 };
        int j;

        ClearImage(&clear, 0, 0, 0);
        DrawSync(0);
        menu_page_arrow_shown = 0;
        menu_equip_info_draw();
        menu_equip_info_draw();
        equip_load_slot_picture(slots[0]);
        menu_equip_info_draw();
        for (j = 1; j < ARRAY_COUNT(slots); j++) {
            if ((viewer.equipment[EQUIP_SLOT_RIGHT_HAND] == EQUIP_NONE ||
                        vis_table_c.types[viewer.equipment[EQUIP_SLOT_RIGHT_HAND]].category != 9 ||
                        slots[j] != 16) &&
                    (viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE] == EQUIP_NONE ||
                            vis_table_c.types[viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE]]
                                            .category != 9 ||
                            slots[j] != 17) &&
                    (viewer.equipment[EQUIP_SLOT_ARMOR] == EQUIP_NONE ||
                            vis_table_c.types[viewer.equipment[EQUIP_SLOT_ARMOR]].category != 10 ||
                            (slots[j] != 2 && slots[j] != 10 && slots[j] != 15))) {
                equip_load_slot_picture(slots[j]);
                menu_equip_info_draw();
                play_cursor_sound();
            }
        }
    }
    menu_equip_info_draw();
    play_cursor_sound();
    pad_clear_input();
    for (;;) {
        if (debounce != 0) {
            pad_state.pressed_repeat = 0;
            debounce--;
        }

        if (sp->mode == 1) {
            if (pad_state.pressed & PAD_BUTTON_R1) {
                menu_second_page = 1;
            } else if (pad_state.pressed & PAD_BUTTON_L1) {
                menu_second_page = 0;
            }

            if (pad_state.held & PAD_BUTTON_TRIANGLE) {
                if (sp->show_item_values == 0) {
                    play_confirm_sound();
                }

                sp->show_item_values = 1;
            } else {
                sp->show_item_values = 0;
            }

            if (pad_state.pressed & PAD_BUTTON_CIRCLE) {
                play_cancel_sound();
                pad_state.pressed = 0;
                break;
            }

            if (pad_state.pressed & PAD_BUTTON_CROSS) {
                pad_state.pressed = 0;
                sp->mode = 2;
                held = sp->cursor;
                if (held == 16) {
                    cur = *(viewer.equipment + 2);
                } else if (held < 10) {
                    cur = *(viewer.equipment + held);
                } else {
                    cur = *(viewer.equipment + held - 1);
                }

                sp->choice_count = 0;
                switch (sp->cursor) {
                case 3:
                case 4:
                    n = sp->category_counts[6];
                    for (k = 0; k < n; k++) {
                        if ((sp->cursor == 3 &&
                                    sp->category_lists[6][k] !=
                                            viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE]) ||
                                (sp->cursor == 4 &&
                                        sp->category_lists[6][k] !=
                                                viewer.equipment[EQUIP_SLOT_RIGHT_HAND])) {
                            sp->choices[sp->choice_count++] = sp->category_lists[6][k];
                        }
                    }

                    play_confirm_sound();
                    sp->list_kind = 6;
                    base = 0;
                    offset = 1;
                    break;
                case 17:
                case 18:
                    n = sp->category_counts[7];
                    for (k = 0; k < n; k++) {
                        if ((sp->cursor == 17 &&
                                    sp->category_lists[7][k] !=
                                            viewer.equipment[EQUIP_SLOT_LEFT_RESERVE]) ||
                                (sp->cursor == 18 &&
                                        sp->category_lists[7][k] !=
                                                viewer.equipment[EQUIP_SLOT_LEFT_HAND])) {
                            sp->choices[sp->choice_count++] = sp->category_lists[7][k];
                        }
                    }

                    play_confirm_sound();
                    sp->list_kind = 7;
                    base = 166;
                    offset = 6;
                    break;
                case 8:
                    n = sp->category_counts[0];
                    for (k = 0; k < n; k++) {
                        sp->choices[sp->choice_count++] = sp->category_lists[0][k];
                    }

                    play_confirm_sound();
                    sp->list_kind = 0;
                    base = 72;
                    offset = 2;
                    break;
                case 9:
                case 10:
                    n = sp->category_counts[1];
                    for (k = 0; k < n; k++) {
                        sp->choices[sp->choice_count++] = sp->category_lists[1][k];
                    }

                    play_confirm_sound();
                    sp->list_kind = 1;
                    offset = 3;
                    base = 93;
                    break;
                case 2:
                case 16:
                    n = sp->category_counts[2];
                    for (k = 0; k < n; k++) {
                        sp->choices[sp->choice_count++] = sp->category_lists[2][k];
                    }

                    play_confirm_sound();
                    sp->list_kind = 2;
                    offset = 4;
                    base = 124;
                    break;
                case 11:
                    n = sp->category_counts[3];
                    for (k = 0; k < n; k++) {
                        sp->choices[sp->choice_count++] = sp->category_lists[3][k];
                    }

                    play_confirm_sound();
                    sp->list_kind = 3;
                    offset = 5;
                    base = 145;
                    break;
                case 0:
                case 14:
                    n = sp->category_counts[4];
                    for (k = 0; k < n; k++) {
                        if ((sp->cursor == 0 && sp->category_lists[4][k] !=
                                                        viewer.equipment[EQUIP_SLOT_LEFT_RING]) ||
                                (sp->cursor == 14 &&
                                        sp->category_lists[4][k] !=
                                                viewer.equipment[EQUIP_SLOT_RIGHT_RING])) {
                            sp->choices[sp->choice_count++] = sp->category_lists[4][k];
                        }
                    }

                    play_confirm_sound();
                    sp->list_kind = 4;
                    offset = 7;
                    base = 202;
                    break;
                case 1:
                case 15:
                    n = sp->category_counts[8];
                    for (k = 0; k < n; k++) {
                        if ((sp->cursor == 1 &&
                                    sp->category_lists[8][k] !=
                                            viewer.equipment[EQUIP_SLOT_LEFT_BRACELET]) ||
                                (sp->cursor == 15 &&
                                        sp->category_lists[8][k] !=
                                                viewer.equipment[EQUIP_SLOT_RIGHT_BRACELET])) {
                            sp->choices[sp->choice_count++] = sp->category_lists[8][k];
                        }
                    }

                    play_confirm_sound();
                    sp->list_kind = 8;
                    offset = 8;
                    base = 238;
                    break;
                case 7:
                    n = sp->category_counts[5];
                    for (k = 0; k < n; k++) {
                        sp->choices[sp->choice_count++] = sp->category_lists[5][k];
                    }

                    play_confirm_sound();
                    sp->list_kind = 5;
                    offset = 9;
                    base = 259;
                    break;
                case 5:
                case 12:
                case 19:
                case 20:
                case 21:
                    n = sp->category_counts[9];
                    for (k = 0; k < n; k++) {
                        if ((sp->category_lists[9][k] != viewer.equipment[EQUIP_SLOT_QUICK_1] &&
                                    sp->category_lists[9][k] !=
                                            viewer.equipment[EQUIP_SLOT_QUICK_2] &&
                                    sp->category_lists[9][k] !=
                                            viewer.equipment[EQUIP_SLOT_QUICK_3] &&
                                    sp->category_lists[9][k] !=
                                            viewer.equipment[EQUIP_SLOT_QUICK_4] &&
                                    sp->category_lists[9][k] !=
                                            viewer.equipment[EQUIP_SLOT_QUICK_5]) ||
                                (sp->cursor == 5 && sp->category_lists[9][k] ==
                                                            viewer.equipment[EQUIP_SLOT_QUICK_1]) ||
                                (sp->cursor == 20 &&
                                        sp->category_lists[9][k] ==
                                                viewer.equipment[EQUIP_SLOT_QUICK_2]) ||
                                (sp->cursor == 12 &&
                                        sp->category_lists[9][k] ==
                                                viewer.equipment[EQUIP_SLOT_QUICK_3]) ||
                                (sp->cursor == 21 &&
                                        sp->category_lists[9][k] ==
                                                viewer.equipment[EQUIP_SLOT_QUICK_4]) ||
                                (sp->cursor == 19 &&
                                        sp->category_lists[9][k] ==
                                                viewer.equipment[EQUIP_SLOT_QUICK_5])) {
                            sp->choices[sp->choice_count++] = sp->category_lists[9][k];
                        }
                    }

                    play_confirm_sound();
                    sp->list_kind = 9;
                    offset = 10;
                    base = 275;
                    break;
                case 6:
                case 13:
                    if ((sp->cursor == 6 &&
                                viewer.equipment[EQUIP_SLOT_RIGHT_RING] != EQUIP_NONE) ||
                            (sp->cursor == 13 &&
                                    viewer.equipment[EQUIP_SLOT_LEFT_RING] != EQUIP_NONE)) {
                        play_confirm_sound();
                    } else {
                        play_refuse_sound();
                        sp->mode = 1;
                        goto next;
                    }

                    sp->list_kind = 10;
                    if (cur == 0xffff) {
                        sp->choice_index = 0;
                    } else {
                        sp->choice_index = MAGIC_CELL(cur);
                    }

                    offset = 977;
                    base = 976;
                    sp->choice_id = MAGIC_IN_CELL(sp->choice_index);
                    player_compute_derived_stats(1);
                    break;
                default:
                    offset = 0;
                    base = 0;
                    break;
                }

                if (sp->list_kind == 10) {
                    sp->tex_pos.vx = 640;
                    sp->tex_pos.vy = 0;
                    if (sp->cursor == 6) {
                        sp->ring_magic = ITEM_RING_BITS(
                                sp->ring_magic_bits, viewer.equipment[EQUIP_SLOT_RIGHT_RING]);
                    } else {
                        sp->ring_magic = ITEM_RING_BITS(
                                sp->ring_magic_bits, viewer.equipment[EQUIP_SLOT_LEFT_RING]);
                    }

                    cd_read_member(ARCHIVE_EQUIP, 975, CD_BUFFER);
                    tim_load_images_at(CD_BUFFER, &sp->tex_pos, NULL, 1);
                    KF_PORT_HOOK(magic_grid);
                    cd_read_member(ARCHIVE_EQUIP, MAGIC_WORDS_FILE(sp->choice_index), CD_BUFFER);
                    tim_load_images_at(CD_BUFFER, &sp->state.vram[0], &sp->state.vram[1], 1);
                } else {
                    if (cur == 0xffff) {
                        sp->choice_index = -1;
                    } else {
                        for (i = 0; i < sp->choice_count; i++) {
                            if (sp->choices[i] == cur) {
                                sp->choice_index = i;
                                break;
                            }
                        }
                    }

                    sel = sp->choice_index;
                    if (sel == -1) {
                        sp->choice_id = sel;
                        file = base;
                    } else {
                        sp->choice_id = sp->choices[sel];
                        file = ITEM_EQUIP_PICTURE(sp->choice_id, offset);
                    }

                    cd_read_member(ARCHIVE_EQUIP, file * 3, CD_BUFFER);
                    tim_load_images_at(CD_BUFFER, &sp->state.vram[0], &sp->state.vram[1], 1);
                    DrawSync(0);
                    cd_read_member(ARCHIVE_EQUIP, file * 3 + 1, CD_BUFFER);
                    tim_load_images_at(CD_BUFFER, &picture, NULL, 1);
                    player_compute_derived_stats(0);
                }

                pad_state.pressed = 0;
                goto moved;
            }

            if (pad_state.pressed_repeat & PAD_BUTTON_RIGHT) {
                debounce = 1;
                switch (sp->cursor) {
                case 0:
                    sp->cursor = 6;
                    break;
                case 6:
                    sp->cursor = 7;
                    break;
                case 7:
                    sp->cursor = 13;
                    break;
                case 13:
                    sp->cursor = 14;
                    break;
                case 5:
                    sp->cursor = 20;
                    break;
                case 20:
                    sp->cursor = 12;
                    break;
                case 12:
                    sp->cursor = 21;
                    break;
                case 21:
                    sp->cursor = 19;
                    break;
                default:
                    if (sp->cursor < 14) {
                        sp->cursor += 7;
                    }

                    break;
                }
            } else if (pad_state.pressed_repeat & PAD_BUTTON_LEFT) {
                debounce = 1;
                switch (sp->cursor) {
                case 14:
                    sp->cursor = 13;
                    break;
                case 13:
                    sp->cursor = 7;
                    break;
                case 7:
                    sp->cursor = 6;
                    break;
                case 6:
                    sp->cursor = 0;
                    break;
                case 19:
                    sp->cursor = 21;
                    break;
                case 21:
                    sp->cursor = 12;
                    break;
                case 12:
                    sp->cursor = 20;
                    break;
                case 20:
                    sp->cursor = 5;
                    break;
                default:
                    if (sp->cursor > 5) {
                        sp->cursor -= 7;
                    }

                    break;
                }
            } else if (pad_state.pressed_repeat & PAD_BUTTON_DOWN) {
                debounce = 1;
                switch (sp->cursor) {
                case 9:
                    sp->cursor = 11;
                    break;
                case 6:
                    sp->cursor = 1;
                    break;
                case 13:
                    sp->cursor = 15;
                    break;
                default:
                    if (sp->cursor != 5 && sp->cursor != 20 && sp->cursor != 12 &&
                            sp->cursor != 21 && sp->cursor != 19) {
                        sp->cursor++;
                    }

                    break;
                }
            } else if (pad_state.pressed_repeat & PAD_BUTTON_UP) {
                debounce = 1;
                switch (sp->cursor) {
                case 10:
                    sp->cursor = 8;
                    break;
                case 20:
                case 21:
                    sp->cursor = 11;
                    break;
                default:
                    if (sp->cursor != 0 && sp->cursor != 6 && sp->cursor != 7 && sp->cursor != 13 &&
                            sp->cursor != 14) {
                        sp->cursor--;
                    }

                    break;
                }
            } else {
                goto idle;
            }

            pad_state.pressed_repeat = 0;
            sp->blink_phase = 0;
idle:
            pad_state.pressed = 0;
moved:
            if (sp->cursor != prev) {
                play_cursor_sound();
                prev = sp->cursor;
            }
        } else {
            if (sp->list_kind != 10) {
                if (pad_state.pressed & PAD_BUTTON_CROSS) {
                    sel = sp->choice_id;
                    if (sel != -1 && vis_table_c.types[sel].max_durability != 0 &&
                            vis_table_c.types[sel].durability == 0 &&
                            vis_table_c.types[sel].category != 4) {
                        play_refuse_sound();
                        pad_state.pressed = 0;
                    } else {
                        play_confirm_sound();
                        equip_apply_slot_change(1);
                        player_compute_derived_stats(0);
                        if (viewer.max_hp < sp->hp_before) {
                            viewer.hp = viewer.max_hp;
                        }

                        if (viewer.max_mp < sp->mp_before) {
                            viewer.mp = viewer.max_mp;
                        }

                        sp->mode = 1;
                        pad_state.pressed = 0;
                    }
                } else if (pad_state.pressed_repeat & PAD_BUTTON_RIGHT) {
                    play_cursor_sound();
                    if (sp->choice_index < sp->choice_count - 1) {
                        sp->choice_index++;
                        sp->choice_id = sp->choices[sp->choice_index];
                    } else {
                        sp->choice_index = -1;
                        sp->choice_id = -1;
                    }
                } else if (pad_state.pressed_repeat & PAD_BUTTON_LEFT) {
                    play_cursor_sound();
                    if (sp->choice_index >= 0) {
                        sp->choice_index--;
                    } else {
                        sp->choice_index = sp->choice_count - 1;
                    }

                    {
                        int at = sp->choice_index;

                        if (at == -1) {
                            sp->choice_id = at;
                        } else {
                            sp->choice_id = sp->choices[at];
                        }
                    }
                }

                if (pad_state.pressed_repeat & (PAD_BUTTON_RIGHT | PAD_BUTTON_LEFT)) {
                    debounce = 3;
                    if (sp->choice_index == -1) {
                        file = base;
                    } else {
                        file = ITEM_EQUIP_PICTURE(sp->choice_id, offset);
                    }

                    cd_read_member(ARCHIVE_EQUIP, file * 3, CD_BUFFER);
                    tim_load_images_at(CD_BUFFER, &sp->state.vram[0], &sp->state.vram[1], 1);
                    cd_read_member(ARCHIVE_EQUIP, file * 3 + 1, CD_BUFFER);
                    tim_load_images_at(CD_BUFFER, &picture, NULL, 1);
                    player_compute_derived_stats(1);
                    pad_state.pressed_repeat = 0;
                }
            } else {
                row = sp->choice_index;
                if (pad_state.pressed_repeat & PAD_BUTTON_RIGHT) {
                    debounce = 1;
                    play_cursor_sound();
                    pad_state.pressed_repeat = 0;
                    if (sp->choice_index < 15) {
                        sp->choice_index += 3;
                    }
                } else if (pad_state.pressed_repeat & PAD_BUTTON_LEFT) {
                    debounce = 1;
                    play_cursor_sound();
                    pad_state.pressed_repeat = 0;
                    if (sp->choice_index > 1) {
                        sp->choice_index -= 3;
                    }
                } else if (pad_state.pressed_repeat & PAD_BUTTON_UP) {
                    debounce = 1;
                    play_cursor_sound();
                    pad_state.pressed_repeat = 0;
                    if (sp->choice_index % 3 != 0) {
                        sp->choice_index--;
                    }
                } else if (pad_state.pressed_repeat & PAD_BUTTON_DOWN) {
                    debounce = 1;
                    play_cursor_sound();
                    pad_state.pressed_repeat = 0;
                    if (sp->choice_index % 3 != 1) {
                        sp->choice_index++;
                    }
                } else if (pad_state.pressed & PAD_BUTTON_CROSS) {
                    pad_state.pressed = 0;
                    if (MAGIC_CELL_IS_LIT(sp->ring_magic, sp->choice_index)) {
                        play_confirm_sound();
                        sp->rect.x = (s16)(sp->choice_index / 3) * 48 + 640;
                        sp->rect.y = (s16)(sp->choice_index % 3) * 24;
                        sp->rect.w = 48;
                        sp->rect.h = 24;
                        if (sp->cursor == 6) {
                            viewer.equipment[EQUIP_SLOT_RIGHT_MAGIC] =
                                    MAGIC_IN_CELL(sp->choice_index);
                            MoveImage(&sp->rect, 740, 124);
                        } else {
                            viewer.equipment[EQUIP_SLOT_LEFT_MAGIC] =
                                    MAGIC_IN_CELL(sp->choice_index);
                            MoveImage(&sp->rect, 788, 124);
                        }

                        sp->mode = 1;
                        player_compute_derived_stats(0);
                    } else {
                        play_refuse_sound();
                    }
                }

                if (row != sp->choice_index) {
                    cd_read_member(ARCHIVE_EQUIP, MAGIC_WORDS_FILE(sp->choice_index), CD_BUFFER);
                    tim_load_images_at(CD_BUFFER, &sp->state.vram[0], &sp->state.vram[1], 1);
                    sp->choice_id = MAGIC_IN_CELL(sp->choice_index);
                    player_compute_derived_stats(1);
                }
            }

            if (pad_state.pressed & PAD_BUTTON_CIRCLE) {
                play_cancel_sound();
                pad_state.pressed = 0;
                player_compute_derived_stats(0);
                sp->mode = 1;
            } else if (sp->list_kind != 10) {
                if (pad_state.held & PAD_BUTTON_TRIANGLE) {
                    if (sp->show_item_values == 0) {
                        play_confirm_sound();
                    }

                    sp->show_item_values = 1;
                } else {
                    sp->show_item_values = 0;
                }
            }
        }

next:
        menu_page_arrow_shown = 1;
        frame_rate_update();
        menu_equip_info_draw();
        sp->blink_phase = (sp->blink_phase + 1) % 32;
    }

    mem_free(sp->category_lists[0]);
    mem_free(sp->category_lists[1]);
    mem_free(sp->category_lists[2]);
    mem_free(sp->category_lists[3]);
    mem_free(sp->category_lists[4]);
    mem_free(sp->category_lists[5]);
    mem_free(sp->category_lists[6]);
    mem_free(sp->category_lists[7]);
    mem_free(sp->category_lists[8]);
    mem_free(sp->category_lists[9]);
    mem_free(sp->item_messages);
    mem_free(sp->ring_magic_bits);
    mem_free(sp->choices);
    menu_reload_assets();
    pad_clear_input();
}
