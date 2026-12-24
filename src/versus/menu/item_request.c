/*
 * The item request screen: whether a player's save lacks an item the other
 * save has, and the request list the player picks it from. Uses PAD, PRESSED
 * and REPEAT from <versus/menu/menu_local.h>.
 * Part of VS.EXE object vs.menu (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/abi.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <versus/core/data.h>
#include <versus/menu/menu.h>
#include <versus/core/main.h>
#include <versus/save/card.h>
#include <versus/core/pad.h>
#include <MALLOC.H>
#include <MEMORY.H>
#include <psyq/libc.h>
#include <game/gfx/tim.h>
#include <game/sound/sound.h>
#include <versus/gfx/gfx.h>
#include <versus/cd/cd.h>
#include <versus/anim/anim.h>
#include <game/item/item_ids.h>
#include <versus/menu/menu_local.h>

/*
 * Whether `player`'s save lacks an item the other save has: an item id
 * (0..265) the other record marks and this one does not, that is not
 * flagged here without its second mark, and that is none of the other
 * record's 21 listed ids.
 */
ADDRESS(0x800193e8, 0x224)
int item_request_any_available(int player) {
    int found = 0;
    StSaveVersus *mine = &saves[player].versus;
    StSaveVersus *other = &saves[~player & 1].versus;
    int i;

    for (i = 0; i < ITEM_CUNES; i++) {
        u32 mask;
        u32 word;

        if (mine->inventory_counts[i] != 0 || other->inventory_counts[i] == 0) {
            continue;
        }

        mask = 1;
        word = saves[player].collected_bits[i / 32];
        mask <<= i % 32;
        if (word & mask) {
            if (mine->items_lost[i] == 0) {
                continue;
            }
        }

        if (other->equipment[EQUIP_SLOT_RIGHT_RING] == i ||
                other->equipment[EQUIP_SLOT_RIGHT_BRACELET] == i ||
                other->equipment[EQUIP_SLOT_GLOVES] == i ||
                other->equipment[EQUIP_SLOT_RIGHT_HAND] == i ||
                other->equipment[EQUIP_SLOT_RIGHT_RESERVE] == i ||
                other->equipment[EQUIP_SLOT_QUICK_1] == i ||
                other->equipment[EQUIP_SLOT_RIGHT_MAGIC] == i ||
                other->equipment[EQUIP_SLOT_AMULET] == i ||
                other->equipment[EQUIP_SLOT_HELMET] == i ||
                other->equipment[EQUIP_SLOT_ARMOR] == i ||
                other->equipment[EQUIP_SLOT_BOOTS] == i ||
                other->equipment[EQUIP_SLOT_QUICK_3] == i ||
                other->equipment[EQUIP_SLOT_LEFT_MAGIC] == i ||
                other->equipment[EQUIP_SLOT_LEFT_RING] == i ||
                other->equipment[EQUIP_SLOT_LEFT_BRACELET] == i ||
                other->equipment[EQUIP_SLOT_GLOVES_MIRROR] == i ||
                other->equipment[EQUIP_SLOT_LEFT_HAND] == i ||
                other->equipment[EQUIP_SLOT_LEFT_RESERVE] == i ||
                other->equipment[EQUIP_SLOT_QUICK_5] == i ||
                other->equipment[EQUIP_SLOT_QUICK_2] == i ||
                other->equipment[EQUIP_SLOT_QUICK_4] == i) {
            continue;
        }

        found = 1;
    }

    return found;
}

/*
 * The item request list (ITEM SELECT): lists the item ids `player` may
 * request from the opponent's save, lets the player scroll it (showing the
 * icon of the item under the cursor) and stores the requested item in
 * requested_items[player].
 */

#define TOP (sp->state.menu.half[0])
#define COUNT (sp->state.menu.half[1])
#define IDS (sp->state.menu.list.ids)

ADDRESS(0x8001960c, 0xb18)
void menu_item_request_run(int player) {
    DVECTOR unused0;
    DVECTOR unused1 = { 640, 0 };
    char path1[28] = "q:\\st\\itemcg\\icon1\\0000.tim";
    char path5[28] = "q:\\st\\itemcg\\icon5\\0000.tim";
    DVECTOR tex = { 896, 448 };
    DVECTOR clut = { 544, 502 };
    DVECTOR pos;
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    StSaveVersus *mine;
    StSaveVersus *other;
    u_long *buf;
    s16 shown;
    s16 id;
    int i;
    int j;

    buf = (u_long *)mem_alloc_main_ram(4096);
    cd_read_member(VS_ARCHIVE_VS_ETC, 6, buf);
    tim_load_images_shifted(buf, 0, 0);
    DrawSync(0);
    free(buf);
    COUNT = 0;
    IDS = (s16 *)mem_alloc_main_ram(630);
    if (IDS == NULL) {
        exit(1);
    }

    memset((u8 *)IDS, 0xff, 0x276);
    mine = &saves[player].versus;
    other = &saves[~player & 1].versus;
    COUNT = 1;
    IDS[0] = -2;
    for (i = 0; i < ITEM_CUNES; i++) {
        u32 mask;
        u32 word;

        if (mine->inventory_counts[i] != 0 || other->inventory_counts[i] == 0) {
            continue;
        }

        mask = 1;
        word = saves[player].collected_bits[i / 32];
        mask <<= i % 32;
        if ((word & mask) && mine->items_lost[i] == 0) {
            continue;
        }

        if (other->equipment[EQUIP_SLOT_RIGHT_RING] == i ||
                other->equipment[EQUIP_SLOT_RIGHT_BRACELET] == i ||
                other->equipment[EQUIP_SLOT_GLOVES] == i ||
                other->equipment[EQUIP_SLOT_RIGHT_HAND] == i ||
                other->equipment[EQUIP_SLOT_RIGHT_RESERVE] == i ||
                other->equipment[EQUIP_SLOT_QUICK_1] == i ||
                other->equipment[EQUIP_SLOT_RIGHT_MAGIC] == i ||
                other->equipment[EQUIP_SLOT_AMULET] == i ||
                other->equipment[EQUIP_SLOT_HELMET] == i ||
                other->equipment[EQUIP_SLOT_ARMOR] == i ||
                other->equipment[EQUIP_SLOT_BOOTS] == i ||
                other->equipment[EQUIP_SLOT_QUICK_3] == i ||
                other->equipment[EQUIP_SLOT_LEFT_MAGIC] == i ||
                other->equipment[EQUIP_SLOT_LEFT_RING] == i ||
                other->equipment[EQUIP_SLOT_LEFT_BRACELET] == i ||
                other->equipment[EQUIP_SLOT_GLOVES_MIRROR] == i ||
                other->equipment[EQUIP_SLOT_LEFT_HAND] == i ||
                other->equipment[EQUIP_SLOT_LEFT_RESERVE] == i ||
                other->equipment[EQUIP_SLOT_QUICK_5] == i ||
                other->equipment[EQUIP_SLOT_QUICK_2] == i ||
                other->equipment[EQUIP_SLOT_QUICK_4] == i) {
            continue;
        }

        IDS[COUNT++] = i;
    }

    sp->mode = 2;
    sp->cursor = 0;
    TOP = 0;
    if (requested_items[player] != -1) {
        /* The count is never stepped: the search ends only by its match. */
        for (j = 0; COUNT != 0; j++) {
            if (requested_items[player] == IDS[j]) {
                break;
            }
        }

        if (COUNT < 12 || j < 6) {
            sp->cursor = j;
        } else if (j > COUNT - 5) {
            TOP = COUNT - 11;
            sp->cursor = j - TOP;
        } else {
            TOP = j - 5;
            sp->cursor = 5;
        }
    }

    shown = -1;
    clear_vram();
    DrawSync(0);
    for (;;) {
        if (player) {
            vs_pad_state.pads[0].pressed = 0;
            vs_pad_state.pads[0].pressed_repeat = 0;
            vs_pad_state.pads[0].held = 0;
        } else {
            vs_pad_state.pads[1].pressed = 0;
            vs_pad_state.pads[1].pressed_repeat = 0;
            vs_pad_state.pads[1].held = 0;
        }

        KF_PORT_HOOK(vs_item_frame, player);
        if (PRESSED & PAD_BUTTON_CIRCLE) {
            play_cancel_sound();
            if (sp->mode & 0x8000) {
                sp->mode &= 0x7fff;
            } else {
                while ((s16)cd_queue_busy() != 0) {
                    KF_BUSY_WAIT();
                }

                break;
            }
        }

        if (PRESSED & PAD_BUTTON_CROSS) {
            play_confirm_sound();
            if (sp->mode & 0x8000) {
                s16 chosen = IDS[TOP + sp->cursor];

                if (chosen == -2) {
                    chosen = -1;
                }

                requested_items[player] = chosen;
                while ((s16)cd_queue_busy() != 0) {
                    KF_BUSY_WAIT();
                }

                break;
            }

            if (IDS[(s16)(TOP + sp->cursor)] != -1) {
                sp->mode |= 0x8000;
            }
        }

        if (!(sp->mode & 0x8000)) {
            if (REPEAT & PAD_BUTTON_UP) {
                play_cursor_sound();
                if (vs_pad_state.pads[0].held & PAD_BUTTON_SQUARE) {
                    if (COUNT < 11) {
                        sp->cursor = 0;
                    } else {
                        TOP -= 11;
                        if (TOP < 0) {
                            if (TOP + 10 < 0) {
                                sp->cursor = 0;
                            }

                            TOP = 0;
                        }
                    }
                } else if (sp->cursor > 0) {
                    sp->cursor--;
                } else if (TOP > 0) {
                    TOP--;
                } else {
                    TOP = 0;
                    sp->cursor = 0;
                }

                vs_pad_state.pads[0].pressed_repeat = 0;
            }

            if (REPEAT & PAD_BUTTON_DOWN) {
                play_cursor_sound();
                if ((vs_pad_state.pads[0].held | vs_pad_state.pads[1].held) & PAD_BUTTON_SQUARE) {
                    if (COUNT >= 11) {
                        TOP += 11;
                        if (TOP > COUNT - 11) {
                            if (TOP >= COUNT) {
                                sp->cursor = 10;
                            }

                            TOP = COUNT - 11;
                        }
                    } else {
                        sp->cursor = COUNT - 1;
                    }
                } else if (COUNT - 1 > sp->cursor + TOP) {
                    if (sp->cursor < 10) {
                        sp->cursor++;
                    } else if (TOP < COUNT - 11) {
                        TOP++;
                    } else {
                        TOP = COUNT - 11;
                        sp->cursor = COUNT - TOP - 1;
                    }
                }
            }

            if (REPEAT & PAD_BUTTON_R1) {
                play_cursor_sound();
                if (COUNT >= 11) {
                    TOP -= 11;
                    if (TOP < 0) {
                        if (TOP + 10 < 0) {
                            sp->cursor = 0;
                        }

                        TOP = 0;
                    }
                } else {
                    sp->cursor = 0;
                    if (REPEAT & PAD_BUTTON_R2) {
                        play_cursor_sound();
                    }
                }

                if (COUNT >= 11) {
                    TOP += 11;
                    if (TOP > COUNT - 11) {
                        if (TOP >= COUNT) {
                            sp->cursor = 10;
                        }

                        TOP = COUNT - 11;
                    }
                } else {
                    sp->cursor = COUNT - 1;
                }
            }

            if (sp->mode == 2 && (s16)cd_queue_busy() == 0) {
                id = IDS[TOP + sp->cursor];
                if (shown != id && id != -1 && id != -2) {
                    tim_load_member_async(11, vis_table_c.types[id].icon + 200, 640, 0);
                    KF_PORT_HOOK(vs_item_picture);
                    shown = id;
                }
            }
        }

        vs_pad_state.pads[0].pressed = 0;
        vs_pad_state.pads[1].pressed = 0;
        vs_pad_state.pads[0].pressed_repeat = 0;
        vs_pad_state.pads[1].pressed_repeat = 0;
        menu_item_request_draw(player);
        sp->blink_phase = (sp->blink_phase + 1) % 32;
    }

    free(IDS);
    pos.vx = 640;
    pos.vy = 124;
    if (requested_items[0] != -1) {
        cd_read_member(VS_ARCHIVE_ICON, vis_table_c.types[requested_items[0]].icon,
                vs_cd_state.load_buffer);
        tim_load_images_at(vs_cd_state.load_buffer, &pos, NULL);
        DrawSync(0);
    }

    pos.vy += 28;
    if (requested_item_2p != -1) {
        cd_read_member(VS_ARCHIVE_ICON, vis_table_c.types[requested_item_2p].icon,
                vs_cd_state.load_buffer);
        tim_load_images_at(vs_cd_state.load_buffer, &pos, NULL);
        DrawSync(1);
    }
}
