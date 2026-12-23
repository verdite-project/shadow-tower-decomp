/*
 * Player motion: moving along a heading with wall sliding, the per-frame
 * motion, looking and walking.
 * Part of ST.EXE object st.player (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <kf/lib/port_hook.h>
#include <LIBGTE.H>
#include <INLINE_C.H>
#include <psyq/libc.h>
#include <game/core/data.h>
#include <game/player/player.h>
#include <game/sound/sound.h>
#include <game/world/vis.h>
#include <game/math/math.h>
#include <game/collision/collision.h>

/* Moves the viewer `speed` units along heading `angle`, sliding along the
 * walls collision_query reports (at most three tries), and keeps the motion
 * in viewer.velocity.
 */
ADDRESS(0x80041150, 0x4dc)
void player_move(int angle, int speed) {
    VECTOR vel;
    VECTOR d;
    SVECTOR n;
    int hits;
    int tries;
    int slid;
    int slid_a;
    int slid_b;
    int ang;
    int dy;
    int initial_z;
    Viewer *source;

    slid_a = 0;
    slid_b = 0;
    slid = 0;
    tries = 0;
    vel.vx = rcos(angle) * speed / 4096;
    initial_z = rsin(angle) * speed / 4096;
    source = &viewer;
    vis_lists.position = source->position;
    vel.vz = initial_z;
    vis_lists.radius = 256;
    vis_lists.height = 1600;
    vel.vy = source->vertical_speed;
    vis_lists.tests = 1074;
loop:
    viewer.velocity.vz = vel.vz + viewer.push_z;
    viewer.velocity.vx = vel.vx + viewer.push_x;
    viewer.velocity.vy = vel.vy;
    vis_lists.velocity = viewer.velocity;
    vis_lists.heading = ratan2(viewer.velocity.vz, viewer.velocity.vx);
    vis_lists.speed = SquareRoot0(vel.vx * vel.vx + vel.vz * vel.vz);
    vis_lists.floor_push_x = 0;
    vis_lists.floor_push_y = 0;
    vis_lists.floor_push_z = 0;
    hits = collision_query(&vis_lists);
    if (hits == 0) {
move:
        viewer.position.vx += vel.vx;
        viewer.position.vy += vel.vy;
        viewer.position.vz += vel.vz;
        goto done;
    }

    if (tries++ >= 3) {
        goto done;
    }

    if (hits & 1) {
        if (!(hits & ~1)) {
            goto move;
        }
    }

    if (hits & 2) {
        vel.vx = (1 - (vis_lists.wall_dist - 256)) * vis_lists.wall_normal.vx / 4096;
        vel.vz = (1 - (vis_lists.wall_dist - 256)) * vis_lists.wall_normal.vz / 4096;
        if (slid_a) {
            goto move;
        }

        slid_a = 1;
        ang = ratan2(vis_lists.wall_normal.vz, vis_lists.wall_normal.vx);
        vis_lists.hit_normal_heading = (short)ang;
        hits = speed * rcos(angle - (ang + 1024)) / 4096;
        vis_lists.slide_speed = hits;
    } else if (hits & 8) {
        vel.vx = (1 - (vis_lists.low_wall_dist - 256)) * vis_lists.low_wall_normal.vx / 4096;
        vel.vz = (1 - (vis_lists.low_wall_dist - 256)) * vis_lists.low_wall_normal.vz / 4096;
        if (slid_b) {
            goto move;
        }

        slid_b = 1;
        ang = ratan2(vis_lists.low_wall_normal.vz, vis_lists.low_wall_normal.vx);
        vis_lists.hit_normal_heading = (short)ang;
        hits = speed * rcos(angle - (ang + 1024)) / 4096;
        vis_lists.slide_speed = hits;
    } else if (hits & 0x50) {
        collision_locate_hit_body((VECTOR *)&viewer.position.vx);
        d.vx = viewer.position.vx - vis_lists.hit_body_position.vx;
        d.vy = 0;
        d.vz = viewer.position.vz - vis_lists.hit_body_position.vz;
        VectorNormalS(&d, &n);
        dy = vis_lists.hit_body_dist - vis_lists.hit_body_radius - 256;
        if (hits & 0x10) {
            dy = vis_lists.hit_body_dist - vis_lists.hit_body_radius - 768;
        }

        dy = 1 - dy;
        vel.vx = dy * n.vx / 4096;
        vel.vz = dy * n.vz / 4096;
        if (slid) {
            goto done;
        }

        slid = 1;
        ang = ratan2(d.vz, d.vx);
        vis_lists.hit_normal_heading = ang;
        hits = speed * rcos(angle - (ang + 1024)) / 4096;
        vis_lists.slide_speed = hits;
    } else {
        goto done;
    }

    if (hits != 0) {
        vel.vx += rcos(ang + 1024) * hits / 4096;
        vel.vz += rsin(ang + 1024) * hits / 4096;
    }

    goto loop;
done:
    viewer.push_x += vis_lists.floor_push_x / 4;
    viewer.push_z += vis_lists.floor_push_z / 4;
    viewer.velocity.vx = vel.vx;
    viewer.velocity.vy = vel.vy;
    viewer.velocity.vz = vel.vz;
}

/* The coasting vertical offset player_update_motion halves each frame. */
DATA(0x8008803c, 0x2, ".sdata")
static s16 vertical_speed_pitch = 0;

/* Coasts the viewer on its push offsets while it is not walking (sliding
 * along walls as player_move does), then steps the vertical speed
 * against the floor, the head bob and the footsteps, and records the
 * visible record the viewer stands in.
 */
ADDRESS(0x8004162c, 0x720)
void player_update_motion(void) {
    VECTOR vel;
    int hits;
    int push;
    int slid_a;
    int slid_b;
    int ang;
    int speed;
    short heading;
    int d;
    int s;

    memset(&vel, 0, sizeof(vel));
    slid_b = 0;
    slid_a = 0;
    if (viewer.walk_speed == 0 || viewer.motion_stopped != 0) {
        int initial_x = viewer.push_x;
        int initial_z = viewer.push_z;

        vis_lists.position = viewer.position;
        vis_lists.radius = 256;
        vis_lists.height = 1600;
        vis_lists.tests = 1074;
        vel.vx = initial_x;
        vel.vy = viewer.vertical_speed;
        vel.vz = initial_z;
        speed = SquareRoot0(initial_x * initial_x + initial_z * initial_z);
        heading = ratan2(vel.vz, vel.vx);
loop:
        vis_lists.heading = 9999;
        vis_lists.velocity.vx = vel.vx;
        vis_lists.velocity.vy = vel.vy;
        vis_lists.velocity.vz = vel.vz;
        vis_lists.speed = SquareRoot0(vel.vx * vel.vx + vel.vz * vel.vz);
        vis_lists.floor_push_x = 0;
        vis_lists.floor_push_y = 0;
        vis_lists.floor_push_z = 0;
        hits = collision_query(&vis_lists);
        if (hits == 0) {
move:
            viewer.position.vx += vel.vx;
            viewer.position.vy += vel.vy;
            viewer.position.vz += vel.vz;
            goto done;
        }

        if (hits & 1) {
            viewer.position.vx += vel.vx;
            viewer.position.vy += vel.vy;
            viewer.position.vz += vel.vz;
        }

        if (hits & 2) {
            vel.vx = (1 - (vis_lists.wall_dist - 256)) * vis_lists.wall_normal.vx / 4096;
            vel.vz = (1 - (vis_lists.wall_dist - 256)) * vis_lists.wall_normal.vz / 4096;
            if (slid_a) {
                goto move;
            }

            slid_a = 1;
            ang = ratan2(vis_lists.wall_normal.vz, vis_lists.wall_normal.vx);
            vis_lists.hit_normal_heading = ang;
            push = speed * rcos(heading - (ang + 1024)) / 4096;
            vis_lists.slide_speed = push;
        } else if (hits & 8) {
            vel.vx = (1 - (vis_lists.low_wall_dist - 256)) * vis_lists.low_wall_normal.vx / 4096;
            vel.vz = (1 - (vis_lists.low_wall_dist - 256)) * vis_lists.low_wall_normal.vz / 4096;
            if (slid_b) {
                goto move;
            }

            slid_b = 1;
            ang = ratan2(vis_lists.low_wall_normal.vz, vis_lists.low_wall_normal.vx);
            vis_lists.hit_normal_heading = ang;
            push = speed * rcos(heading - (ang + 1024)) / 4096;
            vis_lists.slide_speed = push;
        } else {
            goto done;
        }

        if (push != 0) {
            vel.vx += rcos(ang + 1024) * push / 4096;
            vel.vz += rsin(ang + 1024) * push / 4096;
        }

        goto loop;
done:
        viewer.push_x += vis_lists.floor_push_x / 4;
        viewer.push_z += vis_lists.floor_push_z / 4;
        viewer.velocity.vx = vel.vx;
        viewer.velocity.vy = vel.vy;
        viewer.velocity.vz = vel.vz;
    }

    player_check_fall_death();
    d = vis_lists.next_floor_dist - 1600;
    if (d < 0) {
        if (viewer.vertical_speed > 0) {
            play_landing_sound(viewer.vertical_speed);
            viewer.vertical_speed >>= 2;
        } else if (viewer.vertical_speed < 0) {
            if (d >= -1024) {
                viewer.walk_speed_max = 0;
            }

            viewer.vertical_speed -= 48;
            if (vis_lists.next_floor_dist - viewer.vertical_speed > 1600) {
                viewer.vertical_speed = vis_lists.next_floor_dist - 1600;
            }
        } else if (d >= -31) {
            viewer.vertical_speed -= d;
        } else {
            if (d >= -1024) {
                viewer.walk_speed_max = 0;
            }

            viewer.vertical_speed -= 16;
        }
    } else if (d > 0) {
        if (viewer.vertical_speed > 0) {
            if (d < 1025) {
                viewer.walk_speed_max = 0;
            }

            if ((vis_lists.hits & ~15) == 0) {
                viewer.vertical_speed += 48;
            }
        } else if (viewer.vertical_speed < 0) {
            viewer.vertical_speed /= 2;
        } else if (d < 32) {
            viewer.vertical_speed += d;
        } else {
            if (d < 1025) {
                viewer.walk_speed_max = 0;
            }

            viewer.vertical_speed += 16;
        }
    } else {
        viewer.unk239 = 0;
        viewer.vertical_speed = 0;
    }

    KF_PORT_HOOK(player_vertical_speed);
    if (viewer.vertical_speed > 128) {
        vertical_speed_pitch = (viewer.vertical_speed - 128) / 2;
    } else if (viewer.vertical_speed < -128) {
        vertical_speed_pitch = (viewer.vertical_speed + 128) / 2;
    } else {
        vertical_speed_pitch /= 2;
    }

    viewer.fall_pitch = vertical_speed_pitch;
    if (viewer.unk239 == 0) {
        if (game_settings.walk_bob) {
            viewer.bob_phase = (viewer.bob_phase + viewer.walk_speed) & 0xfff;
            s = rsin(viewer.bob_phase) >> 5;
            if (s < 0) {
                s = -s;
            }

            viewer.bob_offset = s - (s >> 2);
        } else {
            viewer.bob_offset = 0;
        }

        if (viewer.unk239 == 0 && viewer.vertical_speed < 256) {
            if (viewer.walk_speed < viewer.walk_speed_max >> 2) {
                viewer.footstep_timer -= viewer.walk_speed * 3;
            } else if (viewer.walk_speed < viewer.walk_speed_max >> 1) {
                viewer.footstep_timer -= viewer.walk_speed * 3 / 2;
            } else {
                viewer.footstep_timer -= viewer.walk_speed;
            }

            if (viewer.footstep_timer < 0) {
                viewer.footstep_timer = 2048;
                play_footstep_sound(viewer.walk_speed);
            }
        }
    }

    player_update_submersion();
    if (vis_lists.hit_block != -1) {
        viewer.prev_block_record = viewer.block_record;
        viewer.block_record = &vis_records[vis_lists.hit_block];
        viewer.block = vis_lists.hit_block;
    }
}

ADDRESS(0x80041d4c, 0x354)
void player_update_look(void) {
    if (pad_state.held & pad_state.buttons[PAD_ACTION_TURN_LEFT]) {
        viewer.yaw_speed += viewer.yaw_speed_max >> 2;
        if (viewer.yaw_speed_max < viewer.yaw_speed) {
            viewer.yaw_speed = viewer.yaw_speed_max;
        }
    } else if (pad_state.held & pad_state.buttons[PAD_ACTION_TURN_RIGHT]) {
        viewer.yaw_speed -= viewer.yaw_speed_max >> 2;
        if (viewer.yaw_speed < -viewer.yaw_speed_max) {
            viewer.yaw_speed = -viewer.yaw_speed_max;
        }
    } else if (viewer.yaw_speed > 0) {
        viewer.yaw_speed -= viewer.yaw_speed_max >> 2;
        if (viewer.yaw_speed < 0) {
            viewer.yaw_speed = 0;
        }
    } else if (viewer.yaw_speed < 0) {
        viewer.yaw_speed += viewer.yaw_speed_max >> 2;
        if (viewer.yaw_speed > 0) {
            viewer.yaw_speed = 0;
        }
    }

    KF_PORT_HOOK(player_turn_speed);
    viewer.view_rot.vy = (viewer.view_rot.vy + viewer.yaw_speed) & 0xfff;
    if (pad_state.held & pad_state.buttons[PAD_ACTION_LOOK_UP]) {
        if (pad_state.held & pad_state.buttons[PAD_ACTION_LOOK_DOWN]) {
            if (viewer.view_rot.vx > 2048) {
                int limit = (4224 - viewer.view_rot.vx) >> 2;

                viewer.pitch_speed += 8;
                if (limit < viewer.pitch_speed) {
                    viewer.pitch_speed = limit;
                    if (limit == 0) {
                        viewer.pitch_speed = 4224 - viewer.view_rot.vx;
                    }
                }
            } else if (viewer.view_rot.vx < 2048) {
                int limit = -((viewer.view_rot.vx - 128) >> 2);

                viewer.pitch_speed -= 8;
                if (viewer.pitch_speed < limit) {
                    viewer.pitch_speed = limit;
                    if (limit == 0) {
                        s16 offset = viewer.view_rot.vx - 128;

                        viewer.pitch_speed = -offset;
                    }
                }
            }
        } else {
            viewer.pitch_speed -= 3;
            if (viewer.pitch_speed < -32) {
                viewer.pitch_speed = -32;
            }
        }
    } else if (pad_state.held & pad_state.buttons[PAD_ACTION_LOOK_DOWN]) {
        viewer.pitch_speed += 3;
        if (viewer.pitch_speed > 32) {
            viewer.pitch_speed = 32;
        }
    } else if (viewer.pitch_speed > 0) {
        viewer.pitch_speed -= 3;
        if (viewer.pitch_speed < 0) {
            viewer.pitch_speed = 0;
        }
    } else if (viewer.pitch_speed < 0) {
        viewer.pitch_speed += 3;
        if (viewer.pitch_speed > 0) {
            viewer.pitch_speed = 0;
        }
    }

    KF_PORT_HOOK(player_look_speed);
    if (viewer.pitch_speed > 0) {
        viewer.view_rot.vx = (viewer.view_rot.vx + viewer.pitch_speed) & 0xfff;
        if (angle_signed_greater(viewer.view_rot.vx, 700)) {
            viewer.view_rot.vx = 700;
        }
    } else if (viewer.pitch_speed < 0) {
        viewer.view_rot.vx = (viewer.view_rot.vx + viewer.pitch_speed) & 0xfff;
        if (angle_signed_greater(3396, viewer.view_rot.vx)) {
            viewer.view_rot.vx = 3396;
        }
    }

    KF_PORT_HOOK(player_update_look);
}

/* Walks the viewer from the held buttons: accelerates the walk velocity
 * (viewer.walk_velocity) towards viewer.walk_speed_max or lets it decay, turns it by the
 * yaw and moves the viewer along it (player_move); eases the push
 * offsets viewer.push_x..push_z back and adds the area's drift. */
ADDRESS(0x800420a0, 0x580)
void player_update_walk(void) {
    SVECTOR sv;
    VECTOR v;
    VECTOR sq;
    MATRIX m;
    SVECTOR rot;
    int ang;

    if (pad_state.held & pad_state.buttons[PAD_ACTION_FORWARD]) {
        v.vz = viewer.walk_velocity.vz + (viewer.walk_speed_max >> 2);
        if (v.vz <= viewer.walk_speed_max) {
            viewer.walk_velocity.vz = v.vz;
        } else {
            viewer.walk_velocity.vz = viewer.walk_speed_max;
        }
    } else if (pad_state.held & pad_state.buttons[PAD_ACTION_BACK]) {
        v.vz = viewer.walk_velocity.vz - (viewer.walk_speed_max >> 2);
        if (v.vz >= -viewer.walk_speed_max) {
            viewer.walk_velocity.vz = v.vz;
        } else {
            viewer.walk_velocity.vz = -viewer.walk_speed_max;
        }
    } else if (viewer.walk_velocity.vz > 0) {
        viewer.walk_velocity.vz -= viewer.walk_speed_max >> 3;
        if (viewer.walk_velocity.vz < 0) {
            viewer.walk_velocity.vz = 0;
        }
    } else if (viewer.walk_velocity.vz < 0) {
        viewer.walk_velocity.vz += viewer.walk_speed_max >> 3;
        if (viewer.walk_velocity.vz > 0) {
            viewer.walk_velocity.vz = 0;
        }
    }

    if ((pad_state.held & pad_state.buttons[PAD_ACTION_MOVE_RIGHT]) &&
            !(pad_state.held & pad_state.buttons[PAD_ACTION_MOVE_LEFT])) {
        v.vx = viewer.walk_velocity.vx + (viewer.walk_speed_max >> 2);
        if (v.vx <= viewer.walk_speed_max) {
            viewer.walk_velocity.vx = v.vx;
        } else {
            viewer.walk_velocity.vx = viewer.walk_speed_max;
        }
    } else if ((pad_state.held & pad_state.buttons[PAD_ACTION_MOVE_LEFT]) &&
               !(pad_state.held & pad_state.buttons[PAD_ACTION_MOVE_RIGHT])) {
        v.vx = viewer.walk_velocity.vx - (viewer.walk_speed_max >> 2);
        if (v.vx >= -viewer.walk_speed_max) {
            viewer.walk_velocity.vx = v.vx;
        } else {
            viewer.walk_velocity.vx = -viewer.walk_speed_max;
        }
    } else if (viewer.walk_velocity.vx > 0) {
        viewer.walk_velocity.vx -= viewer.walk_speed_max >> 3;
        if (viewer.walk_velocity.vx < 0) {
            viewer.walk_velocity.vx = 0;
        }
    } else if (viewer.walk_velocity.vx < 0) {
        viewer.walk_velocity.vx += viewer.walk_speed_max >> 3;
        if (viewer.walk_velocity.vx > 0) {
            viewer.walk_velocity.vx = 0;
        }
    }

    KF_PORT_HOOK(player_walk_velocity);
    gte_ldlvl(&viewer.walk_velocity);
    gte_sqr0();
    gte_stlvnl(&sq);
    viewer.walk_speed = SquareRoot0(sq.vx + sq.vz);
    if (viewer.walk_speed == 0) {
        v.vz = 0;
        v.vx = 0;
    } else {
        if (viewer.walk_velocity.vx < 0) {
            sq.vx = -sq.vx;
        }

        if (viewer.walk_velocity.vz < 0) {
            sq.vz = -sq.vz;
        }

        v.vx = sq.vx / viewer.walk_speed;
        v.vz = sq.vz / viewer.walk_speed;
    }

    rot.vx = 0;
    rot.vz = 0;
    rot.vy = -viewer.view_rot.vy;
    RotMatrix(&rot, &m);
    sv.vx = v.vx;
    sv.vy = v.vy;
    sv.vz = v.vz;
    gte_SetRotMatrix(&m);
    gte_ldv0(&sv);
    gte_rtv0();
    gte_stlvnl(&v);
    ang = ratan2(v.vz, v.vx);
    gte_ldlvl(&v);
    gte_sqr0();
    gte_stlvnl(&sq);
    viewer.walk_speed = SquareRoot0(sq.vx + sq.vz);
    viewer.push_x -= viewer.push_x / 4;
    viewer.push_y -= viewer.push_y / 4;
    viewer.push_z -= viewer.push_z / 4;
    if (viewer.push_x > -4 && viewer.push_x < 4) {
        viewer.push_x = 0;
    }

    if (viewer.push_y > -4 && viewer.push_y < 4) {
        viewer.push_y = 0;
    }

    if (viewer.push_z > -4 && viewer.push_z < 4) {
        viewer.push_z = 0;
    }

    viewer.push_x += vis_table_b.push_x / 4;
    viewer.push_z += vis_table_b.push_z / 4;
    viewer.push_x += vis_table_a.push_x / 2;
    viewer.push_z += vis_table_a.push_z / 2;
    if (viewer.walk_speed != 0 && viewer.motion_stopped == 0) {
        player_move(ang, viewer.walk_speed);
    }
}
