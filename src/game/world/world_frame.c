/*
 * The world frame: world_render_frame runs one rendered frame (camera,
 * texture animation, lighting, HUD, fades, the equipment models, the world,
 * the visible lists, the object passes and the talk overlay);
 * world_run_frame, and storing and restoring the screen behind a menu.
 * Part of ST.EXE object st.render (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <kf/lib/abi.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <game/cd/cd.h>
#include <game/anim/anim.h>
#include <game/model/mesh.h>
#include <game/world/lighting.h>
#include <game/world/vis.h>
#include <game/world/world_objects.h>
#include <game/ui/hud.h>
#include <game/ui/text.h>
#include <game/input/pad.h>
#include <game/player/player.h>
#include <game/world/world.h>
#include <game/area/area_ids.h>

/* Blink phase of world_render_frame's selection frame (0..31). */
DATA(0x80087f18, 0x4, ".sdata")
static s32 hud_selection_blink = 0;

ADDRESS(0x80026afc, 0x2d8)
void world_render_frame(VECTOR *pos, SVECTOR *rot) {
    RECT unused;
    CVECTOR color;
    StHudSprite *frame;
    int level;
    int i;

    pad_update_vibration();
    gfx_set_camera(pos, rot);
    texanim_update();
    if (viewer.state == VIEWER_STATE_NORMAL || viewer.state == VIEWER_STATE_SCRIPTED ||
            viewer.state == VIEWER_STATE_SHOP || viewer.state == VIEWER_STATE_QUICK_ITEM) {
        lighting_update();
    }

    gfx_begin_frame();
    anim_slots_retire();
    anim_sets_retire();
    world_state.vertex_face_counts[1] = 0;
    if (viewer.state == VIEWER_STATE_QUICK_ITEM) {
        frame = &hud_sprites[26 + viewer.quick_item_index];
        hud_selection_blink = (hud_selection_blink + 1) % 32;
        if (hud_selection_blink < 16) {
            level = 8 - (u16)hud_selection_blink;
        } else {
            level = (u16)hud_selection_blink - 24;
        }

        color.b = color.g = color.r = level * 4 + 96;
        ui_draw_rect_outline(&frame->r, &color, 257, 1);
        hud_draw_records(26);
    }

    if (game_settings.show_status != 0 && area_state.area < AREA_SHOP_BUY) {
        hud_update();
        hud_draw_records(0);
        for (i = 4; i != -1; i--) {
            if (viewer.damage_number_timers[i] != 0) {
                hud_sprites[35].r.y = i * 16 + 144;
                hud_sprites[34].r.y = i * 16 + 144;
                hud_sprites[33].r.y = i * 16 + 144;
                hud_sprites[32].r.y = i * 16 + 144;
                hud_set_number(viewer.damage_numbers[i], 32, 8);
                hud_draw_records(32);
                viewer.damage_number_timers[i]--;
            }
        }

        hud_draw_records(37);
    }

    fade_draw_additive();
    fade_draw_subtractive();
    area_draw_entry_fade();
    player_draw_equipment_model(0);
    player_draw_equipment_model(1);
    world_draw();
    vis_collect_creatures();
    vis_collect_objects();
    vis_collect_ground_items();
    world_draw_creatures();
    world_draw_objects();
    world_draw_ground_items();
    world_draw_effects_placements();
    if (world_state.talk_overlay_state != 0) {
        talk_draw_overlay();
    }

    gfx_end_frame();
    vsync_wait_tick();
    world_state.drawn_frames++;
}

/* One frame of the world and the player's status; no value is returned
 * (see the prototype). */
ADDRESS(0x80026dd4, 0x30)
int world_run_frame(VECTOR *pos, SVECTOR *rot, int arg) {
    world_render_frame(pos, rot);
    player_update_status(arg);
    KF_END_WITHOUT_RETURN();
}

/*
 * Moves the second packet buffer up to make room below it and stores the
 * current drawing area there (the screen behind a menu); both drawing
 * environments then clear their background.
 */
ADDRESS(0x80026e04, 0x8c)
void gfx_store_screen(void) {
    DrawSync(0);
    world_state.packets[1].start = world_state.packets[0].end =
            world_state.packets[0].start + 0x3500;
    world_state.packets[1].end = world_state.packets[1].start + 0x3500;
    StoreImage(&world_state.draw[world_state.frame].clip, world_state.packets[1].end);
    world_state.draw[0].isbg = 1;
    world_state.draw[1].isbg = 1;
}

/* Restores the two packet buffers to their full size. */
ADDRESS(0x80026e90, 0x3c)
void gfx_restore_buffers(void) {
    world_state.draw[0].isbg = 1;
    world_state.draw[1].isbg = 1;
    world_state.packets[1].start = world_state.packets[0].end =
            world_state.packets[0].start + 0x8000;
    world_state.packets[1].end = world_state.packets[1].start + 0x8000;
}
