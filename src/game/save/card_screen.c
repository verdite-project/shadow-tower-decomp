/*
 * The memory card save/load screen, card_screen_run: port choice, probe,
 * format offer, directory, file choice and the transfer. Drawn by
 * card_screen_draw (st.render).
 * Part of ST.EXE object st.menu (config/units.toml lists its sources).
 */
#include <kf/lib/abi.h>
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <game/core/memory.h>
#include <game/core/data.h>
#include <game/menu/menu.h>
#include <game/sound/sound.h>
#include <game/save/card.h>
#include <game/input/pad.h>
#include <game/save/save.h>

/* The pressed-button word as the waits read it: one volatile halfword at
 * its own address (the counter interrupt updates it). */
#define PRESSED_NOW (*(volatile u16 *)&pad_state.pressed)

/*
 * The memory card save/load screen (unk2DC's high byte set: save). Steps
 * through port choice, probe, format offer, directory, file headers, file
 * choice and the transfer, shifting unk2DC's step bit as it goes; returns
 * 0 when the port choice is cancelled, else 1 after the result message.
 */
ADDRESS(0x80062c28, 0x450)
int card_screen_run(int arg) {
    MenuScratch *sp = MENU_SCRATCH;
    int result;
    u8 *buf;

    KF_PORT_TAKE_OVER(card_screen, arg);
    sp->state.half[0] = 0;
    sp->state.half[1] = 0;
    sp->show_backdrop = arg;
    pad_clear_input();
    card_screen_draw();
    card_screen_draw();
    sp->mode <<= 1;
select:
    if (card_choose_port() == 0) {
        return 0;
    }

    sp->mode <<= 1;
    card_screen_draw();
    card_screen_draw();
    card_probe(sp->port, 1);
    if ((sp->mode & 0xff00) && sp->card->status == 3) {
        sp->mode <<= 1;
        sp->state.half[1] = 0;
        result = card_ask_yes_no();
        if (result == 0) {
            sp->mode >>= 2;
            goto select;
        }

        if (result == -1) {
            sp->mode <<= 4;
            goto done;
        }

        sp->state.half[1] = 1;
        card_screen_draw();
        card_screen_draw();
        if (card_format(sp->port) == 0) {
            sp->state.half[0] = MSG_CARD_FORMAT_FAILED;
            sp->mode <<= 4;
            goto done;
        }

        sp->mode <<= 1;
    } else {
        if (sp->card->status == 2) {
            sp->state.half[0] = MSG_CARD_NOT_INSERTED;
            sp->mode <<= 5;
            goto done;
        }

        sp->mode <<= 2;
    }

    card_read_directory(sp->port);
    if (sp->card->status != 0) {
        if (sp->card->status == 4) {
            sp->state.half[0] = MSG_CARD_NO_DATA;
        } else if (sp->card->status == 5) {
            sp->state.half[0] = MSG_CARD_NO_ROOM;
        }

        sp->mode <<= 3;
        goto done;
    }

    result = card_read_file_headers();
    if (result == 0) {
        sp->state.half[0] = MSG_CARD_NO_DATA;
        sp->mode <<= 3;
        goto done;
    }

    if (result == -1) {
        sp->mode <<= 3;
        goto done;
    }

    result = card_choose_file();
    if (result == 0) {
        sp->mode >>= 3;
        goto select;
    }

    if (result == -1) {
        sp->mode <<= 3;
        goto done;
    }

    sp->state.half[0] = 0;
    sp->mode <<= 1;
    card_screen_draw();
    card_screen_draw();
    card_probe(sp->port, 0);
    if (sp->card->status == 1) {
        sp->state.half[0] = MSG_CARD_SWITCHED;
        sp->mode <<= 2;
        goto done;
    }

    if (sp->card->status == 2) {
        sp->state.half[0] = MSG_CARD_NOT_INSERTED;
        sp->mode <<= 2;
        goto done;
    }

    buf = (u8 *)mem_alloc(7686);
    if (buf == NULL) {
        sp->mode <<= 2;
        goto done;
    }

    if (sp->mode & 0xff00) {
        save_pack_data((StSaveData *)buf, sp->save_fresh);
        result = card_save_game(buf);
    } else {
        result = card_load_game(buf);
        if (result) {
            save_unpack_data((StSaveData *)buf);
        }
    }

    mem_free(buf);
    if (result == 0) {
        if (sp->state.half[0] == 0) {
            if (sp->mode & 0xff00) {
                sp->state.half[0] = MSG_CARD_SAVE_FAILED;
            } else {
                sp->state.half[0] = MSG_CARD_LOAD_FAILED;
            }
        }

        sp->mode <<= 2;
        goto done;
    }

    sp->mode <<= 1;
done:
    card_screen_draw();
    card_screen_draw();
    if (sp->mode & 0x80) {
        while (PRESSED_NOW == 0) {
            KF_BUSY_WAIT();
        }

        play_cancel_sound();
        pad_state.pressed = 0;
        sp->mode = 2;
        goto select;
    }

    if (sp->mode & 0x8000) {
        while (PRESSED_NOW == 0) {
            KF_BUSY_WAIT();
        }

        play_cancel_sound();
        pad_state.pressed = 0;
        sp->mode = 0x200;
        goto select;
    }

    if (sp->mode & 0xff00) {
        while (PRESSED_NOW == 0) {
            KF_BUSY_WAIT();
        }

        play_cancel_sound();
        pad_state.pressed = 0;
    }

    viewer.card_screen_done = 1;
    pad_clear_input();

    return 1;
}
