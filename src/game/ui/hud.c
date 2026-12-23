/*
 * The HUD: sprite and rectangle records drawn through their draw modes, the
 * four-digit number displays, the per-frame HUD update and the damage number
 * queue. NEW_PRIM comes from <game/ui/prim_local.h>.
 * Part of ST.EXE object st.render (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <game/ui/hud.h>
#include <game/ui/prim_local.h>

#define HUD_END 0xff
/* A record whose width is HUD_SPRITE_SIZE is drawn at its texture size. */
#define HUD_SPRITE_SIZE 0xff
#define HUD_OPAQUE 0xff

/* A sprite at its texture size, behind its draw mode. */
ADDRESS(0x80025c24, 0x1dc)

#ifndef __cplusplus
void hud_draw_sprite(rec, abr, color) StHudSprite *rec;
u16 abr;
CVECTOR *color;
#else
/* C++ has no old-style definitions: its view takes the promoted types
 * (C keeps the old-style form, which retail's register allocation needs). */
void hud_draw_sprite(StHudSprite *rec, int abr, CVECTOR *color)
#endif

{
    StPacketBuffer *buf;
    DR_MODE *mode;
    SPRT *p;

    NEW_PRIM(buf, mode, DR_MODE);
    NEW_PRIM(buf, p, SPRT);
    p->x0 = rec->r.x;
    p->y0 = rec->r.y;
    p->clut = rec->clut;
    p->u0 = rec->u;
    p->v0 = rec->v;
    p->w = rec->uw;
    p->h = rec->vh;
    p->r0 = color->r;
    p->g0 = color->g;
    p->b0 = color->b;
    setSprt(p);
    if (abr != HUD_OPAQUE) {
        SetDrawMode(mode, 0, 1, rec->tpage | (abr & 3) << 5, NULL);
        setSemiTrans(p, 1);
    } else {
        SetDrawMode(mode, 0, 1, rec->tpage, NULL);
        setSemiTrans(p, 0);
    }

    AddPrim(world_state.ot_cur + rec->otz, p);
    AddPrim(world_state.ot_cur + rec->otz, mode);
    world_state.prim_count += 2;
}

/* A sprite scaled to its rectangle. */
ADDRESS(0x80025e00, 0x220)

#ifndef __cplusplus
void hud_draw_sprite_scaled(rec, abr, color) StHudSprite *rec;
u16 abr;
CVECTOR *color;
#else
/* C++ has no old-style definitions: its view takes the promoted types
 * (C keeps the old-style form, which retail's register allocation needs). */
void hud_draw_sprite_scaled(StHudSprite *rec, int abr, CVECTOR *color)
#endif

{
    StPacketBuffer *buf;
    POLY_FT4 *p;

    NEW_PRIM(buf, p, POLY_FT4);
    p->x0 = rec->r.x;
    p->y0 = rec->r.y;
    p->x1 = rec->r.x + rec->r.w;
    p->y1 = rec->r.y;
    p->x2 = rec->r.x;
    p->y2 = rec->r.y + rec->r.h;
    p->x3 = rec->r.x + rec->r.w;
    p->y3 = rec->r.y + rec->r.h;
    p->clut = rec->clut;
    p->u0 = rec->u;
    p->v0 = rec->v;
    p->u1 = rec->u + rec->uw;
    p->v1 = rec->v;
    p->u2 = rec->u;
    p->v2 = rec->v + rec->vh;
    p->u3 = rec->u + rec->uw;
    p->v3 = rec->v + rec->vh;
    p->r0 = color->r;
    p->g0 = color->g;
    p->b0 = color->b;
    setPolyFT4(p);
    if (abr != HUD_OPAQUE) {
        p->tpage = rec->tpage | (abr & 3) << 5;
        setSemiTrans(p, 1);
    } else {
        p->tpage = rec->tpage;
        setSemiTrans(p, 0);
    }

    AddPrim(world_state.ot_cur + rec->otz, p);
    world_state.prim_count++;
}

/* An untextured rectangle, behind its draw mode. */
ADDRESS(0x80026020, 0x208)

#ifndef __cplusplus
void hud_draw_rect(rec, abr, color) StHudSprite *rec;
u16 abr;
CVECTOR *color;
#else
/* C++ has no old-style definitions: its view takes the promoted types
 * (C keeps the old-style form, which retail's register allocation needs). */
void hud_draw_rect(StHudSprite *rec, int abr, CVECTOR *color)
#endif

{
    StPacketBuffer *buf;
    DR_MODE *mode;
    POLY_F4 *p;

    NEW_PRIM(buf, mode, DR_MODE);
    NEW_PRIM(buf, p, POLY_F4);
    p->x0 = rec->r.x;
    p->y0 = rec->r.y;
    p->x1 = rec->r.x + rec->r.w;
    p->y1 = rec->r.y;
    p->x2 = rec->r.x;
    p->y2 = rec->r.y + rec->r.h;
    p->x3 = rec->r.x + rec->r.w;
    p->y3 = rec->r.y + rec->r.h;
    p->r0 = color->r;
    p->g0 = color->g;
    p->b0 = color->b;
    setPolyF4(p);
    if (abr != HUD_OPAQUE) {
        SetDrawMode(mode, 0, 1, rec->tpage | (abr & 3) << 5, NULL);
        setSemiTrans(p, 1);
    } else {
        SetDrawMode(mode, 0, 1, rec->tpage, NULL);
        setSemiTrans(p, 0);
    }

    AddPrim(world_state.ot_cur + rec->otz, p);
    AddPrim(world_state.ot_cur + rec->otz, mode);
    world_state.prim_count += 2;
}

/*
 * Shows `value` (at most 9999) in the four digit records from `first`:
 * leading zeros are hidden and each digit picks its glyph `width` texels
 * apart from u = 96.
 */
ADDRESS(0x80026228, 0x2e0)
void hud_set_number(int value, int first, u8 width) {
    short n;
    short d;
    int third;

    n = 9999;
    if (value < 10000) {
        n = value;
    }

    if (n < 10) {
        hud_sprites[first].flags = 0;
        hud_sprites[first + 1].flags = 0;
        hud_sprites[first + 2].flags = 0;
        hud_sprites[first + 3].flags |= 1;
    } else if (n < 100) {
        hud_sprites[first].flags = 0;
        hud_sprites[first + 1].flags = 0;
        hud_sprites[first + 2].flags |= 1;
        hud_sprites[first + 3].flags |= 1;
    } else if (n < 1000) {
        hud_sprites[first].flags = 0;
        hud_sprites[first + 1].flags |= 1;
        hud_sprites[first + 2].flags |= 1;
        hud_sprites[first + 3].flags |= 1;
    } else {
        hud_sprites[first].flags |= 1;
        hud_sprites[first + 1].flags |= 1;
        hud_sprites[first + 2].flags |= 1;
        hud_sprites[first + 3].flags |= 1;
    }

    d = n / 1000;
    n -= d * 1000;
    hud_sprites[first].u = d * width + 96;
    d = n / 100;
    n -= d * 100;
    hud_sprites[first + 1].u = d * width + 96;
    d = n / 10;
    third = first + 2;
    n -= d * 10;
    hud_sprites[third].u = d * width + 96;
    hud_sprites[first + 3].u = n * width + 96;
}

ADDRESS(0x80026508, 0x45c)
void hud_update(void) {
    if (viewer.hp != viewer.hud_hp || viewer.mp != viewer.hud_mp) {
        viewer.hud_redraw = 2;
        viewer.hud_hp = viewer.hp;
        viewer.hud_mp = viewer.mp;
    }

    if (viewer.hud_redraw != 0) {
        if (viewer.hud_redraw == 2) {
            hud_sprites[23].flags = HUD_END;
            hud_sprites[0].flags |= 1;
            hud_sprites[1].flags |= 1;
            hud_sprites[2].flags |= 2;
            hud_sprites[3].flags |= 2;
            hud_sprites[13].flags |= 1;
            hud_set_number(viewer.hp, 14, 16);
            hud_set_number(viewer.mp, 19, 16);
            viewer.hud_redraw = 0;
        }
    }

    {
        Viewer *v = &viewer;

        if (v->hud_redraw == 0) {
            hud_sprites[0].r.w = v->weapon_gauge * 112 / 5120;
            hud_sprites[1].r.w = v->magic_gauge * 112 / 5120;
            hud_sprites[1].r.x = 307 - hud_sprites[1].r.w;
        }

        if (v->status_flags & STATUS_POISON) {
            hud_sprites[4].flags = 1;
            if (v->status_flags & STATUS_POISON_3) {
                hud_sprites[4].flags = 9;
            } else if (v->status_flags & STATUS_POISON_2) {
                hud_sprites[4].flags = 5;
            }
        } else {
            hud_sprites[4].flags = 0;
        }
    }
    if (viewer.status_flags & STATUS_PARALYZE) {
        hud_sprites[7].flags = 1;
        if (viewer.status_flags & STATUS_PARALYZE_2) {
            hud_sprites[7].flags = 9;
        }
    } else {
        hud_sprites[7].flags = 0;
    }

    if (viewer.status_flags & STATUS_DARK) {
        hud_sprites[9].flags = 1;
        if (viewer.status_flags & 0x40) {
            hud_sprites[9].flags = 9;
        }
    } else {
        hud_sprites[9].flags = 0;
    }

    if (viewer.status_flags & STATUS_SLOW) {
        hud_sprites[11].flags |= 1;
    } else {
        hud_sprites[11].flags = 0;
    }

    if (viewer.status_flags & STATUS_CURSED) {
        hud_sprites[12].flags |= 1;
    } else {
        hud_sprites[12].flags = 0;
    }

    if (viewer.timers.words[5] == 0) {
        hud_sprites[37].flags = 0;
    } else {
        hud_sprites[37].flags |= 1;
    }

    if (viewer.timers.words[12] == 0) {
        hud_sprites[38].flags = 0;
    } else {
        hud_sprites[38].flags |= 1;
    }

    if (viewer.timers.words[7] == 0) {
        hud_sprites[39].flags = 0;
    } else {
        hud_sprites[39].flags |= 1;
    }

    if (viewer.timers.words[8] == 0) {
        hud_sprites[40].flags = 0;
    } else {
        hud_sprites[40].flags |= 1;
    }

    if (viewer.timers.words[9] == 0) {
        hud_sprites[41].flags = 0;
    } else {
        hud_sprites[41].flags |= 1;
    }

    if (viewer.timers.words[10] == 0) {
        hud_sprites[42].flags = 0;
    } else {
        hud_sprites[42].flags |= 1;
    }

    if (viewer.timers.words[11] == 0) {
        hud_sprites[43].flags = 0;
    } else {
        hud_sprites[43].flags |= 1;
    }

    if (viewer.status_flags & STATUS_DURABILITY_WARNING) {
        hud_sprites[44].flags |= 1;
    } else {
        hud_sprites[44].flags = 0;
    }
}

/* Draws the HUD records from `first` up to the next end marker. */
ADDRESS(0x80026964, 0x124)
void hud_draw_records(u8 first) {
    CVECTOR color = { 96, 96, 96, 0 };
    StHudSprite *rec;

    KF_PORT_SKIP(hud_records);
    for (rec = &hud_sprites[first]; rec->flags != HUD_END; rec++) {
        if (rec->flags & 1) {
            if (rec->flags & 4) {
                color.b = 0;
            } else if (rec->flags & 8) {
                color.g = 0;
                color.b = 0;
            } else {
                color.g = 96;
                color.b = 96;
            }

            if ((u16)rec->r.w != HUD_SPRITE_SIZE) {
                hud_draw_sprite_scaled(rec, rec->abr, &color);
            } else {
                hud_draw_sprite(rec, rec->abr, &color);
            }
        } else if (rec->flags & 2) {
            hud_draw_rect(rec, rec->abr, &color);
        }
    }
}

/* Queues `value` in a free one of the five HUD number slots for 60 frames. */
ADDRESS(0x80026a88, 0x74)
void hud_queue_damage_number(short value) {
    int i;

    if (value != -1 && game_settings.show_status != 0) {
        for (i = 4; i != -1; i--) {
            if (viewer.damage_number_timers[i] == 0) {
                viewer.damage_number_timers[i] = 60;
                viewer.damage_numbers[i] = value;
                break;
            }
        }
    }
}
