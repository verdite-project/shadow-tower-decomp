/*
 * FDAT_302.BIN: the map's later handlers. Part of object fdat_302.main,
 * after the shared creature_pick_move.c.
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <game/cd/cd.h>
#include <game/gfx/gfx.h>
#include <game/anim/anim.h>
#include <game/sound/sound.h>
#include <game/core/data.h>
#include <game/world/vis.h>
#include <maps/fdat.h>
#include <game/menu/menu.h>
#include <game/effect/effect.h>
#include <game/input/pad.h>
#include <game/model/model_load.h>
#include <game/creature/creature.h>
#include <game/object/object.h>
#include <game/player/player.h>
#include <game/world/world.h>

/* The current entry's handler: the animation steps as creature_step_script does;
 * kind 0 at the end of entry 0's dying stage turns to its scripts 7 and 9
 * and leaves (scene word 2). */
ADDRESS(0x801edc60, 0x13c)
void map_step_creature(void) {
    Creature *e = vis_table_a.current;
    CreatureType *r = vis_table_a.current_type;

    e->anim_frame += e->anim_step;
    if (creature_step_hurt_timer(e) == 1) {
        return;
    }

    if (e->anim_step >= 0 ? (short)e->anim_frame >= 4096 : (short)e->anim_frame <= 0) {
        if (e->type == 0 && fdat_801ee474 == 1) {
            e->flags |= CREATURE_FLAG_TALKS;
            r->scripts[7]->command = 0x72;
            r->scripts[9]->command = 0x70;
            r->scripts[9]->anim_step = -192;
            creature_force_talk(e, 0, 0);
            fdat_801ee474 = 2;
        } else {
            e->script_state = 0xff;
            creature_pick_move();
        }
    }

    if (e->script != NULL) {
        creature_run_script_command(e);
        e->script_state = 0xf0;
    }
}

/* Moves the viewer, every live table A entry and every live effect 24576
 * along z (`up`) or back. */
ADDRESS(0x801edd9c, 0x104)
void map_shift_player_and_creatures(int up) {
    Creature *e = vis_table_a.entries;
    StEffect *fx = effects.slots;
    int dz = 24576;
    int i;

    if (up == 0) {
        dz = -24576;
    }

    viewer.position.vz += dz;
    i = CREATURE_ROOM;
    while (i--) {
        if (e->spawn_chance != 0xff) {
            e->position.vz += dz;
            creature_move(e);
        }

        e++;
    }

    i = ST_EFFECT_SLOTS;
    while (i--) {
        if (fx->flags != ST_EFFECT_FREE) {
            fx->position.vz += dz;
        }

        fx++;
    }
}

/* The hall scene: fades out, puts the viewer at the hall's start, fades
 * in with table A entry 0 awake (loading its model if needed); unless
 * record 0's stream counter has started it is handed to its exit. */
ADDRESS(0x801edea0, 0x1f0)
void map_warp_player(void) {
    Creature *e = vis_table_a.entries;
    int index = e->type;
    CreatureType *r = &vis_table_a.types[index];
    int slot = e->model_slot + 128;

    play_warp_sound();
    fade_run_frames(2, 0, 4096, 256);
    creatures_bind_previous_zone();
    viewer.position.vx = 284672;
    viewer.position.vy = 260544;
    viewer.position.vz = 262144;
    viewer.view_rot.vy = 0;
    viewer.view_rot.vx = 0;
    viewer.state = VIEWER_STATE_NORMAL;
    viewer.shake_roll = 0;
    viewer.shake_yaw = 0;
    viewer.shake_pitch = 0;
    viewer.rotation = viewer.view_rot;
    viewer.state = VIEWER_STATE_SCRIPTED;
    fade_run_frames(2, 4096, 4096, 0);
    creatures_update();
    creature_spawn_now(e);
    if (world_state.model_files[slot] == NULL) {
        creature_model_load(ARCHIVE_CHR, index * 5, slot, e->vram_tag & 0xf);
    }

    e->fade = -1;
    e->status.bytes[2] &= 0xf2;
    creature_start_script(e, 7);
    vis_table_a.zone = 0;
    cd_wait_idle();
    play_warp_sound();
    fade_run_frames(2, 4096, 0, -256);
    pad_clear_input();
    if (game_progress.talk_counts[r->talk_id] == 0) {
        creature_force_talk(e, 0, 0);
        e->flags &= ~CREATURE_FLAG_TALKS;
    }

    vis_table_a.current = e;
    vis_table_a.current_type = r;
    creature_pick_move();
    player_enter_normal_state();
}

/* Sets the zone of all 512 map-block records (vis_records). */
ADDRESS(0x801ee090, 0x28)
void map_set_block_zones(u8 zone) {
    MapBlock *r = vis_records;
    int i = 512;

    while (i--) {
        r->zone = zone;
        r++;
    }
}

/* Entry 0 finishes animation 10; entry 48 takes its place and goes, entry
 * 3 rises there (animation 10) and entry 49 replaces 48 until 3 is up. */
ADDRESS(0x801ee0b8, 0x2c4)
void map_transform_creature(void) {
    Creature *e0;
    Creature *e48;
    Creature *e49;
    Creature *e3;
    CreatureType *r2;
    StAnimFile *file;

    viewer.state = VIEWER_STATE_SCRIPTED;
    e0 = vis_table_a.entries;
    e48 = &vis_table_a.entries[48];
    e49 = &vis_table_a.entries[49];
    e3 = &vis_table_a.entries[3];
    r2 = &vis_table_a.types[2];
    creature_start_script(e0, 10);
    for (;;) {
        e0->anim_frame += e0->anim_step;
        if ((short)e0->anim_frame >= 4096) {
            goto first_animation_done;
        }

        world_run_frame(NULL, NULL, 0);
    }

first_animation_done:
    e48->position = e0->position;
    e48->rotation = e0->rotation;
    e48->block = e0->block;
    creature_despawn(e0);
    viewer.creatures_killed--;
    creature_spawn_now(e3);
    e3->position = e48->position;
    e3->rotation = e48->rotation;
    e3->fade = -1;
    e3->block = e48->block;
    e3->status.bytes[2] &= 0xf2;
    e3->flags &= ~CREATURE_FLAG_TALKS;
    creature_start_script(e3, 10);
    do {
        e3->anim_frame = 0;
        world_run_frame(NULL, NULL, 0);
        anim_get_file(e3->model_slot + MODEL_SLOT_CREATURES, &file);
    } while (file == NULL);

    e49->position = e3->position;
    e49->rotation = e3->rotation;
    e49->block = e3->block;
    r2->scripts[0]->anim_step = 144;
    creature_start_script(e49, 0);
    creature_despawn(e48);
    for (;;) {
        e49->anim_frame += e49->anim_step;
        e3->anim_frame += e3->anim_step;
        if ((short)e49->anim_frame >= 4096) {
            e49->anim_frame = 0xfff;
        }

        if ((short)e3->anim_frame >= 4096) {
            break;
        }

        creature_update_script_sound(e49);
        creature_update_script_sound(e3);
        world_run_frame(NULL, NULL, 0);
    }

    creature_despawn(e49);
    viewer.state = VIEWER_STATE_NORMAL;
    fdat_801ee474 = 0xff;
}

/* While record 0's stream counter has started: wakes entry 0 (counter 2)
 * until its scene ran, else entry 3 (record 3's counter 1) until it is
 * gone, else entry 5 (record 8's counter 3) until it is gone. */
ADDRESS(0x801ee37c, 0xf0)
void map_talk_on_player_death(void) {
    Creature *e0 = vis_table_a.entries;
    Creature *e3 = &vis_table_a.entries[3];
    CreatureType *r3 = &vis_table_a.types[3];
    Creature *e5 = &vis_table_a.entries[5];
    CreatureType *r8 = &vis_table_a.types[8];
    GameProgress *story = &game_progress;

    if (story->talk_counts[vis_table_a.types[0].talk_id] == 0) {
        return;
    }

    if (fdat_801ee474 != 0xff) {
        story->talk_counts[vis_table_a.types[0].talk_id] = 2;
        e0->flags |= CREATURE_FLAG_TALKS;
        creature_force_talk(e0, 1, 1);
    } else if (fdat_801ee478 != 0xff) {
        story->talk_counts[r3->talk_id] = 1;
        e3->flags |= CREATURE_FLAG_TALKS;
        creature_force_talk(e3, 1, 1);
    } else if (story->talk_counts[r8->talk_id] != 0 && fdat_801ee480 != 0xff) {
        story->talk_counts[r8->talk_id] = 3;
        e5->flags |= CREATURE_FLAG_TALKS;
        creature_force_talk(e5, 1, 1);
    } else {
        return;
    }
}
