/*
 * Model slots of creatures, ground items and area objects: the slot numbers,
 * the load callbacks (texture offsets, heap block states), the archive
 * loaders (a creature's models with its sound bank), and the per-frame syncs
 * that load the models the world passes need and release the rest.
 * Part of ST.EXE object st.render (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <game/core/memory.h>
#include <game/cd/cd.h>
#include <game/core/scratch.h>
#include <game/anim/anim.h>
#include <game/world/vis.h>
#include <LIBSND.H>
#include <game/model/model_load.h>
#include <game/sound/sound.h>
#include <game/area/area_ids.h>

ADDRESS(0x80023208, 0x80)
u16 object_model_slot(u16 id) {
    if (id < 300) {
        return id + 256;
    }

    if (area_state.loading == 1 && area_state.tables_loaded == 1 &&
            area_state.request_area != AREA_KEEP) {
        return area_state.request_area * 32 + 256 + id;
    }

    return area_state.loaded_area * 32 + 256 + id;
}

ADDRESS(0x80023288, 0x100)
void creature_model_loaded(StAnimFile *file) {
    DVECTOR a[4] = { { 0, 0 }, { 64, 0 }, { 128, 0 }, { 192, 0 } };
    DVECTOR b[4] = { { 0, 0 }, { 0, 3 }, { 0, 6 }, { 0, 9 } };
    u8 n = heap_get_tag(file);

    model_offset_textures((Model *)((u8 *)file + file->model), &a[n], &b[n], 0);
    heap_set_state(file, ST_BLOCK_USED);
}

ADDRESS(0x80023388, 0xe8)
void creature_tim_loaded(u_long *tim) {
    DVECTOR a[4] = { { 0, 0 }, { 64, 0 }, { 128, 0 }, { 192, 0 } };
    DVECTOR b[4] = { { 0, 0 }, { 0, 3 }, { 0, 6 }, { 0, 9 } };
    u8 n = heap_get_tag(tim);

    tim_load_images_at(tim, &a[n], &b[n], 0);
}

ADDRESS(0x80023470, 0x194)
void item_model_loaded(StAnimFile *file) {
    DVECTOR a[16] = {
        { 0, 0 },
        { 0, 32 },
        { 0, 64 },
        { 0, 96 },
        { 0, 128 },
        { 0, 160 },
        { 0, 192 },
        { 0, 224 },
        { 64, 0 },
        { 64, 32 },
        { 64, 64 },
        { 64, 96 },
        { 64, 128 },
        { 64, 160 },
        { 64, 192 },
        { 64, 224 },
    };
    DVECTOR b[16] = {
        { 0, 0 },
        { 0, 1 },
        { 0, 2 },
        { 0, 3 },
        { 0, 4 },
        { 0, 5 },
        { 0, 6 },
        { 0, 7 },
        { 0, 8 },
        { 0, 9 },
        { 0, 10 },
        { 0, 11 },
        { 0, 12 },
        { 0, 13 },
        { 0, 14 },
        { 0, 15 },
    };
    u8 n = heap_get_tag(file);

    model_offset_textures((Model *)((u8 *)file + file->model), &a[n], &b[n], 0);
    heap_set_state(file, ST_BLOCK_USED);
}

ADDRESS(0x80023604, 0x184)
void item_tim_loaded(u_long *tim) {
    DVECTOR a[16] = {
        { 0, 0 },
        { 0, 32 },
        { 0, 64 },
        { 0, 96 },
        { 0, 128 },
        { 0, 160 },
        { 0, 192 },
        { 0, 224 },
        { 64, 0 },
        { 64, 32 },
        { 64, 64 },
        { 64, 96 },
        { 64, 128 },
        { 64, 160 },
        { 64, 192 },
        { 64, 224 },
    };
    DVECTOR b[16] = {
        { 0, 0 },
        { 0, 1 },
        { 0, 2 },
        { 0, 3 },
        { 0, 4 },
        { 0, 5 },
        { 0, 6 },
        { 0, 7 },
        { 0, 8 },
        { 0, 9 },
        { 0, 10 },
        { 0, 11 },
        { 0, 12 },
        { 0, 13 },
        { 0, 14 },
        { 0, 15 },
    };
    u8 n = heap_get_tag(tim);

    tim_load_images_at(tim, &a[n], &b[n], 0);
}

ADDRESS(0x80023788, 0x20)
void object_model_loaded(StAnimFile *file) {
    heap_set_state(file, ST_BLOCK_USED);
}

/*
 * Loads members `index` and `index + 1` of `archive` into one heap block
 * (the larger size), then, when member `index + 2` exists, frees the other
 * slots of the bank's column and loads it as a sound bank.
 *
 * A skipped bank advances from self; visited slots advance from the cursor.
 * Keep these as distinct paths so no second VAB-field cursor spans the loop.
 */
ADDRESS(0x800237a8, 0x244)

#ifndef __cplusplus
void creature_model_load(archive, index, slot, tag) int archive;
int index;
u16 slot;
u8 tag;
#else
/* C++ has no old-style definitions: its view takes the promoted types
 * (C keeps the old-style form, which retail's register allocation needs). */
void creature_model_load(int archive, int index, int slot, int tag)
#endif

{
    StVabSlot *self;
    StVabSlot *p;
    u32 second;
    u32 size;
    u8 *data;
    int bank;
    int i;

    second = cd_archive_member_size(archive, index + 1);
    size = cd_archive_member_size(archive, index);
    if (size < second) {
        size = second;
    }

    data = (u8 *)heap_alloc(model_heap, size, &world_state.model_files[slot]);
    if (data == NULL) {
        return;
    }

    heap_set_state(data, ST_BLOCK_LOADING);
    heap_set_slot(data, slot);
    heap_set_tag(data, tag);
    if (second != 0) {
        cd_queue_read_member(archive, index + 1, data, (StCdDone)creature_tim_loaded);
    }

    cd_queue_read_member(archive, index, data, (StCdDone)creature_model_loaded);
    if (cd_archive_member_size(archive, index + 2) == 0) {
        return;
    }

    bank = index / 5;
    KF_PORT_HOOK(creature_bank_wanted, bank);
    self = &sound_state.slots[CREATURE_BANK(bank)];
    p = &sound_state.slots[8 + bank % 4];
    for (i = 4; i--;) {
        if (p == self) {
            p = self + 4;
            continue;
        }

        if (p->buf != NULL) {
            while (p->buf->state == ST_SOUND_BUF_LOADING) {
                cd_wait_frame();
            }

            SsVabClose(p->vab);
            p->vab = -1;
            p->buf = NULL;
        }

        p += 4;
    }

    if (self->buf == NULL) {
        sound_bank_load(archive, index + 2, CREATURE_BANK(bank));
    } else if (self->buf->state == ST_SOUND_BUF_USED) {
        self->buf->state = ST_SOUND_BUF_RELEASABLE;
    }
}

/*
 * Loads member `index + 4` of `archive` into a heap block owned by
 * world_state.model_files[slot - 16].
 */
ADDRESS(0x800239ec, 0xd0)

#ifndef __cplusplus
void creature_second_model_load(archive, index, slot, tag) int archive;
int index;
u16 slot;
u8 tag;
#else
/* C++ has no old-style definitions: its view takes the promoted types
 * (C keeps the old-style form, which retail's register allocation needs). */
void creature_second_model_load(int archive, int index, int slot, int tag)
#endif

{
    int member;
    u32 size;
    u8 *data;

    member = index + 4;
    size = cd_archive_member_size(archive, member);
    if (size == 0) {
        return;
    }

    data = (u8 *)heap_alloc(model_heap, size, &world_state.model_files[CREATURE_SECOND_SLOT(slot)]);
    if (data == NULL) {
        return;
    }

    heap_set_state(data, ST_BLOCK_LOADING);
    heap_set_slot(data, CREATURE_SECOND_SLOT(slot));
    heap_set_tag(data, tag);
    cd_queue_read_member(archive, member, data, (StCdDone)creature_model_loaded);
}

/* Loads members `index` and `index + 1` of `archive` into one heap block (the larger size). */
ADDRESS(0x80023abc, 0x108)

#ifndef __cplusplus
void item_model_load(archive, index, slot, tag) int archive;
int index;
u16 slot;
u8 tag;
#else
/* C++ has no old-style definitions: its view takes the promoted types
 * (C keeps the old-style form, which retail's register allocation needs). */
void item_model_load(int archive, int index, int slot, int tag)
#endif

{
    u32 second;
    u32 size;
    u8 *data;

    second = cd_archive_member_size(archive, index + 1);
    size = cd_archive_member_size(archive, index);
    if (size < second) {
        size = second;
    }

    data = (u8 *)heap_alloc(model_heap, size, &world_state.model_files[slot]);
    if (data == NULL) {
        return;
    }

    heap_set_state(data, ST_BLOCK_LOADING);
    heap_set_slot(data, slot);
    heap_set_tag(data, tag);
    cd_queue_read_member(archive, index + 1, data, (StCdDone)item_tim_loaded);
    cd_queue_read_member(archive, index, data, (StCdDone)item_model_loaded);
}

ADDRESS(0x80023bc4, 0xa8)
void object_model_load(int archive, int index, int slot) {
    u8 *data;

    data = (u8 *)heap_alloc(
            model_heap, cd_archive_member_size(archive, index), &world_state.model_files[slot]);
    if (data != NULL) {
        heap_set_state(data, ST_BLOCK_LOADING);
        heap_set_slot(data, slot);
        cd_queue_read_member(archive, index, data, (StCdDone)object_model_loaded);
    }
}

ADDRESS(0x80023c6c, 0x26c)
void creature_models_sync(int archive, int first, int slot, int count) {
    ScratchPad *sp = SCRATCHPAD;
    u8 *flags = sp->model_needed_cur;
    int end = count + first;
    int i;
    u16 id;
    void *a;
    void *b;
    StVabSlot *vslot;
    StSoundBuf *buf;

    for (i = first; i < end; i++, slot++) {
        id = slot;
        a = world_state.model_files[id];
        b = world_state.model_files[CREATURE_SECOND_SLOT(id)];
        if (*flags++) {
            if (a == NULL) {
                creature_model_load(archive, i * 5, id,
                        CREATURE_TEXTURE_TAGS(sp)[slot & (CREATURE_TYPE_ROOM - 1)]);
            } else if (heap_get_state(a) == ST_BLOCK_RELEASABLE) {
                if (heap_get_tag(a) != CREATURE_TEXTURE_TAGS(sp)[slot & (CREATURE_TYPE_ROOM - 1)]) {
                    heap_free(a);
                    creature_model_load(archive, i * 5, id,
                            CREATURE_TEXTURE_TAGS(sp)[slot & (CREATURE_TYPE_ROOM - 1)]);
                } else {
                    heap_set_state(a, ST_BLOCK_USED);
                }
            }

            if (b == NULL) {
                creature_second_model_load(archive, i * 5, (u16)slot,
                        CREATURE_TEXTURE_TAGS(sp)[slot & (CREATURE_TYPE_ROOM - 1)]);
            } else if (heap_get_state(b) == ST_BLOCK_RELEASABLE) {
                if (heap_get_tag(b) != CREATURE_TEXTURE_TAGS(sp)[slot & (CREATURE_TYPE_ROOM - 1)]) {
                    heap_free(b);
                    creature_second_model_load(archive, i * 5, (u16)slot,
                            CREATURE_TEXTURE_TAGS(sp)[slot & (CREATURE_TYPE_ROOM - 1)]);
                } else {
                    heap_set_state(b, ST_BLOCK_USED);
                }
            }
        } else {
            if (a != NULL && heap_get_state(a) != ST_BLOCK_LOADING) {
                heap_set_state(a, ST_BLOCK_RELEASABLE);
            }

            if (b != NULL && heap_get_state(b) != ST_BLOCK_LOADING) {
                heap_set_state(b, ST_BLOCK_RELEASABLE);
            }

            vslot = &sound_state.slots[CREATURE_BANK(i)];
            buf = vslot->buf;
            if (buf != NULL && buf->state == ST_SOUND_BUF_USED) {
                buf->state = ST_SOUND_BUF_RELEASABLE;
            }
        }
    }
}

ADDRESS(0x80023ed8, 0x12c)
void item_models_sync(int archive, int first, int slot, int count) {
    u8 *flags = SCRATCHPAD->model_needed_cur;
    int end = count + first;
    int i;
    void *p;

    for (i = first; i < end; i++, slot++) {
        p = world_state.model_files[slot];
        if (*flags++) {
            if (p == NULL) {
                item_model_load(archive, i * 2, (u16)slot,
                        vis_table_c.model_slots[slot - MODEL_SLOT_ITEMS]);
            } else if (heap_get_state(p) == ST_BLOCK_RELEASABLE) {
                heap_set_state(p, ST_BLOCK_USED);
            }
        } else if (p != NULL && heap_get_state(p) != ST_BLOCK_LOADING) {
            heap_set_state(p, ST_BLOCK_RELEASABLE);
        }
    }
}

ADDRESS(0x80024004, 0x1cc)
void object_models_sync(int archive, int first, int slot, int count) {
    u8 *flags = SCRATCHPAD->model_needed_cur;
    int end = count + first;
    int i;
    void *p;
    StVabSlot *vslot;
    StSoundBuf *buf;

    for (i = first; i < end; i++, slot++) {
        p = world_state.model_files[slot];
        if (*flags++) {
            if (p == NULL) {
                object_model_load(archive, i * 3, slot);
            } else if (heap_get_state(p) == ST_BLOCK_RELEASABLE) {
                heap_set_state(p, ST_BLOCK_USED);
            }

            if (cd_archive_member_size(archive, i * 3 + 1)) {
                vslot = &sound_state.slots[i + 24];
                if (vslot->buf == NULL) {
                    sound_bank_load(archive, i * 3 + 1, i + 24);
                } else {
                    buf = vslot->buf;
                    if (buf->state == ST_SOUND_BUF_RELEASABLE) {
                        buf->state = ST_SOUND_BUF_USED;
                    }
                }
            }
        } else {
            if (p != NULL && heap_get_state(p) != ST_BLOCK_LOADING) {
                heap_set_state(p, ST_BLOCK_RELEASABLE);
            }

            vslot = &sound_state.slots[i + 24];
            if (vslot->buf != NULL) {
                buf = vslot->buf;
                if (buf->state == ST_SOUND_BUF_USED) {
                    buf->state = ST_SOUND_BUF_RELEASABLE;
                }
            }
        }
    }
}
