/*
 * 2D drawing for the menus: rectangle outlines and fills, images, draw modes,
 * gouraud quads and gradients, arrows, panels and windows, and the menu
 * backgrounds (high and low resolution).
 * Part of VS.EXE object vs.ui (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/abi.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <versus/core/data.h>
#include <versus/menu/menu.h>
#include <versus/save/card.h>
#include <versus/ui/ui.h>
#include <game/model/mesh.h>
#include <versus/ui/prim_local.h>

/* The body of a flat rectangle: the code (semi-transparent when `semi` is
 * 1), the tag linked in front of the ordering table's head, the corners
 * and the colour. */
#define FILL_F4(p, semi, x0, y0, x1, y1, x2, y2, x3, y3, color) \
    (p)->code = (semi) == 1 ? 0x2a : 0x28;                      \
    mesh_set_tag(vs_gfx_state.ot_cur, p, 5);                    \
    setXY4(p, x0, y0, x1, y1, x2, y2, x3, y3);                  \
    setRGB0(p, (color)->r, (color)->g, (color)->b);             \
    mesh_set_ot(vs_gfx_state.ot_cur, p)

/* FILL_F4 over the rectangle with top left (x, y), width w and height h. */
#define FILL_RECT_F4(p, semi, x, y, w, h, color) \
    FILL_F4(p, semi, x, y, (x) + (w), y, x, (y) + (h), (x) + (w), (y) + (h), color)

/* Draws a rectangle outline: bars `border & 0xff` high at the top and
 * bottom and `border >> 8` wide at the sides. */
ADDRESS(0x8001de8c, 0x54c)
void ui_draw_rect_outline(RECT *r, CVECTOR *color, u16 border, u16 semi) {
    POLY_F4 *p;
    StPacketBuffer *buf;
    short w = border >> 8;
    short h = border & 0xff;

    NEW_PRIM(buf, p, POLY_F4);
    FILL_RECT_F4(p, semi, r->x, r->y, r->w, h, color);
    NEW_PRIM(buf, p, POLY_F4);
    FILL_RECT_F4(p, semi, r->x, r->y + r->h - h, r->w, h, color);
    NEW_PRIM(buf, p, POLY_F4);
    FILL_RECT_F4(p, semi, r->x, r->y + h, w, r->h - h * 2, color);
    NEW_PRIM(buf, p, POLY_F4);
    FILL_RECT_F4(p, semi, r->x + r->w - w, r->y + h, w, r->h - h * 2, color);
}

/*
 * Takes the next primitive from the current packet buffer, or returns once
 * the buffer has overflowed (the cursor is advanced first). A statement
 * sequence, as ST.EXE's NEW_PRIM.
 */

/* Fills a rectangle (semi-transparent when `semi` is 1). */
ADDRESS(0x8001e3d8, 0x158)
void ui_fill_rect(RECT *r, CVECTOR *color, u16 semi) {
    POLY_F4 *p;
    StPacketBuffer *buf;

    NEW_PRIM(buf, p, POLY_F4);
    FILL_F4(p, semi, r->x, r->y, r->x + r->w, r->y, r->x, r->y + r->h, r->x + r->w, r->y + r->h,
            color);
}

/*
 * Draws the texture rectangle `tex` over `r` with CLUT `clut`, tinted by
 * `color` (grey when NULL); `mode` as ST.EXE's ui_draw_image, plus bit 8: twice the
 * texture width.
 */
ADDRESS(0x8001e530, 0x360)
void ui_draw_image(RECT *r, DVECTOR *tex, DVECTOR *clut, CVECTOR *color, int mode) {
    POLY_FT4 *p;
    StPacketBuffer *buf;
    int semi = mode & 1;
    int abr = (mode >> 1) & 3;
    int tp = (mode >> 3) & 3;
    int flip = (mode >> 5) & 3;
    int wide = (mode >> 8) & 1;
    short tx, ty;
    u8 u0, v0, u1, v1;

    NEW_PRIM(buf, p, POLY_FT4);
    tx = tex->vx & 0xffc0;
    ty = tex->vy & 0xff00;
    u0 = tex->vx & 0x3f;
    v0 = tex->vy;
    if (tp == 0) {
        if (u0 < 64) {
            u0 *= 4;
        } else {
            u0 = 255;
        }
    } else if (tp == 1) {
        if (u0 < 128) {
            u0 *= 2;
        } else {
            u0 = 255;
        }
    }

    u1 = 255;
    if (u0 + r->w < 256) {
        if (wide) {
            u1 = u0 + r->w * 2;
        } else {
            u1 = u0 + r->w;
        }
    }

    v1 = 255;
    if (v0 + r->h < 256) {
        v1 = v0 + r->h;
    }

    p->tpage = GetTPage(tp, abr, tx, ty);
    p->clut = GetClut(KF_NULL_READ(clut)->vx, KF_NULL_READ(clut)->vy);
    if (color == NULL) {
        setRGB0(p, 128, 128, 128);
    } else {
        setRGB0(p, color->r, color->g, color->b);
    }

    mesh_set_tag(vs_gfx_state.ot_cur, p, 9);
    setXY4(p, r->x, r->y, r->x + r->w, r->y, r->x, r->y + r->h, r->x + r->w, r->y + r->h);
    if (flip == 1) {
        setUV4(p, u1 - 1, v0, u0 - 1, v0, u1 - 1, v1, u0 - 1, v1);
    } else if (flip == 2) {
        setUV4(p, u0, v1 - 1, u1, v1 - 1, u0, v0 - 1, u1, v0 - 1);
    } else {
        setUV4(p, u0, v0, u1, v0, u0, v1, u1, v1);
    }

    p->code = semi ? 0x2e : 0x2c;
    mesh_set_ot(vs_gfx_state.ot_cur, p);
}

/* Adds a draw-mode primitive selecting the texture page at (x, y) with
 * blend rate `abr`. */
ADDRESS(0x8001e890, 0xe8)
void ui_add_draw_mode(int abr, int x, int y) {
    DR_MODE *p;
    StPacketBuffer *buf;

    NEW_PRIM(buf, p, DR_MODE);
    SetDrawMode(p, 0, 0, GetTPage(0, abr, x, y), NULL);
    addPrim(vs_gfx_state.ot_cur, p);
}

/* Draws a Gouraud quad: corner positions and colours in setXY4 order. */
ADDRESS(0x8001e978, 0x1a0)
void ui_draw_gouraud_quad(DVECTOR *xy, CVECTOR *rgb, int semi) {
    StPacketBuffer *buf;
    POLY_G4 *p;

    NEW_PRIM(buf, p, POLY_G4);
    mesh_set_tag(vs_gfx_state.ot_cur, p, 8);
    setRGB0(p, rgb[0].r, rgb[0].g, rgb[0].b);
    setRGB1(p, rgb[1].r, rgb[1].g, rgb[1].b);
    setRGB2(p, rgb[2].r, rgb[2].g, rgb[2].b);
    setRGB3(p, rgb[3].r, rgb[3].g, rgb[3].b);
    setXY4(p, xy[0].vx, xy[0].vy, xy[1].vx, xy[1].vy, xy[2].vx, xy[2].vy, xy[3].vx, xy[3].vy);
    p->code = semi == 0 ? 0x38 : 0x3a;
    mesh_set_ot(vs_gfx_state.ot_cur, p);
}

/*
 * Takes the next primitive from the current packet buffer, or returns once
 * the buffer has overflowed (the cursor is advanced first).
 */

/* Fills `r` with a vertical gradient from `edge` at the top and bottom to
 * `mid` across the middle. */
ADDRESS(0x8001eb18, 0x3dc)
void ui_fill_rect_gradient(RECT *r, CVECTOR *mid, CVECTOR *edge, int semi) {
    StPacketBuffer *buf;
    StPacketBuffer *lower;
    POLY_G4 *p;
    RECT b;

    b = *r;
    b.h = b.h >> 1;
    NEW_PRIM(buf, p, POLY_G4);
    p->code = semi == 0 ? 0x38 : 0x3a;
    mesh_set_tag(vs_gfx_state.ot_cur, p, 8);
    setRGB0(p, edge->r, edge->g, edge->b);
    setRGB1(p, edge->r, edge->g, edge->b);
    setRGB2(p, mid->r, mid->g, mid->b);
    setRGB3(p, mid->r, mid->g, mid->b);
    setXY4(p, b.x, b.y, b.x + b.w, b.y, b.x, b.y + b.h, b.x + b.w, b.y + b.h);
    mesh_set_ot(vs_gfx_state.ot_cur, p);
    b = *r;
    b.h = b.h >> 1;
    b.y += b.h;
    NEW_PRIM(lower, p, POLY_G4);
    p->code = semi == 0 ? 0x38 : 0x3a;
    mesh_set_tag(vs_gfx_state.ot_cur, p, 8);
    setRGB0(p, mid->r, mid->g, mid->b);
    setRGB1(p, mid->r, mid->g, mid->b);
    setRGB2(p, edge->r, edge->g, edge->b);
    setRGB3(p, edge->r, edge->g, edge->b);
    setXY4(p, b.x, b.y, b.x + b.w, b.y, b.x, b.y + b.h, b.x + b.w, b.y + b.h);
    mesh_set_ot(vs_gfx_state.ot_cur, p);
}

/* Draws a triangle filling `r` that points along `dir` (0, 1024, 2048 or
 * 3072), over a copy offset by one pixel. */
ADDRESS(0x8001eef4, 0x348)
void ui_draw_arrow(RECT *r, CVECTOR *color, u16 dir) {
    short x0 = 0, x1 = 0, x2 = 0, y0 = 0, y1 = 0, y2 = 0;
    StPacketBuffer *buf;
    POLY_F3 *p;

    switch (dir) {
    case 0:
        x0 = r->x - r->h / 2;
        x1 = r->x + r->h / 2;
        x2 = x0;
        y0 = r->y - r->w / 2;
        y1 = r->y;
        y2 = y1 + r->w / 2;
        break;
    case 1024:
        x0 = r->x - r->w / 2;
        x1 = r->x;
        x2 = x1 + r->w / 2;
        y0 = r->y - r->h / 2;
        y1 = r->y + r->h / 2;
        y2 = y0;
        break;
    case 2048:
        x0 = r->x + r->h / 2;
        x1 = r->x - r->h / 2;
        x2 = x0;
        y0 = r->y - r->w / 2;
        y1 = r->y;
        y2 = y1 + r->w / 2;
        break;
    case 3072:
        x0 = r->x - r->w / 2;
        x1 = r->x;
        x2 = x1 + r->w / 2;
        y0 = r->y + r->h / 2;
        y1 = r->y - r->h / 2;
        y2 = y0;
        break;
    }

    NEW_PRIM(buf, p, POLY_F3);
    setlen(p, 4);
    setcode(p, 0x22);
    setXY3(p, x0, y0, x1, y1, x2, y2);
    setRGB0(p, color->r, color->g, color->b);
    addPrim(vs_gfx_state.ot_cur, p);
    NEW_PRIM(buf, p, POLY_F3);
    setlen(p, 4);
    setcode(p, 0x22);
    setXY3(p, x0 + 1, y0 + 1, x1 + 1, y1 + 1, x2 + 1, y2 + 1);
    setRGB0(p, color->r, color->g, color->b);
    addPrim(vs_gfx_state.ot_cur, p);
}

/* Draws a menu panel: a dark fill over a lighter border, both blended. */
ADDRESS(0x8001f23c, 0xd0)
void ui_draw_panel(int x, int y, int w, int h) {
    VS_MENU_SCRATCH->border_color.g = 80;
    VS_MENU_SCRATCH->border_color.r = 80;
    VS_MENU_SCRATCH->border_color.b = 96;
    VS_MENU_SCRATCH->fill_color.g = 40;
    VS_MENU_SCRATCH->fill_color.r = 40;
    VS_MENU_SCRATCH->rect.x = x;
    VS_MENU_SCRATCH->rect.y = y;
    VS_MENU_SCRATCH->rect.w = w;
    VS_MENU_SCRATCH->rect.h = h;
    VS_MENU_SCRATCH->fill_color.b = 48;
    VS_MENU_SCRATCH->inner_rect.x = x + 2;
    VS_MENU_SCRATCH->inner_rect.y = y + 1;
    VS_MENU_SCRATCH->inner_rect.w = w - 4;
    VS_MENU_SCRATCH->inner_rect.h = h - 2;
    ui_fill_rect(&VS_MENU_SCRATCH->inner_rect, &VS_MENU_SCRATCH->fill_color, 1);
    ui_add_draw_mode(2, 0, 0);
    ui_fill_rect(&VS_MENU_SCRATCH->rect, &VS_MENU_SCRATCH->border_color, 1);
    ui_add_draw_mode(0, 0, 0);
}

/* ui_draw_image modes: a semi-transparent tile, flipped. */
#define TILE (1)
#define TILE_HFLIP (1 | 1 << 5)
#define TILE_VFLIP (1 | 2 << 5)

/*
 * Draws a window frame from 16x16 tiles of the menu texture page: corners,
 * edges, an inner bevel and the filled middle.
 */
ADDRESS(0x8001f30c, 0x51c)
void ui_draw_window(short x, short y, short w, short h) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    int rows, columns;

    sp->rect.w = 16;
    sp->rect.h = 16;
    sp->clut_pos.vx = 544;
    sp->clut_pos.vy = 504;
    sp->tex_pos.vx = 612;
    sp->rect.x = x;
    sp->rect.y = y;
    sp->tex_pos.vy = 400;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE);
    sp->rect.y = y + h - 16;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE_VFLIP);
    sp->rect.x = x + w - 16;
    sp->rect.y = y;
    sp->tex_pos.vx = 620;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE);
    sp->rect.y = y + h - 16;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE_VFLIP);
    sp->rect.x = x;
    sp->rect.y = y + 16;
    sp->tex_pos.vx = 604;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE);
    sp->rect.y = y + h - 32;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE_VFLIP);
    sp->rect.x = x + w - 16;
    sp->rect.y = y + 16;
    sp->tex_pos.vx = 596;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE);
    sp->rect.y = y + h - 32;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE_VFLIP);
    sp->rect.y = y + 32;
    sp->rect.x = x;
    sp->tex_pos.vx = 624;
    rows = h / 16 - 4;
    while (rows--) {
        sp->rect.x = x;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE_HFLIP);
        sp->rect.x = x + w - 16;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE);
        sp->rect.y += 16;
    }

    sp->rect.x = x + 16;
    sp->tex_pos.vx = 616;
    columns = w / 16 - 2;
    while (columns--) {
        sp->rect.y = y;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE);
        sp->rect.y = y + h - 16;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE_VFLIP);
        sp->rect.x += 16;
    }

    sp->rect.x = x + 16;
    sp->tex_pos.vx = 608;
    columns = w / 16 - 2;
    while (columns--) {
        sp->rect.y = y + 16;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE);
        sp->rect.y = y + h - 32;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE_VFLIP);
        sp->rect.x += 16;
    }

    sp->rect.y = y + 32;
    sp->tex_pos.vx = 600;
    rows = h / 16 - 4;
    while (rows--) {
        sp->rect.x = x + 16;
        columns = w / 16 - 2;
        while (columns--) {
            ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE);
            sp->rect.x += 16;
        }

        sp->rect.y += 16;
    }
}

ADDRESS(0x8001f828, 0x9c)
void menu_draw_background(void) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    int n;

    sp->image_rect.w = 128;
    sp->image_rect.h = 240;
    sp->tex_pos.vx = 768;
    sp->image_rect.y = 0;
    sp->image_rect.x = 0;
    sp->tex_pos.vy = 256;
    n = 5;
    while (n--) {
        ui_draw_image(&sp->image_rect, &sp->tex_pos, 0, 0, 16);
        sp->image_rect.x += 128;
    }
}

/* As menu_draw_background, three strips wide. */
ADDRESS(0x8001f8c4, 0x9c)
void menu_draw_background_lowres(void) {
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    int n;

    sp->image_rect.w = 128;
    sp->image_rect.h = 240;
    sp->tex_pos.vx = 768;
    sp->image_rect.y = 0;
    sp->image_rect.x = 0;
    sp->tex_pos.vy = 256;
    n = 3;
    while (n--) {
        ui_draw_image(&sp->image_rect, &sp->tex_pos, 0, 0, 16);
        sp->image_rect.x += 128;
    }
}
