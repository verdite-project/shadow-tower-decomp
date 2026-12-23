/*
 * ST.EXE: skeletal animation: model files whose clips are blocks of node
 * commands (src/game/anim/anim_list.c runs them), the 16 slots at
 * world_state.anim_sets that pose them, and composing the nodes' matrices
 * on the GTE. The slot functions mirror src/game/anim/anim_slots.c's
 * vertex-animation ones; this file repeats anim_register as
 * anim_set_register. Posing follows in anim_set_pose.c, after the shared
 * anim_compose.c. ANIM_MODEL and its kin come from <game/anim/anim_local.h>.
 * ST.EXE object st.anim_set.
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <game/core/memory.h>
#include <game/gfx/gfx.h>
#include <game/core/scratch.h>
#include <game/anim/anim.h>
#include <game/anim/anim_local.h>

ADDRESS(0x80034f0c, 0x3c)
void anim_set_register(u16 id, StAnimFile *file) {
    world_state.model_files[id] = file;
    SCRATCHPAD->model = ANIM_MODEL(file);
}

ADDRESS(0x80034f48, 0x7c)
void anim_sets_init(void) {
    StAnimSet *set = world_state.anim_sets;
    u16 i;

    i = ANIM_ROOM;
    do {
        set->state = 8;
        set->model_id = 0xffff;
        set->clip = 255;
        set->node_ids = NULL;
        set->node_table = NULL;
        set->first_block = NULL;
        set->blocks_run = 0;
        set->block_count = 0;
        set->length = 0;
        set->posed_frame = 0xffff;
        set->next_block = NULL;
        set->nodes = NULL;
        set->records = NULL;
        set->sub_records = NULL;
        set->list = NULL;
        set->owner = NULL;
        set++;
    } while (--i);
}

ADDRESS(0x80034fc4, 0x44)
void anim_sets_retire(void) {
    StAnimSet *set = world_state.anim_sets;
    u16 i;

    i = ANIM_ROOM;
    do {
        if (set->state & ~8) {
            set->state = 9;
        }

        set++;
    } while (--i);
}

/* Frees a slot: clears its owner's pointer and its node buffer. */
ADDRESS(0x80035008, 0x94)
void anim_set_free(StAnimSet *set) {
    if (set != NULL && (set->state & 8)) {
        set->state = 8;
        *set->owner = NULL;
        set->model_id = 0xffff;
        set->clip = 255;
        set->node_ids = NULL;
        set->node_table = NULL;
        set->first_block = NULL;
        set->blocks_run = 0;
        set->block_count = 0;
        set->length = 0;
        set->posed_frame = 0xffff;
        set->next_block = NULL;
        if (set->nodes != NULL) {
            mem_free(set->nodes);
            set->nodes = NULL;
        }

        set->owner = NULL;
    }
}

/* Frees the slots in state 1. */
ADDRESS(0x8003509c, 0x84)
void anim_sets_free_idle(void) {
    StAnimSet *set = world_state.anim_sets;
    u16 i;

    i = ANIM_ROOM;
    do {
        if ((set->state & ~8) == 1) {
            anim_set_free(set);
        }

        set++;
    } while (--i);
}

/* Frees every slot in use. */
ADDRESS(0x80035120, 0x70)
void anim_sets_free_all(void) {
    StAnimSet *set = world_state.anim_sets;
    s16 i;

    for (i = ANIM_ROOM; i != 0; i--) {
        if (set->state & ~8) {
            anim_set_free(set);
        }

        set++;
    }
}

/* Finds a free slot (freeing the state-1 slots when none is), or NULL. */
ADDRESS(0x80035190, 0xd0)
void anim_set_alloc(StAnimSet **out) {
    u16 i;

    *out = world_state.anim_sets;
    i = ANIM_ROOM;
    do {
        if (!((*out)->state & ~8)) {
            (*out)->clip = 255;

            return;
        }

        (*out)++;
    } while (--i);

    anim_sets_free_idle();
    *out = world_state.anim_sets;
    i = ANIM_ROOM;
    do {
        if (!((*out)->state & ~8)) {
            (*out)->clip = 255;

            return;
        }

        (*out)++;
    } while (--i);

    *out = NULL;
}
