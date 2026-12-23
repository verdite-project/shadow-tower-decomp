/*
 * The registered animation files and the vertex-animation pose slots:
 * looking up a file, a model's vertex and vertex count, the slots (init,
 * retire, free, alloc), anim_pose and anim_prepare. ANIM_MODEL and its
 * kin come from <game/anim/anim_local.h>.
 * ST.EXE object st.anim_slots.
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <kf/lib/abi.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <psyq/libc.h>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <game/core/memory.h>
#include <game/core/scratch.h>
#include <game/anim/anim.h>
#include <game/model/mesh.h>
#include <game/world/vis.h>
#include <game/model/model_load.h>
#include <game/menu/menu.h>
#include <game/anim/anim_local.h>

/* The file registered under `id`; a heap-loaded one (id 112 and up) only
 * while its block is releasable or in use. */
ADDRESS(0x80033db8, 0x78)
void anim_get_file(u16 id, StAnimFile **out) {
    StAnimFile *file = world_state.model_files[id];
    u8 state;

    *out = file;
    if (id >= 112) {
        if (file == NULL) {
            *out = NULL;
        } else {
            state = heap_get_state(file);
            if (state != ST_BLOCK_RELEASABLE && state != ST_BLOCK_USED) {
                *out = NULL;
            }
        }
    }
}

/*
 * Vertex `index` of model `id`: of part `part` & 0x7f when `part` is 128
 * or more, else of part 0 posed at `frame` of clip `part`. Returns 1 (and
 * a zero vector) when the model is missing. `id` arrives as the int its
 * callers pass unconverted and is narrowed on entry, as the old-style
 * definition retail compiled did.
 */
ADDRESS(0x80033e30, 0x22c)
int anim_get_vertex(int id_arg, int part, int frame, int index, SVECTOR *out) {
    u16 id = id_arg;
    StAnimFile *found;
    StAnimFile *file;
    u8 *model;
    SVECTOR *verts;

    anim_get_file(id, &found);
    file = found;
    if (file == NULL) {
        out->vz = 0;
        out->vy = 0;
        out->vx = 0;

        return 1;
    }

    model = ANIM_MODEL(file);
    if (part >= 128) {
part_vertex:
        verts = PART_VERTICES(model, part & 0x7f);
        *out = verts[index];
    } else if (file->animated == 0) {
        part = 0;
        goto part_vertex;
    } else {
        SVECTOR *from;
        SVECTOR *to;
        StAnimKey *k;
        SVECTOR a;
        SVECTOR d;
        int key;
        int frac;
        u_long *frames;

        verts = PART_VERTICES(model, 0);
        k = anim_find_key(file, part, frame, &key, &frac);
        frames = (u_long *)((u8 *)file + file->frames);
        from = (SVECTOR *)((u8 *)file + frames[k->from]);
        to = (SVECTOR *)((u8 *)file + frames[k->to]);
        a.vx = verts[index].vx + from[index].vx;
        a.vy = verts[index].vy + from[index].vy;
        a.vz = verts[index].vz + from[index].vz;
        d.vx = to[index].vx - from[index].vx;
        d.vy = to[index].vy - from[index].vy;
        d.vz = to[index].vz - from[index].vz;
        out->vx = a.vx + ((d.vx * frac) >> 12);
        out->vy = a.vy + ((d.vy * frac) >> 12);
        out->vz = a.vz + ((d.vz * frac) >> 12);
    }

    return 0;
}

/* The vertex count of model `id`'s part 0 (or of part `part` & 0x7f when
 * `part` is 128 or more); 0 when the model is missing. */
ADDRESS(0x8003405c, 0x68)
u_long anim_vertex_count(int id, int part) {
    StAnimFile *file = world_state.model_files[id];
    u8 *model;
    u_long count;

    if (file == NULL) {
        return 0;
    }

    model = ANIM_MODEL(file);
    if (part < 128) {
        count = MODEL_PARTS(model)[0].n_vertices;
    } else {
        count = MODEL_PARTS(model)[part & 0x7f].n_vertices;
    }

    return count;
}

ADDRESS(0x800340c4, 0x34)
void anim_slots_init(void) {
    StAnimSlot *slot = world_state.anim_slots;
    u16 i;

    i = ANIM_ROOM;
    do {
        slot->state = 4;
        slot->deltas = NULL;
        slot++;
    } while (--i);
}

ADDRESS(0x800340f8, 0x44)
void anim_slots_retire(void) {
    StAnimSlot *slot = world_state.anim_slots;
    u16 i;

    i = ANIM_ROOM;
    do {
        if (slot->state & ~4) {
            slot->state = 5;
        }

        slot++;
    } while (--i);
}

/* Frees a slot: clears its owner's pointer and its delta buffer. */
ADDRESS(0x8003413c, 0x64)
void anim_slot_free(StAnimSlot *slot) {
    if (slot != NULL && (slot->state & 4)) {
        slot->state = 4;
        *slot->owner = NULL;
        if (slot->deltas != NULL) {
            mem_free(slot->deltas);
            slot->deltas = NULL;
        }
    }
}

/* Frees the slots in state 1. */
ADDRESS(0x800341a0, 0x84)
void anim_slots_free_idle(void) {
    StAnimSlot *slot = world_state.anim_slots;
    u16 i;

    i = ANIM_ROOM;
    do {
        if ((slot->state & ~4) == 1) {
            anim_slot_free(slot);
        }

        slot++;
    } while (--i);
}

/* Frees every slot in use. */
ADDRESS(0x80034224, 0x70)
void anim_slots_free_all(void) {
    StAnimSlot *slot = world_state.anim_slots;
    s16 i;

    for (i = ANIM_ROOM; i != 0; i--) {
        if (slot->state & ~4) {
            anim_slot_free(slot);
        }

        slot++;
    }
}

/* Finds a free slot (freeing the state-1 slots when none is), or NULL. */
ADDRESS(0x80034294, 0xd0)
void anim_slot_alloc(StAnimSlot **out) {
    u16 i;

    *out = world_state.anim_slots;
    i = ANIM_ROOM;
    do {
        if (!((*out)->state & ~4)) {
            (*out)->clip = 255;

            return;
        }

        (*out)++;
    } while (--i);

    anim_slots_free_idle();
    *out = world_state.anim_slots;
    i = ANIM_ROOM;
    do {
        if (!((*out)->state & ~4)) {
            (*out)->clip = 255;

            return;
        }

        (*out)++;
    } while (--i);

    *out = NULL;
}

/*
 * Poses model `id` at `frame` of `clip` through the slot at *slotp
 * (claiming one first): the posed vertices go to world_state.posed_vertices and
 * the scratchpad's model-space vertex pointer. Returns 0 when no slot or
 * delta buffer is available.
 */
ADDRESS(0x80034364, 0x2a0)
int anim_pose(StAnimSlot **slotp, int id, int clip, int frame) {
    ScratchPad *sp = SCRATCHPAD;
    StAnimFile *file = world_state.model_files[id];
    StAnimSlot *slot = *slotp;
    StAnimKey *k;
    int key;
    int frac;
    u8 *model;
    u_long *frames;

    if (slot == NULL) {
        anim_slot_alloc(&slot);
        if (slot == NULL) {
            return 0;
        }

claim:
        slot->model_id = id;
        slot->owner = slotp;
        if (slot->deltas != NULL) {
            mem_free(slot->deltas);
            slot->deltas = NULL;
        }

        slot->deltas = (SVECTOR *)mem_alloc(sp->header->n_vertices * sizeof(SVECTOR));
        if (slot->deltas == NULL) {
            anim_slots_free_idle();
            anim_sets_free_idle();
            anim_slots_free_all();
            anim_sets_free_all();
            slot->owner = NULL;
            slot->model_id = 0xffff;

            return 0;
        }

        *slotp = slot;
    } else if (slot->model_id != id) {
        anim_slot_free(slot);
        slot->clip = 255;
        goto claim;
    }

    k = anim_find_key(file, clip, frame, &key, &frac);
    if (slot->clip != clip || slot->key != key) {
        model = sp->model;
        sp->header = MODEL_PARTS(model);
        sp->local_vertices = model + (MODEL_PARTS(model)->vertices + MODEL_HEADER_SIZE);
        frames = (u_long *)((u8 *)file + file->frames);
        slot->from_keyframe = (SVECTOR *)((u8 *)file + frames[k->from]);
        slot->to_keyframe = (SVECTOR *)((u8 *)file + frames[k->to]);
        vertices_sub(slot->deltas, slot->from_keyframe, slot->to_keyframe, sp->header->n_vertices);
        slot->clip = clip;
        slot->key = key;
    }

    frames = (u_long *)((u8 *)file + file->frames);
    slot->from_keyframe = (SVECTOR *)((u8 *)file + frames[k->from]);
    vertices_add(world_state.posed_vertices,
            (SVECTOR *)(sp->model + MODEL_HEADER_SIZE + sp->header->vertices), slot->from_keyframe,
            sp->header->n_vertices);
    gteMIMefunc(world_state.posed_vertices, slot->deltas, sp->header->n_vertices, frac);
    sp->local_vertices = (u8 *)world_state.posed_vertices;
    slot->state = 6;

    return KF_PTR_RESULT(slot);
}

/*
 * Prepares model `id` for drawing: a model without animation is set up
 * directly (freeing the slot at *slotp) and gives 1; otherwise the result
 * of the posing function for its kind.
 */
ADDRESS(0x80034604, 0xd8)
int anim_prepare(StAnimSlot **slotp, int id, int clip, int frame) {
    ScratchPad *sp = SCRATCHPAD;
    StAnimSlot *slot = *slotp;
    StAnimFile *file;
    u8 *model;

    if (world_state.model_files[id]->animated == 0) {
        if (slot != NULL) {
            anim_slot_free(slot);
            anim_set_free((StAnimSet *)slot);
        }

        file = world_state.model_files[id];
        model = ANIM_MODEL(file);
        sp->model = model;
        sp->header = MODEL_PARTS(model);
        sp->local_vertices = model + (MODEL_PARTS(model)->vertices + MODEL_HEADER_SIZE);

        return 1;
    }

    if (world_state.model_files[id]->node_count == 0) {
        return anim_pose(slotp, id, clip, frame);
    }

    return anim_set_pose((StAnimSet **)slotp, id, clip, frame);
}
