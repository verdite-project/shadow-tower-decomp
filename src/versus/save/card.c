/*
 * Memory card event handling, the card screen and the match banking. ST.EXE
 * links the same routines (unreconstructed there). match_award_requested_item
 * uses this object's merged "O" literal.
 * Part of VS.EXE object vs.menu (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/abi.h>
#include <kf/lib/null.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <kf/lib/countof.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <versus/core/data.h>
#include <versus/menu/menu.h>
#include <versus/core/main.h>
#include <versus/save/card.h>
#include <versus/core/pad.h>
#include <MALLOC.H>
#include <LIBAPI.H>
#include <psyq/kernel.h>
#include <psyq/libc.h>
#include <versus/core/buffer.h>
#include <game/gfx/tim.h>
#include <game/sound/sound.h>
#include <versus/cd/cd.h>
#include <versus/anim/anim.h>
#include <versus/gfx/gfx.h>
#include <game/item/item_ids.h>

/* Clears the four software card events. */
ADDRESS(0x8001a124, 0x54)
void card_clear_sw_events(void) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;

    TestEvent(sp->state.card.sw_events[0]);
    TestEvent(sp->state.card.sw_events[1]);
    TestEvent(sp->state.card.sw_events[2]);
    TestEvent(sp->state.card.sw_events[3]);
}

/* Clears the four hardware card events. */
ADDRESS(0x8001a178, 0x54)
void card_clear_hw_events(void) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;

    TestEvent(sp->state.card.hw_events[0]);
    TestEvent(sp->state.card.hw_events[1]);
    TestEvent(sp->state.card.hw_events[2]);
    TestEvent(sp->state.card.hw_events[3]);
}

/* Opens and enables the eight card events. */
ADDRESS(0x8001a1cc, 0x190)
void card_open_events(void) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;

    EnterCriticalSection();
    sp->state.card.sw_events[0] = OpenEvent(SwCARD, EvSpIOE, EvMdNOINTR, NULL);
    sp->state.card.sw_events[1] = OpenEvent(SwCARD, EvSpERROR, EvMdNOINTR, NULL);
    sp->state.card.sw_events[2] = OpenEvent(SwCARD, EvSpTIMOUT, EvMdNOINTR, NULL);
    sp->state.card.sw_events[3] = OpenEvent(SwCARD, EvSpNEW, EvMdNOINTR, NULL);
    sp->state.card.hw_events[0] = OpenEvent(HwCARD, EvSpIOE, EvMdNOINTR, NULL);
    sp->state.card.hw_events[1] = OpenEvent(HwCARD, EvSpERROR, EvMdNOINTR, NULL);
    sp->state.card.hw_events[2] = OpenEvent(HwCARD, EvSpTIMOUT, EvMdNOINTR, NULL);
    sp->state.card.hw_events[3] = OpenEvent(HwCARD, EvSpNEW, EvMdNOINTR, NULL);
    EnableEvent(sp->state.card.sw_events[0]);
    EnableEvent(sp->state.card.sw_events[1]);
    EnableEvent(sp->state.card.sw_events[2]);
    EnableEvent(sp->state.card.sw_events[3]);
    EnableEvent(sp->state.card.hw_events[0]);
    EnableEvent(sp->state.card.hw_events[1]);
    EnableEvent(sp->state.card.hw_events[2]);
    EnableEvent(sp->state.card.hw_events[3]);
    ExitCriticalSection();
}

/* Disables and closes the eight card events. */
ADDRESS(0x8001a35c, 0xf0)
void card_close_events(void) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;

    EnterCriticalSection();
    DisableEvent(sp->state.card.sw_events[0]);
    DisableEvent(sp->state.card.sw_events[1]);
    DisableEvent(sp->state.card.sw_events[2]);
    DisableEvent(sp->state.card.sw_events[3]);
    DisableEvent(sp->state.card.hw_events[0]);
    DisableEvent(sp->state.card.hw_events[1]);
    DisableEvent(sp->state.card.hw_events[2]);
    DisableEvent(sp->state.card.hw_events[3]);
    CloseEvent(sp->state.card.sw_events[0]);
    CloseEvent(sp->state.card.sw_events[1]);
    CloseEvent(sp->state.card.sw_events[2]);
    CloseEvent(sp->state.card.sw_events[3]);
    CloseEvent(sp->state.card.hw_events[0]);
    CloseEvent(sp->state.card.hw_events[1]);
    CloseEvent(sp->state.card.hw_events[2]);
    CloseEvent(sp->state.card.hw_events[3]);
    ExitCriticalSection();
}

/* Waits for a software card event: 0 done, 1 error, 2 timeout, 3 new card. */
ADDRESS(0x8001a44c, 0xb4)
int card_wait_sw_event(void) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    long ioe, error, timeout, new_card;

    for (;;) {
        ioe = TestEvent(sp->state.card.sw_events[0]);
        error = TestEvent(sp->state.card.sw_events[1]);
        timeout = TestEvent(sp->state.card.sw_events[2]);
        new_card = TestEvent(sp->state.card.sw_events[3]);
        if (ioe == 1) {
            return 0;
        }

        if (error == 1) {
            return 1;
        }

        if (timeout == 1) {
            return 2;
        }

        if (new_card == 1) {
            return 3;
        }
    }
}

/* The same wait on the hardware card events. */
ADDRESS(0x8001a500, 0xb4)
int card_wait_hw_event(void) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    long ioe, error, timeout, new_card;

    for (;;) {
        ioe = TestEvent(sp->state.card.hw_events[0]);
        error = TestEvent(sp->state.card.hw_events[1]);
        timeout = TestEvent(sp->state.card.hw_events[2]);
        new_card = TestEvent(sp->state.card.hw_events[3]);
        if (ioe == 1) {
            return 0;
        }

        if (error == 1) {
            return 1;
        }

        if (timeout == 1) {
            return 2;
        }

        if (new_card == 1) {
            return 3;
        }
    }
}

/* Checks that the card file of player `port` holds that player's save. */
ADDRESS(0x8001a5b4, 0x128)
void card_check_player_save(int port) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    char path[32];
    u_long buf[32];
    int fd;

    strcpy(path, "bu");
    strcat(path, itoa(port));
    strcat(path, "0:");
    strcat(path, save_file_names[port]);
    fd = open(path, O_RDONLY);
    if (fd == -1) {
        sp->card->status = 4;

        return;
    }

    lseek(fd, 512, SEEK_SET);
    read(fd, buf, 128);
    close(fd);
    if (saves[port].save_id != buf[0]) {
        sp->card->status = 4;
    } else {
        sp->card->status = 0;
    }
}

/* Scans card `port`: free space when unformatted space is asked for, then
 * the game's save files and the first unused save number. */
ADDRESS(0x8001a6dc, 0x3a8)
void card_read_directory(int port) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    struct DIRENTRY dir[15];
    char path[32];
    long used[8];
    int i, n, total;

    sp->card = &sp->state.card.ports[port];
    if (sp->mode & 0xff00) {
        strcpy(path, "bu");
        strcat(path, itoa(port));
        strcat(path, "0:*");
        sp->card->count = 0;
        if (firstfile(path, &dir[sp->card->count])) {
            do {
                sp->card->count++;
            } while (nextfile(&dir[sp->card->count]));
        }

        total = 0;
        for (i = 0; i < sp->card->count; i++) {
            total += dir[i].size;
        }

        if (total > 106496) {
            sp->card->has_room = 0;
        } else {
            sp->card->has_room = 1;
        }
    }

    strcpy(path, "bu");
    strcat(path, itoa(port));
    strcat(path, "0:");
    strcat(path, "BASLUS-00863FS_ST");
    strcat(path, "*");
    sp->card->count = 0;
    if (firstfile(path, &dir[sp->card->count])) {
        do {
            sp->card->count++;
        } while (nextfile(&dir[sp->card->count]));

        KF_LIST_ROOM(sp->card->count, ARRAY_COUNT(sp->card->files));
    }

    if (sp->card->count == 0) {
        sp->free_file_number = 1;
        if (sp->mode & 0xff00) {
            if (sp->card->has_room == 0) {
                sp->card->status = 5;
            } else {
                sp->card->status = 0;
            }
        } else {
            sp->card->status = 4;
        }

        return;
    }

    for (i = 0; i < ARRAY_COUNT(used); i++) {
        used[i] = 0;
    }

    for (i = 0; i < sp->card->count; i++) {
        strcpy(sp->card->files[i].name, dir[i].name);
        /* As retail: the tens digit is the name's last byte, the units the
         * byte after the 20-byte name (the first of attr). */
        n = KF_CARD_INDEX((((u_char *)&dir[i])[19] - '0') * 10 + (((u_char *)&dir[i])[20] - '0'),
                ARRAY_COUNT(used), 0);
        used[n] = -1;
    }

    for (i = 1; i < ARRAY_COUNT(used); i++) {
        if (used[i] != -1) {
            break;
        }
    }

    sp->free_file_number = i;
    sp->card->status = 0;
}

/* Reads card `port`'s state through the BIOS card events, three tries. */
ADDRESS(0x8001aa84, 0x178)
void card_probe(int port, int new_ok) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    int tries;
    int result;

    card_open_events();
    tries = 2;
    do {
        card_clear_sw_events();
        _card_info(port << 4);
        result = card_wait_sw_event();
        if (result == 0) {
            sp->state.card.ports[port].status = 0;
        } else if (result == 1) {
            if (tries) {
                continue;
            }

            sp->state.card.ports[port].status = 2;
            break;
        } else if (result == 2) {
            if (tries) {
                continue;
            }

            sp->state.card.ports[port].status = result;
            break;
        } else if (result == 3) {
            sp->state.card.ports[port].status = 1;
            if (!new_ok) {
                break;
            }
        }

        card_clear_hw_events();
        _card_clear(port << 4);
        if (card_wait_hw_event()) {
            sp->state.card.ports[port].status = 2;
            continue;
        }

        card_clear_sw_events();
        _card_load(port << 4);
        result = card_wait_sw_event();
        if (result == 1 || result == 2) {
            if (tries) {
                continue;
            }

            sp->state.card.ports[port].status = 2;
            break;
        }

        if (result == 0) {
            sp->state.card.ports[port].status = 0;
        } else if (result == 3) {
            sp->state.card.ports[port].status = result;
        }

        break;
    } while (tries--);

    card_close_events();
}

/* A yes/no prompt: returns the choice (0 or 1), 0 on cancel. */
ADDRESS(0x8001abfc, 0x11c)
s16 card_ask_yes_no(int first) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    u32 buttons;

    sp->blink_phase = 0;
    sp->dialog_choice = 0;
    for (;;) {
        if (first) {
            vs_pad_state.pads[0].pressed = 0;
            vs_pad_state.pads[0].pressed_repeat = 0;
            vs_pad_state.pads[0].held = 0;
        } else {
            vs_pad_state.pads[1].pressed = 0;
            vs_pad_state.pads[1].pressed_repeat = 0;
            vs_pad_state.pads[1].held = 0;
        }

        buttons = vs_pad_state.pads[0].pressed | vs_pad_state.pads[1].pressed;
        if (buttons & PAD_BUTTON_CROSS) {
            play_confirm_sound();
            break;
        }

        if (buttons & PAD_BUTTON_CIRCLE) {
            play_cancel_sound();
            sp->dialog_choice = 0;
            break;
        }

        if (buttons & PAD_BUTTON_LEFT) {
            play_cursor_sound();
            sp->dialog_choice = 1;
        }

        if ((vs_pad_state.pads[0].pressed | vs_pad_state.pads[1].pressed) & PAD_BUTTON_RIGHT) {
            play_cursor_sound();
            sp->dialog_choice = 0;
        }

        vs_pad_state.pads[0].pressed = 0;
        vs_pad_state.pads[1].pressed = 0;
        card_screen_draw();
    }

    return sp->dialog_choice;
}

/* Picks a card slot: returns nonzero when one was chosen. */
ADDRESS(0x8001ad18, 0x160)
int card_choose_port(int first) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    u32 buttons;

    KF_PORT_TAKE_OVER(vs_card_choose, first);
    sp->blink_phase = 0;
    for (;;) {
        if (first) {
            vs_pad_state.pads[0].pressed = 0;
            vs_pad_state.pads[0].pressed_repeat = 0;
            vs_pad_state.pads[0].held = 0;
        } else {
            vs_pad_state.pads[1].pressed = 0;
            vs_pad_state.pads[1].pressed_repeat = 0;
            vs_pad_state.pads[1].held = 0;
        }

        KF_PORT_HOOK(vs_card_port_frame, first);
        buttons = vs_pad_state.pads[0].pressed | vs_pad_state.pads[1].pressed;
        if (buttons & PAD_BUTTON_CROSS) {
            play_confirm_sound();
            sp->mode <<= 1;
            break;
        }

        if (buttons & PAD_BUTTON_CIRCLE) {
            play_cancel_sound();
            sp->mode = 0;
            break;
        }

        if ((vs_pad_state.pads[0].pressed_repeat | vs_pad_state.pads[1].pressed_repeat) &
                PAD_BUTTON_UP) {
            play_cursor_sound();
            sp->mode = 2;
        }

        if ((vs_pad_state.pads[0].pressed_repeat | vs_pad_state.pads[1].pressed_repeat) &
                PAD_BUTTON_DOWN) {
            play_cursor_sound();
            sp->mode = 512;
        }

        vs_pad_state.pads[0].pressed = 0;
        vs_pad_state.pads[1].pressed = 0;
        vs_pad_state.pads[0].pressed_repeat = 0;
        vs_pad_state.pads[1].pressed_repeat = 0;
        card_screen_draw();
        sp->blink_phase = (sp->blink_phase + 1) % 32;
    }

    return sp->mode != 0;
}

/* Reads the three header values of each listed save file; -1 on a read
 * error. */
ADDRESS(0x8001ae78, 0x154)
int card_read_file_headers(void) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    char path[32];
    CardHeader header;
    int i, fd;

    i = sp->card->count;
    while (--i != -1) {
        strcpy(path, "bu");
        strcat(path, itoa(sp->port));
        strcat(path, "0:");
        strcat(path, sp->card->files[i].name);
        fd = open(path, O_RDONLY);
        lseek(fd, 0, SEEK_SET);
        if (read(fd, &header, 512) == -1) {
            return -1;
        }

        (i + sp->card->files)->area = header.title.area;
        (i + sp->card->files)->sp_total = header.title.sp_total;
        (i + sp->card->files)->items_found = header.title.items_found;
        close(fd);
    }

    return 1;
}

/* The save file list: returns 1 with the chosen file in file_row, 0 on
 * cancel. */
ADDRESS(0x8001afcc, 0x348)
int card_choose_file(int first) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;

    sp->row_count = sp->card->count;
    sp->has_new_row = 0;
    sp->state.menu.half[1] = 0;
    sp->file_row = 0;
    sp->first_row = 0;
    sp->blink_phase = 0;
    for (;;) {
        if (first) {
            vs_pad_state.pads[0].pressed = 0;
            vs_pad_state.pads[0].pressed_repeat = 0;
            vs_pad_state.pads[0].held = 0;
        } else {
            vs_pad_state.pads[1].pressed = 0;
            vs_pad_state.pads[1].pressed_repeat = 0;
            vs_pad_state.pads[1].held = 0;
        }

        if ((sp->mode & 0xff00) || ((vs_pad_state.pads[0].pressed | vs_pad_state.pads[1].pressed) &
                                           PAD_BUTTON_CROSS)) {
            play_confirm_sound();
            vs_pad_state.pads[0].pressed = 0;
            vs_pad_state.pads[1].pressed = 0;
            sp->state.menu.half[1] = 1;
            sp->blink_phase = 32;
            sp->dialog_choice = 1;
            for (;;) {
                u32 buttons;

                if (first) {
                    vs_pad_state.pads[0].pressed = 0;
                    vs_pad_state.pads[0].pressed_repeat = 0;
                    vs_pad_state.pads[0].held = 0;
                } else {
                    vs_pad_state.pads[1].pressed = 0;
                    vs_pad_state.pads[1].pressed_repeat = 0;
                    vs_pad_state.pads[1].held = 0;
                }

                buttons = vs_pad_state.pads[0].pressed | vs_pad_state.pads[1].pressed;
                if (buttons & PAD_BUTTON_CROSS) {
                    play_confirm_sound();
                    break;
                }

                if (buttons & PAD_BUTTON_CIRCLE) {
                    play_cancel_sound();
                    sp->dialog_choice = 0;
                    break;
                }

                if (buttons & PAD_BUTTON_LEFT) {
                    play_cursor_sound();
                    sp->dialog_choice = 1;
                }

                if ((vs_pad_state.pads[0].pressed | vs_pad_state.pads[1].pressed) &
                        PAD_BUTTON_RIGHT) {
                    play_cursor_sound();
                    sp->dialog_choice = 0;
                }

                vs_pad_state.pads[0].pressed = 0;
                vs_pad_state.pads[1].pressed = 0;
                card_screen_draw();
            }

            vs_pad_state.pads[0].pressed = 0;
            vs_pad_state.pads[1].pressed = 0;
            if (sp->dialog_choice) {
                goto done;
            }

            if (sp->mode & 0xff00) {
                sp->file_row = -1;
                goto done;
            }

            sp->state.menu.half[1] = 0;
            continue;
        }

        if ((vs_pad_state.pads[0].pressed | vs_pad_state.pads[1].pressed) & PAD_BUTTON_CIRCLE) {
            play_cancel_sound();
            sp->file_row = -1;
            goto done;
        }

        if ((vs_pad_state.pads[0].pressed_repeat | vs_pad_state.pads[1].pressed_repeat) &
                PAD_BUTTON_UP) {
            play_cursor_sound();
            if (sp->file_row == 0) {
                if (sp->first_row > 0) {
                    sp->first_row--;
                }
            } else {
                sp->file_row--;
            }
        }

        if ((vs_pad_state.pads[0].pressed_repeat | vs_pad_state.pads[1].pressed_repeat) &
                PAD_BUTTON_DOWN) {
            play_cursor_sound();
            if (sp->file_row == 2) {
                if (sp->first_row < sp->row_count - 3) {
                    sp->first_row++;
                }
            } else if (sp->file_row + sp->first_row < sp->row_count - 1) {
                sp->file_row++;
            }
        }

        vs_pad_state.pads[0].pressed = 0;
        vs_pad_state.pads[1].pressed = 0;
        vs_pad_state.pads[0].pressed_repeat = 0;
        vs_pad_state.pads[1].pressed_repeat = 0;
        card_screen_draw();
        sp->blink_phase = (sp->blink_phase + 1) % 32;
    }

done:
    if (sp->file_row == -1) {
        return 0;
    }

    sp->file_row += sp->first_row;

    return 1;
}

/* Writes `size` bytes of `data` at `offset` in 128-byte blocks of 127 data
 * bytes and an inverted sum byte; returns the sum of those bytes, or -1. */
ADDRESS(0x8001b314, 0xe4)
int card_write_blocks(int fd, int offset, u8 *buf, int size) {
    u8 *data = buf;
    u8 block[128];
    int sum = 0;
    int n, i;

    for (n = 0; size > 0; n++) {
        for (block[127] = i = 0; i < 127; i++) {
            block[i] = *data;
            block[127] += *data;
            data++;
        }

        block[127] = ~block[127];
        lseek(fd, offset + n * 128, SEEK_SET);
        if (write(fd, block, 128) != 128) {
            return -1;
        }

        size -= 127;
        sum += block[127];
    }

    return sum & 0xff;
}

/* Reads blocks written by card_write_blocks, rereading a bad block up to three
 * times; returns the sum of the check bytes, or -1. */
ADDRESS(0x8001b3f8, 0x10c)
int card_read_blocks(int fd, int offset, u8 *buf, int size) {
    u8 *data = buf;
    u8 block[128];
    int retries = 0;
    u8 sum = 0;
    int n = 0;
    u8 check;
    int i;

    while (size > 0) {
        lseek(fd, offset + n * 128, SEEK_SET);
        if (read(fd, block, 128) != 128) {
            return -1;
        }

        for (check = i = 0; i < 127; i++) {
            check += block[i];
            *data++ = block[i];
        }

        check = ~check;
        if (check != block[127]) {
            data -= 127;
            if (retries >= 3) {
                return -1;
            }

            retries++;
        } else {
            size -= 127;
            n++;
            sum += check;
        }
    }

    return sum;
}

/* Loads the chosen save file into `save`: 1 on success, 0 on failure. */
ADDRESS(0x8001b504, 0x34c)
int card_load_game(StSaveData *save) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    StSaveData *loaded;
    char path[32];
    CardHeader *dst;
    CardHeader *header;
    int tries = 3;
    int fd, sum, i;
    u16 count;

    if (save == &saves[0]) {
        dst = &save_headers[0];
    } else {
        dst = &save_headers[1];
    }

open:
    strcpy(path, "bu");
    strcat(path, itoa(sp->port));
    strcat(path, "0:");
    strcat(path, sp->card->files[sp->file_row].name);
    fd = open(path, O_WRONLY);
    if (fd == -1) {
        if (!tries) {
            return 0;
        }

        tries--;
        goto open;
    }

    header = (CardHeader *)mem_alloc_main_ram(512);
read:
    lseek(fd, 0, SEEK_SET);
    if (read(fd, header, 512) == -1) {
        if (!tries) {
            close(fd);
            free(header);

            return 0;
        }

        tries--;
        goto read;
    }

    loaded = &shared_buffer.save;
    sum = card_read_blocks(fd, 512, (u8 *)loaded, 7560);
    if (sum == -1) {
        if (!tries) {
            close(fd);

            return 0;
        }

        tries--;
        goto read;
    }

    if (sum != header->title.data_sum) {
        if (!tries) {
            close(fd);
            sp->state.menu.half[0] = MSG_CARD_CORRUPTED;

            return 0;
        }

        tries--;
        goto read;
    }

    close(fd);
    *dst = *header;
    *save = *loaded;
    count = 0;
    {
#ifndef __cplusplus
        char zero[2] = "\x82\x4f";
#else
        /* C++ rejects a string that fills its array without the terminator. */
        char zero[2] = { '\x82', '\x4f' };
#endif
        for (i = 0; i < ITEM_CUNES; i++) {
            if (save->collected_bits[i / 32] & (1 << (i % 32))) {
                count++;
            }
        }
    }
    dst->title.items_found = count;
    free(header);

    return 1;
}

/* Writes `save` to its card file, creating it first when asked: 1 on
 * success, 0 on failure. */
ADDRESS(0x8001b850, 0x290)
int card_save_game(StSaveData *save) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    char number[3];
    char path[32];
    CardHeader *header;
    int tries = 3;
    int blocks = 2;
    int create;
    int fd, sum;

    if (save == &saves[0]) {
        header = &save_headers[0];
    } else {
        header = &save_headers[1];
    }

    create = 0;
open:
    strcpy(path, "bu");
    strcat(path, itoa(sp->port));
    strcat(path, "0:");
    if (create) {
        strcat(path, "BASLUS-00863FS_ST");
        number[0] = sp->free_file_number / 10 + '0';
        number[1] = sp->free_file_number % 10 + '0';
        number[2] = 0;
        strcat(path, number);
        fd = open(path, (blocks << 16) | O_CREAT);
        if (fd == -1) {
            goto retry;
        }

        close(fd);
    } else {
        strcat(path, sp->card->files[sp->file_row].name);
    }

    fd = open(path, O_WRONLY);
    if (fd == -1) {
retry:
        if (tries) {
            tries--;
            goto open;
        }

        return 0;
    }

write:
    lseek(fd, 0, SEEK_SET);
    if (write(fd, header, 512) == -1) {
        if (!tries) {
            close(fd);

            return 0;
        }

        tries--;
        lseek(fd, 0, SEEK_SET);
        goto write;
    }

    sum = card_write_blocks(fd, 512, (u8 *)save, 7560);
    if (sum == -1) {
        if (!tries) {
            close(fd);

            return 0;
        }

        tries--;
        lseek(fd, 0, SEEK_SET);
        goto write;
    }

    header->title.data_sum = sum;
    lseek(fd, 0, SEEK_SET);
    if (write(fd, header, 512) == -1) {
        if (!tries) {
            close(fd);

            return 0;
        }

        tries--;
        lseek(fd, 0, SEEK_SET);
        goto write;
    }

    close(fd);

    return 1;
}

/* Formats the card in `port`. */
ADDRESS(0x8001bae0, 0x68)
void card_format(int port) {
    char path[32];

    strcpy(path, "bu");
    strcat(path, itoa(port));
    strcat(path, "0:");
    format(path);
}

/* Waits for a new press on `pad`: the controller interrupt sets its
 * pressed bits behind the compiler's back, so the poll reads through a
 * volatile view (retail rereads the halfword after its own store). */
#define WAIT_PRESS(pad)                            \
    do {                                           \
        (pad).pressed = 0;                         \
        while (!*(volatile u16 *)&(pad).pressed) { \
            KF_BUSY_WAIT();                        \
        }                                          \
        (pad).pressed = 0;                         \
    } while (0)

/*
 * The card screen of player `port`: loads its pictures, then steps
 * through the card checks (sp->mode holds the step as a moving bit),
 * saving (step bits 0xff00) or loading that player's record, showing a
 * message and waiting for a press when a step fails; 0x80 and 0x8000
 * restart. Reloads the menu pictures and both players' fighter faces
 * before returning 1 when the card was used, else 0.
 */
ADDRESS(0x8001bb48, 0x830)
int card_screen_run(int mode, int port) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    DVECTOR pos = { 896, 448 };
    DVECTOR clut = { 544, 502 };
    DVECTOR unused_pos = { 576, 384 };
    DVECTOR unused_clut = { 544, 502 };
    DVECTOR face;
    u_long *buf;
    int started = 0;
    int result;
    int status;

    clear_vram();
    DrawSync(0);
    gfx_setup_320x240();
    buf = vs_cd_state.load_buffer;
    cd_read_member(VS_ARCHIVE_STAT, STAT_MESSAGES, buf);
    copy_words(vs_menu_messages[0].offsets, (buf + 1), WORD_COUNT(VsMessages));
    buf = (u_long *)((u8 *)buf + (buf[0] + 4));
    tim_load_images_at(buf + 1, &sp->message_font_vram, &sp->message_font_clut);
    DrawSync(0);
    cd_read_member(VS_ARCHIVE_STAT, 6, vs_cd_state.load_buffer);
    tim_load_images_at(vs_cd_state.load_buffer, &pos, &clut);
    DrawSync(0);
    sp->state.menu.half[0] = 0;
    sp->state.menu.half[1] = 0;
    sp->show_backdrop = mode;
    vs_pad_state.pads[0].pressed = 0;
    vs_pad_state.pads[1].pressed = 0;
    vs_pad_state.pads[0].pressed_repeat = 0;
    vs_pad_state.pads[1].pressed_repeat = 0;
again:
    sp->port = port;
    sp->card = &sp->state.card.ports[sp->port];
    if (!card_choose_port(port)) {
        result = 0;
        goto done;
    }

    result = 0;
    if (sp->mode & 0xff00) {
        if (port == 0) {
            if (!save_loaded_1p) {
                sp->state.menu.half[0] = MSG_CARD_NOT_LOADED;
                sp->mode <<= 5;
                goto wait;
            }
        } else {
            if (!save_loaded_2p) {
                sp->state.menu.half[0] = MSG_CARD_NOT_LOADED;
                sp->mode <<= 5;
                goto wait;
            }
        }
    }

    card_screen_draw();
    card_screen_draw();
    if (!started) {
        StartCARD();
        started = 1;
        _bu_init();
    }

    card_probe(sp->port, 1);
    if (sp->card->status == 2) {
        sp->state.menu.half[0] = MSG_CARD_NOT_INSERTED;
        sp->mode <<= 5;
        goto wait;
    }

    sp->mode <<= 2;
    vs_pad_state.pads[0].pressed = 0;
    vs_pad_state.pads[1].pressed = 0;
    vs_pad_state.pads[0].pressed_repeat = 0;
    vs_pad_state.pads[1].pressed_repeat = 0;
    if (sp->mode & 0xff00) {
        card_check_player_save(sp->port);
        if (sp->card->status == 0) {
            strcpy(sp->card->files[0].name, save_file_names[port]);
            sp->card->count = 1;
            sp->card->has_room = 0;
        } else {
            sp->state.menu.half[0] = MSG_CARD_CHANGED;
            sp->mode <<= 3;
            goto wait;
        }
    } else {
        card_read_directory(sp->port);
        status = sp->card->status;
        if (status != 0) {
            if (status == 4) {
                sp->state.menu.half[0] = MSG_CARD_NO_DATA;
            } else if (status == 5) {
                sp->state.menu.half[0] = MSG_CARD_NO_ROOM;
            }

            sp->mode <<= 3;
            goto wait;
        }
    }

    if (card_read_file_headers() == -1) {
        sp->state.menu.half[0] = MSG_CARD_NOT_INSERTED;
        sp->mode <<= 3;
        goto wait;
    }

    if (!card_choose_file(port)) {
        sp->mode >>= 3;
        goto again;
    }

    sp->mode <<= 1;
    card_screen_draw();
    card_screen_draw();
    card_probe(sp->port, 0);
    status = sp->card->status;
    if (status == 1) {
        sp->state.menu.half[0] = MSG_CARD_SWITCHED;
        sp->mode <<= 2;
        goto wait;
    }

    if (status == 2) {
        sp->state.menu.half[0] = MSG_CARD_NOT_INSERTED;
        sp->mode <<= 2;
        goto wait;
    }

    if (sp->mode & 0xff00) {
        saves[port].versus.lineup[0] = lineups[port].slot[0];
        saves[port].versus.lineup[1] = lineups[port].slot[1];
        saves[port].versus.lineup[2] = lineups[port].slot[2];
        result = card_overwrite_player_save(&saves[port]);
    } else {
        result = card_load_game(&saves[port]);
    }

    if (!result) {
        if (sp->state.menu.half[0] == 0) {
            if (sp->mode & 0xff00) {
                sp->state.menu.half[0] = MSG_CARD_SAVE_FAILED;
            } else {
                sp->state.menu.half[0] = MSG_CARD_LOAD_FAILED;
            }
        }

        sp->mode <<= 2;
        goto wait;
    }

    if (!(sp->mode & 0xff00)) {
        lineups[port].slot[0] = saves[port].versus.lineup[0];
        lineups[port].slot[1] = saves[port].versus.lineup[1];
        lineups[port].slot[2] = saves[port].versus.lineup[2];
        requested_item_2p = -1;
        requested_items[0] = -1;
        strcpy(save_file_names[port], sp->card->files[sp->file_row].name);
        save_source_rows[port] = sp->file_row;
        if (port == 0) {
            save_loaded_1p = 1;
        } else {
            save_loaded_2p = 1;
        }
    }

    sp->mode <<= 1;
wait:
    card_screen_draw();
    card_screen_draw();
    if (port) {
        WAIT_PRESS(vs_pad_state.pads[1]);
    } else {
        WAIT_PRESS(vs_pad_state.pads[0]);
    }

    play_cancel_sound();
    if (sp->mode & 0x80) {
        sp->mode = 2;
        goto again;
    }

    if (sp->mode & 0x8000) {
        sp->mode = 512;
        goto again;
    }

    result = 1;
done: {
    u_long *menu_buf;
    u_long *tim;

    clear_vram();
    DrawSync(0);
    gfx_setup_640x240();
    face.vx = 640;
    face.vy = 124;
    vs_cd_state.load_cursor = menu_buf = vs_cd_state.load_buffer;
    cd_read_member(VS_ARCHIVE_STAT, STAT_ITEM_NAMES_HIGH_RES, menu_buf);
    copy_words(vs_menu_messages[1].offsets, &menu_buf[1], WORD_COUNT(VsMessages));
    tim = (u_long *)((u8 *)menu_buf + vs_cd_state.load_buffer[0]);
    tim_load_images_at(tim + 2, &sp->item_font_vram, &sp->item_font_clut);
    DrawSync(0);
    cd_read_member(VS_ARCHIVE_STAT, 8, menu_buf);
    copy_words(vs_menu_messages[0].offsets, &menu_buf[1], WORD_COUNT(VsMessages));
    tim = (u_long *)((u8 *)menu_buf + vs_cd_state.load_buffer[0]);
    tim_load_images_at(tim + 2, &sp->message_font_vram, &sp->message_font_clut);
    DrawSync(0);
    cd_read_member(VS_ARCHIVE_STAT, STAT_SCREEN_IMAGES, menu_buf);
    tim_load_images_at(menu_buf, &pos, &clut);
    DrawSync(0);
    if (requested_items[0] != -1) {
        cd_read_member(VS_ARCHIVE_ICON, vis_table_c.types[requested_items[0]].icon, menu_buf);
        tim_load_images_at(menu_buf, &face, NULL);
        DrawSync(0);
    }

    face.vy += 28;
    if (requested_item_2p != -1) {
        cd_read_member(VS_ARCHIVE_ICON, vis_table_c.types[requested_item_2p].icon, menu_buf);
        tim_load_images_at(menu_buf, &face, NULL);
        DrawSync(1);
    }

    return result;
}
}

/* Writes `save` over its player's card file (named in save_file_names): 1 on
 * success, 0 on failure.
 *
 * card_save_game without its create branch: `number` (the new file's digits
 * there) is still declared ahead of `path` and never used.
 */
ADDRESS(0x8001c378, 0x1b8)
int card_overwrite_player_save(StSaveData *save) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    char number[3];
    char path[32];
    CardHeader *header;
    char *name;
    int tries = 3;
    int fd, sum;

    KF_PORT_TAKE_OVER(vs_card_overwrite, save);
    if (save == &saves[0]) {
        header = &save_headers[0];
        name = save_file_names[0];
    } else {
        header = &save_headers[1];
        name = save_file_names[1];
    }

open:
    strcpy(path, "bu");
    strcat(path, itoa(sp->port));
    strcat(path, "0:");
    strcat(path, name);
    fd = open(path, O_WRONLY);
    if (fd == -1) {
        if (!tries) {
            return 0;
        }

        tries--;
        goto open;
    }

write:
    lseek(fd, 0, SEEK_SET);
    if (write(fd, header, 512) == -1) {
        if (!tries) {
            close(fd);

            return 0;
        }

        tries--;
        lseek(fd, 0, SEEK_SET);
        goto write;
    }

    sum = card_write_blocks(fd, 512, (u8 *)save, 7560);
    if (sum == -1) {
        if (!tries) {
            close(fd);

            return 0;
        }

        tries--;
        lseek(fd, 0, SEEK_SET);
        goto write;
    }

    header->title.data_sum = sum;
    lseek(fd, 0, SEEK_SET);
    if (write(fd, header, 512) == -1) {
        if (!tries) {
            close(fd);

            return 0;
        }

        tries--;
        lseek(fd, 0, SEEK_SET);
        goto write;
    }

    close(fd);

    return 1;
}

/* Starts the card system and checks both players' card files: 1 when
 * either fails the check. */
ADDRESS(0x8001c530, 0xb0)
int card_check_saves_changed(void) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    int i;

    KF_PORT_TAKE_OVER(vs_card_check);
    sp->state.menu.half[0] = 0;
    StartCARD();
    _bu_init();
    for (i = 0; i < ARRAY_COUNT(sp->state.card.ports); i++) {
        sp->port = i;
        sp->card = &sp->state.card.ports[sp->port];
        card_check_player_save(sp->port);
        if (sp->card->status) {
            return 1;
        }
    }

    return 0;
}

/*
 * Banks a won match: unless `again`, gives the winner (side `side`) the
 * item it requested (requested_items[side]): marks it held in its save
 * record (and collected, bumping the header's three-digit count the
 * first time), moves the loser's durability of it over and takes it
 * from the loser; then writes both records back. Returns a bit per
 * player whose write failed.
 *
 * The unused `number` (card_overwrite_player_save's) is retail's eight
 * untouched bytes at sp+24, right after `zero`, in a 56-byte frame.
 */
ADDRESS(0x8001c5e0, 0x2d8)
int match_award_requested_item(int side, int again) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    int failed = 0;
    u16 id = requested_items[side];
#ifndef __cplusplus
    char zero[2] = "\x82\x4f";
#else
    /* C++ rejects a string that fills its array without the terminator. */
    char zero[2] = { '\x82', '\x4f' };
#endif
    char number[3]; /* unused */
    StSaveVersus *win = &saves[side].versus;
    StSaveVersus *lose = &saves[1 - side].versus;
    int started = failed;
    u16 count;
    int i;

    if (!again) {
        if (!(saves[side].collected_bits[id / 32] & (1 << (id % 32)))) {
            /* The count is reached through its own address (header + 0x40),
             * not as a member of the header element. */
            count = *(u16 *)&save_headers[side].title.items_found + 1;
            saves[side].items_found = count;
            if (count >= 100) {
                save_headers[side].title.text[48] = zero[0];
                save_headers[side].title.text[49] = zero[1] + count / 100 % 10;
            }

            if (count >= 10) {
                save_headers[side].title.text[50] = zero[0];
                save_headers[side].title.text[51] = zero[1] + count / 10 % 10;
            }

            save_headers[side].title.text[52] = zero[0];
            save_headers[side].title.text[53] = zero[1] + count % 10;
            *(u16 *)&save_headers[side].title.items_found = count;
            saves[side].collected_bits[id / 32] |= 1 << (id % 32);
        }

        win->inventory_counts[id] = 1;
        win->item_durability[id] = lose->item_durability[id];
        win->items_lost[id] = 0;
        {
            /* Retail loads this 1 on its own: an int-typed value, not the
             * byte constant stored above. */
            int on = 1;

            lose->items_lost[id] = on;
        }
        lose->inventory_counts[id] = 0;
        lose->item_durability[id] = 0;
    }

    if (!started) {
        StartCARD();
        _bu_init();
    }

    for (i = 0; i < ARRAY_COUNT(saves); i++) {
        sp->port = i;
        sp->card = &sp->state.card.ports[sp->port];
        if (!card_overwrite_player_save(&saves[i])) {
            failed |= 1 << i;
        }
    }

    return failed;
}
