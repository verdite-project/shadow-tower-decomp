/*
 * Memory card access for the menu screens: the card events, directory
 * reads and probes, choosing the port and the file, block reads and
 * writes, loading, saving and formatting.
 * Part of ST.EXE object st.menu (config/units.toml lists its sources).
 */
#include <kf/lib/abi.h>
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <psyq/kernel.h>
#include <psyq/libc.h>
#include <game/core/memory.h>
#include <game/core/data.h>
#include <game/menu/menu.h>
#include <game/sound/sound.h>
#include <game/save/card.h>
#include <game/input/pad.h>
#include <kf/lib/countof.h>

/* Clears any pending SwCARD event. */
ADDRESS(0x80060bac, 0x54)
void card_clear_sw_events(void) {
    MenuCardScratch *sp = MENU_CARD_SCRATCH;

    TestEvent(sp->sw_events[0]);
    TestEvent(sp->sw_events[1]);
    TestEvent(sp->sw_events[2]);
    TestEvent(sp->sw_events[3]);
}

/* Clears any pending HwCARD event. */
ADDRESS(0x80060c00, 0x54)
void card_clear_hw_events(void) {
    MenuCardScratch *sp = MENU_CARD_SCRATCH;

    TestEvent(sp->hw_events[0]);
    TestEvent(sp->hw_events[1]);
    TestEvent(sp->hw_events[2]);
    TestEvent(sp->hw_events[3]);
}

ADDRESS(0x80060c54, 0x190)
void card_open_events(void) {
    MenuCardScratch *sp;

    EnterCriticalSection();
    MENU_CARD_SCRATCH->sw_events[0] = OpenEvent(SwCARD, EvSpIOE, EvMdNOINTR, NULL);
    MENU_CARD_SCRATCH->sw_events[1] = OpenEvent(SwCARD, EvSpERROR, EvMdNOINTR, NULL);
    MENU_CARD_SCRATCH->sw_events[2] = OpenEvent(SwCARD, EvSpTIMOUT, EvMdNOINTR, NULL);
    MENU_CARD_SCRATCH->sw_events[3] = OpenEvent(SwCARD, EvSpNEW, EvMdNOINTR, NULL);
    MENU_CARD_SCRATCH->hw_events[0] = OpenEvent(HwCARD, EvSpIOE, EvMdNOINTR, NULL);
    MENU_CARD_SCRATCH->hw_events[1] = OpenEvent(HwCARD, EvSpERROR, EvMdNOINTR, NULL);
    MENU_CARD_SCRATCH->hw_events[2] = OpenEvent(HwCARD, EvSpTIMOUT, EvMdNOINTR, NULL);
    MENU_CARD_SCRATCH->hw_events[3] = OpenEvent(HwCARD, EvSpNEW, EvMdNOINTR, NULL);
    sp = MENU_CARD_SCRATCH;
    EnableEvent(sp->sw_events[0]);
    EnableEvent(sp->sw_events[1]);
    EnableEvent(sp->sw_events[2]);
    EnableEvent(sp->sw_events[3]);
    EnableEvent(sp->hw_events[0]);
    EnableEvent(sp->hw_events[1]);
    EnableEvent(sp->hw_events[2]);
    EnableEvent(sp->hw_events[3]);
    ExitCriticalSection();
}

ADDRESS(0x80060de4, 0xf0)
void card_close_events(void) {
    MenuCardScratch *sp = MENU_CARD_SCRATCH;

    EnterCriticalSection();
    DisableEvent(sp->sw_events[0]);
    DisableEvent(sp->sw_events[1]);
    DisableEvent(sp->sw_events[2]);
    DisableEvent(sp->sw_events[3]);
    DisableEvent(sp->hw_events[0]);
    DisableEvent(sp->hw_events[1]);
    DisableEvent(sp->hw_events[2]);
    DisableEvent(sp->hw_events[3]);
    CloseEvent(sp->sw_events[0]);
    CloseEvent(sp->sw_events[1]);
    CloseEvent(sp->sw_events[2]);
    CloseEvent(sp->sw_events[3]);
    CloseEvent(sp->hw_events[0]);
    CloseEvent(sp->hw_events[1]);
    CloseEvent(sp->hw_events[2]);
    CloseEvent(sp->hw_events[3]);
    ExitCriticalSection();
}

/* Waits for a SwCARD event: 0 done, 1 error, 2 timeout, 3 new card. */
ADDRESS(0x80060ed4, 0xb4)
int card_wait_sw_event(void) {
    MenuCardScratch *sp = MENU_CARD_SCRATCH;
    long ioe, error, timeout, new_card;

    while (1) {
        ioe = TestEvent(sp->sw_events[0]);
        error = TestEvent(sp->sw_events[1]);
        timeout = TestEvent(sp->sw_events[2]);
        new_card = TestEvent(sp->sw_events[3]);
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

/* The same wait on the HwCARD events. */
ADDRESS(0x80060f88, 0xb4)
int card_wait_hw_event(void) {
    MenuCardScratch *sp = MENU_CARD_SCRATCH;
    long ioe, error, timeout, new_card;

    while (1) {
        ioe = TestEvent(sp->hw_events[0]);
        error = TestEvent(sp->hw_events[1]);
        timeout = TestEvent(sp->hw_events[2]);
        new_card = TestEvent(sp->hw_events[3]);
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

/*
 * Reads port's directory into its CardDirectory: when mode's high byte is set
 * it first measures the space all files use, then lists this game's files
 * and records the lowest unused file number in free_file_number.
 */
ADDRESS(0x8006103c, 0x3ac)
void card_read_directory(int port) {
    MenuScratch *sp = MENU_SCRATCH;
    MenuCardScratch *cs = (MenuCardScratch *)sp;
    struct DIRENTRY dir[15];
    char path[32];
    int used[8];
    int total, i, n;

    sp->card = &cs->cards[port];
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

    for (i = 7; i >= 0; i--) {
        used[i] = 0;
    }

    for (i = 0; i < sp->card->count; i++) {
        strcpy(sp->card->files[i].name, dir[i].name);
        n = KF_CARD_INDEX(
                (dir[i].name[17] - '0') * 10 + (dir[i].name[18] - '0'), ARRAY_COUNT(used), 0);
        used[n] = -1;
        sp->card->files[i].number = n;
    }

    for (i = 1; i < ARRAY_COUNT(used); i++) {
        if (used[i] != -1) {
            break;
        }
    }

    sp->free_file_number = i;
    sp->card->status = 0;
}

/*
 * Probes port with _card_info (and, for mode 1, clears and loads it with
 * _card_clear/_card_load), retrying up to ten times, and leaves the result
 * in the port's CardDirectory status.
 */
ADDRESS(0x800613e8, 0x190)
void card_probe(int port, int mode) {
    MenuCardScratch *sp = MENU_CARD_SCRATCH;
    int retry;
    int result;

    card_open_events();
    retry = 9;
    do {
        card_clear_sw_events();
        _card_info(port << 4);
        result = card_wait_sw_event();
        if (result == 0) {
            sp->cards[port].status = 0;
        } else if (result == 1) {
            if (retry == 0) {
                sp->cards[port].status = 2;
                break;
            }

            continue;
        } else if (result == 2) {
            if (retry == 0) {
                sp->cards[port].status = 2;
                break;
            }

            continue;
        } else if (result == 3) {
            sp->cards[port].status = 1;
        }

        if (mode == 1) {
            card_clear_hw_events();
            _card_clear(port << 4);
            if (card_wait_hw_event() != 0) {
                sp->cards[port].status = 2;
                continue;
            }

            card_clear_sw_events();
            _card_load(port << 4);
            result = card_wait_sw_event();
            if (result == 1 || result == 2) {
                if (retry == 0) {
                    sp->cards[port].status = 2;
                    break;
                }

                continue;
            }

            if (result == 0) {
                sp->cards[port].status = 0;
            } else if (result == 3) {
                sp->cards[port].status = 3;
            }

            break;
        }
    } while (retry--);

    card_close_events();
}

/* Probes port; 0 with a message id in unk0 when it has no usable card. */
ADDRESS(0x80061578, 0x60)
int card_check_inserted(int port) {
    MenuScratch *sp = MENU_SCRATCH;

    card_probe(port, 0);
    if (sp->card->status == 1) {
        sp->state.half[0] = MSG_CARD_SWITCHED;
    } else if (sp->card->status == 2) {
        sp->state.half[0] = MSG_CARD_NOT_INSERTED;
    } else {
        return 1;
    }

    return 0;
}

/*
 * A yes/no dialog over the menu loop: returns the choice in dialog_choice, or -1
 * when the card in the selected port goes away (probed every third frame).
 */
ADDRESS(0x800615d8, 0x120)
int card_ask_yes_no(void) {
    MenuScratch *sp = MENU_SCRATCH;
    int n = 0;

    sp->blink_phase = 0;
    sp->dialog_choice = 0;
    pad_clear_input();
    while (1) {
        if (n == 0) {
            if (card_check_inserted(sp->port) == 0) {
                return -1;
            }

            n = 3;
        }

        if (pad_state.pressed & PAD_BUTTON_CROSS) {
            play_confirm_sound();
            pad_state.pressed = 0;
            break;
        }

        if (pad_state.pressed & PAD_BUTTON_CIRCLE) {
            play_cancel_sound();
            pad_state.pressed = 0;
            sp->dialog_choice = 0;
            break;
        }

        if (pad_state.pressed & PAD_BUTTON_LEFT) {
            play_cursor_sound();
            pad_state.pressed = 0;
            sp->dialog_choice = 1;
        }

        if (pad_state.pressed & PAD_BUTTON_RIGHT) {
            play_cursor_sound();
            pad_state.pressed = 0;
            sp->dialog_choice = 0;
        }

        n--;
        card_screen_draw();
    }

    pad_clear_input();

    return sp->dialog_choice;
}

/* The port choice: 1 with port and card set to the chosen port, 0 when cancelled. */
ADDRESS(0x800616f8, 0x154)
int card_choose_port(void) {
    MenuScratch *sp = MENU_SCRATCH;

    sp->port = 0;
    sp->blink_phase = 0;
    pad_clear_input();
    while (1) {
        if (pad_state.pressed & PAD_BUTTON_CROSS) {
            play_confirm_sound();
            pad_state.pressed = 0;
            sp->card = &((MenuCardScratch *)sp)->cards[sp->port];
            break;
        }

        if (pad_state.pressed & PAD_BUTTON_CIRCLE) {
            play_cancel_sound();
            pad_state.pressed = 0;
            sp->port = -1;
            break;
        }

        if (pad_state.pressed_repeat & PAD_BUTTON_UP) {
            play_cursor_sound();
            pad_state.pressed_repeat = 0;
            sp->port = 0;
            sp->blink_phase = 0;
        }

        if (pad_state.pressed_repeat & PAD_BUTTON_DOWN) {
            play_cursor_sound();
            pad_state.pressed_repeat = 0;
            sp->port = 1;
            sp->blink_phase = 0;
        }

        card_screen_draw();
        sp->blink_phase = (sp->blink_phase + 1) % 32;
    }

    pad_clear_input();

    return sp->port != -1;
}

/*
 * Reads each listed file's header bytes into its CardFileEntry.
 */
ADDRESS(0x8006184c, 0x1bc)
int card_read_file_headers(void) {
    MenuScratch *sp = MENU_SCRATCH;
    int retry;
    char path[32];
    CardHeader header;
    int i, fd;

    retry = 3;
    i = sp->card->count;
    while (i--) {
        if (card_check_inserted(sp->port) == 0) {
            return -1;
        }

        strcpy(path, "bu");
        strcat(path, itoa(sp->port));
        strcat(path, "0:");
        strcat(path, sp->card->files[i].name);
        fd = open(path, O_RDONLY);
        if (fd == -1) {
            sp->state.half[0] = MSG_CARD_LOAD_FAILED;

            return 0;
        }

read:
        lseek(fd, 0, SEEK_SET);
        if (read(fd, &header, sizeof(header)) == -1) {
            if (retry == 0) {
                close(fd);

                return 0;
            }

            retry--;
            lseek(fd, 0, SEEK_SET);
            goto read;
        }

        (i + sp->card->files)->area = header.title.area;
        (i + sp->card->files)->sp_total = header.title.sp_total;
        (i + sp->card->files)->items_found = header.title.items_found;
        (i + sp->card->files)->data_sum = header.title.data_sum;
        close(fd);
    }

    return 1;
}

/*
 * The file list: moves the cursor over the port's files (plus a "new file"
 * row when there is room) and asks for confirmation. Returns 1 with the
 * chosen row in file_row, 0 when cancelled, -1 when the card goes away.
 */
ADDRESS(0x80061a08, 0x32c)
int card_choose_file(void) {
    MenuScratch *sp = MENU_SCRATCH;
    int n = 0;

    if ((sp->mode & 0xff00) && sp->card->has_room) {
        sp->row_count = sp->card->count + 1;
        sp->has_new_row = 1;
    } else {
        sp->row_count = sp->card->count;
        sp->has_new_row = 0;
    }

    sp->state.half[1] = 0;
    sp->file_row = 0;
    sp->first_row = 0;
    sp->blink_phase = 0;
    pad_clear_input();
    while (1) {
        if (n == 0) {
            if (card_check_inserted(sp->port) == 0) {
                return -1;
            }

            n = 20;
        }

        if (pad_state.pressed & PAD_BUTTON_CROSS) {
            play_confirm_sound();
            pad_state.pressed = 0;
            sp->state.half[1] = 1;
            sp->blink_phase = 32;
            sp->dialog_choice = 1;
            while (1) {
                if (pad_state.pressed & PAD_BUTTON_CROSS) {
                    play_confirm_sound();
                    pad_state.pressed = 0;
                    break;
                }

                if (pad_state.pressed & PAD_BUTTON_CIRCLE) {
                    play_cancel_sound();
                    pad_state.pressed = 0;
                    sp->dialog_choice = 0;
                    break;
                }

                if (pad_state.pressed & PAD_BUTTON_LEFT) {
                    play_cursor_sound();
                    pad_state.pressed = 0;
                    sp->dialog_choice = 1;
                }

                if (pad_state.pressed & PAD_BUTTON_RIGHT) {
                    play_cursor_sound();
                    pad_state.pressed = 0;
                    sp->dialog_choice = 0;
                }

                card_screen_draw();
            }

            if (sp->dialog_choice) {
                break;
            }

            sp->state.half[1] = 0;
            continue;
        }

        if (pad_state.pressed & PAD_BUTTON_CIRCLE) {
            play_cancel_sound();
            pad_state.pressed = 0;
            sp->file_row = -1;
            break;
        }

        if (pad_state.pressed_repeat & PAD_BUTTON_UP) {
            play_cursor_sound();
            pad_state.pressed_repeat = 0;
            if (sp->file_row == 0) {
                if (sp->first_row > 0) {
                    sp->first_row--;
                }
            } else {
                sp->file_row--;
            }

            sp->blink_phase = 0;
        }

        if (pad_state.pressed_repeat & PAD_BUTTON_DOWN) {
            play_cursor_sound();
            pad_state.pressed_repeat = 0;
            if (sp->file_row == 2) {
                if (sp->first_row < sp->row_count - 3) {
                    sp->first_row++;
                }
            } else if (sp->file_row + sp->first_row < sp->row_count - 1) {
                sp->file_row++;
            }

            sp->blink_phase = 0;
        }

        card_screen_draw();
        sp->blink_phase = (sp->blink_phase + 1) % 32;
        n--;
    }

    pad_clear_input();
    if (sp->file_row == -1) {
        return 0;
    }

    sp->file_row += sp->first_row;

    return 1;
}

/*
 * Writes size bytes from data to the open file fd at offset, 127 bytes per
 * 128-byte frame with an inverted byte sum in the last byte, reading each
 * frame back to verify it (three tries). Returns the sum of the frame sums,
 * or -1.
 */
ADDRESS(0x80061d34, 0x1b4)
int card_write_blocks(int fd, int offset, u8 *data, int size) {
    MenuScratch *sp = MENU_SCRATCH;
    u8 frame[128];
    u8 check[128];
    u8 *src = data;
    int retry = 0;
    int n = 0;
    u8 total = 0;
    u8 sum;
    int i;

    if (size > 0) {
        int block = 0;

        do {
            frame[127] = i = 0;
            for (; i < 127; i++) {
                frame[i] = *src;
                frame[127] += *src++;
            }

            frame[127] = ~frame[127];
again:
            if (n == 0) {
                if (card_check_inserted(sp->port) == 0) {
                    return -1;
                }

                n = 3;
            }

            if (retry >= 3) {
                sp->state.half[0] = MSG_CARD_SAVE_FAILED;

                return -1;
            }

            retry++;
            lseek(fd, offset + block * 128, SEEK_SET);
            if (write(fd, frame, 128) == -1) {
                goto again;
            }

            lseek(fd, offset + block * 128, SEEK_SET);
            if (read(fd, check, 128) == -1) {
                goto again;
            }

            sum = i = 0;
            for (; i < 127; i++) {
                sum += check[i];
            }

            sum = ~sum;
            if (sum != frame[127]) {
                goto again;
            }

            size -= 127;
            block++;
            retry = 0;
            total += sum;
            n--;
        } while (size > 0);
    }

    return total;
}

/* Reads size bytes back the same way, verifying each frame's sum. */
ADDRESS(0x80061ee8, 0x174)
int card_read_blocks(int fd, int offset, u8 *data, int size) {
    MenuScratch *sp = MENU_SCRATCH;
    u8 frame[128];
    u8 *dst = data;
    int retry = 0;
    int n = 0;
    u8 total = 0;
    u8 sum;
    int i;

    if (size > 0) {
        int block = 0;

        do {
again:
            if (n == 0) {
                if (card_check_inserted(sp->port) == 0) {
                    return -1;
                }

                n = 3;
            }

            if (retry >= 3) {
                return -1;
            }

            retry++;
            lseek(fd, offset + block * 128, SEEK_SET);
            if (read(fd, frame, 128) == -1) {
                sp->state.half[0] = MSG_CARD_LOAD_FAILED;
                goto again;
            }

            for (i = 0, sum = 0; i < 127; i++) {
                sum += frame[i];
            }

            sum = ~sum;
            if (sum != frame[127]) {
                sp->state.half[0] = MSG_CARD_CORRUPTED;
                goto again;
            }

            for (i = 0; i < 127; i++) {
                *dst++ = frame[i];
            }

            size -= 127;
            block++;
            retry = 0;
            n--;
            total += frame[127];
        } while (size > 0);
    }

    return total;
}

/*
 * Loads the selected save file (row file_row) into data: opens it, skips the
 * header and reads 7560 bytes, checking the sum against the record's.
 */
ADDRESS(0x8006205c, 0x1cc)
int card_load_game(u8 *data) {
    MenuScratch *sp = MENU_SCRATCH;
    char path[32];
    CardHeader header;
    int retry = 3;
    int fd, sum;

open:
    strcpy(path, "bu");
    strcat(path, itoa(sp->port));
    strcat(path, "0:");
    strcat(path, sp->card->files[sp->file_row].name);
    fd = open(path, O_WRONLY);
    if (fd == -1) {
        if (retry) {
            retry--;
            goto open;
        }

        sp->state.half[0] = MSG_CARD_LOAD_FAILED;

        return 0;
    }

read:
    lseek(fd, 0, SEEK_SET);
    if (read(fd, &header, sizeof(header)) == -1) {
        if (retry) {
            retry--;
            lseek(fd, 0, SEEK_SET);
            goto read;
        }

        sp->state.half[0] = MSG_CARD_LOAD_FAILED;
        close(fd);

        return 0;
    }

    sum = card_read_blocks(fd, sizeof(header), data, 7560);
    if (sum == -1 || sum != sp->card->files[sp->file_row].data_sum) {
        if (sum != sp->card->files[sp->file_row].data_sum) {
            sp->state.half[0] = MSG_CARD_CORRUPTED;
        }

        if (retry == 0) {
            pad_clear_input();
            close(fd);

            return 0;
        }

        retry--;
        lseek(fd, 0, SEEK_SET);
        goto read;
    }

    close(fd);

    return 1;
}

/*
 * Saves to the selected file, or to a new file numbered free_file_number: builds the
 * header (the title with the file number, the area name and the play
 * time, an icon by file number), writes the 7560 bytes of data after it,
 * then the header again with the data's sum, and records the position the
 * game resumes from.
 *
 * The header's block count is a local set at the top and used once. Its
 * `li` is not in the header block when sched1 orders it (local-alloc moves
 * a once-used constant's initialisation down to the use afterwards), which
 * is what leaves the file_row load ahead of the icon store.
 */
ADDRESS(0x80062228, 0x998)
int card_save_game(u8 *data) {
    MenuScratch *sp = MENU_SCRATCH;
    int retry = 3;
    int blocks = 2;
    char num[8];
    char path[32];
    CardHeader header;
    u16 cluts[7][16] = {
        {
                0x7fff,
                0x03bf,
                0x033f,
                0x05dd,
                0x027d,
                0x0275,
                0x060e,
                0x060c,
                0x05e9,
                0x09a6,
                0x1560,
                0x0ce0,
                0x0000,
                0x0000,
                0x0000,
                0x0000,
        },
        {
                0x7fff,
                0x019b,
                0x6739,
                0x1018,
                0x0535,
                0x00f2,
                0x1991,
                0x0c10,
                0x112d,
                0x00ac,
                0x008a,
                0x09a6,
                0x1560,
                0x0ce0,
                0x0000,
                0x249c,
        },
        {
                0x7fff,
                0x6739,
                0x5aff,
                0x00f2,
                0x019b,
                0x0ce0,
                0x1560,
                0x2200,
                0x5a23,
                0x28c0,
                0x5180,
                0x6f9f,
                0x1018,
                0x0000,
                0x0d20,
                0x2a40,
        },
        {
                0x7fff,
                0x2d6b,
                0x4210,
                0x4631,
                0x4e73,
                0x5ad6,
                0x6739,
                0x739c,
                0x6e80,
                0x76c9,
                0x5180,
                0x0000,
                0x0421,
                0x0000,
                0x0000,
                0x0000,
        },
        {
                0x7fff,
                0x39ce,
                0x5294,
                0x0421,
                0x6739,
                0x0ce7,
                0x1fbd,
                0x02d6,
                0x0e52,
                0x0dac,
                0x0e69,
                0x0d85,
                0x0d24,
                0x08a2,
                0x0ce0,
                0x0000,
        },
        {
                0x7fff,
                0x00f2,
                0x10eb,
                0x019b,
                0x2e15,
                0x25d3,
                0x3678,
                0x25d2,
                0x2e36,
                0x1d90,
                0x1db2,
                0x112d,
                0x08a7,
                0x0000,
                0x0000,
                0x0000,
        },
        {
                0x4500,
                0x2108,
                0x318c,
                0x4e73,
                0x739c,
                0x263d,
                0x0d98,
                0x019b,
                0x04ca,
                0x473f,
                0x010d,
                0x5962,
                0x2ca0,
                0x2418,
                0x49bc,
                0x0000,
        },
    };
    u8 icons[7][256] = {
        {
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0x6c,
                0x65,
                0x69,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0x5c,
                0x57,
                0x59,
                0xc9,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0x95,
                0x96,
                0x66,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xc7,
                0x6a,
                0x9a,
                0xc9,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0x56,
                0xc6,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0x9a,
                0x99,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0x56,
                0x65,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xac,
                0x99,
                0xa9,
                0xc9,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0x56,
                0x55,
                0x65,
                0x98,
                0xcc,
                0xcc,
                0xcc,
                0xac,
                0xaa,
                0x9a,
                0x56,
                0x59,
                0xc9,
                0xcc,
                0xcc,
                0x56,
                0x55,
                0x55,
                0x59,
                0x59,
                0x69,
                0xcc,
                0xac,
                0x39,
                0x33,
                0x33,
                0x59,
                0x69,
                0x59,
                0xc9,
                0x56,
                0x55,
                0x55,
                0x65,
                0x6a,
                0xca,
                0x6a,
                0xca,
                0x89,
                0xcc,
                0xcc,
                0x89,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0x56,
                0x96,
                0xc6,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0x7c,
                0x95,
                0x95,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0x56,
                0x69,
                0x59,
                0xc6,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0x7c,
                0xac,
                0x56,
                0xc6,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0x9a,
                0xc9,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0x56,
                0xc6,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0x9a,
                0xc9,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0x56,
                0xc6,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xac,
                0x99,
                0xa9,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0x56,
                0x55,
                0x65,
                0x98,
                0xcc,
                0xcc,
                0xcc,
                0xac,
                0x44,
                0x94,
                0x56,
                0x59,
                0xc9,
                0xcc,
                0xcc,
                0x46,
                0x2a,
                0x42,
                0x59,
                0x59,
                0x69,
                0xcc,
                0xac,
                0x39,
                0x1b,
                0x31,
                0x59,
                0x69,
                0x59,
                0xc9,
                0x56,
                0x55,
                0x55,
                0x65,
                0x6a,
                0xca,
                0x6a,
                0xca,
                0x89,
                0xcc,
                0xcc,
                0x89,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
                0xcc,
        },
        {
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xbe,
                0xee,
                0xed,
                0xed,
                0xbe,
                0xee,
                0xee,
                0xee,
                0xee,
                0xdc,
                0x14,
                0xd4,
                0xec,
                0xeb,
                0xee,
                0xee,
                0xee,
                0x5b,
                0x11,
                0x51,
                0xeb,
                0xec,
                0xee,
                0xee,
                0xee,
                0x4e,
                0x11,
                0x41,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0x14,
                0xc0,
                0x10,
                0xe4,
                0xee,
                0xee,
                0xee,
                0xee,
                0x14,
                0x11,
                0x11,
                0xe4,
                0xee,
                0xee,
                0xee,
                0xee,
                0x45,
                0x44,
                0x44,
                0xe5,
                0xee,
                0xee,
                0xee,
                0xae,
                0x99,
                0x99,
                0x99,
                0xa9,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0x68,
                0xe8,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0x8e,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0x9e,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xef,
                0xef,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xf3,
                0xe3,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xce,
                0x37,
                0xc7,
                0xee,
                0xee,
                0xee,
                0xee,
                0xce,
                0xbe,
                0xbe,
                0xbe,
                0xce,
                0xee,
                0xee,
                0xee,
                0xeb,
                0xcd,
                0xbd,
                0xcd,
                0xed,
                0xeb,
                0xee,
                0xee,
                0xee,
                0xde,
                0x14,
                0xd4,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0x5e,
                0x11,
                0x51,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0x4e,
                0x02,
                0x42,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0x24,
                0xc0,
                0x20,
                0xe4,
                0xee,
                0xee,
                0xee,
                0xee,
                0x14,
                0x02,
                0x12,
                0xe4,
                0xee,
                0xee,
                0xee,
                0xee,
                0x45,
                0x44,
                0x44,
                0xe5,
                0xee,
                0xee,
                0xee,
                0xae,
                0x99,
                0x99,
                0x99,
                0xa9,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0x68,
                0xe8,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0x8e,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0x9e,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
                0xee,
        },
        {
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xd7,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xfe,
                0x67,
                0x6d,
                0x7d,
                0xdf,
                0xdd,
                0xdd,
                0x5d,
                0x76,
                0x56,
                0xd6,
                0x67,
                0xfe,
                0xdd,
                0xdd,
                0x80,
                0x5b,
                0x65,
                0x75,
                0x56,
                0x6d,
                0xdd,
                0xdd,
                0x98,
                0xea,
                0xf7,
                0xe6,
                0xd5,
                0x5d,
                0xdd,
                0xdd,
                0xab,
                0x62,
                0x7f,
                0x5e,
                0xdd,
                0x6d,
                0xdd,
                0xdd,
                0x65,
                0xe5,
                0xe6,
                0xe5,
                0xdd,
                0xe5,
                0xdd,
                0xdd,
                0x7d,
                0x56,
                0x55,
                0xd6,
                0xdd,
                0xd6,
                0xdd,
                0xdd,
                0xdd,
                0x7f,
                0xe6,
                0xdd,
                0x5d,
                0xd7,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0x5d,
                0x6e,
                0x64,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0x11,
                0x11,
                0xdd,
                0x6d,
                0xdd,
                0xdd,
                0xdd,
                0x0d,
                0xb8,
                0x00,
                0xd2,
                0x4d,
                0xd7,
                0xdd,
                0xdd,
                0x80,
                0xa9,
                0xc0,
                0xc0,
                0x4d,
                0xdf,
                0xdd,
                0xdd,
                0xb0,
                0x2a,
                0x00,
                0x1c,
                0x3d,
                0xd6,
                0xdd,
                0xdd,
                0x00,
                0x00,
                0x20,
                0x20,
                0x6d,
                0xd5,
                0xdd,
                0xdd,
                0x01,
                0xc0,
                0x00,
                0x2c,
                0x56,
                0xdd,
                0xdd,
                0xdd,
                0x1d,
                0x2c,
                0x1c,
                0x52,
                0xdd,
                0x76,
                0xdd,
                0xdd,
                0xdd,
                0x11,
                0xc2,
                0xe5,
                0x56,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0x76,
                0xdf,
                0xdd,
                0xdd,
                0xdd,
                0x6d,
                0x44,
                0x53,
                0x5d,
                0x76,
                0xd6,
                0xdd,
                0xdd,
                0xdd,
                0x6f,
                0xd5,
                0xdd,
                0x65,
                0x6f,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0x57,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xd6,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0x5d,
                0xde,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0x5d,
                0x6e,
                0x54,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
        },
        {
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0x5b,
                0x76,
                0xb0,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xb5,
                0xbb,
                0x0b,
                0xbb,
                0xbb,
                0xb7,
                0xbb,
                0x5b,
                0xb7,
                0xbb,
                0xbb,
                0xb0,
                0x6b,
                0xb0,
                0xbb,
                0x3b,
                0x60,
                0x0b,
                0xbb,
                0xb7,
                0x7b,
                0x60,
                0x77,
                0x67,
                0x70,
                0xbb,
                0xb7,
                0xb7,
                0x05,
                0x00,
                0x00,
                0x00,
                0x00,
                0xb5,
                0xb6,
                0xb6,
                0xc6,
                0x00,
                0x03,
                0x00,
                0x0c,
                0x36,
                0xbb,
                0xb6,
                0x01,
                0x50,
                0x37,
                0x00,
                0x00,
                0xb1,
                0xbb,
                0xb5,
                0x05,
                0x00,
                0x00,
                0x00,
                0x00,
                0xb5,
                0x5b,
                0xbb,
                0x6b,
                0x00,
                0x00,
                0x00,
                0x70,
                0xbb,
                0x3b,
                0xbb,
                0xbb,
                0x76,
                0x77,
                0x77,
                0x67,
                0xb3,
                0xb3,
                0xbb,
                0xbb,
                0xbb,
                0x53,
                0x76,
                0x00,
                0x27,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0x64,
                0x07,
                0x70,
                0xb5,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0x5b,
                0x76,
                0x56,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0x5b,
                0x76,
                0xb0,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xb6,
                0xbb,
                0x0b,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0x6b,
                0xbb,
                0xbb,
                0xbb,
                0xb0,
                0xbb,
                0xbb,
                0xbb,
                0x5b,
                0xbb,
                0x7b,
                0xbb,
                0xb7,
                0xbb,
                0xbb,
                0xbb,
                0x4b,
                0xb2,
                0xbb,
                0xb6,
                0xb7,
                0x67,
                0xb0,
                0xbb,
                0xbb,
                0x60,
                0xb7,
                0xb5,
                0xb6,
                0x7b,
                0x60,
                0x77,
                0x67,
                0x70,
                0x42,
                0xbb,
                0xb6,
                0x05,
                0x00,
                0x00,
                0x00,
                0x00,
                0xbb,
                0xbb,
                0xb5,
                0xc6,
                0x0c,
                0x03,
                0xc0,
                0x0c,
                0xb6,
                0x4b,
                0xbb,
                0x01,
                0x50,
                0x37,
                0x00,
                0x00,
                0xb1,
                0x3b,
                0xbb,
                0x05,
                0x00,
                0x90,
                0x00,
                0x00,
                0xb5,
                0xb2,
                0xbb,
                0x6b,
                0x00,
                0x80,
                0x00,
                0x70,
                0x26,
                0xbb,
                0xbb,
                0xbb,
                0x76,
                0xa7,
                0x77,
                0x67,
                0xb5,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0x4b,
                0x65,
                0x56,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
                0xbb,
        },
        {
                0xff,
                0xff,
                0xdf,
                0xab,
                0xdb,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xbd,
                0xaa,
                0xba,
                0xfd,
                0xff,
                0xff,
                0x20,
                0xff,
                0xac,
                0xac,
                0xac,
                0xfc,
                0x2f,
                0xf0,
                0x02,
                0xd4,
                0x3c,
                0xb3,
                0x3c,
                0xdc,
                0x04,
                0xf2,
                0x1f,
                0xcf,
                0x63,
                0x87,
                0x9d,
                0xc7,
                0x1f,
                0xff,
                0xff,
                0xbf,
                0x33,
                0x33,
                0x73,
                0xb5,
                0xff,
                0xff,
                0xff,
                0xbf,
                0x33,
                0x33,
                0x33,
                0xb3,
                0xff,
                0xff,
                0xff,
                0xcf,
                0x79,
                0x33,
                0x67,
                0xb5,
                0xff,
                0xff,
                0xff,
                0xcf,
                0x57,
                0x3c,
                0xe8,
                0xc8,
                0xff,
                0xff,
                0xff,
                0xcf,
                0xc3,
                0xcc,
                0x33,
                0xcc,
                0xff,
                0xff,
                0xff,
                0xdf,
                0xac,
                0xab,
                0xaa,
                0xdc,
                0xff,
                0xff,
                0xff,
                0xff,
                0xbc,
                0xaa,
                0xba,
                0xfc,
                0xff,
                0xff,
                0xff,
                0xff,
                0xdf,
                0xcc,
                0xdc,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xdf,
                0xab,
                0xdb,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xcd,
                0xaa,
                0xba,
                0xfd,
                0xff,
                0xff,
                0xff,
                0xff,
                0xac,
                0xab,
                0xac,
                0xfc,
                0xff,
                0xff,
                0x1f,
                0xd4,
                0x3c,
                0xc3,
                0x3c,
                0xdb,
                0x14,
                0xff,
                0x04,
                0xcf,
                0x63,
                0x7e,
                0x9d,
                0xc7,
                0x0f,
                0xf4,
                0x10,
                0xbf,
                0x93,
                0x97,
                0x73,
                0xc5,
                0x1f,
                0xf0,
                0xff,
                0xbf,
                0x33,
                0x33,
                0x33,
                0xb3,
                0xff,
                0xff,
                0xff,
                0xbf,
                0x79,
                0x33,
                0x33,
                0xb3,
                0xff,
                0xff,
                0xff,
                0xcf,
                0x57,
                0x3c,
                0x78,
                0xc8,
                0xff,
                0xff,
                0xff,
                0xcf,
                0xc3,
                0xcb,
                0x33,
                0xcc,
                0xff,
                0xff,
                0xff,
                0xdf,
                0xab,
                0xac,
                0xaa,
                0xdb,
                0xff,
                0xff,
                0xff,
                0xff,
                0xbc,
                0xaa,
                0xca,
                0xfc,
                0xff,
                0xff,
                0xff,
                0xff,
                0xdf,
                0xcc,
                0xdc,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
        },
        {
                0xdd,
                0xdd,
                0x2b,
                0x2d,
                0xdb,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0x5b,
                0x6c,
                0xb5,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xc2,
                0x68,
                0xb6,
                0xdc,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0x87,
                0x66,
                0x86,
                0xb5,
                0xdd,
                0xdd,
                0xdd,
                0xbd,
                0x68,
                0x6c,
                0x66,
                0x58,
                0xdc,
                0xdd,
                0xdd,
                0x82,
                0x66,
                0x66,
                0x66,
                0x86,
                0xdb,
                0xdd,
                0xdd,
                0x7c,
                0x66,
                0x66,
                0x67,
                0x66,
                0xc5,
                0xdd,
                0xdd,
                0x2d,
                0x9b,
                0x77,
                0x66,
                0x66,
                0x28,
                0xdd,
                0xdd,
                0xdd,
                0x5c,
                0x68,
                0x66,
                0x66,
                0x28,
                0xdd,
                0xdd,
                0xdd,
                0x82,
                0xb6,
                0x66,
                0x66,
                0xb8,
                0xdd,
                0xd0,
                0xd0,
                0x82,
                0x6c,
                0x66,
                0x66,
                0xb8,
                0xdd,
                0xd0,
                0xd0,
                0x8b,
                0x66,
                0x66,
                0x66,
                0x58,
                0xdb,
                0xdd,
                0xdd,
                0x52,
                0x85,
                0x88,
                0x58,
                0xb5,
                0xdd,
                0xdd,
                0xdd,
                0xcd,
                0x2c,
                0x22,
                0xc2,
                0xdc,
                0xdd,
                0x1d,
                0xd3,
                0x2c,
                0xcd,
                0xcd,
                0xcd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xcd,
                0xb2,
                0x2b,
                0xdc,
                0xdd,
                0xdd,
                0xdd,
                0x22,
                0x4c,
                0x44,
                0x24,
                0xcb,
                0xdc,
                0xdd,
                0xbd,
                0xc8,
                0x22,
                0x22,
                0x42,
                0x42,
                0xc5,
                0xdd,
                0xad,
                0x66,
                0x48,
                0x44,
                0x68,
                0x66,
                0x24,
                0xdd,
                0xdd,
                0x6a,
                0x66,
                0x66,
                0x66,
                0x66,
                0x24,
                0xdd,
                0xdd,
                0xca,
                0x6c,
                0xc6,
                0x6c,
                0x66,
                0xb4,
                0xdd,
                0xdd,
                0x6a,
                0x66,
                0x66,
                0x66,
                0x68,
                0xb8,
                0xdd,
                0xdd,
                0xad,
                0x66,
                0x66,
                0x86,
                0x65,
                0xb8,
                0xdd,
                0xdd,
                0x8a,
                0xb7,
                0x9b,
                0x57,
                0x66,
                0x28,
                0xdd,
                0xdd,
                0x6b,
                0x28,
                0xa2,
                0x68,
                0x66,
                0xc4,
                0xdd,
                0xdd,
                0x5a,
                0x6b,
                0xb6,
                0xa5,
                0x66,
                0x54,
                0xdb,
                0xdd,
                0x7b,
                0x84,
                0x48,
                0x48,
                0x48,
                0xb7,
                0xdd,
                0xdd,
                0xcd,
                0x22,
                0xbb,
                0xbb,
                0x22,
                0xdc,
                0xdd,
                0xdd,
                0xdc,
                0xdc,
                0xdc,
                0xcd,
                0xcd,
                0xcd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
                0xdd,
        },
        {
                0xff,
                0xff,
                0x9f,
                0xff,
                0xff,
                0xf9,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0x85,
                0x51,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0x9f,
                0xf5,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0x61,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xb2,
                0x95,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0x1f,
                0x0b,
                0xc6,
                0xf0,
                0xff,
                0xff,
                0xff,
                0xff,
                0x2f,
                0xcf,
                0xf0,
                0xfb,
                0xff,
                0xff,
                0xff,
                0xff,
                0x1f,
                0x8c,
                0x0c,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0x7f,
                0x7f,
                0x75,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xf1,
                0xf5,
                0xf9,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xf3,
                0xf0,
                0xf0,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xf2,
                0x0c,
                0xfb,
                0xff,
                0xff,
                0xff,
                0xff,
                0x3f,
                0xf1,
                0xcf,
                0xfb,
                0xff,
                0xff,
                0xff,
                0xff,
                0x1f,
                0x42,
                0xff,
                0xfb,
                0x43,
                0xff,
                0xff,
                0xff,
                0xf4,
                0x31,
                0xc4,
                0x40,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0x9f,
                0xff,
                0xff,
                0xf9,
                0xef,
                0xff,
                0xff,
                0xff,
                0xff,
                0x85,
                0x51,
                0xff,
                0xef,
                0xfd,
                0xff,
                0xff,
                0xff,
                0x9f,
                0xf5,
                0xef,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0x6f,
                0xff,
                0xf7,
                0x3f,
                0xf4,
                0xff,
                0xff,
                0x71,
                0xb3,
                0x15,
                0x2b,
                0x11,
                0xf2,
                0xff,
                0x21,
                0xcf,
                0x0b,
                0x06,
                0xfc,
                0x2f,
                0xf1,
                0x1f,
                0xff,
                0xff,
                0xcc,
                0xc0,
                0xff,
                0x3f,
                0xf1,
                0xff,
                0xff,
                0xff,
                0x8f,
                0xfc,
                0xff,
                0x3f,
                0xf1,
                0xff,
                0xff,
                0xff,
                0x7f,
                0xf5,
                0xff,
                0x4f,
                0xff,
                0xff,
                0xff,
                0xff,
                0xf5,
                0xf9,
                0xff,
                0x4f,
                0xff,
                0xff,
                0xff,
                0xff,
                0xf0,
                0xf0,
                0xff,
                0x42,
                0xff,
                0xff,
                0xff,
                0xff,
                0x0c,
                0xfb,
                0xff,
                0xf3,
                0xff,
                0xff,
                0xff,
                0xff,
                0xcf,
                0xfb,
                0xff,
                0xf4,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xfb,
                0x4f,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xcf,
                0xf0,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
                0xff,
        },
    };
#ifndef __cplusplus
    char title[64] =
            "\x82\x72\x82\x73\x81\x40\x82\x4f\x82\x4f\x81\x40\x81\x40\x81\x40\x81\x40\x81\x40\x81\x40\x81\x40\x81\x40\x81\x40\x81\x40\x81\x40\x81\x40\x81\x40\x81\x40\x81\x40\x81\x40\x82\x72\x82\x6f\x81\x40\x81\x40\x81\x40\x82\x4f\0\0\0\0\0\0\0\0\0\0";
#else
    /* C++ rejects a string that fills its array without the terminator. */
    char title[64] = {
        '\x82',
        '\x72',
        '\x82',
        '\x73',
        '\x81',
        '\x40',
        '\x82',
        '\x4f',
        '\x82',
        '\x4f',
        '\x81',
        '\x40',
        '\x81',
        '\x40',
        '\x81',
        '\x40',
        '\x81',
        '\x40',
        '\x81',
        '\x40',
        '\x81',
        '\x40',
        '\x81',
        '\x40',
        '\x81',
        '\x40',
        '\x81',
        '\x40',
        '\x81',
        '\x40',
        '\x81',
        '\x40',
        '\x81',
        '\x40',
        '\x81',
        '\x40',
        '\x81',
        '\x40',
        '\x81',
        '\x40',
        '\x81',
        '\x40',
        '\x82',
        '\x72',
        '\x82',
        '\x6f',
        '\x81',
        '\x40',
        '\x81',
        '\x40',
        '\x81',
        '\x40',
        '\x82',
        '\x4f',
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
    };
#endif
#ifndef __cplusplus
    char zero[2] = "\x82\x4f";
#else
    /* C++ rejects a string that fills its array without the terminator. */
    char zero[2] = { '\x82', '\x4f' };
#endif
    u16 areas[42][14] = {
        {
                0x7282,
                0x6782,
                0x6082,
                0x6382,
                0x6e82,
                0x7682,
                0x4081,
                0x7382,
                0x6e82,
                0x7682,
                0x6482,
                0x7182,
                0x4081,
                0x4081,
        },
        {
                0x6782,
                0x7482,
                0x6c82,
                0x6082,
                0x6d82,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x6c82,
                0x6e82,
                0x6d82,
                0x7282,
                0x7382,
                0x6482,
                0x7182,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
        },
        {
                0x6582,
                0x6882,
                0x7182,
                0x6482,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x6782,
                0x7482,
                0x6c82,
                0x6082,
                0x6d82,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x6782,
                0x7482,
                0x6c82,
                0x6082,
                0x6d82,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x6782,
                0x7482,
                0x6c82,
                0x6082,
                0x6d82,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x6882,
                0x6b82,
                0x6b82,
                0x7482,
                0x7282,
                0x6882,
                0x6e82,
                0x6d82,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
        },
        {
                0x6882,
                0x6b82,
                0x6b82,
                0x7482,
                0x7282,
                0x6882,
                0x6e82,
                0x6d82,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
        },
        {
                0x7682,
                0x6082,
                0x7382,
                0x6482,
                0x7182,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x6482,
                0x6082,
                0x7182,
                0x7382,
                0x6782,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x6482,
                0x6082,
                0x7182,
                0x7382,
                0x6782,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x6882,
                0x6b82,
                0x6b82,
                0x7482,
                0x7282,
                0x6882,
                0x6e82,
                0x6d82,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
        },
        {
                0x6382,
                0x6482,
                0x6082,
                0x7382,
                0x6782,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x6482,
                0x6082,
                0x7182,
                0x7382,
                0x6782,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x6c82,
                0x6e82,
                0x6d82,
                0x7282,
                0x7382,
                0x6482,
                0x7182,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
        },
        {
                0x6582,
                0x6882,
                0x7182,
                0x6482,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x6582,
                0x6882,
                0x7182,
                0x6482,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x7682,
                0x6082,
                0x7382,
                0x6482,
                0x7182,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x6382,
                0x6482,
                0x6082,
                0x7382,
                0x6782,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x6582,
                0x6882,
                0x7182,
                0x6482,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x6382,
                0x6482,
                0x6082,
                0x7382,
                0x6782,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x6382,
                0x6482,
                0x6082,
                0x7382,
                0x6782,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x6482,
                0x6082,
                0x7182,
                0x7382,
                0x6782,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x6482,
                0x6082,
                0x7182,
                0x7382,
                0x6782,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x7582,
                0x6e82,
                0x6882,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x7682,
                0x6082,
                0x7382,
                0x6482,
                0x7182,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x6482,
                0x6082,
                0x7182,
                0x7382,
                0x6782,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x7682,
                0x6082,
                0x7382,
                0x6482,
                0x7182,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x6882,
                0x6b82,
                0x6b82,
                0x7482,
                0x7282,
                0x6882,
                0x6e82,
                0x6d82,
                0x4081,
                0x7682,
                0x6e82,
                0x7182,
                0x6b82,
                0x6382,
        },
        {
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
                0x4081,
        },
        {
                0x7282,
                0x6782,
                0x6082,
                0x6382,
                0x6e82,
                0x7682,
                0x4081,
                0x7382,
                0x6e82,
                0x7682,
                0x6482,
                0x7182,
                0x4081,
                0x4081,
        },
        {
                0x7282,
                0x6782,
                0x6082,
                0x6382,
                0x6e82,
                0x7682,
                0x4081,
                0x7382,
                0x6e82,
                0x7682,
                0x6482,
                0x7182,
                0x4081,
                0x4081,
        },
    };
    int new_file, n, fd, sum;

    new_file = sp->file_row == sp->card->count;
    strcpy(header.magic, "SC");
    header.icon = 0x12;
    header.blocks = blocks;
    memset(header.reserved, 0, sizeof(header.reserved));
    if (new_file) {
        n = sp->free_file_number;
    } else {
        n = sp->card->files[sp->file_row].number;
    }

    memcpy(header.clut, cluts[n % 7], sizeof(header.clut));
    memcpy(header.icons, icons[n % 7], sizeof(header.icons));
    title[6] = zero[0];
    title[7] = zero[1] + n / 10;
    title[8] = zero[0];
    title[9] = zero[1] + n % 10;
    copy_halfwords((u16 *)&title[12], areas[AREA_LISTED_AS(area_state.area)], 14);
    if (viewer.sp_total >= 1000) {
        title[46] = zero[0];
        title[47] = zero[1] + viewer.sp_total / 1000;
    }

    if (viewer.sp_total >= 100) {
        title[48] = zero[0];
        title[49] = zero[1] + viewer.sp_total / 100 % 10;
    }

    if (viewer.sp_total >= 10) {
        title[50] = zero[0];
        title[51] = zero[1] + viewer.sp_total / 10 % 10;
    }

    title[52] = zero[0];
    title[53] = zero[1] + viewer.sp_total % 10;
    ((CardTitle *)title)->area = AREA_LISTED_AS(area_state.area);
    ((CardTitle *)title)->sp_total = viewer.sp_total;
    ((CardTitle *)title)->items_found = viewer.items_found;
    memcpy(&header.title, title, sizeof(title));
open:
    strcpy(path, "bu");
    strcat(path, itoa(sp->port));
    strcat(path, "0:");
    if (new_file) {
        strcat(path, "BASLUS-00863FS_ST");
        num[0] = sp->free_file_number / 10 + '0';
        num[1] = sp->free_file_number % 10 + '0';
        num[2] = '\0';
        strcat(path, num);
        fd = open(path, O_CREAT | (2 << 16));
        if (fd == -1) {
            if (retry == 0) {
                sp->state.half[0] = MSG_CARD_SAVE_FAILED;

                return 0;
            }

            retry--;
            goto open;
        }

        close(fd);
    } else {
        strcat(path, sp->card->files[sp->file_row].name);
    }

    fd = open(path, O_RDWR);
    if (fd == -1) {
        if (retry == 0) {
            sp->state.half[0] = MSG_CARD_SAVE_FAILED;

            return 0;
        }

        retry--;
        goto open;
    }

write:
    lseek(fd, 0, SEEK_SET);
    if (write(fd, &header, sizeof(header)) == -1) {
        if (retry == 0) {
            sp->state.half[0] = MSG_CARD_SAVE_FAILED;
            close(fd);

            return 0;
        }

        retry--;
        lseek(fd, 0, SEEK_SET);
        goto write;
    }

    sum = card_write_blocks(fd, sizeof(header), data, 7560);
    if (sum == -1) {
        if (retry == 0) {
            pad_clear_input();
            close(fd);

            return 0;
        }

        retry--;
        lseek(fd, 0, SEEK_SET);
        goto write;
    }

    header.title.data_sum = sum;
    lseek(fd, 0, SEEK_SET);
    if (write(fd, &header, sizeof(header)) == -1) {
        if (retry == 0) {
            sp->state.half[0] = MSG_CARD_SAVE_FAILED;
            close(fd);

            return 0;
        }

        retry--;
        lseek(fd, 0, SEEK_SET);
        goto write;
    }

    viewer.save_point.area = area_state.loaded_area;
    viewer.save_point.x = viewer.position.vx >> 12;
    viewer.save_point.y = viewer.position.vy >> 12;
    viewer.save_point.z = viewer.position.vz >> 12;
    viewer.save_point.dx = viewer.position.vx - (viewer.save_point.x << 12);
    viewer.save_point.dy = viewer.position.vy - (viewer.save_point.y << 12);
    viewer.save_point.dz = viewer.position.vz - (viewer.save_point.z << 12);
    viewer.save_point.yaw = viewer.view_rot.vy + 2048;
    close(fd);
    pad_clear_input();

    return 1;
}

/* Formats the memory card in port. */
ADDRESS(0x80062bc0, 0x68)
long card_format(int port) {
    char path[32];

    strcpy(path, "bu");
    strcat(path, itoa(port));
    strcat(path, "0:");

    return format(path);
}
