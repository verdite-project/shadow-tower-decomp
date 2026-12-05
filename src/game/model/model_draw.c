/*
 * Model drawing: the player's equipment model, the scratchpad model list and
 * model_draw, which places one part of a model block (world or camera space,
 * optional scale) and hands it to a mesh drawer from mesh.c, mesh_nccs.c or
 * mesh_div.c.
 * Part of ST.EXE object st.render (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <INLINE_C.H>
#include <game/core/scratch.h>
#include <game/anim/anim.h>
#include <game/model/mesh.h>
#include <GTEMAC.H>
#include <game/model/model_load.h>
#include <game/math/math.h>
#include <game/player/player.h>

/* A camera-space vertex (RT result). */
#define MODEL_POS(sp) ((VECTOR *)&(sp)->vertex_pos)

/* A model block's part data. */
#define MODEL_DATA(block) ((u8 *)(block) + ((StAnimFile *)(block))->model)

/*
 * Projects the current part's model-space vertices (RTPS) into the
 * transformed-vertex buffer, with a depth-cue value from the lighting's
 * near/far depths (ScratchPad.depth_cue_near/depth_cue_far).
 */
#define MODEL_PROJECT(sp, out, in, n)                                \
    while (n--) {                                                    \
        gte_ldv0(in);                                                \
        gte_rtps();                                                  \
        gte_stsxy(&(out)->sxy);                                      \
        gte_stsz(&(out)->z);                                         \
        if ((sp)->depth_cue_near != (sp)->depth_cue_far) {           \
            (out)->p = (((out)->z - (sp)->depth_cue_near) << 12) /   \
                       ((sp)->depth_cue_far - (sp)->depth_cue_near); \
        } else {                                                     \
            (out)->p = 0;                                            \
        }                                                            \
        if ((out)->p > 4065) {                                       \
            (out)->p = 4065;                                         \
        }                                                            \
        if ((out)->p < 0) {                                          \
            (out)->p = 0;                                            \
        }                                                            \
        out++;                                                       \
        in++;                                                        \
    }

/*
 * Transforms the current part's vertices to camera space (RT) without
 * projecting them: x and y become the screen word, the caller's z the
 * depth and the camera-space z the depth-cue slot.
 */
#define MODEL_TRANSFORM(sp, depth)              \
    {                                           \
        MeshVertex *tout;                       \
        SVECTOR *tin;                           \
        int tn;                                 \
        (sp)->z_ot += (sp)->header->n_vertices; \
        tout = (MeshVertex *)(sp)->vertices;    \
        tin = (SVECTOR *)(sp)->local_vertices;  \
        tn = (sp)->header->n_vertices;          \
        while (tn--) {                          \
            gte_ldv0(tin);                      \
            gte_rt();                           \
            gte_stlvnl(MODEL_POS(sp));          \
            tin++;                              \
            tout->sxy.vx = MODEL_POS(sp)->vx;   \
            tout->sxy.vy = MODEL_POS(sp)->vy;   \
            tout->p = MODEL_POS(sp)->vz;        \
            tout->z = depth;                    \
            tout++;                             \
        }                                       \
    }

/* Draws viewer model slot `slot` (skipped while viewer.action_timers.halves[slot] is -1). */
ADDRESS(0x80021ac4, 0x54c)
void player_draw_equipment_model(u8 slot) {
    ScratchPad *sp;
    MATRIX light;
    SVECTOR rot;
    MeshVertex *out;
    SVECTOR *in;
    int n;

    if (viewer.action_timers.halves[slot] == -1) {
        return;
    }

    KF_PORT_HOOK(player_draw_equipment_model, slot);
    lighting_load_gte(0, 0);
    sp = SCRATCHPAD;
    gte_MulMatrix0((MATRIX *)&sp->model_light->light[3], &world_state.view_matrix, &light);
    gte_SetLightMatrix(&light);
    sp->model_t[0] = viewer.slot_model_info[slot]->pos_x;
    sp->model_t[1] = viewer.slot_model_info[slot]->pos_y;
    sp->model_t[2] = viewer.slot_model_info[slot]->pos_z;
    if (viewer.equipment[EQUIP_SLOT_LEFT_HAND] != EQUIP_NONE && slot != 0) {
        rot.vx = viewer.slot_model_info[slot]->rotation.vx + viewer.hand_rot_x;
        rot.vy = viewer.slot_model_info[slot]->rotation.vy + viewer.hand_rot_y;
        rot.vz = viewer.slot_model_info[slot]->rotation.vz + viewer.hand_rot_z;
        RotMatrix(&rot, SCRATCH_MATRIX(sp));
    } else {
        RotMatrix(&viewer.slot_model_info[slot]->rotation, SCRATCH_MATRIX(sp));
    }

    sp->far_z = 64;
    sp->near_z = 4;
    sp->ot = world_state.ot2_cur;
    sp->z_ot = world_state.vertex_face_counts[0];
    sp->face_count = world_state.vertex_face_counts[1];
    sp->prim_count.count = world_state.prim_count;
    sp->prim_alloc_count = world_state.prim_alloc_count;
    sp->prim = world_state.packet->cur;
    sp->prim_end = world_state.packet->end;
    sp->vertices = (u8 *)world_state.world_vertices;
    sp->clut_base = 0;
    *(u_long *)&sp->rgb = equipment_model_rgb;
    if (viewer.slot_model_files[slot]->node_count == 0) {
        gte_SetRotMatrix(SCRATCH_MATRIX(sp));
        gte_SetTransMatrix(SCRATCH_MATRIX(sp));
        sp->model = MODEL_DATA(world_state.model_files[slot + 32]);
        sp->header = MODEL_PARTS(sp->model);
        if (anim_prepare(&viewer.slot_anims[slot].slot, slot + 32, viewer.slot_anim_ids[slot],
                    viewer.action_timers.halves[slot])) {
            sp->z_ot += sp->header->n_vertices;
            out = (MeshVertex *)sp->vertices;
            in = (SVECTOR *)sp->local_vertices;
            n = sp->header->n_vertices;
            MODEL_PROJECT(sp, out, in, n);
            mesh_draw_part_nccs(0, 0x80);
        }
    } else {
        sp->model = MODEL_DATA(world_state.model_files[slot + 32]);
        if (anim_prepare_any(&viewer.slot_anims[slot], slot + 32, viewer.slot_anim_ids[slot],
                    viewer.action_timers.halves[slot])) {
            model_draw_list(0x80, 0);
        }
    }

    world_state.packet->cur = sp->prim;
    world_state.packet->end = sp->prim_end;
    world_state.vertex_face_counts[0] = sp->z_ot;
    world_state.vertex_face_counts[1] = sp->face_count;
    world_state.prim_alloc_count = sp->prim_alloc_count;
    world_state.prim_count = sp->prim_count.count;
}

/*
 * Draws each entry of the scratchpad's model list: kind 2 turns its joint
 * matrix to face the viewer first, kinds 1, 3 and 4 draw scaled and only on
 * the entries whose index matches the frame counter (every 6th, 4th, 8th).
 */
ADDRESS(0x80022010, 0x668)
void model_draw_list(u8 flags, SVECTOR *rot) {
    ScratchPad *sp = SCRATCHPAD;
    StAnimNode *e = sp->anims->nodes;
    int i = sp->anims->count;
    MATRIX work; /* unused: retail reserves its frame slot */
    MATRIX scale = { { { ONE, 0, 0 }, { 0, ONE, 0 }, { 0, 0, ONE } }, { 0, 0, 0 } };
    MeshVertex *out;
    SVECTOR *in;
    int n;

    while (i--) {
        e->record->composed = 0;
        e++;
    }

    e = sp->anims->nodes;
    i = sp->anims->count;
    while (i--) {
        e->record->composed = 0;
        if (e->key == -1 || e->part == 0xffff) {
            e++;
            continue;
        }

        if (e->kind == 2) {
            MATRIX face = { { { ONE, 0, 0 }, { 0, ONE, 0 }, { 0, 0, ONE } }, { 0, 0, 0 } };
            SVECTOR angle;

            angle.vx = -viewer.rotation.vx;
            angle.vy = -viewer.rotation.vy;
            angle.vz = -viewer.rotation.vz;
            RotMatrixX(angle.vx, &face);
            RotMatrixY(angle.vy + rot->vy, &face);
            RotMatrixZ(angle.vz, &face);
            if (e->record->parent->relative_set == 0) {
                RotMatrix(&e->record->parent->transform->rot, &e->record->parent->local_matrix);
            }

            gte_MulMatrix0(
                    &e->record->parent->local_matrix, &face, &e->record->parent->local_matrix);
            e->record->parent->relative_set = 0;
        }

        anim_record_compose(e->record);
        if (e->kind == 1) {
            if (i % 6 != world_state.drawn_frames % 6) {
                e++;
                continue;
            }

            ScaleMatrix(&scale, &e->record->transform->scale);
            gte_SetRotMatrix(&scale);
        } else if (e->kind == 3) {
            if (i % 4 != world_state.drawn_frames % 4) {
                e++;
                continue;
            }

            ScaleMatrix(&scale, &e->record->transform->scale);
            gte_SetRotMatrix(&scale);
        } else if (e->kind == 4) {
            if (i % 8 != world_state.drawn_frames % 8) {
                e++;
                continue;
            }

            ScaleMatrix(&scale, &e->record->transform->scale);
            gte_SetRotMatrix(&scale);
        }

        sp->header = MODEL_PARTS(sp->model) + e->part;
        sp->local_vertices = sp->model + MODEL_HEADER_SIZE + sp->header->vertices;
        out = (MeshVertex *)sp->vertices;
        in = (SVECTOR *)sp->local_vertices;
        n = sp->header->n_vertices;
        MODEL_PROJECT(sp, out, in, n);
        if (flags & 0x40) {
            mesh_div_draw_part(e->part, flags);
        } else if (flags & 0x80) {
            mesh_draw_part(e->part, flags);
        } else {
            mesh_draw_part_nccs(e->part, flags);
        }

        e++;
    }
}

/*
 * Draws part `part` of model block `model` at `pos` with rotation `rot`
 * and an optional scale. With a view matrix, `pos` is a world position
 * (made viewer-relative and turned by the camera) and the vertices are
 * projected; without one, `pos` is already in camera space and the
 * vertices are only transformed, at depth `z`. Flag 0x40 selects the
 * subdividing renderers (dropped when the packet buffer runs low), 0x80
 * the depth-cued ones; part numbers from 128 select a part directly.
 */
ADDRESS(0x80022678, 0xb90)
void model_draw(int unused0, u16 model, VECTOR *pos, SVECTOR *rot, SVECTOR *scale,
        StAnimState *anim, MATRIX *view, u16 part, u16 arg8, short light, short unused10, u8 flags,
        int z) {
    ScratchPad *sp = SCRATCHPAD;
    SVECTOR rel;
    VECTOR rel_l; /* stored but never read */
    VECTOR s;
    MATRIX work0; /* unused, like work1: retail reserves their frame slots */
    MATRIX lm;
    MATRIX work1;
    long flag;
    MeshVertex *out;
    SVECTOR *in;
    u_int i;
    int n;

    (void)unused0;
    (void)unused10;
    KF_PORT_HOOK(model_draw, model, pos, anim, view, part);
    sp->vertices = (u8 *)world_state.world_vertices;
    /* 0x44 holds a second vertex cursor in this phase. */
    (&sp->vertices)[1] = (u8 *)world_state.world_vertices;
    sp->z_ot = world_state.vertex_face_counts[0];
    sp->face_count = world_state.vertex_face_counts[1];
    sp->prim_count.count = world_state.prim_count;
    sp->prim_alloc_count = world_state.prim_alloc_count;
    sp->prim = world_state.packet->cur;
    sp->prim_end = world_state.packet->end;
    if ((u8 *)sp->prim_end - 0x7800 < (u8 *)sp->prim) {
        flags &= ~0x40;
    }

    if (sp->prim_end < sp->prim) {
        player_load_equipment_model(0xffff, 0, 0);
        player_load_equipment_model(0xffff, 1, 0);
    }

    gte_SetRotMatrix(&world_state.view_matrix);
    gte_SetTransMatrix(&world_state.view_matrix);
    if (view) {
        rel_l.vx = pos->vx - viewer.position.vx;
        rel_l.vy = pos->vy - (viewer.position.vy + viewer.bob_offset + viewer.eye_height_adjust);
        rel_l.vz = pos->vz - viewer.position.vz;
        rel.vx = pos->vx - viewer.position.vx;
        rel.vy = pos->vy - (viewer.position.vy + viewer.bob_offset + viewer.eye_height_adjust);
        rel.vz = pos->vz - viewer.position.vz;
        gte_RotTrans(&rel, sp->model_t, &flag);
    } else {
        sp->model_t[0] = pos->vx;
        sp->model_t[1] = pos->vy;
        sp->model_t[2] = pos->vz;
    }

    matrix_rot_yxz(rot, SCRATCH_MATRIX(sp));
    lighting_load_gte(light, flags);
    gte_MulMatrix0((MATRIX *)sp->model_light, SCRATCH_MATRIX(sp), &lm);
    gte_SetLightMatrix(&lm);
    if (scale) {
        s.vx = scale->vx;
        s.vy = scale->vy;
        s.vz = scale->vz;
        ScaleMatrix(SCRATCH_MATRIX(sp), &s);
    }

    if (view) {
        gte_MulMatrix0(view, SCRATCH_MATRIX(sp), SCRATCH_MATRIX(sp));
    }

    gte_SetRotMatrix(SCRATCH_MATRIX(sp));
    gte_SetTransMatrix(SCRATCH_MATRIX(sp));
    if (world_state.model_files[model]->node_count == 0) {
        sp->model = MODEL_DATA(world_state.model_files[model]);
        if (part < 128) {
            i = 0;
            sp->header = MODEL_PARTS(sp->model);
            if (anim_prepare(&anim->slot, model, part, arg8) == 0) {
                sp->header = MODEL_PARTS(sp->model);
                sp->local_vertices = sp->model + MODEL_HEADER_SIZE + sp->header->vertices;
            }
        } else {
            i = part & 0x7f;
            sp->header = MODEL_PARTS(sp->model) + i;
            sp->local_vertices = sp->model + MODEL_HEADER_SIZE + sp->header->vertices;
        }
    } else {
        sp->model = MODEL_DATA(world_state.model_files[model]);
        if (part < 128) {
            if (anim_prepare_any(anim, model, part, arg8) == 0) {
                sp->header = MODEL_PARTS(sp->model);
                sp->local_vertices = sp->model + MODEL_HEADER_SIZE + sp->header->vertices;
            } else {
                model_draw_list(flags, rot);
            }

            goto done;
        } else {
            i = part & 0x7f;
            sp->header = MODEL_PARTS(sp->model) + i;
            sp->local_vertices = sp->model + MODEL_HEADER_SIZE + sp->header->vertices;
        }
    }

    if (flags & 0x40) {
        sp->z_ot += sp->header->n_vertices;
        out = (MeshVertex *)sp->vertices;
        in = (SVECTOR *)sp->local_vertices;
        n = sp->header->n_vertices;
        MODEL_PROJECT(sp, out, in, n);
        if (view) {
            mesh_div_draw_part(i, flags);
        } else {
            MODEL_TRANSFORM(sp, z);
            mesh_draw_part_nccs(i, flags);
        }
    } else if (flags & 0x80) {
        sp->z_ot += sp->header->n_vertices;
        out = (MeshVertex *)sp->vertices;
        in = (SVECTOR *)sp->local_vertices;
        n = sp->header->n_vertices;
        MODEL_PROJECT(sp, out, in, n);
        if (view) {
            mesh_draw_part(i, flags);
        } else {
            MODEL_TRANSFORM(sp, z);
            mesh_draw_part_nccs(i, flags);
        }
    } else if (view) {
        sp->z_ot += sp->header->n_vertices;
        out = (MeshVertex *)sp->vertices;
        in = (SVECTOR *)sp->local_vertices;
        n = sp->header->n_vertices;
        MODEL_PROJECT(sp, out, in, n);
        mesh_draw_part_nccs(i, flags);
    } else {
        MODEL_TRANSFORM(sp, z);
        mesh_draw_part_nccs(i, flags);
    }

done:
    world_state.packet->cur = sp->prim;
    world_state.packet->end = sp->prim_end;
    world_state.vertex_face_counts[0] = sp->z_ot;
    world_state.vertex_face_counts[1] = sp->face_count;
    world_state.prim_count = sp->prim_count.count;
    world_state.prim_alloc_count = sp->prim_alloc_count;
}
