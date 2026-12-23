/*
 * ST.EXE: a data-only module (WIP) defining game .bss: the model heap arena
 * and the two area buffers. PSYLINK allocates each object's tentative
 * definitions (COMMON) after the previous object's, starting eight-aligned,
 * in symbol-hash bucket order (docs/executable-linking.md), so the
 * definitions here are listed in address order and their spellings ascend
 * in bucket; every user declares them extern. The spelling model_heap sorts
 * below common_anim_pack in that order (buckets 24 and 155), so it starts
 * an object of its own.
 */
#include <kf/lib/address.h>
#include <sys/types.h>
#include <game/core/data.h>
#include <game/area/area.h>
#include <game/core/memory.h>

DATA(0x8009c888, 0x56400, ".bss")
StBlock model_heap[MODEL_HEAP_BYTES / sizeof(StBlock)];
DATA(0x800f2c88, 0x9800, ".bss")
u_long area_collision_buffer[AREA_COLLISION_BYTES / 4];
DATA(0x800fc488, 0x20000, ".bss")
u_long area_world_buffer[AREA_WORLD_BYTES / 4];
