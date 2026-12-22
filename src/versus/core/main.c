/*
 * Versus mode's main: opening the archives, loading the round's fighters,
 * graphics start-up, the round camera, the round's frame and loop, loading the
 * match resources, the end-of-match screens and main. Uses PACKET_WORDS,
 * ANIM_MODEL and MODEL_PARTS from <versus/core/main_local.h>.
 * Part of VS.EXE object vs.main (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <kf/lib/countof.h>
#include <kf/lib/memory_layout.h>
#include <sys/types.h>
#include <psyq/libc.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <LIBETC.H>
#include <LIBCD.H>
#include <LIBSND.H>
#include <game/model/mesh.h>
#include <game/anim/anim.h>
#include <versus/core/data.h>
#include <versus/core/buffer.h>
#include <versus/core/pad.h>
#include <versus/sound/sound.h>
#include <INLINE_C.H>
#include <versus/menu/menu.h>
#include <versus/core/main.h>
#include <psyq/kernel.h>
#include <LIBMCRD.H>
#include <game/core/data.h>
#include <game/effect/effect.h>
#include <versus/cd/cd.h>
#include <versus/effect/effect.h>
#include <versus/fighter/fighter.h>
#include <versus/ui/ui.h>
#include <versus/anim/anim.h>
#include <versus/core/main_local.h>

/* Opens the five archives versus mode reads. */
ADDRESS(0x80014070, 0x68)
void cd_open_vs_archives(void) {
    cd_archive_open(VS_ARCHIVE_VS_CRT, "VS\\VS_CRT.T");
    cd_archive_open(VS_ARCHIVE_VS_ETC, "VS\\VS_ETC.T");
    cd_archive_open(VS_ARCHIVE_STAT, "COM\\STAT.T");
    cd_archive_open(VS_ARCHIVE_CRT, "COM\\CRT.T");
    cd_archive_open(VS_ARCHIVE_ICON, "COM\\ICON.T");
}

/* The fighter being loaded. */
#define FIGHTER (shared_buffer.fighter[i])

/* Loads both fighters of the current round: each one's model, sound bank,
 * animations and second model from archive 0 (five members per
 * character), registers its animations, and resets its state from its
 * character's data block.
 *
 * The code is retail's once the fighter is indexed as
 * shared_buffer.fighter[i] at every use and the page and palette row are
 * i * 4 and i * 12 at the call. The two unused RECTs (match_load_resources'
 * pair for tim_load_images_at) are retail's never-referenced sp+16..31,
 * which puts the loop's spilled offset at sp+32 in an 80-byte frame.
 */
ADDRESS(0x800140d8, 0x3a8)
void fighters_load_round(void) {
    RECT pos, clut; /* unused */
    int member;
    int i;

    for (i = 0; i < ARRAY_COUNT(lineups); i++) {
        member = lineups[i].slot[round_index] * 5;
        cd_read_member(VS_ARCHIVE_VS_CRT, member + 1, (u_long *)&FIGHTER);
        tim_load_images_shifted((u_long *)&FIGHTER, i * 4, i * 12);
        DrawSync(0);
        cd_read_member(VS_ARCHIVE_VS_CRT, member + 2, (u_long *)sound_banks[i].head);
        cd_read_member(VS_ARCHIVE_VS_CRT, member + 3, (u_long *)&FIGHTER);
        sound_bank_open(i);
        if (cd_read_member(VS_ARCHIVE_VS_CRT, member + 4, FIGHTER.effect_model)) {
            model_fixup_face_indices((Model *)FIGHTER.effect_model);
        } else {
            FIGHTER.effect_model[0] = 0;
        }

        cd_read_member(VS_ARCHIVE_VS_CRT, member, (u_long *)&FIGHTER);
        if (((StAnimFile *)FIGHTER.file)->node_count) {
            FIGHTER.model_kind = 1;
            anim_set_register(i, (StAnimFile *)FIGHTER.file);
        } else {
            FIGHTER.model_kind = 2;
            anim_register(i, (StAnimFile *)FIGHTER.file);
        }

        fighter_offset_textures(i);
        FIGHTER.data = fighter_data[lineups[i].slot[round_index]];
        FIGHTER.state = FIGHTER_STATE_STAND;
        FIGHTER.anim_frame = 0;
        FIGHTER.position.vz = 0;
        FIGHTER.rot_x = 0;
        FIGHTER.anim = FIGHTER.data.anims[FIGHTER_ANIM_STAND].anim;
        FIGHTER.anim_step = FIGHTER.data.anims[FIGHTER_ANIM_STAND].anim_step;
        FIGHTER.hp = FIGHTER.data.max_hp;
        FIGHTER.gauge = FIGHTER.data.max_gauge;
        FIGHTER.position.vy = -FIGHTER.data.origin_height;
        FIGHTER.facing = i == 0 ? 3072 : 1024;
        FIGHTER.brightness = 128;
        FIGHTER.rot_z = 0;
        FIGHTER.anim_set = 0;
        FIGHTER.anim_slot = 0;
        FIGHTER.guard_flash = 0;
        FIGHTER.hp_target = 0;
    }

    if (shared_buffer.fighter[0].data.radius >= 1400 ||
            shared_buffer.fighter[1].data.radius >= 1400) {
        shared_buffer.fighter[0].position.vx = -3072;
        shared_buffer.fighter[1].position.vx = 3072;
    } else {
        shared_buffer.fighter[0].position.vx = -2048;
        shared_buffer.fighter[1].position.vx = 2048;
    }
}

/* The camera's height over the fighters' midpoint and its distance from
 * them, by the fighters' size. */
#define CAMERA_NEAR 1400
#define CAMERA_NEAR_TALL 1700
#define CAMERA_FAR 8000

/* The graphics start-up, VS's version of ST.EXE's gfx_init
 * (src/game/gfx/display.c): the 320x240 double buffer, the GTE offset,
 * screen, back and far colours, and the two packet buffers. */
ADDRESS(0x80014480, 0x1b4)
void gfx_init(void) {
    ResetGraph(0);
    SetGraphDebug(0);
    InitGeom();
    gte_SetGeomOffset(160, 120);
    gte_SetGeomScreen(300);
    SetDefDrawEnv(&vs_gfx_state.draw[0], 0, 0, 320, 240);
    SetDefDispEnv(&vs_gfx_state.disp[0], 0, 240, 320, 240);
    SetDefDrawEnv(&vs_gfx_state.draw[1], 0, 240, 320, 240);
    SetDefDispEnv(&vs_gfx_state.disp[1], 0, 0, 320, 240);
    vs_gfx_state.draw[0].dtd = 1;
    vs_gfx_state.draw[1].dtd = 1;
    vs_gfx_state.draw[0].isbg = 1;
    vs_gfx_state.draw[1].isbg = 1;
    setRGB0(&vs_gfx_state.draw[0], 0, 0, 0);
    setRGB0(&vs_gfx_state.draw[1], 0, 0, 0);
    PutDispEnv(&vs_gfx_state.disp[0]);
    PutDrawEnv(&vs_gfx_state.draw[0]);
    gte_SetBackColor(80, 80, 80);
    gte_SetFarColor(5, 5, 5);
    vs_gfx_state.frame = 255;
    vs_gfx_state.packet_base = packet_buffers;
    vs_gfx_state.packets[0].start = vs_gfx_state.packet_base;
    vs_gfx_state.packets[0].end = vs_gfx_state.packets[0].start + PACKET_WORDS;
    vs_gfx_state.packets[1].start = vs_gfx_state.packets[0].end;
    vs_gfx_state.packets[1].end = vs_gfx_state.packets[1].start + PACKET_WORDS;
    SetDispMask(1);
}

/*
 * Moves the camera: after a round it circles the winner (fighter
 * round_phase & 1), framed by its height; otherwise it looks at the
 * fighters' midpoint from the side, from a distance that follows their
 * separation, sweeping in during the round start. The camera eases toward
 * its target at camera_speed units per frame, keeps within +-32767 on x
 * and z, and faces the target.
 */
ADDRESS(0x80014634, 0x9ec)
void camera_update(void) {
    SVECTOR look;
    SVECTOR eye;
    VsFighter *f;
    int height;
    int dist;
    int near;
    int far;
    int x;
    int y;
    int z;

    if (round_phase & 8) {
        f = &shared_buffer.fighter[round_phase & 1];
        height = f->data.height + f->data.origin_height;
        if (height > 3000) {
            look.vx = f->position.vx;
            look.vz = f->position.vz;
            look.vy = -1800;
            eye.vx = f->position.vx + rsin(f->facing + 1536) * 3 / 2;
            eye.vy = -800;
            eye.vz = f->position.vz + rcos(f->facing + 1536) * 3 / 2;
        } else if (height > 2000) {
            look.vx = f->position.vx;
            look.vz = f->position.vz;
            look.vy = -1500;
            eye.vx = f->position.vx + rsin(f->facing + 1536);
            eye.vy = -500;
            eye.vz = f->position.vz + rcos(f->facing + 1536);
        } else if (height < 1000) {
            look.vx = f->position.vx;
            look.vz = f->position.vz;
            look.vy = -1000;
            eye.vx = f->position.vx + rsin(f->facing + 1536);
            eye.vy = -1000;
            eye.vz = f->position.vz + rcos(f->facing + 1536);
        } else {
            look.vx = f->position.vx;
            look.vz = f->position.vz;
            look.vy = -1200;
            eye.vx = f->position.vx + rsin(f->facing + 1536) * 3 / 4;
            eye.vy = -500;
            eye.vz = f->position.vz + rcos(f->facing + 1536) * 3 / 4;
        }

        if ((u32)vs_pad_state.vsync_count < screen_start_frame + 5) {
            vs_gfx_state.camera_pos.vx = f->position.vx + rsin(f->facing + 3072) * 2;
            vs_gfx_state.camera_pos.vy = -7000;
            vs_gfx_state.camera_pos.vz = f->position.vz + rcos(f->facing + 3072) * 2;
        }
    } else {
        int delta_x;
        int delta_z;

        look.vx = (shared_buffer.fighter[0].position.vx + shared_buffer.fighter[1].position.vx) / 2;
        delta_x = shared_buffer.fighter[1].position.vx - look.vx;
        look.vz = (shared_buffer.fighter[0].position.vz + shared_buffer.fighter[1].position.vz) / 2;
        delta_z = shared_buffer.fighter[1].position.vz - look.vz;
        look.vy = (shared_buffer.fighter[0].position.vy + shared_buffer.fighter[1].position.vy) / 2;
        dist = SquareRoot0(delta_z * delta_z + delta_x * delta_x) + 1;
        near = CAMERA_NEAR;
        far = CAMERA_FAR;
        if (shared_buffer.fighter[0].data.height > 2500 ||
                shared_buffer.fighter[1].data.height > 2500) {
            near = CAMERA_NEAR_TALL;
        }

        if (dist < near) {
            eye.vy = -near * 2;
            eye.vx = look.vx + (shared_buffer.fighter[1].position.vz - look.vz) * near * 3 / dist;
            eye.vz = look.vz + (look.vx - shared_buffer.fighter[1].position.vx) * near * 3 / dist;
        } else if (dist > far) {
            eye.vy = -far * 2;
            eye.vx = look.vx + (shared_buffer.fighter[1].position.vz - look.vz) * far * 3 / dist;
            eye.vz = look.vz + (look.vx - shared_buffer.fighter[1].position.vx) * far * 3 / dist;
        } else {
            eye.vx = look.vx + (shared_buffer.fighter[1].position.vz - look.vz) * 3;
            eye.vy = -dist * 2;
            eye.vz = look.vz + (look.vx - shared_buffer.fighter[1].position.vx) * 3;
        }

        if (round_phase == 0) {
            if ((s32)round_timer < 34) {
                look.vx = 0;
                look.vz = round_timer * 300 - 10000;
            } else {
                look.vx = 0;
                look.vz = 0;
            }
        }
    }

    eye.vx -= vs_gfx_state.camera_pos.vx;
    eye.vy -= vs_gfx_state.camera_pos.vy;
    eye.vz -= vs_gfx_state.camera_pos.vz;
    dist = SquareRoot0(eye.vx * eye.vx + eye.vy * eye.vy + eye.vz * eye.vz) + 1;
    if (dist < 200) {
        camera_speed = 0;
    } else if (dist < 1000) {
        if (camera_speed > 100) {
            camera_speed -= 20;
        } else if (camera_speed < 100) {
            camera_speed += 20;
        }
    } else if (dist < 3000) {
        if (camera_speed > 200) {
            camera_speed -= 20;
        } else if (camera_speed < 200) {
            camera_speed += 20;
        }
    } else {
        if (camera_speed > 500) {
            camera_speed -= 20;
        } else if (camera_speed < 500) {
            camera_speed += 20;
        }
    }

    x = eye.vx * camera_speed / dist;
    y = eye.vy * camera_speed / dist;
    z = eye.vz * camera_speed / dist;
    vs_gfx_state.camera_pos.vx += x;
    vs_gfx_state.camera_pos.vy += y;
    vs_gfx_state.camera_pos.vz += z;
    if (vs_gfx_state.camera_pos.vx > 32767) {
        vs_gfx_state.camera_pos.vy += 32767 - vs_gfx_state.camera_pos.vx;
        vs_gfx_state.camera_pos.vx = 32767;
    }

    if (vs_gfx_state.camera_pos.vx < -32767) {
        vs_gfx_state.camera_pos.vy += 32767 + vs_gfx_state.camera_pos.vx;
        vs_gfx_state.camera_pos.vx = -32767;
    }

    if (vs_gfx_state.camera_pos.vz > 32767) {
        vs_gfx_state.camera_pos.vy += 32767 - vs_gfx_state.camera_pos.vz;
        vs_gfx_state.camera_pos.vz = 32767;
    }

    if (vs_gfx_state.camera_pos.vz < -32767) {
        vs_gfx_state.camera_pos.vy += 32767 + vs_gfx_state.camera_pos.vz;
        vs_gfx_state.camera_pos.vz = -32767;
    }

    if (look.vz == vs_gfx_state.camera_pos.vz) {
        vs_gfx_state.camera_rot.vy = 2048;
    } else {
        vs_gfx_state.camera_rot.vy =
                ratan2(look.vx - vs_gfx_state.camera_pos.vx, look.vz - vs_gfx_state.camera_pos.vz);
    }

    look.vx -= vs_gfx_state.camera_pos.vx;
    look.vz -= vs_gfx_state.camera_pos.vz;
    if (round_phase & 8) {
        vs_gfx_state.camera_rot.vx = ratan2(vs_gfx_state.camera_pos.vy - look.vy,
                SquareRoot0(look.vx * look.vx + look.vz * look.vz));
    } else {
        vs_gfx_state.camera_rot.vx = ratan2((vs_gfx_state.camera_pos.vy - look.vy) * 2 / 3,
                SquareRoot0(look.vx * look.vx + look.vz * look.vz));
    }

    RotMatrixZYX(&vs_gfx_state.camera_rot, &vs_gfx_state.view_matrix);
    TransposeMatrix(&vs_gfx_state.view_matrix, &vs_gfx_state.view_matrix);
    vs_gfx_state.view_matrix.t[0] = 0;
    vs_gfx_state.view_matrix.t[1] = 0;
    vs_gfx_state.view_matrix.t[2] = 0;
}

/* The callback's frame clock and the current screen's starting frame. */
#define FRAME_CLOCK() (vs_pad_state.vsync_count)
#define SCREEN_START() (screen_start_frame)
#define ELAPSED() (FRAME_CLOCK() - SCREEN_START())

/* Arena pieces beyond this distance from the centre are hidden. */
#define ARENA_EDGE 12000

/*
 * Draws one frame of the round: swaps the buffers, runs the round start
 * and the screen of the current phase (round_phase: the captions and
 * menus hud_draw_banner fades by level), the clock, both fighters, their
 * gauges and the arena (the pieces past the camera hidden), then shows the
 * frame and measures its length in fields (frames_per_draw, at most 5).
 */
ADDRESS(0x80015020, 0xe30)
void round_draw_frame(void) {
    SVECTOR rot;
    SVECTOR pos;
    SVECTOR scale;
    StPacketBuffer *packet;
    int i;
    u8 mask;
    s16 a;
    s16 b;

    vs_gfx_state.frame = vs_gfx_state.frame == 0;
    packet = &vs_gfx_state.packets[vs_gfx_state.frame];
    vs_gfx_state.packet = packet;
    packet->cur = packet->start;
    vs_gfx_state.ot_cur = vs_gfx_state.ot[vs_gfx_state.frame];
    ClearOTagR(vs_gfx_state.ot_cur, VS_OT_LENGTH);
    vs_gfx_state.prim_alloc_count = 0;
    vs_gfx_state.prim_count = 0;
    vs_gfx_state.vertex_face_counts[1] = 0;
    vs_gfx_state.div_prim_count = 0;
    vs_gfx_state.unk8330 = 0;
    vs_gfx_state.unk8338[0] = 0;
    vs_gfx_state.unk8338[1] = 0;
    vs_gfx_state.unk8338[2] = 0;
    vs_gfx_state.unk8338[3] = 0;
    vs_gfx_state.unk8338[4] = 0;
    KF_PORT_HOOK(vs_frame_begin);
    anim_sets_retire();
    anim_slots_retire();
    if (round_phase == 0 && round_draw_opening(round_timer++)) {
        fight_banner = 3;
        round_phase = 1;
        round_timer = vs_pad_state.vsync_count + 1800;
        KF_PORT_HOOK(vs_round_time, &round_timer);
        screen_start_frame = vs_pad_state.vsync_count;
        while (!CdRead2(CdlModeSpeed | CdlModeRT | CdlModeSF))
            ;

        cd_audio_set_volume(64);
    }

    if (round_phase != 0) {
        hud_draw_fighter_names(32);
    }

    switch (round_phase) {
    case 1: {
        u32 end;

        if (ELAPSED() < 16) {
            u32 fade = SCREEN_START();

            fade += 16;
            hud_draw_banner(fight_banner, fade - FRAME_CLOCK());
            if (fight_banner == 12) {
                u32 left;
                u32 rest = 16 - ELAPSED();

                hud_draw_banner(17, rest - choice_slider + 2);
                hud_draw_banner(18, choice_slider - ELAPSED() + 6);
                left = SCREEN_START();
                left += 16;
                hud_draw_dialog_box(left - FRAME_CLOCK(), 0);
            }
        }

        end = round_timer;
        if ((u32)FRAME_CLOCK() < end) {
            hud_draw_clock(end - FRAME_CLOCK());
        } else {
            hud_draw_clock(0);
        }

        break;
    }
    case 2:
        if (ELAPSED() < 16) {
            hud_draw_banner(12, ELAPSED());
            hud_draw_banner(17, ELAPSED());
            hud_draw_banner(18, ELAPSED() / 3);
            hud_draw_dialog_box(ELAPSED(), 0);
        } else {
            hud_draw_banner(12, 16);
            hud_draw_banner(17, 16 - choice_slider);
            hud_draw_banner(18, choice_slider + 6);
            hud_draw_dialog_box(16, 0);
        }

        hud_draw_clock(round_timer);
        break;
    case 4:
draw:
        if (ELAPSED() <= 200) {
            hud_draw_banner(0, ELAPSED());
        }

        if (ELAPSED() > 200) {
            if (round_index == round_count - 1) {
                hud_draw_banner(0, 216 - ELAPSED());
            } else {
                hud_draw_banner(0, 16);
            }
        }

        hud_draw_clock(round_timer);
        break;
    case 5:
        if (ELAPSED() < 30) {
            hud_draw_banner(5, ELAPSED());
            hud_draw_clock(0);
            break;
        }

        if (ELAPSED() < 46) {
            u32 left = SCREEN_START();

            left += 46;
            hud_draw_banner(5, left - FRAME_CLOCK());
            hud_draw_clock(0);
            break;
        }

        a = (shared_buffer.fighter[0].hp << 12) / shared_buffer.fighter[0].data.max_hp;
        b = (shared_buffer.fighter[1].hp << 12) / shared_buffer.fighter[1].data.max_hp;
        round_timer = 0;
        screen_start_frame = vs_pad_state.vsync_count;
        if (a == b) {
            round_phase = 4;
            goto draw;
        }

        if (b < a) {
            round_phase = 8;
            fighter_set_semi_trans(1, 1);
        } else {
            round_phase = 9;
            fighter_set_semi_trans(0, 1);
        }

        goto result;
    case 6:
    case 7:
        if (ELAPSED() < 30) {
            hud_draw_banner(1, ELAPSED());
            hud_draw_banner(4, ELAPSED());
        } else if (ELAPSED() < 46) {
            u32 left = SCREEN_START() + 46;
            u32 left2;

            hud_draw_banner(1, left - FRAME_CLOCK());
            left2 = SCREEN_START() + 46;
            hud_draw_banner(4, left2 - FRAME_CLOCK());
        } else {
            screen_start_frame = vs_pad_state.vsync_count;
            round_phase += 2;
            fighter_set_semi_trans(9 - round_phase, 1);
            goto result;
        }

        hud_draw_clock(round_timer);
        break;
    case 8:
    case 9:
result:
        if (ELAPSED() > 30 && ELAPSED() < 159) {
            shared_buffer.fighter[~round_phase & 1].brightness =
                    screen_start_frame - (vs_pad_state.vsync_count - 158);
        }

        if (ELAPSED() > 100 && ELAPSED() <= 200) {
            hud_draw_banner(2, ELAPSED() - 100);
        }

        if (ELAPSED() > 200) {
            if (round_index == round_count - 1) {
                hud_draw_banner(2, 216 - ELAPSED());
            } else {
                hud_draw_banner(2, 16);
            }
        }

        hud_draw_clock(round_timer);
        break;
    case 16:
        hud_draw_banner(9, ELAPSED());
        hud_draw_banner(19, ELAPSED());
        hud_draw_dialog_box(ELAPSED(), 1);
        hud_draw_clock(round_timer);
        break;
    case 17:
        hud_draw_banner(19, 16 - ELAPSED());
        hud_draw_banner(9, 16 - ELAPSED());
        hud_draw_banner(15, ELAPSED());
        hud_draw_banner(14, ELAPSED());
        hud_draw_banner(11, ELAPSED());
        hud_draw_dialog_box(11, 1);
        hud_draw_clock(round_timer);
        break;
    case 18:
        if (ELAPSED() >= 20) {
            goto menu;
        }

        hud_draw_banner(19, 16 - ELAPSED());
        hud_draw_banner(9, 16 - ELAPSED());
        hud_draw_banner(10, ELAPSED() - 4);
        hud_draw_banner(16, ELAPSED() - 4);
        hud_draw_banner(13, ELAPSED() - 4);
        hud_draw_banner(17, ELAPSED() - 4);
        hud_draw_banner(18, ELAPSED() / 3);
        hud_draw_dialog_box(16, 1);
        hud_draw_clock(round_timer);
        break;
    case 19:
        hud_draw_banner(10, 16 - ELAPSED());
        hud_draw_banner(16, 16 - ELAPSED());
        hud_draw_banner(13, 16 - ELAPSED());
        {
            u32 rest = 16 - ELAPSED();

            hud_draw_banner(17, rest - choice_slider + 2);
        }
        hud_draw_banner(18, choice_slider - ELAPSED() + 6);
        hud_draw_banner(19, ELAPSED() - 4);
        hud_draw_banner(9, ELAPSED() - 4);
        hud_draw_dialog_box(16, 1);
        hud_draw_clock(round_timer);
        break;
    case 20:
        if (ELAPSED() < 20) {
            hud_draw_banner(11, 16 - ELAPSED());
            hud_draw_banner(15, 16 - ELAPSED());
            hud_draw_banner(14, 16 - ELAPSED());
            hud_draw_banner(10, ELAPSED() - 4);
            hud_draw_banner(16, ELAPSED() - 4);
            hud_draw_banner(13, ELAPSED() - 4);
            hud_draw_banner(17, ELAPSED() - 4);
            hud_draw_banner(18, ELAPSED() / 3);
        } else {
menu:
            hud_draw_banner(10, 16);
            hud_draw_banner(16, 16);
            hud_draw_banner(13, 16);
            hud_draw_banner(17, 16 - choice_slider);
            hud_draw_banner(18, choice_slider + 6);
        }

        hud_draw_dialog_box(16, 1);
        hud_draw_clock(round_timer);
        break;
    }

    if (round_phase != 0) {
        for (i = 0; i < ARRAY_COUNT(shared_buffer.fighter); i++) {
            current_fighter = &shared_buffer.fighter[i];
            KF_PORT_HOOK(vs_fighter_draw, i);
            switch (current_fighter->model_kind) {
            case 1:
                fighter_draw_skeletal();
                break;
            case 2:
                mesh_mirror = 0;
                fighter_draw_vertex_anim();
                break;
            }

            KF_PORT_HOOK(vs_fighter_drawn, i);
            if (current_fighter->guard_flash) {
                fighter_draw_guard_flash(i);
                current_fighter->guard_flash--;
            }

            fighter_draw_shadow(i, 4096);
        }

        hud_draw_gauges(32);
        hud_draw_round_wins((u32)vs_pad_state.vsync_count % 96, 32);
    }

    round_draw_backdrop(round_phase == 2 || round_phase >= 16);
    rot.vz = 0;
    rot.vy = 0;
    rot.vx = 0;
    pos.vz = 0;
    pos.vy = 0;
    pos.vx = 0;
    scale.vz = 4;
    scale.vy = 4;
    scale.vx = 4;
    effects_draw();
    sparks_update();
    mesh_fixed_depth = 2;
    model_draw_part_at((u8 *)arena_model_0, 0, &rot, &rot, &scale);
    mesh_fixed_depth = 4;
    model_draw_part_at(arena_model_1, 0, &rot, &rot, &scale);
    mesh_fixed_depth = 3;
    mask = 0;
    if (vs_gfx_state.camera_pos.vz > ARENA_EDGE) {
        mask = 0x83;
    }

    if (vs_gfx_state.camera_pos.vx > ARENA_EDGE) {
        mask |= 0x0e;
    }

    if (vs_gfx_state.camera_pos.vz < -ARENA_EDGE) {
        mask |= 0x38;
    }

    if (vs_gfx_state.camera_pos.vx < -ARENA_EDGE) {
        mask |= 0xe0;
    }

    for (i = 0; i < 8; i++) {
        mesh_semi_trans = mask & (1 << i);
        model_draw_part_at(arena_model_2, 0, &rot, &pos, &scale);
        pos.vy += 512;
    }

    mesh_fixed_depth = 0;
    DrawSync(0);
    frames_per_draw = VSync(0) / 256 + 1;
    if (frames_per_draw >= 6) {
        frames_per_draw = 5;
    }

    FntFlush(-1);
    PutDispEnv(&vs_gfx_state.disp[vs_gfx_state.frame]);
    PutDrawEnv(&vs_gfx_state.draw[vs_gfx_state.frame]);
    KF_PORT_HOOK(vs_frame_draw);
    DrawOTag(vs_gfx_state.ot_cur + VS_OT_LENGTH - 1);
    anim_sets_free_idle();
    anim_slots_free_idle();
    vs_gfx_state.drawn_frames++;
}

/* Top of the heap: main RAM (KSEG0) below the 8 KB stack (0x801fe000). */
#define HEAP_TOP ((u8 *)(KF_KSEG0_BASE + KF_MAIN_RAM_BYTES - 0x2000))

/* The heap starts at the first 2 KB boundary past the load image. */
#define HEAP_ALIGN 2048

/* Frames each screen fades over. */
#define FADE_FRAMES 20

/* round_phase: the round loop's screens (round_draw_frame draws them). */
#define SCREEN_FADE_IN 16
#define SCREEN_SAVE_ASK 17
#define SCREEN_RETRY_ASK 18
#define SCREEN_FADE_OUT 19
#define SCREEN_SAVE 20

/* round_phase: the round's phase. */
#define PHASE_START 0
#define PHASE_FIGHT 1
#define PHASE_PAUSE 2
#define PHASE_TIME_UP 5
#define PHASE_DRAW 4
#define PHASE_KO_SECOND 6
#define PHASE_KO_FIRST 7
#define PHASE_FIRST_WINS 8
#define PHASE_SECOND_WINS 9

/* Frames a round's result shows. */
#define RESULT_FRAMES 240

/*
 * Plays one round: loads the fighters, places the camera, starts the
 * round's music, then runs the frame loop: the pause menu (resume or
 * quit), the round clock, knock-outs and the result, until the result has
 * shown for RESULT_FRAMES frames. Button 1 with 8 held toggles the frame
 * statistics, button 1 held for a second calls debug_pan_display.
 */
ADDRESS(0x80015e50, 0x638)
void round_play(void) {
    int choice;
    int ko;
    int side;

    KF_PORT_HOOK(vs_round_start);
    camera_speed = 100;
    round_phase = PHASE_START;
    round_timer = 0;
    if (requested_items[0] != -1 && requested_item_2p != -1) {
        both_items_requested = 1;
    } else {
        both_items_requested = 0;
    }

    DAT_80063310 = 0;
    fighters_load_round();
    KF_PORT_HOOK(vs_fighters_loaded);
    effects_clear();
    sparks_clear_all();
    vs_gfx_state.camera_pos.vy = -14000;
    vs_gfx_state.camera_pos.vx = 0;
    vs_gfx_state.camera_pos.vz = -15000;
    vs_gfx_state.camera_rot.vx = 0;
    vs_gfx_state.camera_rot.vy = 0;
    vs_gfx_state.camera_rot.vz = 0;
    if (round_index == 0) {
        gfx_setup_320x240();
        DrawSync(0);
    }

    xa_cue_bgm(round_index);
    for (;;) {
        camera_update();
        if (round_phase == PHASE_PAUSE) {
            choice = 0;
            choice_slider = 0;
            for (;;) {
                KF_PORT_HOOK(vs_choice_frame, &choice);
                if ((vs_pad_state.pads[0].pressed | vs_pad_state.pads[1].pressed) & PAD_BUTTON_UP) {
                    choice = 0;
                }

                if ((vs_pad_state.pads[0].pressed | vs_pad_state.pads[1].pressed) &
                        PAD_BUTTON_DOWN) {
                    choice = 1;
                }

                if ((vs_pad_state.pads[0].pressed | vs_pad_state.pads[1].pressed) &
                        (PAD_BUTTON_SELECT | PAD_BUTTON_START)) {
                    round_timer += vs_pad_state.vsync_count;
                    round_phase = PHASE_FIGHT;
                    screen_start_frame = vs_pad_state.vsync_count;
                    while (!CdRead2(CdlModeSpeed | CdlModeRT | CdlModeSF))
                        ;

                    break;
                }

                if ((vs_pad_state.pads[0].pressed | vs_pad_state.pads[1].pressed) &
                        PAD_BUTTON_CROSS) {
                    if (choice == 0) {
                        round_timer += vs_pad_state.vsync_count;
                        round_phase = PHASE_FIGHT;
                        screen_start_frame = vs_pad_state.vsync_count;
                        while (!CdRead2(CdlModeSpeed | CdlModeRT | CdlModeSF))
                            ;

                        break;
                    }

                    round_index = round_count;
                    round_wins[0] = 0;
                    round_wins_2p = 0;

                    return;
                }

                if (choice) {
                    if (++choice_slider > 10) {
                        choice_slider = 10;
                    }
                } else {
                    if (--choice_slider < 0) {
                        choice_slider = 0;
                    }
                }

                vs_pad_state.pads[0].pressed = 0;
                vs_pad_state.pads[1].pressed = 0;
                round_draw_frame();
            }
        } else if (round_phase == PHASE_FIGHT &&
                   ((vs_pad_state.pads[0].pressed | vs_pad_state.pads[1].pressed) &
                           (PAD_BUTTON_SELECT | PAD_BUTTON_START))) {
            while (!CdControl(CdlPause, 0, 0))
                ;

            fight_banner = 12;
            round_phase = PHASE_PAUSE;
            round_timer -= vs_pad_state.vsync_count;
            screen_start_frame = vs_pad_state.vsync_count;
        }

        if ((vs_pad_state.pads[0].pressed & PAD_BUTTON_SELECT) &&
                (vs_pad_state.pads[0].held & PAD_BUTTON_START)) {
            vs_pad_state.show_frame_stats = 1 - vs_pad_state.show_frame_stats;
        }

        if (vs_pad_state.pads[0].held & PAD_BUTTON_SELECT) {
            if (++vs_pad_state.pan_hold_frames >= 60) {
                debug_pan_display();
            }
        } else {
            vs_pad_state.pan_hold_frames = 0;
        }

        if (round_phase == PHASE_FIGHT) {
            if (round_timer <= (u32)vs_pad_state.vsync_count) {
                round_phase = PHASE_TIME_UP;
                screen_start_frame = vs_pad_state.vsync_count;
            } else {
                if (shared_buffer.fighter[0].hp == 0) {
                    if (shared_buffer.fighter[1].hp == 0) {
                        round_phase = PHASE_DRAW;
                        round_timer -= vs_pad_state.vsync_count;
                        screen_start_frame = vs_pad_state.vsync_count;
                    } else {
                        ko = 0;
                        side = 1;
                        round_phase = PHASE_SECOND_WINS;
                        round_timer -= vs_pad_state.vsync_count;
                        screen_start_frame = vs_pad_state.vsync_count;
                        fighter_set_semi_trans(ko, side);
                    }
                } else if (shared_buffer.fighter[1].hp == 0) {
                    ko = 1;
                    side = 1;
                    round_phase = PHASE_FIRST_WINS;
                    round_timer -= vs_pad_state.vsync_count;
                    screen_start_frame = vs_pad_state.vsync_count;
                    fighter_set_semi_trans(ko, side);
                }

                if (fighter_is_out_of_bounds(0)) {
                    round_phase = PHASE_KO_FIRST;
                    round_timer -= vs_pad_state.vsync_count;
                    screen_start_frame = vs_pad_state.vsync_count;
                }

                if (fighter_is_out_of_bounds(1)) {
                    round_phase = PHASE_KO_SECOND;
                    round_timer -= vs_pad_state.vsync_count;
                    screen_start_frame = vs_pad_state.vsync_count;
                }
            }
        } else if (round_phase == PHASE_DRAW || round_phase == PHASE_FIRST_WINS ||
                   round_phase == PHASE_SECOND_WINS) {
            pad_clear_input();
            if (vs_pad_state.vsync_count - screen_start_frame > RESULT_FRAMES) {
                if (round_phase == PHASE_FIRST_WINS) {
                    round_wins[0]++;
                } else if (round_phase == PHASE_SECOND_WINS) {
                    round_wins_2p++;
                }

                round_index++;

                return;
            }
        }

        effects_run();
        if (round_phase != PHASE_START && round_phase != PHASE_PAUSE) {
            KF_PORT_HOOK(vs_fight_frame);
            fighter_update(round_timer & 1);
            fighter_update(1 - (round_timer & 1));
            KF_PORT_HOOK(vs_fight_frame_end);
            fighters_push_apart();
        }

        vs_pad_state.pads[0].pressed = 0;
        vs_pad_state.pads[1].pressed = 0;
        round_draw_frame();
        fighters_play_anim_sounds();
        vs_gfx_state.vertex_face_counts[1] = 0;
        vs_gfx_state.prim_count = 0;
        if (vs_pad_state.rate_vsync + 59 < (u32)vs_pad_state.vsync_count) {
            vs_gfx_state.frame_rate = vs_gfx_state.drawn_frames * 60 /
                                      (vs_pad_state.vsync_count - vs_pad_state.rate_vsync);
            vs_gfx_state.drawn_frames = 0;
            vs_pad_state.rate_vsync = vs_pad_state.vsync_count;
        }

        if (vs_pad_state.show_frame_stats == 1) {
            FntPrint("frm      =%d\n", vs_gfx_state.frame_rate);
            FntPrint("frm/draw =%d\n", frames_per_draw);
            FntPrint("calc_poly=%d\n", vs_gfx_state.vertex_face_counts[1]);
            FntPrint("draw_poly=%d\n", vs_gfx_state.prim_count);
        }
    }
}

/* Loads the match's resources: the creature names (archive 8 member 2)
 * with the picture behind them, the HUD font pages (archive 5 member 10)
 * and the four arena models model_fixup_face_indices sets up, then clears
 * the round state. */
ADDRESS(0x80016488, 0x16c)
void match_load_resources(void) {
    RECT pos;
    RECT clut;
    RECT unused = { 0, 0, 1023, 511 };
    u_long *p;

    pos.x = 640;
    pos.y = 0;
    clut.x = 640;
    clut.y = 480;
    p = arena_model_0;
    cd_read_member(VS_ARCHIVE_STAT, STAT_CREATURE_NAMES, p);
    copy_words(vs_menu_messages[1].offsets, (p + 1), WORD_COUNT(VsMessages));
    p = (u_long *)((u8 *)p + (p[0] + 4));
    tim_load_images_at(p + 1, (DVECTOR *)&pos, (DVECTOR *)&clut);
    DrawSync(0);
    cd_read_member(VS_ARCHIVE_VS_ETC, 10, arena_model_0);
    tim_load_images_shifted(arena_model_0, 0, 0);
    DrawSync(0);
    cd_read_member(VS_ARCHIVE_VS_ETC, 0, arena_model_0);
    model_fixup_face_indices((Model *)arena_model_0);
    cd_read_member(VS_ARCHIVE_VS_ETC, 1, (u_long *)arena_model_1);
    model_fixup_face_indices((Model *)arena_model_1);
    cd_read_member(VS_ARCHIVE_VS_ETC, 2, (u_long *)arena_model_2);
    model_fixup_face_indices((Model *)arena_model_2);
    cd_read_member(VS_ARCHIVE_VS_ETC, 3, (u_long *)guard_flash_model);
    model_fixup_face_indices((Model *)guard_flash_model);
    round_wins[0] = 0;
    round_wins_2p = 0;
    round_index = 0;
}

/*
 * The end of a match: fades in, then asks whether to save (when a card is
 * ready; the winner side passed) or to retry, and repeats until the
 * player picks retry or the save is done. Left/right (0x10/0x40) move the
 * choice, 0x4000 confirms; the choice also slides choice_slider (0..10).
 */
ADDRESS(0x800165f4, 0x248)
void match_end_screen_run(void) {
    int asked = 0;
    int choice;
    int bits;
    int i;

    StartCARD();
    _bu_init();
    pad_clear_input();
    round_phase = SCREEN_FADE_IN;
    round_index--;
    screen_start_frame = vs_pad_state.vsync_count;
    for (i = FADE_FRAMES - 1; i != -1; i--) {
        round_draw_frame();
        DrawSync(0);
    }

    for (;;) {
        if (card_check_saves_changed() == 0) {
            round_phase = SCREEN_SAVE_ASK;
        } else {
            choice = 0;
            round_phase = SCREEN_RETRY_ASK;
            choice_slider = 0;
        }

        screen_start_frame = vs_pad_state.vsync_count;
        for (i = FADE_FRAMES - 1; i != -1; i--) {
            round_draw_frame();
            DrawSync(0);
        }

        if (round_phase == SCREEN_SAVE_ASK) {
            if (match_award_requested_item(round_wins[0] < round_wins_2p, asked) == 0) {
                DrawSync(0);

                return;
            }

            asked = 1;
            choice = 0;
            round_phase = SCREEN_SAVE;
            choice_slider = 0;
            screen_start_frame = vs_pad_state.vsync_count;
            for (i = FADE_FRAMES - 1; i != -1; i--) {
                round_draw_frame();
                DrawSync(0);
            }
        }

        vs_pad_state.pads[0].pressed = 0;
        vs_pad_state.pads[1].pressed = 0;
        for (;;) {
            KF_PORT_HOOK(vs_choice_frame, &choice);
            bits = vs_pad_state.pads[0].pressed | vs_pad_state.pads[1].pressed;
            if (bits & 0x10) {
                choice = 0;
            }

            if (bits & 0x40) {
                choice = 1;
            }

            if (bits & 0x4000) {
                if (choice) {
                    DrawSync(0);

                    return;
                }

                break;
            }

            if (choice) {
                if (++choice_slider > 10) {
                    choice_slider = 10;
                }
            } else {
                if (--choice_slider < 0) {
                    choice_slider = 0;
                }
            }

            vs_pad_state.pads[0].pressed = 0;
            vs_pad_state.pads[1].pressed = 0;
            round_draw_frame();
            DrawSync(0);
        }

        round_phase = SCREEN_FADE_OUT;
        screen_start_frame = vs_pad_state.vsync_count;
        for (i = FADE_FRAMES - 1; i != -1; i--) {
            round_draw_frame();
            DrawSync(0);
        }
    }
}

/*
 * VS.EXE's main: the heap, controllers, CD and memory card, the two root
 * counter events, the graphics, the loading picture and the menu sound
 * bank; then the character select / match loop until menu_vs_setup_run
 * declines, and the shutdown back to TITLE.EXE (next program 1).
 */
ADDRESS(0x8001683c, 0x40c)
int main(void) {
    u8 *heap;
    u_char result[8];
    DVECTOR pos;
    DVECTOR clut;
    DVECTOR pos2;
    DVECTOR clut2;
    u_long *picture;

    ResetCallback();
    heap = heap_align_base + ((heap_floor - heap_align_base + HEAP_ALIGN - 1) & ~(HEAP_ALIGN - 1));
    heap_base = heap;
    InitHeap((unsigned long *)heap, HEAP_TOP - heap);
    InitPAD((char *)&pad_buffers[0], 16, (char *)&pad_buffers[1], 16);
    StartPAD();
    while (CdInit() == 0) {
        CdSync(0, result);
    }

    CdSetDebug(0);
    InitCARD(1);
    ExitCriticalSection();
    vs_pad_state.vsync_event =
            OpenEvent(RCntCNT3, EvSpINT, EvMdINTR, (long (*)(void))vsync_handler);
    EnableEvent(vs_pad_state.vsync_event);
    SetRCnt(RCntCNT3, 60000, RCntMdINTR);
    StartRCnt(RCntCNT3);
    vs_pad_state.rcnt2_event =
            OpenEvent(RCntCNT2, EvSpINT, EvMdINTR, (long (*)(void))rcnt2_handler);
    EnableEvent(vs_pad_state.rcnt2_event);
    SetRCnt(RCntCNT2, 60000, RCntMdINTR);
    StartRCnt(RCntCNT2);
    vs_pad_state.show_frame_stats = 0;
    cd_init();
    gfx_init();
    {
        u_long *loading_picture = (u_long *)&shared_buffer;

        pos.vx = 0;
        pos.vy = 300;
        memset(&clut, 0, sizeof(clut));
        load_file(loading_picture, "\\LOAD02.TIM;1", 0);
        tim_load_images_at(loading_picture, &pos, &clut);
    }
    DrawSync(0);
    sound_init();
    cd_open_vs_archives();
    cd_read_member(VS_ARCHIVE_VS_ETC, 4, (u_long *)menu_vab_head);
    cd_read_member(VS_ARCHIVE_VS_ETC, 5, (u_long *)menu_vab_body);
    load_menu_sound_bank();
    cd_read_member(VS_ARCHIVE_VS_ETC, 20, (u_long *)vis_table_c.types);
    lineups[0].slot[0] = -1;
    lineups[0].slot[1] = -1;
    lineups[0].slot[2] = -1;
    lineups[1].slot[0] = -1;
    lineups[1].slot[1] = -1;
    lineups[1].slot[2] = -1;
    requested_items[0] = -1;
    requested_item_2p = -1;
    save_loaded_1p = 0;
    save_loaded_2p = 0;
    while (menu_vs_setup_run()) {
        match_load_resources();
        do {
            round_play();
            DrawSync(0);
            SsVabClose(sound_banks[0].vab);
            SsVabClose(sound_banks[1].vab);
        } while (round_index < round_count && round_wins[0] < 2 && round_wins_2p < 2);

        while (CdControl(CdlStop, 0, 0) == 0)
            ;

        if (both_items_requested != 0 && round_wins[0] != round_wins_2p) {
            match_end_screen_run();
            requested_items[0] = -1;
            requested_item_2p = -1;
        }
    }

    DrawSync(0);
    picture = (u_long *)&shared_buffer;
    pos2.vx = 0;
    pos2.vy = 60;
    memset(&clut2, 0, sizeof(clut2));
    gfx_setup_320x240();
    load_file(picture, "\\LOAD02.TIM;1", 0);
    tim_load_images_at(picture, &pos2, &clut2);
    DrawSync(0);
    *NEXT_PROGRAM_BYTE = 1;
    SsSetMVol(0, 0);
    SsVabClose(menu_sound_vab_id);
    SsEnd();
    *MAILBOX_BYTE_2 = 0;
    PadStop();
    ResetGraph(3);
    EnterCriticalSection();
    CloseEvent(vs_pad_state.vsync_event);
    ExitCriticalSection();

    return StopCallback();
}
