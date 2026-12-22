/*
 * Depth-cued mesh part drawers (NCDS/NCDT): one drawer per face kind (FT3,
 * FT4, GT3, GT4) with its two tint callbacks, and mesh_draw_part, which sets
 * up a model part on the scratchpad and runs the four. Before them sit the
 * small helpers the object keeps here: model_offset_textures, the area
 * geometry setters (world_set_area_geometry), mesh_nclip_triangle and
 * lighting_load_gte, which blends the GTE lighting.
 * Part of ST.EXE object st.render (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/gfx/gfx.h>
#include <INLINE_C.H>
#include <game/core/scratch.h>
#include <game/model/mesh.h>
#include <game/world/lighting.h>
#include <kf/lib/countof.h>

/* Texture fields shared by the textured primitive kinds. */
typedef struct {
    u8 u0, v0;
    u16 cba;
    u8 u1, v1;
    u16 tsb;
    u8 u2, v2;
    u16 unkA;
    u8 u3, v3;
} TexPrim;

/*
 * Moves every textured primitive of the first `count` parts (all parts
 * when zero) by a texture-page offset and a CLUT offset.
 */
ADDRESS(0x800177a0, 0x4bc)
void model_offset_textures(Model *model, DVECTOR *uv, DVECTOR *clut, u8 count) {
    ModelPart *part;
    u8 *p;
    TexPrim *t;
    int n, i;

    KF_PORT_SKIP(model_offset_textures, model);
    n = count;
    if (n == 0) {
        n = model->parts_count;
    }

    for (part = model->parts; n--; part++) {
        p = (u8 *)model + (part->offset + MODEL_HEADER_SIZE);
        for (i = part->counts[0]; i--; p += sizeof(MeshFaceFT3)) {
            t = (TexPrim *)p;
            t->tsb += (uv->vx >> 6) + ((uv->vy >> 8) << 4);
            t->cba += (clut->vy << 6) + (clut->vx >> 4);
            t->u0 += uv->vx & 0x3f;
            t->v0 += uv->vy & 0xff;
            t->u1 += uv->vx & 0x3f;
            t->v1 += uv->vy & 0xff;
            t->u2 += uv->vx & 0x3f;
            t->v2 += uv->vy & 0xff;
        }

        for (i = part->counts[2]; i--; p += sizeof(MeshFaceFT4)) {
            t = (TexPrim *)p;
            t->tsb += (uv->vx >> 6) + ((uv->vy >> 8) << 4);
            t->cba += (clut->vy << 6) + (clut->vx >> 4);
            t->u0 += uv->vx & 0x3f;
            t->v0 += uv->vy & 0xff;
            t->u1 += uv->vx & 0x3f;
            t->v1 += uv->vy & 0xff;
            t->u2 += uv->vx & 0x3f;
            t->v2 += uv->vy & 0xff;
            t->u3 += uv->vx & 0x3f;
            t->v3 += uv->vy & 0xff;
        }

        for (i = part->counts[1]; i--; p += sizeof(MeshFaceGT3)) {
            t = (TexPrim *)p;
            t->tsb += (uv->vx >> 6) + ((uv->vy >> 8) << 4);
            t->cba += (clut->vy << 6) + (clut->vx >> 4);
            t->u0 += uv->vx & 0x3f;
            t->v0 += uv->vy & 0xff;
            t->u1 += uv->vx & 0x3f;
            t->v1 += uv->vy & 0xff;
            t->u2 += uv->vx & 0x3f;
            t->v2 += uv->vy & 0xff;
        }

        for (i = part->counts[3]; i--; p += sizeof(MeshFaceGT4)) {
            t = (TexPrim *)p;
            t->tsb += (uv->vx >> 6) + ((uv->vy >> 8) << 4);
            t->cba += (clut->vy << 6) + (clut->vx >> 4);
            t->u0 += uv->vx & 0x3f;
            t->v0 += uv->vy & 0xff;
            t->u1 += uv->vx & 0x3f;
            t->v1 += uv->vy & 0xff;
            t->u2 += uv->vx & 0x3f;
            t->v2 += uv->vy & 0xff;
            t->u3 += uv->vx & 0x3f;
            t->v3 += uv->vy & 0xff;
        }

        /* The untextured kinds only count down (retail keeps the loops). */
        for (i = part->counts[4]; i--;)
            ;

        for (i = part->counts[6]; i--;)
            ;

        for (i = part->counts[5]; i--;)
            ;

        for (i = part->counts[7]; i--;)
            ;
    }
}

ADDRESS(0x80017c5c, 0x30)
void func_80017c5c(u16 index, void *p) {
    world_state.area_geometry[index] = p;
    world_state.unk8318 = p;
}

ADDRESS(0x80017c8c, 0x24)
void world_set_area_geometry(u16 index, void *p) {
    world_state.area_geometry[index] = p;
}

ADDRESS(0x80017cb0, 0x14)
u_char *mesh_vertex_at(u16 offset) {
    return SCRATCHPAD->vertices + offset;
}

/* Loads three screen points from the scratchpad buffer and stores NCLIP. */
ADDRESS(0x80017cc4, 0x64)
void mesh_nclip_triangle(u16 i0, u16 i1, u16 i2) {
    ScratchPad *sp = SCRATCHPAD;
    u_char *base = sp->vertices;

    sp->nclip_v0.ptr = (u_long *)(base + i0);
    sp->nclip_v1 = (u_long *)(base + i1);
    sp->vertex_out = (u_long *)(base + i2);
    gte_ldsxy3(*sp->nclip_v0.ptr, *sp->nclip_v1, *sp->vertex_out);
    gte_nclip();
    gte_stopz(&SCRATCHPAD->opz);
}

/* Blends the current lighting with one of three targets by t / 4096. */
ADDRESS(0x80017d28, 0x718)
void lighting_load_gte(u32 t, int flags) {
    ScratchPad *sp = SCRATCHPAD;
    StLight *cur = world_state.light;
    short m[3][3];
    CVECTOR back1, back2, back3;
    u32 to_00, current_00;
    u32 to_01, current_01;
    u32 to_02, current_02;
    u32 to_10, current_10;
    u32 to_11, current_11;
    u32 to_12, current_12;
    u32 to_20, current_20;
    u32 to_21, current_21;
    u32 to_22, current_22;
    u32 to_r, current_r;
    u32 to_g, current_g;
    u32 to_b, current_b;

    sp->model_light = cur;
    if (flags & 0x20) {
        StLight *to = &lighting.light[47];
        u32 s = 4096 - t;

        to_00 = to->color.m[0][0] * s;
        sp->depth_cue_near = cur->depth_cue_near;
        sp->depth_cue_far = cur->depth_cue_far;
        sp->model_light = to;
        current_00 = cur->color.m[0][0] * t;
        to_01 = to->color.m[0][1] * s;
        m[0][0] = (to_00 + current_00) >> 12;
        current_01 = cur->color.m[0][1] * t;
        to_02 = to->color.m[0][2] * s;
        m[0][1] = (to_01 + current_01) >> 12;
        current_02 = cur->color.m[0][2] * t;
        to_10 = to->color.m[1][0] * s;
        m[0][2] = (to_02 + current_02) >> 12;
        current_10 = cur->color.m[1][0] * t;
        to_11 = to->color.m[1][1] * s;
        m[1][0] = (to_10 + current_10) >> 12;
        current_11 = cur->color.m[1][1] * t;
        to_12 = to->color.m[1][2] * s;
        m[1][1] = (to_11 + current_11) >> 12;
        current_12 = cur->color.m[1][2] * t;
        to_20 = to->color.m[2][0] * s;
        m[1][2] = (to_12 + current_12) >> 12;
        current_20 = cur->color.m[2][0] * t;
        to_21 = to->color.m[2][1] * s;
        m[2][0] = (to_20 + current_20) >> 12;
        current_21 = cur->color.m[2][1] * t;
        to_22 = to->color.m[2][2] * s;
        m[2][1] = (to_21 + current_21) >> 12;
        current_22 = cur->color.m[2][2] * t;
        to_r = to->back.r * s;
        m[2][2] = (to_22 + current_22) >> 12;
        current_r = cur->back.r * t;
        back1.r = (to_r + current_r) >> 12;
        to_g = to->back.g * s;
        current_g = cur->back.g * t;
        to_b = to->back.b * s;
        back1.g = (to_g + current_g) >> 12;
        current_b = cur->back.b * t;
        back1.b = (to_b + current_b) >> 12;
        gte_SetColorMatrix(m);
        gte_SetBackColor(back1.r, back1.g, back1.b);
    } else if (flags & 0x10) {
        StLight *to = &lighting.light[46];

        sp->depth_cue_near = cur->depth_cue_near;
        sp->depth_cue_far = cur->depth_cue_far;
        sp->model_light = to;
        m[0][0] = ((to->color.m[0][0] + cur->color.m[0][0]) * (4096 - t)) >> 13;
        m[0][1] = ((to->color.m[0][1] + cur->color.m[0][1]) * (4096 - t)) >> 13;
        m[0][2] = ((to->color.m[0][2] + cur->color.m[0][2]) * (4096 - t)) >> 13;
        m[1][0] = ((to->color.m[1][0] + cur->color.m[1][0]) * (4096 - t)) >> 13;
        m[1][1] = ((to->color.m[1][1] + cur->color.m[1][1]) * (4096 - t)) >> 13;
        m[1][2] = ((to->color.m[1][2] + cur->color.m[1][2]) * (4096 - t)) >> 13;
        m[2][0] = ((to->color.m[2][0] + cur->color.m[2][0]) * (4096 - t)) >> 13;
        m[2][1] = ((to->color.m[2][1] + cur->color.m[2][1]) * (4096 - t)) >> 13;
        m[2][2] = ((to->color.m[2][2] + cur->color.m[2][2]) * (4096 - t)) >> 13;
        back2.r = ((to->back.r + cur->back.r) * (4096 - t)) >> 13;
        back2.g = ((to->back.g + cur->back.g) * (4096 - t)) >> 13;
        back2.b = ((to->back.b + cur->back.b) * (4096 - t)) >> 13;
        gte_SetColorMatrix(m);
        gte_SetBackColor(back2.r, back2.g, back2.b);
    } else if (flags & 0x8) {
        StLight *to = &lighting.light[45];

        sp->depth_cue_near = cur->depth_cue_near;
        sp->depth_cue_far = cur->depth_cue_far;
        sp->model_light = to;
        m[0][0] = ((to->color.m[0][0] + cur->color.m[0][0]) * t) >> 13;
        m[0][1] = ((to->color.m[0][1] + cur->color.m[0][1]) * t) >> 13;
        m[0][2] = ((to->color.m[0][2] + cur->color.m[0][2]) * t) >> 13;
        m[1][0] = ((to->color.m[1][0] + cur->color.m[1][0]) * t) >> 13;
        m[1][1] = ((to->color.m[1][1] + cur->color.m[1][1]) * t) >> 13;
        m[1][2] = ((to->color.m[1][2] + cur->color.m[1][2]) * t) >> 13;
        m[2][0] = ((to->color.m[2][0] + cur->color.m[2][0]) * t) >> 13;
        m[2][1] = ((to->color.m[2][1] + cur->color.m[2][1]) * t) >> 13;
        m[2][2] = ((to->color.m[2][2] + cur->color.m[2][2]) * t) >> 13;
        back3.r = ((to->back.r + cur->back.r) * t) >> 13;
        back3.g = ((to->back.g + cur->back.g) * t) >> 13;
        back3.b = ((to->back.b + cur->back.b) * t) >> 13;
        gte_SetColorMatrix(m);
        gte_SetBackColor(back3.r, back3.g, back3.b);
    } else {
        gte_SetBackColor(cur->back.r, cur->back.g, cur->back.b);
        gte_SetColorMatrix(cur->color.m);
        sp->depth_cue_near = cur->depth_cue_near;
        sp->depth_cue_far = cur->depth_cue_far;
    }
}

ADDRESS(0x80018440, 0x40)
void mesh_ft3_tint_a(CVECTOR *c) {
    if (c->b > 85) {
        c->b = 85;
    }

    c->r = c->b * 3;
    c->g = c->b * 2;
}

ADDRESS(0x80018480, 0x44)
void mesh_ft3_tint_b(CVECTOR *c) {
    if (c->r > 85) {
        c->r = 85;
    }

    c->b = c->r * 3;
    c->g = c->r * 3;
}

ADDRESS(0x800184c4, 0x2e0)
void mesh_draw_ft3(int count, MeshFaceFT3 *face, u_long *ot, int flags) {
    ScratchPad *sp = SCRATCHPAD;
    u_long *start;
    void (*tint)(CVECTOR *);
    MeshVertex *v0;
    MeshVertex *v1;
    MeshVertex *v2;
    POLY_FT3 *p;
    int t;
    MeshFaceFT3 *next;
    short z;

    tint = 0;
    start = sp->prim;
    sp->face_count += count;
    if (MESH_MODE & MESH_TINT_A) {
        tint = mesh_ft3_tint_a;
    } else if (MESH_MODE & MESH_TINT_B) {
        tint = mesh_ft3_tint_b;
    }

    while ((t = count, count = count - 1, t)) {
        v0 = (MeshVertex *)(sp->vertices + face->i0);
        v1 = (MeshVertex *)(sp->vertices + face->i1);
        v2 = (MeshVertex *)(sp->vertices + face->i2);
        gte_ldsxy3(*(u_long *)&v0->sxy, *(u_long *)&v1->sxy, *(u_long *)&v2->sxy);
        next = face + 1;
        gte_nclip();
        sp->rgb.cd = face->code | ((flags & 2) | 0x24);
        gte_stopz(&sp->opz);
        if (sp->opz > 0) {
            z = ((v0->z + v1->z + v2->z) >> 5) / 3 + face->depth_bias;
            if (z < sp->far_z && z > sp->near_z) {
                p = (POLY_FT3 *)sp->prim;
                sp->prim = (u_long *)(p + 1);
                gte_stsxy3_ft3(p);
                gte_ldv0(sp->normals + face->normal);
                *(u_long *)&p->u0 = face->uv0_clut;
                gte_ldrgb(&sp->rgb);
                *(u_long *)&p->u1 = face->uv1_tpage | (flags & 0x600000);
                gte_lddp((v0->p + v1->p + v2->p) / 3);
                *(u_short *)&p->u2 = face->uv2;
                gte_ncds_b();
                mesh_add_prim(ot + z, p, 7);
                gte_strgb(&p->r0);
                if (MESH_MODE & (MESH_TINT_A | MESH_TINT_B)) {
                    tint((CVECTOR *)&p->r0);
                }
            }
        }

        face = next;
    }

    sp->faces = (u8 *)face;
    sp->prim_count.count += (sp->prim - start) / WORD_COUNT(POLY_FT3);
}

ADDRESS(0x800187a4, 0x40)
void mesh_ft4_tint_a(CVECTOR *rgb) {
    if (rgb->b > 85) {
        rgb->b = 85;
    }

    rgb->r = rgb->b * 3;
    rgb->g = rgb->b * 2;
}

ADDRESS(0x800187e4, 0x44)
void mesh_ft4_tint_b(CVECTOR *rgb) {
    if (rgb->r > 85) {
        rgb->r = 85;
    }

    rgb->b = rgb->r * 3;
    rgb->g = rgb->r * 3;
}

ADDRESS(0x80018828, 0x2f4)
void mesh_draw_ft4(int count, MeshFaceFT4 *face, u_long *ot, int flags) {
    ScratchPad *sp = SCRATCHPAD;
    u_long *start;
    void (*tint)(CVECTOR *);
    MeshVertex *v0;
    MeshVertex *v1;
    MeshVertex *v2;
    MeshVertex *v3;
    POLY_FT4 *p;
    int t;
    MeshFaceFT4 *next;
    short z;

    tint = 0;
    start = sp->prim;
    sp->face_count += count;
    if (MESH_MODE & MESH_TINT_A) {
        tint = mesh_ft4_tint_a;
    } else if (MESH_MODE & MESH_TINT_B) {
        tint = mesh_ft4_tint_b;
    }

    while ((t = count, count = count - 1, t)) {
        v0 = (MeshVertex *)(sp->vertices + face->i0);
        v1 = (MeshVertex *)(sp->vertices + face->i1);
        v2 = (MeshVertex *)(sp->vertices + face->i2);
        gte_ldsxy3(*(u_long *)&v0->sxy, *(u_long *)&v1->sxy, *(u_long *)&v2->sxy);
        next = face + 1;
        gte_nclip();
        sp->rgb.cd = face->code | ((flags & 2) | 0x2c);
        gte_stopz(&sp->opz);
        if (sp->opz > 0) {
            v3 = (MeshVertex *)(sp->vertices + face->i3);
            z = ((v0->z + v1->z + v2->z + v3->z) >> 7) + face->depth_bias;
            if (z < sp->far_z && z > sp->near_z) {
                p = (POLY_FT4 *)sp->prim;
                sp->prim = (u_long *)(p + 1);
                gte_stsxy3_ft4(p);
                gte_ldv0(sp->normals + face->normal);
                *(u_long *)&p->x3 = *(u_long *)&v3->sxy;
                gte_ldrgb(&sp->rgb);
                *(u_long *)&p->u0 = face->uv0_clut;
                gte_lddp((v0->p + v1->p + v2->p + v3->p) >> 2);
                *(u_long *)&p->u1 = face->uv1_tpage | (flags & 0x600000);
                gte_ncds_b();
                *(u_short *)&p->u2 = face->uv2;
                *(u_short *)&p->u3 = face->uv3;
                mesh_add_prim(ot + z, p, 9);
                gte_strgb(&p->r0);
                if (MESH_MODE & (MESH_TINT_A | MESH_TINT_B)) {
                    tint((CVECTOR *)&p->r0);
                }
            }
        }

        face = next;
    }

    sp->faces = (u8 *)face;
    sp->prim_count.count += (sp->prim - start) / WORD_COUNT(POLY_FT4);
}

ADDRESS(0x80018b1c, 0x40)
void mesh_gt3_tint_a(CVECTOR *rgb) {
    if (rgb->b > 85) {
        rgb->b = 85;
    }

    rgb->r = rgb->b * 3;
    rgb->g = rgb->b * 2;
}

ADDRESS(0x80018b5c, 0x44)
void mesh_gt3_tint_b(CVECTOR *rgb) {
    if (rgb->r > 85) {
        rgb->r = 85;
    }

    rgb->b = rgb->r * 3;
    rgb->g = rgb->r * 3;
}

ADDRESS(0x80018ba0, 0x324)
void mesh_draw_gt3(int count, MeshFaceGT3 *face, u_long *ot, int flags) {
    ScratchPad *sp = SCRATCHPAD;
    u_long *start;
    void (*tint)(CVECTOR *);
    MeshVertex *v0;
    MeshVertex *v1;
    MeshVertex *v2;
    POLY_GT3 *p;
    int t;
    MeshFaceGT3 *next;
    short z;

    tint = 0;
    start = sp->prim;
    sp->face_count += count;
    if (MESH_MODE & MESH_TINT_A) {
        tint = mesh_gt3_tint_a;
    } else if (MESH_MODE & MESH_TINT_B) {
        tint = mesh_gt3_tint_b;
    }

    while ((t = count, count = count - 1, t)) {
        v0 = (MeshVertex *)(sp->vertices + face->i0);
        v1 = (MeshVertex *)(sp->vertices + face->i1);
        v2 = (MeshVertex *)(sp->vertices + face->i2);
        gte_ldsxy3(*(u_long *)&v0->sxy, *(u_long *)&v1->sxy, *(u_long *)&v2->sxy);
        next = face + 1;
        gte_nclip();
        sp->rgb.cd = face->code | ((flags & 2) | 0x34);
        gte_stopz(&sp->opz);
        if (sp->opz > 0) {
            z = ((v0->z + v1->z + v2->z) >> 5) / 3 + face->depth_bias;
            if (z < sp->far_z && z > sp->near_z) {
                p = (POLY_GT3 *)sp->prim;
                sp->prim = (u_long *)(p + 1);
                gte_stsxy3_gt3(p);
                gte_ldv3(sp->normals + face->n0, sp->normals + face->n1, sp->normals + face->n2);
                *(u_long *)&p->u0 = face->uv0_clut;
                gte_ldrgb(&sp->rgb);
                *(u_long *)&p->u1 = face->uv1_tpage | (flags & 0x600000);
                gte_lddp((v0->p * 2 + v1->p + v2->p) >> 2);
                *(u_short *)&p->u2 = face->uv2;
                gte_ncdt_b();
                mesh_add_prim(ot + z, p, 9);
                gte_strgb3(&p->r0, &p->r1, &p->r2);
                if (MESH_MODE & (MESH_TINT_A | MESH_TINT_B)) {
                    tint((CVECTOR *)&p->r0);
                    tint((CVECTOR *)&p->r1);
                    tint((CVECTOR *)&p->r2);
                }
            }
        }

        face = next;
    }

    sp->faces = (u8 *)face;
    sp->prim_count.count += (sp->prim - start) / WORD_COUNT(POLY_GT3);
}

ADDRESS(0x80018ec4, 0x40)
void mesh_gt4_tint_a(CVECTOR *rgb) {
    if (rgb->b > 85) {
        rgb->b = 85;
    }

    rgb->r = rgb->b * 3;
    rgb->g = rgb->b * 2;
}

ADDRESS(0x80018f04, 0x44)
void mesh_gt4_tint_b(CVECTOR *rgb) {
    if (rgb->r > 85) {
        rgb->r = 85;
    }

    rgb->b = rgb->r * 3;
    rgb->g = rgb->r * 3;
}

ADDRESS(0x80018f48, 0x38c)
void mesh_draw_gt4(int count, MeshFaceGT4 *face, u_long *ot, int flags) {
    ScratchPad *sp = SCRATCHPAD;
    u_long *start;
    void (*tint)(CVECTOR *);
    MeshVertex *v0;
    MeshVertex *v1;
    MeshVertex *v2;
    MeshVertex *v3;
    POLY_GT4 *p;
    int t;
    MeshFaceGT4 *next;
    short z;

    tint = 0;
    start = sp->prim;
    sp->face_count += count;
    if (MESH_MODE & MESH_TINT_A) {
        tint = mesh_gt4_tint_a;
    } else if (MESH_MODE & MESH_TINT_B) {
        tint = mesh_gt4_tint_b;
    }

    while ((t = count, count = count - 1, t)) {
        v0 = (MeshVertex *)(sp->vertices + face->i0);
        v1 = (MeshVertex *)(sp->vertices + face->i1);
        v2 = (MeshVertex *)(sp->vertices + face->i2);
        gte_ldsxy3(*(u_long *)&v0->sxy, *(u_long *)&v1->sxy, *(u_long *)&v2->sxy);
        next = face + 1;
        gte_nclip();
        sp->rgb.cd = face->code | ((flags & 2) | 0x3c);
        gte_stopz(&sp->opz);
        if (sp->opz > 0) {
            v3 = (MeshVertex *)(sp->vertices + face->i3);
            z = ((v0->z + v1->z + v2->z + v3->z) >> 7) + face->depth_bias;
            if (z < sp->far_z && z > sp->near_z) {
                p = (POLY_GT4 *)sp->prim;
                sp->prim = (u_long *)(p + 1);
                gte_stsxy3_gt4(p);
                gte_ldv3(sp->normals + face->n0, sp->normals + face->n1, sp->normals + face->n2);
                *(u_long *)&p->x3 = *(u_long *)&v3->sxy;
                gte_ldrgb(&sp->rgb);
                *(u_long *)&p->u0 = face->uv0_clut;
                gte_lddp((v0->p + v1->p + v2->p + v3->p) >> 2);
                *(u_long *)&p->u1 = face->uv1_tpage | (flags & 0x600000);
                gte_ncdt_b();
                *(u_short *)&p->u2 = face->uv2;
                gte_strgb3(&p->r0, &p->r1, &p->r2);
                gte_ldv0(sp->normals + face->n3);
                gte_ldrgb(&sp->rgb);
                gte_lddp(v0->p);
                *(u_short *)&p->u3 = face->uv3;
                gte_ncds_b();
                mesh_add_prim(ot + z, p, 12);
                gte_strgb(&p->r3);
                if (MESH_MODE & (MESH_TINT_A | MESH_TINT_B)) {
                    tint((CVECTOR *)&p->r0);
                    tint((CVECTOR *)&p->r1);
                    tint((CVECTOR *)&p->r2);
                    tint((CVECTOR *)&p->r3);
                }
            }
        }

        face = next;
    }

    sp->faces = (u8 *)face;
    /* 12 words per primitive, although a POLY_GT4 is 13. */
    sp->prim_count.count +=
            (sp->prim - start) / 12; /* 12, not WORD_COUNT(POLY_GT4) = 13: retail's count */
}

ADDRESS(0x800192d4, 0x1f0)
void mesh_draw_part(u_short part, u_int flags) {
    ScratchPad *sp = SCRATCHPAD;
    int mode;

    mode = (flags >> 1) & 2;
    mode |= (flags & 3) << 21;
    sp->header = MODEL_PARTS(sp->model) + part;
    sp->normals = sp->model + MODEL_HEADER_SIZE + sp->header->normals;
    if (MESH_MODE & MESH_TINT_A) {
        if (MESH_MODE & MESH_TINT_SLOW) {
            sp->rgb.r = sp->rgb.g = sp->rgb.b = -120 - (MESH_TINT_LEVEL >> 13);
        } else {
            sp->rgb.r = sp->rgb.g = sp->rgb.b = -96 - (MESH_TINT_LEVEL >> 11);
        }
    } else {
        sp->rgb.r = sp->rgb.g = sp->rgb.b = 128;
    }

    if (MESH_MODE & MESH_TINT_A) {
        gte_SetFarColor(6, 4, 2);
    } else if (MESH_MODE & MESH_TINT_B) {
        gte_SetFarColor(2, 6, 6);
    } else {
        gte_SetFarColor(5, 5, 5);
    }

    sp->faces = sp->model + MODEL_HEADER_SIZE + sp->header->faces;
    mesh_draw_ft3(sp->header->n_ft3, (MeshFaceFT3 *)sp->faces, sp->ot, mode);
    mesh_draw_ft4(sp->header->n_ft4, (MeshFaceFT4 *)sp->faces, sp->ot, mode);
    mesh_draw_gt3(sp->header->n_gt3, (MeshFaceGT3 *)sp->faces, sp->ot, mode);
    mesh_draw_gt4(sp->header->n_gt4, (MeshFaceGT4 *)sp->faces, sp->ot, mode);
    KF_PORT_HOOK(mesh_draw_part, part, flags);
}
