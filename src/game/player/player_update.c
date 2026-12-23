/*
 * The per-frame player update and its states: swapping hand items, the
 * hands update, examining, the normal, hurt and frozen states, and freeing
 * the animations for the menu.
 * Part of ST.EXE object st.player (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <kf/lib/null.h>
#include <kf/lib/port_hook.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <psyq/libc.h>
#include <game/cd/cd.h>
#include <game/anim/anim.h>
#include <game/core/data.h>
#include <game/effect/effect.h>
#include <game/gfx/gfx.h>
#include <game/world/lighting.h>
#include <game/menu/menu.h>
#include <game/player/player.h>
#include <game/sound/sound.h>
#include <game/world/vis.h>
#include <game/save/card.h>
#include <game/item/item.h>
#include <game/menu/menu_main.h>
#include <game/object/object.h>
#include <game/input/pad.h>
#include <game/player/stats.h>
#include <game/world/world.h>
#include <game/sound/sound_ids.h>

/* Swaps hand `a`'s item with slot `b`, twice for a two-handed item. */
ADDRESS(0x80042620, 0x2e0)
void player_swap_hand_items(u8 a, u8 b) {
    int n = 1;
    SVECTOR unused0 = { 0, 128, 0, -128 };
    SVECTOR unused1 = { 0, 4, 0, -4 };
    u16 id;
    EquipmentModel *model_a;
    StAnimFile *block_a;
    u8 model_id_a;
    u8 sound_a;

    if ((viewer.equipment[EQUIP_SLOT_RIGHT_HAND] != EQUIP_NONE &&
                vis_table_c.types[viewer.equipment[EQUIP_SLOT_RIGHT_HAND]].category == 9) ||
            (viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE] != EQUIP_NONE &&
                    vis_table_c.types[viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE]].category == 9)) {
        n = 2;
    }

    do {
        if (a == 0) {
            id = viewer.equipment[EQUIP_SLOT_RIGHT_HAND];
            viewer.equipment[EQUIP_SLOT_RIGHT_HAND] = viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE];
            viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE] = id;
        } else {
            id = viewer.equipment[EQUIP_SLOT_LEFT_HAND];
            viewer.equipment[EQUIP_SLOT_LEFT_HAND] = viewer.equipment[EQUIP_SLOT_LEFT_RESERVE];
            viewer.equipment[EQUIP_SLOT_LEFT_RESERVE] = id;
        }

        model_a = viewer.slot_model_info[a];
        viewer.slot_model_info[a] = viewer.slot_model_info[b];
        viewer.slot_model_info[b] = model_a;
        block_a = viewer.slot_model_files[a];
        viewer.slot_model_files[a] = viewer.slot_model_files[b];
        viewer.slot_model_files[b] = block_a;
        model_id_a = viewer.slot_model_ids[a];
        viewer.slot_model_ids[a] = viewer.slot_model_ids[b];
        viewer.slot_model_ids[b] = model_id_a;
        if (viewer.slot_model_ids[a] != 0xff) {
            anim_register(a + 32, viewer.slot_model_files[a]);
        }

        if (viewer.slot_model_ids[b] != 0xff) {
            anim_register(b + 32, viewer.slot_model_files[b]);
        }

        if (viewer.slot_anims[a].slot) {
            viewer.slot_anims[a].slot->model_id = 0xffff;
        }

        if (viewer.slot_anims[b].slot) {
            viewer.slot_anims[b].slot->model_id = 0xffff;
        }

        sound_a = viewer.slot_sounds[a];
        viewer.slot_sounds[a] = viewer.slot_sounds[b];
        viewer.slot_sounds[b] = sound_a;
        if (a == 0) {
            viewer.weapon_gauge = 0;
            a = 1;
            b = 3;
        } else {
            a = 0;
            b = 2;
        }
    } while (--n);

    if (viewer.slot_model_ids[0] >= 31 && viewer.slot_model_ids[0] < 35) {
        anim_register(33, viewer.slot_model_files[1]);
    }

    if (viewer.slot_model_ids[2] >= 31 && viewer.slot_model_ids[2] < 35) {
        anim_register(35, viewer.slot_model_files[3]);
    }

    viewer.slot_anims[0].slot = NULL;
    viewer.slot_anims[1].slot = NULL;
    viewer.slot_anims[2].slot = NULL;
    viewer.slot_anims[3].slot = NULL;
    player_recalc_stats();
    viewer.hud_hp = 0xffff;
}

/*
 * Consumes the frame's item request, then steps the queued magic.
 * The paired timer word must be -1 before either equipment request runs.
 */
ADDRESS(0x80042900, 0x29c)
void player_update_hands(void) {
    if (pad_state.combo == PAD_COMBO_SWAP_RIGHT) {
        pad_state.combo = PAD_COMBO_NONE;
        if (viewer.action_timers.word == -1 &&
                viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE] != EQUIP_NONE) {
            player_swap_hand_items(0, 2);
            player_update_durability_warning();
        }
    }

    if (pad_state.combo == PAD_COMBO_SWAP_LEFT) {
        pad_state.combo = PAD_COMBO_NONE;
        if (viewer.action_timers.word == -1 &&
                viewer.equipment[EQUIP_SLOT_LEFT_RESERVE] != EQUIP_NONE) {
            player_swap_hand_items(1, 3);
            player_update_durability_warning();
        }
    }

    if (pad_state.combo == PAD_COMBO_CAST_RIGHT) {
        pad_state.combo = PAD_COMBO_NONE;
        if (viewer.magic_gauge >= 5120) {
            player_start_cast(0, 0);
        }
    }

    if (pad_state.combo == PAD_COMBO_CAST_LEFT) {
        pad_state.combo = PAD_COMBO_NONE;
        if (viewer.magic_gauge >= 5120) {
            player_start_cast(0, 1);
        }
    }

    if (viewer.shot_magic[0] != 0xff && --viewer.shot_countdown[0] == 0) {
        KF_PORT_HOOK(magic_shot, viewer.shot_magic[0], 0);
        player_fire_magic_shot(viewer.shot_magic[0], 0);
        KF_PORT_HOOK(magic_shot_fired);
        if (--viewer.shots_left[0] == 0) {
            viewer.shot_magic[0] = 0xff;
        } else {
            viewer.shot_countdown[0] = viewer.shot_interval[0];
        }
    }

    if (viewer.shot_magic[1] != 0xff && --viewer.shot_countdown[1] == 0) {
        KF_PORT_HOOK(magic_shot, viewer.shot_magic[1], 1);
        player_fire_magic_shot(viewer.shot_magic[1], 1);
        KF_PORT_HOOK(magic_shot_fired);
        if (--viewer.shots_left[1] == 0) {
            viewer.shot_magic[1] = 0xff;
        } else {
            viewer.shot_countdown[1] = viewer.shot_interval[1];
        }
    }

    if (viewer.state != VIEWER_STATE_QUICK_ITEM) {
        if (viewer.weapon_gauge_delay == 0 &&
                (pad_state.pressed & pad_state.buttons[PAD_ACTION_RIGHT_HAND])) {
            player_start_hand_action(0, 0);
        }

        if (pad_state.pressed & pad_state.buttons[PAD_ACTION_LEFT_HAND]) {
            player_start_hand_action(0, 1);
        }
    }
}

ADDRESS(0x80042b9c, 0x74)
void player_handle_examine(void) {
    u8 mode = viewer.state;

    if (mode != VIEWER_STATE_DYING && (pad_state.pressed & pad_state.buttons[PAD_ACTION_EVENT]) &&
            !pad_state.combo_timer) {
        pad_state.pressed &= ~pad_state.buttons[PAD_ACTION_EVENT];
        if (mode == VIEWER_STATE_NORMAL) {
            player_examine(&viewer.position.vx, &viewer.view_rot);
        }
    }
}

ADDRESS(0x80042c10, 0x34)
void player_enter_normal_state(void) {
    viewer.state = VIEWER_STATE_NORMAL;
    viewer.rot_offset.halves[0] = viewer.rot_offset.halves[1] = viewer.roll_offset = 0;
    viewer.shake_pitch = viewer.shake_yaw = viewer.shake_roll = 0;
    viewer.fall_pitch = viewer.yaw_adjust = viewer.roll_adjust = 0;
}

DATA(0x80088050, 0x4, ".sdata")
static u32 guard_sound_frame = 0;

ADDRESS(0x80042c44, 0xa8)
void player_enter_hurt_state(SVECTOR *arg0, SVECTOR *arg1, s16 arg2, int arg3) {
    (void)arg0;
    (void)arg1;
    viewer.state = VIEWER_STATE_HURT;
    viewer.red_fade = 3500;
    viewer.red_fade_step = arg2;
    if (viewer.max_hp < arg3 * 10) {
        viewer.action_recoil = 1;
    }

    if (viewer.equipment[EQUIP_SLOT_LEFT_HAND] != EQUIP_NONE && viewer.shield_raised &&
            guard_sound_frame != viewer.frame_count) {
        sound_play(viewer.slot_sounds[1], 128);
        guard_sound_frame = viewer.frame_count;
    }
}

ADDRESS(0x80042cec, 0x10)
void player_enter_frozen_state(void) {
    viewer.state = VIEWER_STATE_FROZEN;
}

/* Frees the animation slots and objects with two state bytes held. */
ADDRESS(0x80042cfc, 0x78)
void anim_free_all_for_menu(void) {
    u8 *flags = (u8 *)&game_settings;
    u8 a = flags[3];
    u8 b = flags[5];

    flags[3] = 0;
    world_render_frame(0, 0);
    anim_slots_free_idle();
    anim_sets_free_idle();
    anim_slots_free_all();
    anim_sets_free_all();
    flags[3] = a;
    flags[5] = b;
}

/* The per-frame player update: the status timers, opening the pause menu
 * and the map, the walk and stamina limits, the state machine of
 * viewer.state (walking, using an item, dying, falling into a pit), the
 * floor damage and the status damage over time, the view angles, the
 * swings and the hit/magic point recovery. */
ADDRESS(0x80042d74, 0x1678)
void player_update(void) {
    RECT r;
    StAnimFile *file;
    StEffect *fx;
    int n;
    int i;
    int k;
    int d;

    player_update_status(1);
    if (viewer.state == VIEWER_STATE_NORMAL || viewer.state == VIEWER_STATE_DYING ||
            viewer.state == VIEWER_STATE_HURT || viewer.state == VIEWER_STATE_QUICK_ITEM) {
        if (((pad_state.pressed & PAD_BUTTON_SELECT) || pad_state.combo == PAD_COMBO_MENU) &&
                viewer.action_timers.word == -1 && viewer.state != VIEWER_STATE_QUICK_ITEM &&
                viewer.state != VIEWER_STATE_DYING && !(viewer.status_flags & STATUS_PARALYZE_2) &&
                area_state.loading == 0 && vis_table_a.object_sequence_state == 0 &&
                area_state.entry_fade_start == -1) {
            AreaObject *entry;
            int left;

            i = CREATURE_TYPE_ROOM;
            lighting.paused = 1;
            play_confirm_sound();
            anim_free_all_for_menu();
            pad_clear_input();
            pad_vibrate(0);
            entry = vis_table_b.entries;
            left = OBJECT_ROOM;
            while (left--) {
                if (entry->kind == OBJECT_KIND_SOUND && entry->kind_data.snd.voice != -1) {
                    sound_stop(entry->kind_data.snd.voice, entry->params.snd.sound + 1108);
                    entry->kind_data.snd.voice = -1;
                }

                entry++;
            }

            viewer.free_anims_after_menu = 0;
            viewer.save_warp_request = 0;
            viewer.card_screen_done = 0;
            menu_main_run();
            if (game_settings.show_status == 0) {
                hud_clear_damage_numbers();
            }

            if (viewer.card_screen_done) {
                hud_clear_damage_numbers();
                pad_clear_input();
                pad_state.disabled = 1;
                fade_reset();
                viewer.red_fade = viewer.red_fade_step = viewer.yellow_fade =
                        viewer.yellow_fade_step = 0;
                fade_run_frames(2, 4096, 4096, 0);
                fade_run_frames(2, 4096, 4096, 0);
                cd_wait_idle();
                player_reload_equipment();
                vis_table_a.zone = 254;
                vis_table_a.zone_history[0] = vis_table_a.zone_history[1] =
                        vis_table_a.zone_history[2] = vis_table_a.zone_history[3] = 255;
                pad_vibrate(0);
                fx = effects.slots;
                k = ST_EFFECT_SLOTS;
                while (k--) {
                    fx->flags = ST_EFFECT_FREE;
                    fx++;
                }

                area_load_set_blocking(area_state.loaded_area, area_state.loaded_area,
                        area_state.loaded_area, area_state.loaded_sound_bank, area_state.unk8, 255);
                cd_wait_idle();
                player_stop_motion();
            } else {
                if (viewer.free_anims_after_menu) {
                    while (i--) {
                        anim_get_file(i + MODEL_SLOT_CREATURES, &file);
                        if (file) {
                            heap_free(file);
                        }
                    }

                    i = MODEL_ITEM_SLOTS;
                    while (i--) {
                        anim_get_file(i + MODEL_SLOT_ITEMS, &file);
                        if (file) {
                            heap_free(file);
                        }
                    }
                }

                player_sum_equipment_bonuses();
                player_update_durability_warning();
                {
                    world_state.draw[0].clip.w = 0;
                    world_state.draw[0].clip.h = 0;
                    world_state.draw[1].clip.w = 0;
                    world_state.draw[1].clip.h = 0;
                    r.x = 0;
                    r.y = world_state.frame ? 0 : 240;
                    r.w = 320;
                    r.h = 240;
                    MoveImage(&r, 0, world_state.frame * 240);
                    DrawSync(0);
                    player_update_status(0);
                    world_render_frame(0, 0);
                    player_update_status(0);
                    cd_wait_idle();
                    world_state.draw[0].clip.w = 320;
                    world_state.draw[0].clip.h = 240;
                    world_state.draw[1].clip.w = 320;
                    world_state.draw[1].clip.h = 240;
                }
            }

            pad_clear_input();
            lighting.paused = 2;
        }

        if (viewer.save_warp_request) {
            player_warp_to_save_point();
        }

        if ((pad_state.pressed & PAD_BUTTON_START) && viewer.state != VIEWER_STATE_DYING &&
                area_state.loading == 0 && vis_table_a.object_sequence_state == 0 &&
                area_state.entry_fade_start == -1) {
            lighting.paused = 1;
            play_confirm_sound();
            pad_state.pressed &= ~PAD_BUTTON_START;
            pad_clear_input();
            pad_vibrate(0);
            pause_screen_run();
            pad_clear_input();
            lighting.paused = 2;
        }

        viewer.walk_speed_max = 192;
        viewer.yaw_speed_max = 32;
        if (!(pad_state.held &
                    (pad_state.buttons[PAD_ACTION_FORWARD] | pad_state.buttons[PAD_ACTION_BACK]))) {
            viewer.yaw_speed_max = 40;
        }

        if (viewer.timers.halves[3][0] != 0) {
            viewer.walk_speed_max = 96;
        }

        if (viewer.timers.halves[1][0] != 0) {
            viewer.walk_speed_max = 0;
            if (viewer.status_flags & STATUS_PARALYZE_2) {
                viewer.yaw_speed_max = 0;
            }

            if (viewer.timers.halves[1][0] % 20 == 0) {
                sound_play(SOUND_PARALYSIS_TICK, 128);
            }
        }

        if (viewer.equip_weight > viewer.equip_weight_limit) {
            int limit =
                    viewer.walk_speed_max - (viewer.equip_weight - viewer.equip_weight_limit) / 5;

            if (limit < 0) {
                viewer.walk_speed_max = 0;
            } else {
                viewer.walk_speed_max = limit;
            }
        }

        KF_PORT_HOOK(player_limits);
        switch (viewer.state) {
        case VIEWER_STATE_NORMAL:
            player_update_hands();
            if (area_state.loading != 1 && vis_table_a.object_sequence_state == 0) {
                player_update_look();
                player_update_walk();
                player_update_motion();
                viewer.motion_stopped = 0;
                if ((pad_state.pressed & pad_state.buttons[PAD_ACTION_MAGIC_MENU]) &&
                        pad_state.combo_timer == 0 &&
                        (viewer.equipment[EQUIP_SLOT_QUICK_1] != EQUIP_NONE ||
                                viewer.equipment[EQUIP_SLOT_QUICK_2] != EQUIP_NONE ||
                                viewer.equipment[EQUIP_SLOT_QUICK_3] != EQUIP_NONE ||
                                viewer.equipment[EQUIP_SLOT_QUICK_4] != EQUIP_NONE ||
                                viewer.equipment[EQUIP_SLOT_QUICK_5] != EQUIP_NONE)) {
                    play_confirm_sound();
                    pad_state.pressed &= pad_state.buttons[PAD_ACTION_MAGIC_MENU];
                    viewer.state = VIEWER_STATE_QUICK_ITEM;
                    pad_clear_input();
                }
            }

            player_handle_examine();
            break;
        case VIEWER_STATE_QUICK_ITEM:
            player_update_hands();
            if (area_state.loading == 1 || vis_table_a.object_sequence_state) {
                goto status;
            }

            player_update_look();
            player_update_walk();
            player_update_motion();
            viewer.motion_stopped = 0;
            if (pad_state.pressed & pad_state.buttons[PAD_ACTION_RIGHT_HAND]) {
                play_cursor_sound();
                pad_state.pressed &= ~pad_state.buttons[PAD_ACTION_RIGHT_HAND];
                if (++viewer.quick_item_index >= 5) {
                    viewer.quick_item_index = 0;
                }
            } else if (pad_state.pressed & pad_state.buttons[PAD_ACTION_LEFT_HAND]) {
                play_cursor_sound();
                pad_state.pressed &= ~pad_state.buttons[PAD_ACTION_LEFT_HAND];
                if (--viewer.quick_item_index < 0) {
                    viewer.quick_item_index = 4;
                }
            } else {
                if ((pad_state.pressed & pad_state.buttons[PAD_ACTION_MAGIC_MENU]) &&
                        pad_state.combo_timer == 0) {
                    play_cancel_sound();
                    viewer.state = VIEWER_STATE_NORMAL;
                    pad_state.pressed &= ~pad_state.buttons[PAD_ACTION_MAGIC_MENU];
                    pad_state.pressed &= ~pad_state.buttons[PAD_ACTION_EVENT];
                } else if ((pad_state.pressed & pad_state.buttons[PAD_ACTION_EVENT]) &&
                           pad_state.combo_timer == 0) {
                    int ids[5] = { viewer.equipment[EQUIP_SLOT_QUICK_1],
                        viewer.equipment[EQUIP_SLOT_QUICK_2], viewer.equipment[EQUIP_SLOT_QUICK_3],
                        viewer.equipment[EQUIP_SLOT_QUICK_4],
                        viewer.equipment[EQUIP_SLOT_QUICK_5] };

                    viewer.state = VIEWER_STATE_NORMAL;
                    pad_state.pressed &= ~pad_state.buttons[PAD_ACTION_RIGHT_HAND];
                    pad_state.pressed &= ~pad_state.buttons[PAD_ACTION_MAGIC_MENU];
                    pad_state.pressed &= ~pad_state.buttons[PAD_ACTION_LEFT_HAND];
                    pad_state.pressed &= ~pad_state.buttons[PAD_ACTION_EVENT];
                    if (ids[viewer.quick_item_index] != 0xffff) {
                        viewer.save_warp_request = 0;
                        item_use(ids[viewer.quick_item_index]);
                        if (game_progress.item_use_result == 1) {
                            play_confirm_sound();
                            if (ITEM_LIKE(ids[viewer.quick_item_index]) == ITEM_DIVINE_SYMBOL) {
                                player_compute_derived_stats(0);
                            }

                            if (inventory.counts[ids[viewer.quick_item_index]].count == 0) {
                                RECT icon = { 896, 256, 24, 24 };

                                switch (viewer.quick_item_index) {
                                case 0:
                                    viewer.equipment[EQUIP_SLOT_QUICK_1] = EQUIP_NONE;
                                    break;
                                case 1:
                                    viewer.equipment[EQUIP_SLOT_QUICK_2] = EQUIP_NONE;
                                    break;
                                case 2:
                                    viewer.equipment[EQUIP_SLOT_QUICK_3] = EQUIP_NONE;
                                    break;
                                case 3:
                                    viewer.equipment[EQUIP_SLOT_QUICK_4] = EQUIP_NONE;
                                    break;
                                case 4:
                                    viewer.equipment[EQUIP_SLOT_QUICK_5] = EQUIP_NONE;
                                    break;
                                }

                                icon.y = viewer.quick_item_index * 24 + 256;
                                ClearImage(&icon, 0, 0, 0);
                            }
                        } else if (game_progress.item_use_result == 2) {
                            play_refuse_sound();
                        }
                    } else {
                        play_refuse_sound();
                    }
                } else {
                    goto status;
                }

                pad_clear_input();
            }

status:
            player_handle_examine();
            break;
        case VIEWER_STATE_DYING:
            if (viewer.death_timer < 17) {
                fade_add_color(255, 255, 255, viewer.death_timer << 8, 2);
                viewer.rot_offset.halves[0] += viewer.death_pitch_step;
                if (viewer.death_timer == 16) {
                    area_state.hooks->player_died();
                    fade_add_color(255, 255, 255, viewer.death_timer << 8, 2);
                }
            } else {
                fade_add_color(255, 255, 255, 4096, 2);
                if (viewer.death_timer == 20) {
                    RECT clear = { 0, 0, 320, 480 };

                    anim_slots_free_idle();
                    anim_sets_free_idle();
                    anim_slots_free_all();
                    anim_sets_free_all();
                    fx = effects.slots;
                    k = ST_EFFECT_SLOTS;
                    while (k--) {
                        fx->flags = ST_EFFECT_FREE;
                        fx++;
                    }

                    for (;;) {
                        if (menu_game_over_run() == 0) {
                            AreaObject *b;

                            b = vis_table_b.entries;
                            fade_reset();
                            viewer.red_fade = viewer.red_fade_step = viewer.yellow_fade =
                                    viewer.yellow_fade_step = 0;
                            fade_run_frames(2, 4096, 4096, 256);
                            n = OBJECT_ROOM;
                            while (n--) {
                                if (b->kind == OBJECT_KIND_SOUND && b->kind_data.snd.voice != -1) {
                                    sound_stop(b->kind_data.snd.voice, b->params.snd.sound + 1108);
                                    b->kind_data.snd.voice = -1;
                                }

                                b++;
                            }

                            game_exit_request = 2;
                            world_state.no_plane_test = 0;
                            break;
                        }

                        hud_clear_damage_numbers();
                        ClearImage(&clear, 0, 0, 0);
                        DrawSync(0);
                        card_screen_open(0, 1);
                        if (card_screen_run(1) == 1) {
                            AreaObject *b;

                            b = vis_table_b.entries;
                            n = OBJECT_ROOM;
                            while (n--) {
                                if (b->kind == OBJECT_KIND_SOUND && b->kind_data.snd.voice != -1) {
                                    sound_stop(b->kind_data.snd.voice, b->params.snd.sound + 1108);
                                    b->kind_data.snd.voice = -1;
                                }

                                b++;
                            }

                            pad_clear_input();
                            card_screen_close();
                            fade_reset();
                            viewer.red_fade = viewer.red_fade_step = viewer.yellow_fade =
                                    viewer.yellow_fade_step = 0;
                            fade_run_frames(2, 0, 4096, 256);
                            cd_wait_idle();
                            player_reload_equipment();
                            vis_table_a.zone = 254;
                            vis_table_a.zone_history[0] = vis_table_a.zone_history[1] =
                                    vis_table_a.zone_history[2] = vis_table_a.zone_history[3] = 255;
                            pad_vibrate(0);
                            area_load_set_blocking(area_state.loaded_area, area_state.loaded_area,
                                    area_state.loaded_area, area_state.loaded_sound_bank,
                                    area_state.unk8, 255);
                            cd_wait_idle();
                            player_stop_motion();
                            break;
                        }

                        pad_clear_input();
                        card_screen_close();
                        ClearImage(&clear, 0, 0, 0);
                        DrawSync(0);
                    }
                }
            }

            viewer.death_timer++;
            break;
        case VIEWER_STATE_HURT:
            player_update_hands();
            player_update_look();
            player_update_walk();
            if (viewer.rot_offset.word == 0 && viewer.roll_offset == 0) {
                player_enter_normal_state();
            }

            player_update_motion();
            viewer.motion_stopped = 0;
            player_handle_examine();
            break;
        case VIEWER_STATE_SCRIPTED:
        case VIEWER_STATE_SHOP:
            player_stop_motion();
            vis_table_b.push_x = vis_table_b.push_y = vis_table_b.push_z = 0;
            vis_lists.floor_push_x = vis_lists.floor_push_y = vis_lists.floor_push_z = 0;
            vis_table_a.push_x = vis_table_a.push_y = vis_table_a.push_z = 0;
            viewer.push_x = viewer.push_y = viewer.push_z = 0;
            break;
        }

        {
            u16 hit[9];
            long from[4];
            u16 hit2[9];
            long from2[4];
            u16 hit3[9];
            long from3[4];

            if ((vis_lists.floor_kinds & 0x10) && vis_lists.floor_dist < 1601) {
                memset(hit, 0, sizeof(hit));
                memset(from, 0, sizeof(from));
                player_hit(hit, 4096, STATUS_POISON, from);
            }

            if ((vis_lists.floor_kinds & 0x20) && vis_lists.floor_dist < 1601) {
                memset(hit2, 0, sizeof(hit2));
                memset(from2, 0, sizeof(from2));
                player_hit(hit2, 4096, STATUS_FLOOR_HIT, from2);
            }

            if ((vis_lists.floor_kinds & 8) && vis_lists.floor_dist < 1601) {
                memset(hit3, 0, sizeof(hit3));
                hit3[3] = 150;
                memset(from3, 0, sizeof(from3));
                player_hit(hit3, 4096, 0, from3);
            }

            if (viewer.timers.halves[0][0] != 0) {
                d = 0;
                if (viewer.status_flags & STATUS_POISON_3) {
                    d = -256;
                } else if (viewer.status_flags & STATUS_POISON_2) {
                    d = -64;
                } else if (viewer.status_flags & STATUS_POISON_1) {
                    d = -16;
                }

                if (viewer.timers.halves[0][0] % 20 == 0) {
                    player_add_hp(d);
                    sound_play(SOUND_POISON_TICK, 128);
                }
            }

            if (viewer.timers.halves[4][0] != 0 && viewer.timers.halves[4][0] % 20 == 0) {
                player_add_hp(-1);
                player_add_mp(-1);
            }

            if (viewer.equip_weight > viewer.equip_weight_limit && viewer.frame_count % 20 == 0) {
                player_add_hp(viewer.equip_weight_limit / 10 - viewer.equip_weight / 10);
            }

            if ((viewer.status_flags & STATUS_FLOOR_HIT) || viewer.submerged_acid) {
                if (viewer.frame_count % 20 == 0) {
                    int heal = (viewer.element_defence[3] - 256) / 4;

                    if (viewer.status_flags & STATUS_ACID_WARD) {
                        player_add_hp(heal / 2);
                    } else {
                        player_add_hp(heal);
                    }
                }

                if (viewer.frame_count % 60 == 0) {
                    u16 *slots[9] = { &viewer.equipment[EQUIP_SLOT_HELMET],
                        &viewer.equipment[EQUIP_SLOT_ARMOR], &viewer.equipment[EQUIP_SLOT_BOOTS],
                        &viewer.equipment[EQUIP_SLOT_RIGHT_HAND],
                        &viewer.equipment[EQUIP_SLOT_LEFT_HAND],
                        &viewer.equipment[EQUIP_SLOT_GLOVES],
                        &viewer.equipment[EQUIP_SLOT_RIGHT_RING],
                        &viewer.equipment[EQUIP_SLOT_LEFT_RING], NULL };

                    if (viewer.submerged_acid) {
                        int j;

                        if (viewer.status_flags & STATUS_ACID_WARD) {
                            for (j = 0; j < 8; j++) {
                                if (*slots[j] != 0xffff) {
                                    player_wear_item(1, slots[j]);
                                }
                            }
                        } else {
                            for (j = 0; j < 8; j++) {
                                if (*slots[j] != 0xffff) {
                                    player_wear_item(2, slots[j]);
                                }
                            }
                        }
                    } else if (viewer.status_flags & STATUS_ACID_WARD) {
                        if (*slots[2] != 0xffff) {
                            player_wear_item(1, slots[2]);
                        }
                    } else if (*slots[2] != 0xffff) {
                        player_wear_item(2, slots[2]);
                    }
                }

                viewer.status_flags &= ~STATUS_FLOOR_HIT;
            }

            player_update_shake();
            viewer.rotation.vx = viewer.view_rot.vx + viewer.rot_offset.halves[0] +
                                 viewer.shake_pitch + viewer.fall_pitch;
            viewer.rotation.vy = viewer.view_rot.vy + viewer.rot_offset.halves[1] +
                                 viewer.shake_yaw + viewer.yaw_adjust;
            viewer.rotation.vz = viewer.view_rot.vz + viewer.roll_offset + viewer.shake_roll +
                                 viewer.roll_adjust;
            viewer.shake_pitch = viewer.shake_yaw = viewer.shake_roll = 0;
            viewer.camera_rot.vx = 4096 - viewer.rotation.vx;
            viewer.camera_rot.vy = 4096 - viewer.rotation.vy;
            viewer.camera_rot.vz = 4096 - viewer.rotation.vz;
            RotMatrixZYX(&viewer.camera_rot, &viewer.camera_matrix);
            vis_lists.floor_push_x /= 2;
            vis_lists.floor_push_y /= 2;
            vis_lists.floor_push_z /= 2;
            if (vis_lists.floor_push_x >= -4 && vis_lists.floor_push_x < 4) {
                vis_lists.floor_push_x = 0;
            }

            if (vis_lists.floor_push_y >= -4 && vis_lists.floor_push_y < 4) {
                vis_lists.floor_push_y = 0;
            }

            if (vis_lists.floor_push_z >= -4 && vis_lists.floor_push_z < 4) {
                vis_lists.floor_push_z = 0;
            }

            player_update_hand_action(0);
            player_update_hand_action(1);
            player_update_cast(0);
            player_update_cast(1);
            if (viewer.state != VIEWER_STATE_DYING) {
                if (viewer.hp * 2 < viewer.max_hp && viewer.hp_regen_interval &&
                        viewer.frame_count % viewer.hp_regen_interval == 0) {
                    player_add_hp(1);
                }

                if (viewer.mp * 2 < viewer.max_mp && viewer.mp_regen_interval &&
                        viewer.frame_count % viewer.mp_regen_interval == 0) {
                    player_add_mp(1);
                }
            }

            viewer.frame_count++;
        }
    }
}
