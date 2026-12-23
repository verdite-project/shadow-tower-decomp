/*
 * The player's hands: loading magic and equipment models into the hand
 * slots, starting hand actions and casts, launch vectors and magic shots,
 * and the per-hand cast and action updates.
 * Part of ST.EXE object st.player (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <kf/lib/abi.h>
#include <sys/types.h>
#include <stdarg.h>
#include <kf/lib/null.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/port_magic.h>
#include <RAND.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <INLINE_C.H>
#include <psyq/libc.h>
#include <game/cd/cd.h>
#include <game/anim/anim.h>
#include <game/core/data.h>
#include <game/effect/effect.h>
#include <game/gfx/gfx.h>
#include <game/ui/hud.h>
#include <game/player/player.h>
#include <game/core/scratch.h>
#include <game/world/vis.h>
#include <game/creature/creature.h>
#include <game/math/math.h>
#include <game/effect/effect_kinds.h>

/* Loads item `id`'s parts and textures into item slot `slot` (0xffff:
 * empty), freeing the slot's old effects. */
ADDRESS(0x8003ee38, 0x2f4)
void player_load_magic(u16 id, u8 slot) {
    u8 item = 255;
    DVECTOR pix[2] = { { 0, 0 }, { 64, 0 } };
    DVECTOR clut[2] = { { 0, 0 }, { 0, 6 } };
    StEffect *rec;
    int i;
    u8 *p;
    u16 n;
    u16 part;
    u_long size;

    if (id != 0xffff) {
        item = MAGIC_LIKE(id);
    }

    if (viewer.magic_ids[slot] != 255) {
        rec = effects.slots;
        i = ST_EFFECT_SLOTS;
        while (i--) {
            int side = rec->flags;

            if (side != ST_EFFECT_FREE) {
                side &= 0x20;
                if ((side != 0) == slot) {
                    if (rec->kind < EFFECT_KIND_BOW_SHOT_0) {
                        rec->flags = ST_EFFECT_FREE;
                    }

                    if (rec->kind >= 170 && rec->kind < 180) {
                        rec->flags = ST_EFFECT_FREE;
                    }
                }
            }

            rec++;
        }
    }

    viewer.magic_ids[slot] = item;
    KF_PORT_HOOK(magic_loaded, id, slot);
    if (item != 255) {
        viewer.magic_defs[slot] = &effects.defs[MAGIC_IN_HAND(item, slot)];
        cd_read_member(ARCHIVE_FDAT, MAGIC_FILE(id, item, 0), (u_long *)viewer.magic_buffers[slot]);
        p = viewer.magic_buffers[slot];
        n = *(u16 *)p;
        p += 4;
        part = slot * 8 + 96;
        while (n--) {
            size = *(u_long *)p;
            if (size >= 5) {
                world_state.model_files[part] = (StAnimFile *)p;
                model_offset_textures((Model *)(p + ((u_long *)p)[2]), &pix[slot], &clut[slot], 0);
            }

            p += size;
            part++;
        }

        cd_read_member(ARCHIVE_FDAT, MAGIC_FILE(id, item, 1), cd_file_buffer);
        tim_load_images_at(cd_file_buffer, &pix[slot], &clut[slot], 0);
        DrawSync(0);
        sound_bank_load(ARCHIVE_FDAT, MAGIC_FILE(id, item, 2), slot + 6);
    }

    viewer.magic_gauge_delay = 30;
    viewer.magic_gauge = 0;
    viewer.cast_gauge = 0;
    viewer.cast_request[slot] = -1;
    viewer.unk128[slot] = 0;
    viewer.shot_magic[slot] = 255;
    cd_wait_idle();
}

/* Loads equipment `id`'s model and textures into model slot `slot` (0xffff:
 * empty); a two-handed model (31..34) also fills the paired slot. */
ADDRESS(0x8003f12c, 0x3c0)
void player_load_equipment_model(u16 id, u8 slot, u8 reload) {
    DVECTOR pix[4] = { { 0, 0 }, { 64, 0 }, { 0, 128 }, { 64, 128 } };
    DVECTOR clut[4] = { { 0, 0 }, { 0, 2 }, { 0, 4 }, { 0, 6 } };
    ScratchPad *sp;
    ItemType *item;
    u8 model;
    u8 cur;
    u8 paired;
    u8 other;
    u8 pair;

    paired = 0;
    other = 0;
    sp = SCRATCHPAD;
    if (id != 0xffff) {
        item = &vis_table_c.types[id];
        model = item->model;
        KF_PORT_HOOK(held_model, id, &model);
    } else {
        model = 255;
    }

    viewer.weapon_gauge_delay = 15;
    viewer.weapon_gauge = 0;
    viewer.swing_gauge = 0;
    if (model != 255 && (cur = viewer.slot_model_ids[slot]) == model && reload) {
        cd_read_member(ARCHIVE_FDAT, cur * 4 + 485, cd_file_buffer);
        tim_load_images_at(cd_file_buffer, &pix[slot], &clut[slot], 0);
        DrawSync(0);
    }

    viewer.slot_model_ids[slot] = model;
    if (model >= 31 && model <= 34) {
        paired = 1;
        other = model + 29;
    }

    if (model != 255) {
        viewer.slot_model_info[slot] = &equipment_model_placements[model];
        if (paired) {
            pair = slot ^ 1;
            viewer.slot_model_info[pair] = &equipment_model_placements[other];
            cd_read_member(ARCHIVE_FDAT, model * 4 + 484, (u_long *)viewer.slot_model_files[slot]);
            cd_read_member(ARCHIVE_FDAT, other * 4 + 484, (u_long *)viewer.slot_model_files[pair]);
            anim_register(slot + 32, viewer.slot_model_files[slot]);
            model_offset_textures((Model *)sp->model, &pix[slot], &clut[slot], 0);
            anim_register(pair + 32, viewer.slot_model_files[pair]);
        } else {
            cd_read_member(ARCHIVE_FDAT, model * 4 + 484, (u_long *)viewer.slot_model_files[slot]);
            KF_PORT_HOOK(held_model_read, id, viewer.slot_model_files[slot], sizeof(equipment_model_buffers[0]));
            anim_register(slot + 32, viewer.slot_model_files[slot]);
            model_offset_textures((Model *)sp->model, &pix[slot], &clut[slot], 1);
        }

        cd_read_member(ARCHIVE_FDAT, model * 4 + 485, cd_file_buffer);
        tim_load_images_at(cd_file_buffer, &pix[slot], &clut[slot], 0);
        DrawSync(0);
        sound_bank_load(ARCHIVE_FDAT, model * 4 + 486, viewer.slot_sounds[slot] - 22);
    }

    if (slot < 2) {
        viewer.action_timers.halves[slot] = -1;
    }

    viewer.slot_anims[slot].slot = NULL;
    viewer.action_recoil = 0;
    viewer.shield_lowering = 0;
    viewer.hand_rot_x = 0;
    viewer.hand_rot_y = 0;
    viewer.hand_rot_z = 0;
    viewer.shield_raised = 0;
    cd_wait_idle();
}

/* Starts model slot `slot`'s action animation when it is idle. */
ADDRESS(0x8003f4ec, 0x184)
void player_start_hand_action(u8 value, u8 slot) {
    if (slot == 0) {
        if (viewer.action_timers.halves[0] != -1) {
            return;
        }

        if (viewer.action_timers.halves[1] >= 2048 && !viewer.shield_lowering) {
            return;
        }

        if (viewer.slot_model_ids[0] == 255) {
            return;
        }

        if (viewer.timers.halves[1][0] != 0) {
            return;
        }

        viewer.slot_anim_ids[0] = value;
        viewer.action_timers.halves[0] = 0;
        viewer.action_started = 1;
        pad_state.pressed &= ~pad_state.buttons[PAD_ACTION_RIGHT_HAND];
        viewer.action_timers.halves[2] = viewer.slot_model_info[0]->hit_time;
        viewer.action_sound_time[0] = viewer.slot_model_info[0]->sound_time;
        viewer.weapon_gauge_delay = 15;
    } else {
        if (viewer.action_timers.halves[slot] != -1 || viewer.action_timers.halves[0] != -1) {
            return;
        }

        if (viewer.cast_request[slot] != -1 || viewer.cast_request[0] != -1) {
            return;
        }

        if (viewer.slot_model_ids[slot] == 255) {
            return;
        }

        if (viewer.timers.halves[1][0] != 0) {
            return;
        }

        pad_state.pressed &= ~pad_state.buttons[PAD_ACTION_LEFT_HAND];
        viewer.slot_anim_ids[slot] = value;
        viewer.action_timers.halves[slot] = 0;
        viewer.action_started = 1;
        viewer.action_timers.halves[slot + 2] = viewer.slot_model_info[slot]->hit_time;
        viewer.action_sound_time[slot] = viewer.slot_model_info[slot]->sound_time;
    }
}

/* Starts item slot `slot`'s use when both model slots are idle. */
ADDRESS(0x8003f670, 0x94)
void player_start_cast(u8 unused, u8 slot) {
    Viewer *v;

    (void)unused;
    v = &viewer;
    if (*(s32 *)v->cast_request == -1 && v->action_timers.word == -1 && v->magic_ids[slot] != 255 &&
            !(v->status_flags & STATUS_PARALYZE_2) &&
            (!v->blocks_magic || v->timers.halves[12][0] != 0)) {
        v->cast_request[slot] = 0;
        v->cast_gauge = v->magic_gauge;
        v->magic_gauge = 0;
        v->magic_gauge_delay = 30;
    }
}

/*
 * Places an equipment effect: `pos` gets slot `slot`'s offset turned by the
 * viewer's matrix, and `dir` a `length`-long direction along `rot` (or the
 * viewer's facing when `rot` is null).
 */
ADDRESS(0x8003f704, 0x20c)
int player_get_launch_vector(int length, VECTOR *pos, SVECTOR *dir, SVECTOR *rot, int slot) {
    if (pos) {
        gte_SetRotMatrix(&viewer.camera_matrix);
        gte_ldv0(&viewer.shot_offsets[slot]);
        gte_rtv0();
        gte_stlvnl(pos);
        pos->vx += viewer.position.vx;
        pos->vy += viewer.position.vy;
        pos->vz += viewer.position.vz;
    }

    if (rot) {
        if (dir) {
            MATRIX m;
            SVECTOR v;

            memset(&v, 0, sizeof(v));
            v.vz = 4096;
            RotMatrixZYX(rot, &m);
            gte_SetRotMatrix(&m);
            gte_ldv0(&v);
            gte_rtv0();
            gte_stsv(dir);
            vector_scale(length, dir);
        }
    } else if (dir) {
        SVECTOR v;

        memset(&v, 0, sizeof(v));
        v.vz = 4096;
        gte_SetRotMatrix(&viewer.camera_matrix);
        gte_ldv0(&v);
        gte_rtv0();
        gte_stsv(dir);
        vector_scale(length, dir);
    }

    return 0;
}

/* The scratchpad model matrix (rotation and translation). */
#define PLAYER_MATRIX(sp) ((MATRIX *)&(sp)->part_pos)
/* Fires equipment slot `slot`'s effect of kind `kind`. va_start names
 * `kind`, so kind lives in its home slot: retail reads its low byte back
 * (lbu 128(sp)) for each effect request. */
ADDRESS(0x8003f910, 0x714)
void player_fire_magic_shot(int kind, int slot, ...) {
    VECTOR pos;
    VECTOR pos2;
    SVECTOR rot;
    SVECTOR dir;
    SVECTOR aim;
    ScratchPad *sp;
    int count;
    int speed;
    int length;
    int turn;
    int i;
    int side;
    va_list ap;

    KF_HOME_SLOT(ap, kind);
    side = slot << 5;
    sp = SCRATCHPAD;
    count = viewer.shots_left[slot] - 1;
    switch (kind) {
    case EFFECT_KIND_EXPLOSIVE:
        speed = 4096;
        goto shoot;
    case EFFECT_KIND_CORROSIVE_ELEMENTS:
        speed = 2048;
shoot:
        rot.vx = viewer.camera_rot.vx;
        rot.vy = viewer.camera_rot.vy;
        rot.vz = viewer.camera_rot.vz;
        player_get_launch_vector(700, &pos, &dir, &rot, slot);
        effect_spawn(10, side | 0x42, kind, &pos, &dir, speed, &viewer.rotation);
        break;
    case EFFECT_KIND_DUAL_POISON:
        i = 2;
        while (i--) {
            length = i * 32 - 16;
            aim.vx = viewer.camera_rot.vx - 512;
            aim.vy = viewer.camera_rot.vy + length;
            aim.vz = viewer.camera_rot.vz;
            player_get_launch_vector(700, &pos, &dir, &aim, slot);
            effect_spawn(10, side | 0x42, kind, &pos, &dir, 1024, &viewer.rotation);
            viewer.shot_offsets[slot].vx += 1024;
        }

        break;
    case EFFECT_KIND_BLAZE:
        length = 256;
        turn = 0;
        speed = 1024;
        goto spray;
    case EFFECT_KIND_FROZEN_HORNET:
        length = 384;
        turn = count * 32 - 80;
        speed = 512;
        goto spray;
    case EFFECT_KIND_BUBBLE_SHOWER:
        length = 256;
        turn = 128 - rand() / 128;
        speed = 768;
        goto spray;
    case EFFECT_KIND_QUEEN_EYES:
        length = 512;
        turn = 0;
        speed = 3072;
        goto spray;
    case EFFECT_KIND_ICE_SABRE:
        length = 384;
        turn = 0;
        speed = 8192;
        goto spray;
    case EFFECT_KIND_JUDGEMENT:
        length = 384;
        turn = 0;
        speed = 2048;
        goto spray;
    case EFFECT_KIND_CLEANSING_RAY:
        length = 320;
        turn = 0;
        speed = 8192;
        goto spray;
    case EFFECT_KIND_SLAYER:
        length = 768;
        turn = 0;
        speed = 1024;
        goto spray;
    case EFFECT_KIND_UNHOLY_SPIRITS:
        length = 320;
        turn = 0;
        speed = 1024;
spray:
        rot.vx = viewer.camera_rot.vx;
        rot.vy = viewer.camera_rot.vy + turn;
        rot.vz = viewer.camera_rot.vz;
        player_get_launch_vector(length, &pos, &dir, &rot, slot);
        rot.vx = viewer.camera_rot.vx;
        rot.vy = -viewer.camera_rot.vy;
        rot.vz = -viewer.camera_rot.vz;
        effect_spawn(10, side | 0x42, kind, &pos, &dir, speed, &rot, count);
        break;
    case EFFECT_KIND_BOW_SHOT_0:
    case EFFECT_KIND_BOW_SHOT_1:
    case EFFECT_KIND_BOW_SHOT_2:
    case EFFECT_KIND_BOW_SHOT_3:
        anim_get_vertex(32, viewer.slot_anim_ids[0], viewer.slot_model_info[0]->hit_time,
                viewer.slot_model_info[0]->shot_vertex, &dir);
        sp->model_t[0] = viewer.slot_model_info[slot]->pos_x;
        sp->model_t[1] = viewer.slot_model_info[slot]->pos_y;
        sp->model_t[2] = viewer.slot_model_info[slot]->pos_z;
        RotMatrix(&viewer.slot_model_info[slot]->rotation, PLAYER_MATRIX(sp));
        gte_SetRotMatrix(PLAYER_MATRIX(sp));
        gte_SetTransMatrix(PLAYER_MATRIX(sp));
        gte_ldv0(&dir);
        gte_rt();
        gte_stlvnl(&pos);
        dir.vx = pos.vx;
        dir.vy = pos.vy;
        dir.vz = pos.vz;
        rot = viewer.camera_rot;
        sp->model_t[0] = viewer.position.vx;
        sp->model_t[1] = viewer.position.vy;
        sp->model_t[2] = viewer.position.vz;
        RotMatrixZYX(&rot, PLAYER_MATRIX(sp));
        gte_SetRotMatrix(PLAYER_MATRIX(sp));
        gte_SetTransMatrix(PLAYER_MATRIX(sp));
        gte_ldv0(&dir);
        gte_rt();
        gte_stlvnl(&pos);
        anim_get_vertex(32, viewer.slot_anim_ids[0], viewer.slot_model_info[0]->hit_time,
                viewer.slot_model_info[0]->rotation.pad, &dir);
        sp->model_t[0] = viewer.slot_model_info[slot]->pos_x;
        sp->model_t[1] = viewer.slot_model_info[slot]->pos_y;
        sp->model_t[2] = viewer.slot_model_info[slot]->pos_z;
        RotMatrix(&viewer.slot_model_info[slot]->rotation, PLAYER_MATRIX(sp));
        gte_SetRotMatrix(PLAYER_MATRIX(sp));
        gte_SetTransMatrix(PLAYER_MATRIX(sp));
        gte_ldv0(&dir);
        gte_rt();
        gte_stlvnl(&pos2);
        dir.vx = pos2.vx;
        dir.vy = pos2.vy;
        dir.vz = pos2.vz;
        rot = viewer.camera_rot;
        sp->model_t[0] = viewer.position.vx;
        sp->model_t[1] = viewer.position.vy;
        sp->model_t[2] = viewer.position.vz;
        RotMatrixZYX(&rot, PLAYER_MATRIX(sp));
        gte_SetRotMatrix(PLAYER_MATRIX(sp));
        gte_SetTransMatrix(PLAYER_MATRIX(sp));
        gte_ldv0(&dir);
        gte_rt();
        gte_stlvnl(&pos2);
        vector_to_angles_ratan2(pos.vx - pos2.vx, pos.vy - pos2.vy, pos.vz - pos2.vz, &rot);
        vector_from_angles_zyx(&rot, &dir);
        if (kind == EFFECT_KIND_BOW_SHOT_0) {
            vector_scale(viewer.swing_gauge * 768 / 5120, &dir);
        } else {
            vector_scale(viewer.swing_gauge * 1024 / 5120, &dir);
        }

        pos.vx = pos2.vx;
        pos.vy = pos2.vy + viewer.bob_offset + viewer.eye_height_adjust;
        pos.vz = pos2.vz;
        effect_spawn(10, side | 0x42, kind, &pos, &dir, &rot, viewer.swing_gauge);
        break;
    }
}

/* Per hand: starts the queued magic, or recovers the second bar. */
ADDRESS(0x80040024, 0x288)
void player_update_cast(u8 hand) {
    ItemType *item;
    int active;
    int rate = 36;

    if (viewer.cast_request[hand] != -1) {
        if (hand) {
            if (viewer.equipment[EQUIP_SLOT_LEFT_RING] != EQUIP_NONE) {
                item = &vis_table_c.types[viewer.equipment[EQUIP_SLOT_LEFT_RING]];
                if (item->durability) {
                    player_cast_magic(viewer.magic_ids[hand], hand);
                }
            }
        } else {
            if (viewer.equipment[EQUIP_SLOT_RIGHT_RING] != EQUIP_NONE) {
                item = &vis_table_c.types[viewer.equipment[EQUIP_SLOT_RIGHT_RING]];
                if (item->durability) {
                    player_cast_magic(viewer.magic_ids[0], 0);
                }
            }
        }

        viewer.cast_request[hand] = -1;

        return;
    }

    active = 0;
    if (viewer.equipment[EQUIP_SLOT_RIGHT_RING] != EQUIP_NONE) {
        item = &vis_table_c.types[viewer.equipment[EQUIP_SLOT_RIGHT_RING]];
        if (item->durability) {
            active = viewer.equipment[EQUIP_SLOT_RIGHT_MAGIC] != EQUIP_NONE;
        }
    }

    if (viewer.equipment[EQUIP_SLOT_LEFT_RING] != EQUIP_NONE) {
        item = &vis_table_c.types[viewer.equipment[EQUIP_SLOT_LEFT_RING]];
        if (item->durability && viewer.equipment[EQUIP_SLOT_LEFT_MAGIC] != EQUIP_NONE) {
            active = 1;
        }
    }

    if (!viewer.blocks_magic || viewer.timers.halves[12][0] != 0) {
        if (!active) {
            return;
        }

        if (viewer.magic_gauge_delay == 0) {
            viewer.magic_gauge += (viewer.attributes[8] / (viewer.attributes[8] + 1000) * rate + 36)
                                  << 1;
            KF_PORT_HOOK(fix_focus_speed_magic);
            if (viewer.magic_gauge > 5120) {
                viewer.magic_gauge = 5120;
            }
        } else {
            viewer.magic_gauge_delay--;
        }
    } else {
        if (viewer.magic_gauge - 128 > 0) {
            viewer.magic_gauge -= 128;
        } else {
            viewer.magic_gauge = 0;
        }
    }
}

/* Steps hand `hand`'s swing or cast for its held item kind: the swing
 * timer viewer.action_timers.halves[hand] against its hit window (action_timers.halves[hand + 2]) and
 * its end (action_sound_time[hand]), the weapon gauge viewer.weapon_gauge, the hit search
 * over vis_table_a's entries and the item wear.
 *
 * The step and the gauge gain are loaded and then scaled in place
 * (`x = base; x += x * skill / n`): retail multiplies by the register
 * that holds 96 instead of shifting, and keeps the raw argument in a0.
 * In case 0..30 retail keeps the step's add ahead of the pad address
 * and the limit's load behind it, where the scheduler would otherwise
 * sink the add into the load gap: a loop note between them (a
 * statement macro's do/while (0)) and the pad pointer taken before the
 * limit reproduce that; the other two cases have neither.
 * The unused locals stand for stack retail reserves and never touches:
 * 24 bytes after sv, 32 after v and 8 after p. */
ADDRESS(0x800402ac, 0xc58)
void player_update_hand_action(u8 hand) {
    EquipmentModel *rec;
    SVECTOR sv;
    VECTOR unused1;
    SVECTOR unused2;
    VECTOR v;
    MATRIX unused3;
    CollisionRequest req;
    VECTOR p;
    SVECTOR unused4;
    Creature *e;
    Creature *hit;
    int d;
    int i;
    int r;
    int hr;
    u32 best;
    short dmg;
    int reach;
    int inc;
    int kind;
    CreatureType *def;

    rec = viewer.slot_model_info[hand];
    switch (viewer.slot_model_ids[hand]) {
    case 36 ... 54: {
        int cost;

        if (viewer.hand_rot_x != 0) {
            viewer.hand_rot_x >>= 1;
        }

        if (viewer.hand_rot_z != 0) {
            viewer.hand_rot_z >>= 1;
        }

        if (viewer.hand_rot_y != 0) {
            viewer.hand_rot_y -= viewer.hand_rot_y / 20;
        }

        if (viewer.action_timers.halves[hand] == -1) {
            break;
        }

        cost = rec->action_step;
        cost += cost * viewer.attributes[1] / 1600;
        if (viewer.action_timers.halves[hand ^ 1] != -1) {
            viewer.shield_lowering = 1;
        }

        if (viewer.shield_lowering) {
            viewer.action_timers.halves[hand] -= cost;
        } else if ((!(pad_state.held & pad_state.buttons[PAD_ACTION_RIGHT_HAND]) && hand == 0) ||
                   (!(pad_state.held & pad_state.buttons[PAD_ACTION_LEFT_HAND]) && hand != 0)) {
            viewer.action_timers.halves[hand] -= cost;
            viewer.shield_raised = 0;
        } else if (viewer.action_timers.halves[hand + 2] - cost <
                           viewer.action_timers.halves[hand] &&
                   viewer.action_timers.halves[hand] <= viewer.action_timers.halves[hand + 2]) {
            viewer.shield_raised = 1;
            sv.vx = 0;
            sv.vy = 0;
            sv.vz = rec->reach << 1;
            ApplyMatrix(&viewer.camera_matrix, &sv, &v);
            v.vy = v.vy * (3600 - rec->reach) / 1800;
            v.vx /= 4;
            v.vy /= 4;
            v.vz /= 4;
            d = 0xffff;
            i = 4;
            p.vx = viewer.position.vx;
            p.vy = viewer.position.vy;
            p.vz = viewer.position.vz;
            while (i--) {
                p.vx += v.vx;
                p.vy += v.vy;
                p.vz += v.vz;
                req.position = p;
                req.radius = 1024;
                req.height = 1024;
                r = creature_find_in_reach(&req, 4);
                if (r != -1) {
                    d = viewer.rotation.vy - (short)vis_table_a.entries[r].player_heading;
                    if (d > 2048) {
                        d -= 4096;
                    }

                    if (d < -2048) {
                        d += 4096;
                    }
                }
            }

            if (d != 0xffff) {
                viewer.hand_rot_y += (d - viewer.hand_rot_y) / 4;
            }
        } else if (viewer.action_started) {
            viewer.action_started = 0;
        } else {
            viewer.action_timers.halves[hand] += cost;
        }

        if ((u16)viewer.action_timers.halves[hand] > 4095) {
            viewer.action_timers.halves[hand] = -1;
            viewer.shield_lowering = 0;
            viewer.hand_rot_x = 0;
            viewer.hand_rot_y = 0;
            viewer.hand_rot_z = 0;
        }

        break;
    }
    case 31 ... 34: {
        int cost;

        if (viewer.action_timers.halves[hand] != -1) {
            cost = rec->action_step;
            cost += cost * viewer.attributes[1] / 1600;
            if (viewer.bow_released) {
                if (viewer.action_sound_time[hand] - cost >= viewer.action_timers.halves[hand]) {
                    viewer.action_timers.halves[hand] -= cost;
                } else {
                    viewer.action_timers.halves[hand] += cost;
                    if (viewer.action_timers.halves[hand] > viewer.action_timers.halves[hand + 2] &&
                            viewer.action_timers.halves[hand] <=
                                    viewer.action_timers.halves[hand + 2] + cost) {
                        kind = viewer.slot_model_ids[hand] + 13;
                        sound_play((viewer.slot_sounds[hand] - 24) / 2 + 22, 128);
                        viewer.action_timers.halves[hand] -= cost;
                        player_cast_magic(kind, hand);
                        viewer.action_timers.halves[hand] += cost;
                    }
                }
            } else if ((!(pad_state.held & pad_state.buttons[PAD_ACTION_RIGHT_HAND]) &&
                               hand == 0) ||
                       (!(pad_state.held & pad_state.buttons[PAD_ACTION_LEFT_HAND]) && hand != 0)) {
                viewer.bow_released = 1;
                viewer.swing_gauge = viewer.weapon_gauge;
                viewer.weapon_gauge = 0;
            } else if (viewer.action_timers.halves[hand + 2] - cost <
                               viewer.action_timers.halves[hand] &&
                       viewer.action_timers.halves[hand] <= viewer.action_timers.halves[hand + 2]) {
                inc = 96;
                inc += viewer.attributes[1] * inc / 800;
                viewer.weapon_gauge += inc * 2;
                if (viewer.weapon_gauge > 5120) {
                    viewer.weapon_gauge = 5120;
                }
            } else if (viewer.action_timers.halves[hand] == 0 && viewer.action_started) {
                viewer.action_started = 0;
                viewer.bow_released = 0;
            } else {
                {
                    int gain = 96;

                    gain += viewer.attributes[1] * gain / 800;
                    viewer.weapon_gauge += gain;
                }
                if (viewer.weapon_gauge > 5120) {
                    viewer.weapon_gauge = 5120;
                }

                viewer.action_timers.halves[hand] += cost;
                if (viewer.action_timers.halves[hand] > viewer.action_sound_time[hand] - cost &&
                        viewer.action_timers.halves[hand] <= viewer.action_sound_time[hand]) {
                    sound_play(viewer.slot_sounds[hand], 128);
                    player_wear_item(1, &viewer.equipment[EQUIP_SLOT_RIGHT_HAND]);
                }
            }

            if ((u16)viewer.action_timers.halves[hand] > 4095) {
                viewer.action_timers.halves[hand] = -1;
                viewer.action_recoil = 0;
                viewer.bow_released = 0;
            }

            viewer.action_timers.halves[hand ^ 1] = viewer.action_timers.halves[hand];
        } else {
            viewer.weapon_gauge_delay = 0;
        }

        break;
    }
    case 0 ... 30: {
        int cost;
        int max;
        PadState *pad;

        if (viewer.action_timers.halves[hand] != -1) {
            do {
                cost = rec->action_step;
                cost += cost * viewer.attributes[1] / 1600;
            } while (0);

            pad = &pad_state;
            max = rec->sound_time;
            if (pad->pressed & pad->buttons[PAD_ACTION_RIGHT_HAND]) {
                pad->pressed &= ~pad->buttons[PAD_ACTION_RIGHT_HAND];
            }

            if (viewer.action_recoil && !(viewer.action_timers.halves[hand + 2] - cost <
                                                viewer.action_timers.halves[hand])) {
                viewer.action_timers.halves[hand] -= cost;
            } else if (viewer.action_started) {
                viewer.swing_gauge = viewer.weapon_gauge;
                viewer.weapon_gauge = 0;
                viewer.action_started = 0;
            } else {
                viewer.action_timers.halves[hand] += cost;
            }

            if (viewer.action_sound_time[hand] - cost < viewer.action_timers.halves[hand] &&
                    viewer.action_timers.halves[hand] <= viewer.action_sound_time[hand]) {
                sound_play(viewer.slot_sounds[hand], 128);
                if (viewer.action_sound_time[hand] >= max) {
                    viewer.action_sound_time[hand] = 5000;
                } else {
                    viewer.action_sound_time[hand] = viewer.action_sound_time[hand];
                }
            }

            if (viewer.slot_model_ids[hand] < 36 || viewer.slot_model_ids[hand] > 254) {
                if (viewer.action_timers.halves[hand + 2] - cost <
                                viewer.action_timers.halves[hand] &&
                        viewer.action_timers.halves[hand] <=
                                viewer.action_timers.halves[hand + 2]) {
                    int side;

                    e = vis_table_a.entries;
                    best = -1;
                    hit = NULL;
                    hr = 0;
                    dmg = 0;
                    reach = viewer.slot_model_info[hand]->reach;
                    for (vis_table_a.current_index = 0; vis_table_a.current_index < CREATURE_ROOM;
                            vis_table_a.current_index++, e++) {
                        if (e->spawn_chance != 255) {
                            creature_set_current(e);
                            if (e->state == CREATURE_STATE_ACTIVE && e->status.bytes[3] != 1 &&
                                    e->hp != 0 &&
                                    (side = creature_test_player_aim(e, reach)) != 0 &&
                                    e->player_dist_sq < best) {
                                best = e->player_dist_sq;
                                hit = e;
                                hr = side;
                            }
                        }
                    }

                    if (hit != NULL) {
                        dmg = creature_take_damage(
                                hit, hr, viewer.swing_gauge, viewer.weapon_attack, 0);
                        hud_queue_damage_number(dmg);
                    }

                    if (hr != 0 && dmg != -1) {
                        def = &vis_table_a.types[hit->type];
                        if (dmg * 4 < def->max_hp) {
                            viewer.weapon_wear += 3;
                        } else if (dmg * 2 < def->max_hp) {
                            viewer.weapon_wear += 2;
                        } else if (dmg < def->max_hp) {
                            viewer.weapon_wear += 1;
                        }

                        if (viewer.weapon_wear >= 7) {
                            viewer.weapon_wear -= 7;
                            player_wear_item(1, &viewer.equipment[EQUIP_SLOT_RIGHT_HAND]);
                        }
                    }
                }

                if ((u16)viewer.action_timers.halves[hand] > 4095) {
                    viewer.action_timers.halves[hand] = -1;
                    viewer.action_recoil = 0;
                }
            }
        } else {
            viewer.action_recoil = 0;
            if (!(pad_state.held & pad_state.buttons[PAD_ACTION_RIGHT_HAND])) {
                if (viewer.weapon_gauge_delay == 0) {
                    inc = 96;
                    inc += viewer.attributes[1] / (viewer.attributes[1] + 1000) * inc;
                    KF_PORT_HOOK(fix_focus_speed_weapon, &inc);
                    if (viewer.equipment[EQUIP_SLOT_LEFT_HAND] != EQUIP_NONE &&
                            viewer.action_timers.halves[1] >= 0) {
                        inc >>= 1;
                    }

                    viewer.weapon_gauge += inc * 2;
                    if (viewer.weapon_gauge > 5120) {
                        viewer.weapon_gauge = 5120;
                    }
                } else {
                    viewer.weapon_gauge_delay--;
                }
            }
        }

        break;
    }
    case 255: /* no item: an empty out-of-range label; with it GCC dispatches
               * by the compare tree retail has instead of a jump table */
        break;
    }
}

/* Starts hand `hand` casting magic `magic` if it is idle and the magic
 * points cover the cost: per-magic cast timers and launch offsets, then
 * the hand's item wears unless the magic is 44..47. */
ADDRESS(0x80040f04, 0x24c)
void player_cast_magic(u8 magic, u8 hand) {
    StEffectDef *rec;
    int cost;
    SVECTOR unused;

    if (viewer.shot_magic[hand] != 255 || magic == 255) {
        return;
    }

    rec = &effects.defs[MAGIC_IN_HAND(magic, hand)];
    cost = rec->mp_cost;
    if (viewer.mp < cost) {
        return;
    }

    KF_PORT_HOOK(magic_cast, MAGIC_IN_HAND(magic, hand), &cost);
    viewer.mp -= cost;
    viewer.shot_magic[hand] = magic;
    switch (magic) {
    case EFFECT_KIND_EXPLOSIVE:
    case EFFECT_KIND_CORROSIVE_ELEMENTS:
        viewer.shot_countdown[hand] = 1;
        viewer.shots_left[hand] = 1;
        viewer.shot_interval[hand] = 1;
        viewer.shot_offsets[hand].vx = 0;
        viewer.shot_offsets[hand].vy = 50;
        viewer.shot_offsets[hand].vz = 0;
        break;
    case EFFECT_KIND_DUAL_POISON:
        viewer.shot_countdown[hand] = 1;
        viewer.shots_left[hand] = 1;
        viewer.shot_interval[hand] = 1;
        viewer.shot_offsets[hand].vx = -512;
        viewer.shot_offsets[hand].vy = -1024;
        viewer.shot_offsets[hand].vz = 0;
        break;
    case EFFECT_KIND_FROZEN_HORNET:
        viewer.shots_left[hand] = 4;
        viewer.shot_interval[hand] = 8;
        viewer.shot_offsets[hand].vx = 0;
        viewer.shot_offsets[hand].vy = 200;
        viewer.shot_offsets[hand].vz = 0;
        goto fire;
    case EFFECT_KIND_BUBBLE_SHOWER:
        viewer.shots_left[hand] = 3;
        viewer.shot_interval[hand] = 4;
        viewer.shot_offsets[hand].vx = 0;
        viewer.shot_offsets[hand].vy = 200;
        viewer.shot_offsets[hand].vz = 0;
        goto fire;
    case EFFECT_KIND_JUDGEMENT:
        viewer.shots_left[hand] = 2;
        viewer.shot_interval[hand] = 4;
        viewer.shot_offsets[hand].vx = 0;
        viewer.shot_offsets[hand].vy = 200;
        viewer.shot_offsets[hand].vz = 0;
        goto fire;
    case EFFECT_KIND_BLAZE:
    case EFFECT_KIND_ICE_SABRE:
    case EFFECT_KIND_QUEEN_EYES:
    case EFFECT_KIND_CLEANSING_RAY:
    case EFFECT_KIND_SLAYER:
    case EFFECT_KIND_UNHOLY_SPIRITS:
        viewer.shots_left[hand] = 1;
        viewer.shot_interval[hand] = 1;
        viewer.shot_offsets[hand].vx = 0;
        viewer.shot_offsets[hand].vy = 200;
        viewer.shot_offsets[hand].vz = 0;
fire:
        viewer.shot_countdown[hand] = 1;
        break;
    case EFFECT_KIND_BOW_SHOT_0:
    case EFFECT_KIND_BOW_SHOT_1:
    case EFFECT_KIND_BOW_SHOT_2:
    case EFFECT_KIND_BOW_SHOT_3:
        viewer.shot_countdown[hand] = 1;
        viewer.shots_left[hand] = 1;
        viewer.shot_interval[hand] = 1;
        break;
    }

    viewer.magic_defs[hand] = rec;
    switch (magic) {
    case EFFECT_KIND_BOW_SHOT_0:
    case EFFECT_KIND_BOW_SHOT_1:
    case EFFECT_KIND_BOW_SHOT_2:
    case EFFECT_KIND_BOW_SHOT_3:
        break;
    default:
        if (hand) {
            player_wear_item(1, &viewer.equipment[EQUIP_SLOT_LEFT_RING]);
        } else {
            player_wear_item(1, &viewer.equipment[EQUIP_SLOT_RIGHT_RING]);
        }
    }
}
