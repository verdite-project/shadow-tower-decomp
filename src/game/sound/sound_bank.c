/*
 * ST.EXE: sound key-off and the VAB bank loads that run through the CD
 * request ring (WIP module, 0x8005850c..0x80058c04). It continues
 * src/game/sound/sound.c, which ends at the non-exact sound_key_on so that these
 * functions keep their retail offsets in their own unit.
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBCD.H>
#include <LIBSND.H>
#include <game/cd/cd.h>
#include <game/core/data.h>
#include <game/sound/sound.h>

RODATA(0x80012870, 0x60)

ADDRESS(0x8005850c, 0x28)
void sound_stop(s16 voice, int sound) {
    sound_key_off(voice, sound, 0);
}

/* Keys sound `id` off on `voice`. */
ADDRESS(0x80058534, 0xec)
void sound_key_off(short voice, int id, int note) {
    StSound *snd;
    StVabSlot *slot;

    if (id == 255) {
        return;
    }

    if (game_settings.sfx_volume == 0) {
        return;
    }

    snd = &sound_state.sounds[id & 0x7ff];
    if (snd->slot == -1) {
        return;
    }

    slot = &sound_state.slots[snd->slot];
    if (slot->vab == -1) {
        return;
    }

    if (slot->vab == 254) {
        return;
    }

    note += snd->note;
    if (note < 0) {
        note = 0;
    } else if (note >= 128) {
        note = 127;
    }

    SsUtKeyOff(voice, slot->vab, snd->prog, snd->tone, note);
    sound_state.voices[voice] = -1;
}

/*
 * Transfers the body of the bank the current CD request (kind 4) reads: a
 * failed transfer reloads the bank, a partial one seeks on, the last one
 * marks the bank's buffer loaded.
 */
ADDRESS(0x80058620, 0x150)
void sound_bank_transfer_body(void) {
    StCdRequest *request = cd_state.current;
    StVabSlot *slot;
    int r;

    if (request->kind != CD_REQUEST_READ_UNCHECKED) {
        return;
    }

    if (request->bank_step != 2) {
        return;
    }

    slot = &sound_state.slots[request->payload.bank.slot];
    for (;;) {
        r = SsVabTransBodyPartly(request->dest, 0xa000, slot->vab);
        if (r == -1) {
            SsVabClose(slot->vab);
            slot->vab = r;
            cd_request_retire(request);
            /* A bank request keeps its archive number in the byte the read
             * requests use for the callbacks' state; retail reads it as a
             * plain byte (one combined load, first of the three). */
            sound_bank_load(*(u8 *)&request->status, request->payload.bank.member,
                    request->payload.bank.slot);
        } else if (r == -2) {
            request->step = CD_STEP_SEEK;
            request->bank_step = 1;
            cd_loc_add_sectors(&request->loc, request->sectors, &request->loc);
            SsVabTransCompleted(1);
            while (CdControl(CdlSeekL, (u_char *)&request->loc, NULL) == 0)
                ;

            return;
        } else {
            if (r == slot->vab) {
                SsVabTransCompleted(1);
                cd_request_retire(request);
                /* The bank payload holds its typed buffer pointer at +8. */
                request->payload.bank.buffer->state = 1;
                request->sectors_left = 0;
            }

            return;
        }
    }
}

/*
 * Finds a free buffer among `bufs` from `buf`, else frees a loaded one
 * (closing the bank of the `count` slots from `first` that uses it); stores
 * its index and returns it, or NULL.
 */
ADDRESS(0x80058770, 0x144)
StSoundBuf *sound_bank_find_buffer(int first, int count, int buf, int bufs, int *index) {
    StSoundBuf *b;
    StVabSlot *slot;
    int i;
    int n;

    i = 0;
    b = &sound_state.bufs[buf];
    n = bufs;
    while (n--) {
        if (b->state == 0) {
            *index = i;

            return b;
        }

        i++;
        b++;
    }

    i = 0;
    b = &sound_state.bufs[buf];
    n = bufs;
    while (n--) {
        if (b->state == 2) {
            slot = &sound_state.slots[first];
            while (count--) {
                if (slot->vab != -1 && slot->buf == b) {
                    SsVabClose(slot->vab);
                    slot->vab = -1;
                    slot->buf = NULL;
                    break;
                }

                slot++;
            }

            b->state = 0;
            *index = i;

            return b;
        }

        i++;
        b++;
    }

    return NULL;
}

/*
 * CD completion callback of a bank request: opens the bank's header once
 * read, then seeks on for its body (sound_bank_transfer_body transfers it).
 */
ADDRESS(0x800588b4, 0x158)
void sound_bank_read_done(StCdRequest *request) {
    StVabSlot *slot;

    switch (request->bank_step) {
    case 0:
        slot = &sound_state.slots[request->payload.bank.slot];
        if (cd_checksum_mismatch(request->payload.bank.buffer->data, request->sectors)) {
            request->step = CD_STEP_SEEK;
            while (CdControl(CdlSeekL, (u_char *)&request->loc, NULL) == 0)
                ;

            return;
        }

        if (slot->vab != -1 && slot->vab != 254) {
            SsVabClose(slot->vab);
            slot->vab = -1;
        }

        if ((slot->vab = SsVabOpenHeadSticky(request->payload.bank.buffer->data, -1,
                     *(u32 *)&request->stream_sectors)) == -1) {
            cd_request_retire(request);

            return;
        }

        cd_loc_add_sectors(&request->loc, request->sectors, &request->loc);
        request->bank_step = 1;
        request->dest = (u8 *)cd_file_buffer;
        request->step = CD_STEP_SEEK;
        request->sectors = 20;
        while (CdControl(CdlSeekL, (u_char *)&request->loc, NULL) == 0)
            ;

        break;
    case 1:
        request->bank_step = 2;
        break;
    }
}

/*
 * Loads member `index` of `archive` as the VAB of bank slot `slot`: slots
 * 0..23 have fixed buffers and SPU addresses, slots 24..323 share four.
 */
ADDRESS(0x80058a0c, 0x1f8)
void sound_bank_load(int archive, int index, int slot) {
    StVabSlot *s = &sound_state.slots[slot];
    StSoundBuf *buf;
    u32 spu;
    StCdRequest *request;
    int n;

    switch (CREATURE_BANK_LIKE(slot)) {
    case 2:
    case 3:
    case 4:
    case 5:
        buf = &sound_state.bufs[slot + 8];
        spu = (slot - 2) * 0x3000 + 0x19800;
        break;
    case 1:
        buf = &sound_state.bufs[14];
        spu = 0x65400;
        break;
    case 0:
        buf = &sound_state.bufs[15];
        spu = 0x1000;
        break;
    case 6:
    case 7:
        buf = &sound_state.bufs[slot - 6];
        spu = (slot - 6) * 0x3000 + 0x25800;
        break;
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
        buf = &sound_state.bufs[(CREATURE_BANK_LIKE(slot) - 8) % 4 + 2];
        spu = (CREATURE_BANK_LIKE(slot) - 8) % 4 * 0x9c00 + 0x3e400;
        break;
    default:
        if (slot < 324) {
            buf = sound_bank_find_buffer(24, 300, 6, 4, &n);
            spu = n * 0x3c00 + 0x2b800;
        } else {
            buf = NULL;
            spu = 0;
        }

        if (buf == NULL) {
            return;
        }

        s->vab = 254;
        break;
    }

    s->buf = buf;
    buf->state = 3;
    request = cd_state.next_free;
    cd_request_wait_free(request);
    request->bank_step = 0;
    request->payload.bank.buffer = buf;
    request->payload.bank.slot = slot;
    *(u32 *)&request->stream_sectors = spu;
    request->status = archive;
    request->payload.bank.member = index;
    cd_queue_read_member_unchecked(archive, index, buf->data, (StCdDone)sound_bank_read_done);
}
