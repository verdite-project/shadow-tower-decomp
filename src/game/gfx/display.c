/*
 * Display setup and the frame: GPU and GTE initialisation, the 320x240,
 * 640x240 and 640x480 modes, the double-buffered ordering tables and packet
 * buffers, the begin / flip / draw / end sequence of a frame and the camera
 * matrices.
 * Part of ST.EXE object st.render (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <kf/lib/port_hook.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/gfx/gfx.h>
#include <LIBETC.H>
#include <INLINE_C.H>
#include <game/anim/anim.h>
#include <game/math/math.h>

#define OT_LENGTH 4096
#define OT2_LENGTH 64

ADDRESS(0x80016fb8, 0x210)
void gfx_init(void) {
    int h = 240;
    int i;
    u8 *p;

    ResetGraph(3);
    SetGraphDebug(0);
    InitGeom();
    gte_SetGeomOffset(160, 120);
    gte_SetGeomScreen(300);
    SetDefDrawEnv(&world_state.draw[0], 0, 0, 320, h);
    SetDefDispEnv(&world_state.disp[0], 0, h, 320, h);
    SetDefDrawEnv(&world_state.draw[1], 0, h, 320, h);
    SetDefDispEnv(&world_state.disp[1], 0, 0, 320, h);
    world_state.draw[0].dtd = 1;
    world_state.draw[1].dtd = 1;
    world_state.draw[0].isbg = 1;
    world_state.draw[1].isbg = 1;
    setRGB0(&world_state.draw[0], 0, 0, 0);
    setRGB0(&world_state.draw[1], 0, 0, 0);
    PutDispEnv(&world_state.disp[0]);
    PutDrawEnv(&world_state.draw[0]);
    gte_SetBackColor(80, 80, 80);
    world_state.frame = 255;
    world_state.packet_base = packet_buffers;
    world_state.packets[0].start = world_state.packet_base;
    world_state.packets[0].end = world_state.packets[0].start + PACKET_WORDS;
    world_state.packets[1].start = world_state.packets[0].end;
    world_state.packets[1].end = world_state.packets[1].start + PACKET_WORDS;
    world_state.unk1ECCF = 0;
    world_state.unk1ECCD = 0;
    world_state.unk1ECCE = 0;
    p = world_state.unk1ECC5;
    i = 8;
    while (i--) {
        *p++ = 255;
    }

    texanim_clear_all();
    world_state.unk1ECD2 = 255;
    world_state.unk1ECC3 = 13;
    world_state.no_plane_test = 0;
    world_state.unk1EDF0 = 0;
    world_state.draw_collision = 0;
    placement_objects.frame = 0;
    anim_slots_init();
    anim_sets_init();
    world_state.render_mode = 17;
    world_state.selected_light = 0;
    world_state.light_blend = 0;
    world_state.talk_overlay_state = 0;
}

ADDRESS(0x800171c8, 0xf4)
void gfx_setup_640x480(void) {
    int h = 480;

    gte_SetGeomOffset(320, 240);
    gte_SetGeomScreen(300);
    SetDefDrawEnv(&world_state.draw[0], 0, 0, 640, h);
    SetDefDispEnv(&world_state.disp[0], 0, h, 640, h);
    SetDefDrawEnv(&world_state.draw[1], 0, 0, 640, h);
    SetDefDispEnv(&world_state.disp[1], 0, h, 640, h);
    world_state.disp[0].isinter = 1;
    world_state.draw[0].dfe = 0;
    world_state.draw[0].dtd = 1;
    world_state.draw[1].dtd = 1;
    world_state.draw[0].isbg = 1;
    world_state.draw[1].isbg = 1;
    setRGB0(&world_state.draw[0], 0, 0, 0);
    setRGB0(&world_state.draw[1], 0, 0, 0);
}

ADDRESS(0x800172bc, 0xec)
void gfx_setup_640x240(void) {
    int h = 240;

    gte_SetGeomOffset(320, 120);
    gte_SetGeomScreen(300);
    SetDefDrawEnv(&world_state.draw[0], 0, 0, 640, h);
    SetDefDispEnv(&world_state.disp[0], 0, h, 640, h);
    SetDefDrawEnv(&world_state.draw[1], 0, h, 640, h);
    SetDefDispEnv(&world_state.disp[1], 0, 0, 640, h);
    world_state.draw[0].dtd = 1;
    world_state.draw[1].dtd = 1;
    world_state.draw[0].isbg = 1;
    world_state.draw[1].isbg = 1;
    setRGB0(&world_state.draw[0], 0, 0, 0);
    setRGB0(&world_state.draw[1], 0, 0, 0);
}

ADDRESS(0x800173a8, 0x11c)
void gfx_setup_320x240(void) {
    int h = 240;

    gte_SetGeomOffset(160, 120);
    gte_SetGeomScreen(300);
    SetDefDrawEnv(&world_state.draw[0], 0, 0, 320, h);
    SetDefDispEnv(&world_state.disp[0], 0, h, 320, h);
    SetDefDrawEnv(&world_state.draw[1], 0, h, 320, h);
    SetDefDispEnv(&world_state.disp[1], 0, 0, 320, h);
    world_state.draw[0].dtd = 1;
    world_state.draw[1].dtd = 1;
    setRGB0(&world_state.draw[0], 0, 0, 0);
    setRGB0(&world_state.draw[1], 0, 0, 0);
    PutDrawEnv(&world_state.draw[0]);
    PutDrawEnv(&world_state.draw[1]);
    PutDispEnv(&world_state.disp[0]);
    PutDispEnv(&world_state.disp[1]);
}

ADDRESS(0x800174c4, 0xe0)
void gfx_begin_frame(void) {
    world_state.frame = !world_state.frame;
    world_state.packet = &world_state.packets[world_state.frame];
    world_state.packet->cur = world_state.packet->start;
    world_state.ot_cur = world_state.ot[world_state.frame];
    ClearOTagR(world_state.ot_cur, OT_LENGTH);
    world_state.ot2_cur = world_state.ot2[world_state.frame];
    ClearOTagR(world_state.ot2_cur, OT2_LENGTH);
    world_state.vertex_face_counts[0] = world_state.vertex_face_counts[1] = world_state.prim_count =
            world_state.prim_alloc_count = 0;
    world_state.div_prim_count = 0;
    world_state.unk8330 = 0;
    world_state.unk8338[0] = 0;
    world_state.unk8338[1] = 0;
    world_state.unk8338[2] = 0;
    world_state.unk8338[3] = 0;
    world_state.unk8338[4] = 0;
    KF_PORT_HOOK(frame_begin);
}

ADDRESS(0x800175a4, 0x90)
void gfx_flip(void) {
    DrawSync(0);
    VSync(3);
    PutDispEnv(&world_state.disp[world_state.frame]);
    PutDrawEnv(&world_state.draw[world_state.frame]);
}

ADDRESS(0x80017634, 0x4c)
void gfx_draw_ot(void) {
    AddPrims(world_state.ot_cur, &world_state.ot2_cur[OT2_LENGTH - 1], world_state.ot2_cur);
    KF_PORT_HOOK(frame_draw);
    DrawOTag(&world_state.ot_cur[OT_LENGTH - 1]);
}

ADDRESS(0x80017680, 0x28)
void gfx_end_frame(void) {
    gfx_flip();
    gfx_draw_ot();
}

ADDRESS(0x800176a8, 0xf8)
void gfx_set_camera(VECTOR *pos, SVECTOR *rot) {
    SVECTOR angle;

    if (pos) {
        world_state.camera_pos = *pos;
    }

    if (rot) {
        world_state.camera_rot = *rot;
    }

    angle.vx = world_state.camera_rot.vx;
    angle.vz = world_state.camera_rot.vz;
    angle.vy = world_state.camera_rot.vy;
    RotMatrix(&angle, &world_state.view_matrix);
    matrix_rot_x(angle.vx, &world_state.pitch_matrix);
    matrix_quarter_turns_y(&world_state.view_matrix, world_state.view_quarter_turns);
}
