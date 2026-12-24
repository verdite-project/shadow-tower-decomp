/*
 * Drawing the current fighter's model: its object parts through the model
 * list (VS's copy of ST.EXE's model_draw_list, src/game/model/model_draw.c)
 * and the fighter itself, lit and posed. Part of VS.EXE object vs.anim_set,
 * after the pose (src/versus/anim/anim_set_pose.c).
 */
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/model/mesh.h>
#include <versus/model/mesh.h>
#include <game/gfx/gfx.h>
#include <game/core/scratch.h>
#include <game/anim/anim.h>
#include <versus/core/data.h>
#include <INLINE_C.H>
#include <versus/core/scratch.h>
#include <GTEMAC.H>
#include <versus/core/buffer.h>
#include <versus/fighter/fighter.h>

/* The renderers' default NCCS colour (128, 128, 128). */
u_long fighter_skeletal_rgb = 0x808080;
/* The frame slot of the model list's every-nth parts. */
DATA(0x800632d4, 0x4, ".sdata")
static s32 model_list_slot = 0;

/* Projects the current part's vertices: RTPT in threes, the first group
 * ahead of the loop so each pass stores one group and starts the next, then
 * RTPS for the rest. */
#define PROJECT(sp, out, in, n)                                    \
    {                                                              \
        out = (MeshVertex *)(sp)->vertices;                        \
        in = (SVECTOR *)(sp)->local_vertices;                      \
        n = (sp)->header->n_vertices / 3;                          \
        if (n--) {                                                 \
            gte_ldv3c(in);                                         \
            gte_rtpt();                                            \
            in += 3;                                               \
            for (;;) {                                             \
                gte_stsxy3(&out[0].sxy, &out[1].sxy, &out[2].sxy); \
                gte_stsz3(&out[0].z, &out[1].z, &out[2].z);        \
                out += 3;                                          \
                if (!n--)                                          \
                    break;                                         \
                gte_ldv3c(in);                                     \
                in += 3;                                           \
                gte_rtpt();                                        \
            }                                                      \
        }                                                          \
        n = (sp)->header->n_vertices % 3;                          \
        while (n--) {                                              \
            gte_ldv0(in);                                          \
            gte_rtps();                                            \
            in++;                                                  \
            gte_stsxy(&out->sxy);                                  \
            gte_stsz(&out->z);                                     \
            out++;                                                 \
        }                                                          \
    }

/*
 * Draws each entry of the scratchpad's model list: kind 2 turns its parent
 * matrix to face the camera first, kinds 1, 3 and 4 draw scaled and only
 * on the entry whose index matches model_list_slot's slot (every 6th, 4th,
 * 8th), stepping it.
 */
ADDRESS(0x80024b5c, 0x6a8)
void model_draw_list(void) {
    VsScratchPad *sp = VS_SCRATCHPAD;
    StAnimNode *e = sp->anims->nodes;
    int i = sp->anims->count;
    MATRIX scale = { { { ONE, 0, 0 }, { 0, ONE, 0 }, { 0, 0, ONE } }, { 0, 0, 0 } };
    MeshVertex *out;
    SVECTOR *in;
    int n;

    while (i--) {
        e->record->composed = 0;
        e++;
    }

    i = sp->anims->count;
    e = sp->anims->nodes;
    while (i--) {
        e->record->composed = 0;
        if (e->key != -1 && e->part != 0xffff) {
            if (e->kind == 2) {
                MATRIX face = { { { ONE, 0, 0 }, { 0, ONE, 0 }, { 0, 0, ONE } }, { 0, 0, 0 } };
                SVECTOR angle;

                angle.vx = -current_fighter->rot_x + vs_gfx_state.camera_rot.vx;
                angle.vy = -current_fighter->facing + vs_gfx_state.camera_rot.vy;
                angle.vz = -current_fighter->rot_z + vs_gfx_state.camera_rot.vz;
                RotMatrixX(angle.vx, &face);
                RotMatrixY(angle.vy, &face);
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
                if (model_list_slot >= 6) {
                    model_list_slot = 0;
                }

                ScaleMatrix(&scale, &e->record->transform->scale);
                gte_SetRotMatrix(&scale);
                if (i % 6 != model_list_slot) {
                    e++;
                    continue;
                }

                model_list_slot = i % 6 + 1;
            } else if (e->kind == 3) {
                if (model_list_slot >= 4) {
                    model_list_slot = 0;
                }

                ScaleMatrix(&scale, &e->record->transform->scale);
                gte_SetRotMatrix(&scale);
                if (i % 4 != model_list_slot) {
                    e++;
                    continue;
                }

                model_list_slot = i % 4 + 1;
            } else if (e->kind == 4) {
                if (model_list_slot >= 8) {
                    model_list_slot = 0;
                }

                ScaleMatrix(&scale, &e->record->transform->scale);
                gte_SetRotMatrix(&scale);
                if (i % 8 != model_list_slot) {
                    e++;
                    continue;
                }

                model_list_slot = i % 8 + 1;
            }

            sp->header = MODEL_PARTS(sp->model) + e->part;
            sp->local_vertices = sp->model + MODEL_HEADER_SIZE + sp->header->vertices;
            PROJECT(sp, out, in, n);
            mesh_mirror = 0;
            KF_PORT_HOOK(vs_model_node, i);
            mesh_draw_part_nccs(e->part);
        }

        e++;
    }
}

/*
 * Draws the current fighter (current_fighter) unless it has no animation
 * frame: lights it, places it at its position turned by its rotation and
 * the camera, poses its model and draws it (dimmed by its brightness
 * below 128) with its object parts.
 */
ADDRESS(0x80025204, 0x46c)
void fighter_draw_skeletal(void) {
    if (current_fighter->anim_frame != -1) {
        VsScratchPad *sp = VS_SCRATCHPAD;
        VsLights lights = { { { 3000, 3700, -1500 }, { -2000, 3700, -3000 },
                                    { -1300, -1000, 1024 } },
            0, { { 4096, 3000, 3000 }, { 4096, 3000, 3000 }, { 4096, 3000, 3000 } }, 0,
            { 100, 100, 100, 0 }, { -1, -1 } };
        MATRIX m = { { { ONE, 0, 0 }, { 0, ONE, 0 }, { 0, 0, ONE } }, { 0, 0, 0 } };
        VECTOR unused0; /* unused: retail reserves their frame slots */
        SVECTOR unused1;
        int rx;
        int ry;
        int n;

        rx = light_rot_x + current_fighter->rot_x;
        ry = light_rot_y + current_fighter->facing;
        ScaleMatrix(&m, &light_scale);
        RotMatrixX(rx, &m);
        RotMatrixY(ry, &m);
        MulMatrix((MATRIX *)&lights.l, &m);
        gte_SetColorMatrix(&lights.lc);
        gte_SetLightMatrix(&lights.l);
        sp->depth_cue_near = lights.dq[0];
        sp->depth_cue_far = lights.dq[1];
        gte_SetBackColor(lights.bk.r, lights.bk.g, lights.bk.b);
        sp->matrix.t[0] = current_fighter->position.vx - vs_gfx_state.camera_pos.vx;
        sp->matrix.t[1] = current_fighter->position.vy - vs_gfx_state.camera_pos.vy;
        sp->matrix.t[2] = current_fighter->position.vz - vs_gfx_state.camera_pos.vz;
        RotMatrix((SVECTOR *)&current_fighter->rot_x, &sp->matrix);
        CompMatrix(&vs_gfx_state.view_matrix, &sp->matrix, &sp->matrix);
        n = current_fighter - shared_buffer.fighter;
        sp->model = (u8 *)vs_gfx_state.model_files[n] + vs_gfx_state.model_files[n]->model;
        if (anim_set_pose(&current_fighter->anim_set, n, current_fighter->anim,
                    current_fighter->anim_frame) == 0) {
            return;
        }

        sp->ot = vs_gfx_state.ot_cur;
        sp->far_z = 4096;
        if (current_fighter->brightness < 128) {
            sp->rgb.r = current_fighter->brightness;
            sp->rgb.g = current_fighter->brightness;
            sp->rgb.b = current_fighter->brightness;
            sp->rgb.cd = 0;
            mesh_semi_trans = 1;
        } else {
            *(u_long *)&sp->rgb = fighter_skeletal_rgb;
            mesh_semi_trans = 0;
        }

        sp->face_count = vs_gfx_state.vertex_face_counts[1];
        sp->prim_count = vs_gfx_state.prim_count;
        sp->prim_alloc_count = vs_gfx_state.prim_alloc_count;
        sp->prim = vs_gfx_state.packet->cur;
        sp->prim_end = vs_gfx_state.packet->end;
        sp->vertices = (u8 *)vs_gfx_state.projected_vertices;
        sp->clut_base = 0;
        if (current_fighter->anim_frame != -1) {
            model_draw_list();
        }

        vs_gfx_state.packet->cur = sp->prim;
        vs_gfx_state.packet->end = sp->prim_end;
        vs_gfx_state.vertex_face_counts[1] = sp->face_count;
        vs_gfx_state.prim_alloc_count = sp->prim_alloc_count;
        vs_gfx_state.prim_count = sp->prim_count;
    }
}
