/*
 * Texture animation: per-area slots that animate a VRAM rectangle, stepping
 * through frames stacked below it or rotating its CLUT colours, advanced once
 * a frame by texanim_update.
 * Part of ST.EXE object st.render (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <kf/lib/abi.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/core/data.h>
#include <game/gfx/gfx.h>

#define TEXANIM_FREE 255
/* Slot area that is active everywhere. */
#define TEXANIM_ANY_AREA 255

ADDRESS(0x80016878, 0x2c)
void texanim_clear_all(void) {
    StTexAnim *slot = world_state.texanim;
    int i = ST_TEXANIM_SLOTS;

    while (i--) {
        slot->type = TEXANIM_FREE;
        slot++;
    }
}

ADDRESS(0x800168a4, 0x3c)
StTexAnim *texanim_find_free(void) {
    StTexAnim *slot = world_state.texanim;
    int i;

    for (i = ST_TEXANIM_SLOTS; i != 0; i--, slot++) {
        if (slot->type == TEXANIM_FREE) {
            goto found;
        }
    }

    return 0;
found:

    return slot;
}

/*
 * Returns no value although it is not void: retail keeps v0 live to the
 * exit, which decides the delay slot of the switch's range branch.
 */
ADDRESS(0x800168e0, 0x134)
int texanim_start(RECT *rect, int period, int step, int type, short area) {
    StTexAnim *slot = texanim_find_free();
    RECT unused;

    if (slot != 0) {
        slot->type = type;
        slot->phase = 0;
        slot->area = area;
        slot->period = period;
        slot->step = step;
        slot->countdown = 0;
        slot->dst = slot->src = *rect;
        switch (type) {
        case 1:
        case 2:
        case 6:
        case 33:
        case 34:
            slot->src.x += slot->src.w >> 2;
            slot->dst.w = slot->dst.w >> 2;
            slot->src.w = slot->src.w >> 2;
            break;
        case 49:
            StoreImage(&slot->src, (u_long *)texanim_clut_buffer);
            break;
        }
    }

    KF_END_WITHOUT_RETURN();
}

ADDRESS(0x80016a14, 0x5a4)
void texanim_update(void) {
    StTexAnim *slot;
    RECT r;
    int i;
    int x, y, offset;
    u16 first;

    for (slot = world_state.texanim, i = ST_TEXANIM_SLOTS; i--;) {
        if (slot->area == area_state.area || slot->area == TEXANIM_ANY_AREA) {
            if (slot->countdown == 0) {
                r = slot->src;
                slot->countdown = slot->period;
                switch (slot->type) {
                case 1 ... 5:
                    /* Scroll vertically. */
                    slot->phase += slot->step;
                    if (slot->phase >= slot->src.h) {
                        slot->phase -= slot->src.h;
                    }

                    x = slot->dst.x;
                    y = slot->dst.y + slot->phase;
                    r.h = slot->src.h - slot->phase;
                    MoveImage(&r, x, y);
                    if (slot->phase) {
                        y = slot->dst.y;
                        r.y = slot->src.y + r.h;
                        r.h = slot->phase;
                        MoveImage(&r, x, y);
                    }

                    break;
                case 6 ... 9: {
                    short row_phase, row_count;

                    /* Scroll each row horizontally, one more pixel per row. */
                    slot->phase += slot->step;
                    if (slot->phase >= slot->src.w) {
                        slot->phase -= slot->src.w;
                    }

                    row_count = slot->src.h;
                    r.h = 1;
                    row_phase = slot->phase;
                    y = slot->dst.y;
                    for (; row_count--;) {
                        if (row_phase >= slot->src.w) {
                            row_phase -= slot->src.w;
                        }

                        x = slot->dst.x + row_phase;
                        r.x = slot->src.x;
                        r.w = slot->src.w - row_phase;
                        MoveImage(&r, x, y);
                        if (row_phase) {
                            x = slot->dst.x;
                            r.x = slot->src.x + r.w;
                            r.w = row_phase;
                            MoveImage(&r, x, y);
                        }

                        y++;
                        row_phase++;
                        r.y++;
                    }

                    break;
                }
                case 33 ... 37: {
                    short column_phase, column_count;

                    /* Wave each column vertically. */
                    slot->phase += slot->step;
                    if (slot->phase >= slot->src.h) {
                        slot->phase -= slot->src.h;
                    }

                    column_count = slot->src.w;
                    r.w = 1;
                    column_phase = slot->phase;
                    x = slot->dst.x;
                    for (; column_count--;) {
                        offset = slot->src.h / 2 +
                                 slot->src.h / 4 * rsin(4096 / slot->src.w * column_phase) / 4096;
                        if (offset >= slot->src.h) {
                            offset -= slot->src.h;
                        }

                        y = slot->dst.y + offset;
                        r.y = slot->src.y;
                        r.h = slot->src.h - offset;
                        MoveImage(&r, x, y);
                        if (offset) {
                            y = slot->dst.y;
                            r.y = slot->src.y + r.h;
                            r.h = offset;
                            MoveImage(&r, x, y);
                        }

                        x++;
                        column_phase++;
                        r.x++;
                    }

                    break;
                }
                case 17 ... 20:
                    /* Step through frames stacked below the source. */
                    if (++slot->phase >= slot->step) {
                        slot->phase = 0;
                        LoadImage(&r, (u_long *)texanim_clut_buffer);
                    } else {
                        r.y += slot->phase * slot->src.h;
                        MoveImage(&r, slot->dst.x, slot->dst.y);
                    }

                    break;
                case 49:
                    /* Entry zero is fixed; rotate the fourteen following colours. */
                    {
                        u16 *colors = &texanim_clut_buffer[1];

                        first = colors[0];
                        colors[0] = colors[1];
                        colors[1] = colors[2];
                        colors[2] = colors[3];
                        colors[3] = colors[4];
                        colors[4] = colors[5];
                        colors[5] = colors[6];
                        colors[6] = colors[7];
                        colors[7] = colors[8];
                        colors[8] = colors[9];
                        colors[9] = colors[10];
                        colors[10] = colors[11];
                        colors[11] = colors[12];
                        colors[12] = colors[13];
                        colors[13] = first;
                        LoadImage(&r, (u_long *)(colors - 1));
                    }
                    break;
                case TEXANIM_FREE:
                    break;
                }
            } else {
                slot->countdown--;
            }
        }

        slot++;
    }
}
