/*
 * ST.EXE: a data-only module (WIP) defining game .bss: the GPU packet
 * buffers. PSYLINK allocates each object's tentative definitions (COMMON)
 * after the previous object's, starting eight-aligned, in symbol-hash
 * bucket order (docs/executable-linking.md), and every user declares it
 * extern.
 */
#include <kf/lib/address.h>
#include <sys/types.h>
#include <game/gfx/gfx.h>

DATA(0x8011c488, 0x40000, ".bss")
u_long packet_buffers[2 * PACKET_WORDS];
