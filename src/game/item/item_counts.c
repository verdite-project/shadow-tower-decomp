/*
 * ST.EXE: clears the item counts (WIP module, 0x80055990..0x800559bc; split
 * from src/game/save/save.c because this function is not exact and 4 bytes short).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <game/core/data.h>
#include <game/item/item.h>
#include <game/item/item_ids.h>

/* Clears the counts: each byte (count and flag) whole, which lets the
 * compiler reverse the loop (one store, no reads). */
ADDRESS(0x80055990, 0x2c)
void item_counts_clear(void) {
    int i;

    for (i = 0; i < ITEM_LIMIT; i++) {
        *(u8 *)&inventory.counts[i] = 0;
    }

    viewer.cunes_found = 0;
}
