/*
 * VS.EXE's large buffer at 0x800633b0 (bss, the first .bss object): two
 * 319720-byte sound bank body buffers, also used as the card read buffer
 * of a save record, and the two fighters (VsFighter, versus/core/data.h: each
 * 0x4e0e8-byte half holds a fighter's model file and state). It ends where
 * the menu sound bank's body begins.
 */
#ifndef VS_BUFFER_H
#define VS_BUFFER_H

#include <kf/lib/types.h>
#include <versus/save/card.h>
#include <versus/core/data.h>

/* A bank's body is loaded over its fighter (fighters_load_round reads it to the
 * VsFighter's start, sound_bank_open sends it from there), so the two halves
 * are the fighters': 0x4e0e8 bytes on the PS1 (VsFighterSize), more where a
 * port's pointers are wider. */
#define VS_BANK_BODY_SIZE sizeof(VsFighter)

typedef union {
    StSaveData save; /* card_load_game's card read */
    u8 bank[2][VS_BANK_BODY_SIZE]; /* sound_bank_open's VAB bodies */
    VsFighter fighter[2]; /* the two fighters (src/versus/fighter/) */
} VsBuffer;

extern VsBuffer shared_buffer;
#endif
