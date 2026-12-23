/*
 * World object passes: draws the visible creatures, area objects (with their
 * area sounds and shadows), ground items, effects and placement objects
 * through model_draw, and records which models they need for the syncs in
 * model_load.c.
 * Part of ST.EXE object st.render (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <LIBGTE.H>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <game/core/memory.h>
#include <game/cd/cd.h>
#include <game/core/scratch.h>
#include <game/anim/anim.h>
#include <game/model/mesh.h>
#include <game/world/vis.h>
#include <RAND.H>
#include <game/model/model_load.h>
#include <LIBSPU.H>
#include <game/menu/menu.h>
#include <game/world/world_objects.h>
#include <game/effect/effect.h>
#include <game/object/object.h>
#include <game/sound/sound.h>
#include <game/math/math.h>

ADDRESS(0x800241d0, 0x514)
void world_draw_creatures(void) {
    ScratchPad *sp = SCRATCHPAD;
    Creature *e;
    CreatureType *t;
    VECTOR unused;
    StAnimFile *model;
    VECTOR *at;
    u8 flags;
    int depth;
    u32 bit;
    int i;

    sp->model_needed_cur = CREATURE_MODEL_FLAGS(sp);
    sp->unkF4 = sp->unk244;
    fill_words(CREATURE_MODEL_FLAGS(sp), 0, 32);
    fill_words(sp->unk244, 0, 4);
    i = vis_table_a.count;
    sp->clut_base = 0;
    while (--i != -1) {
        e = &vis_table_a.entries[vis_table_a.list[i]];
        t = &vis_table_a.types[e->type];
        anim_get_file(e->model_slot + MODEL_SLOT_CREATURES, &model);
        e->draw_state = 0;
        flags = e->status.bytes[2] & 0x3f;
        e->status.bytes[2] = flags;
        if (e->player_dist_sq <= world_state.range_mid * world_state.range_mid) {
            e->status.bytes[2] = flags | 0x40;
        } else if (e->player_dist_sq >= world_state.range_near * world_state.range_near) {
            e->status.bytes[2] = flags | 0x80;
        }

        if (e->status.word & 0x300000) {
            depth = e->hurt_timer;
        } else {
            depth = e->fade;
        }

        if (CREATURE_KIND_MET(e->type, t->kind) != 0xffff) {
            bit = t->kind;
            game_progress.creature_kind_bits[0][bit >> 5] |= 1 << (bit & 0x1f);
        }

        if (model != NULL) {
            at = &e->position;
            if (e->flags & 0x20) {
                sp->model_rot.vx = sp->model_rot.vy = sp->model_rot.vz = 0;
                sp->ot = world_state.ot_cur + e->depth_bias;
                sp->near_z = 4 - e->depth_bias;
                sp->far_z = 4096 - e->depth_bias;
                model_draw(0, e->model_slot + MODEL_SLOT_CREATURES, at, &sp->model_rot, &e->scale,
                        &e->anim_slot, &identity_matrix, e->anim, e->anim_frame, 4096 - depth,
                        e->unk24, e->status.bytes[2], 0);
            } else {
                VECTOR pos;
                SVECTOR scale = { 4096, 4096, 4096, 0 };

                e->draw_state = 1;
                sp->model_rot.vx = e->rotation.vx;
                sp->model_rot.vy = e->rotation.vy;
                sp->model_rot.vz = e->rotation.vz;
                if (e->visibility != 3) {
                    sp->ot = world_state.ot_cur + e->depth_bias;
                    sp->near_z = 4 - e->depth_bias;
                    sp->far_z = 4096 - e->depth_bias;
                    model_draw(0, e->model_slot + MODEL_SLOT_CREATURES, at, &sp->model_rot,
                            &e->scale, &e->anim_slot, &world_state.view_matrix, e->anim,
                            e->anim_frame, 4096 - depth, e->unk24, e->status.bytes[2], 0);
                }

                if (e->shadow_size != 0) {
                    pos = e->position;
                    scale.vx = e->shadow_size * 2 + 1024;
                    scale.vz = e->shadow_size * 2 + 1024;
                    sp->ot = world_state.ot_cur + e->depth_bias - 4;
                    sp->near_z = 8 - e->depth_bias;
                    sp->far_z = 4100 - e->depth_bias;
                    model_draw(0, 44, &pos, &sp->model_rot, &scale, NULL, &world_state.view_matrix,
                            128, 0, 0, 0, 4, 0);
                }
            }
        } else {
            e->draw_state = 2;
        }

        if (e->voice != -1) {
            SpuGetAllKeysStatus(sound_state.keys);
            if (sound_state.keys[e->voice] == 0) {
                e->voice = -1;
            }
        }

        CREATURE_MODEL_FLAGS(sp)[e->model_slot] = 1;
        CREATURE_TEXTURE_TAGS(sp)[e->model_slot] = e->vram_tag;
    }

    if (area_state.skip_model_sync == 0) {
        creature_models_sync(ARCHIVE_CHR, 0, MODEL_SLOT_CREATURES, CREATURE_TYPE_ROOM);
    }
}

/* Steps the visible table B entries: the two kinds of area sound (over a
 * floor rectangle, around a point) and the models with their shadows. */
ADDRESS(0x800246e4, 0xae4)
void world_draw_objects(void) {
    ScratchPad *sp = SCRATCHPAD;
    AreaObject *e;
    AreaObjectType *r;
    VECTOR unused;
    StAnimFile *model;
    SVECTOR *size;
    u32 now;
    u8 flags;
    u16 id;
    int volume, range, d, dz;
    int i;

    sp->model_needed_cur = sp->model_needed;
    sp->unkF4 = sp->unk244;
    fill_words(sp->model_needed, 0, 83);
    fill_words(sp->unk244, 0, 75);
    sp->clut_base = 0;
    i = vis_table_b.count;
    now = cd_state.vsync_count;
    while (--i != -1) {
        e = &vis_table_b.entries[vis_table_b.list[i]];
        e->drawn = 0;
        if (e->visibility == 2) {
            continue;
        }

        flags = e->draw_flags & 0x3f;
        e->draw_flags = flags;
        if (e->player_dist_sq <= world_state.range_mid * world_state.range_mid) {
            e->draw_flags = flags | 0x40;
        } else if (e->player_dist_sq >= world_state.range_near * world_state.range_near) {
            e->draw_flags = flags | 0x80;
        }

        switch (e->kind) {
        case 37:
        case OBJECT_KIND_HEALING:
        case 229:
        case 233:
            continue;
        case 31:
            /* A sound over a rectangle of the floor. */
            if (player_in_cell_rect(e->position.vx >> 12, e->position.vz >> 12, e->params.snd.width,
                        e->params.snd.depth, 0x8000)) {
                if ((s32)(e->kind_data.snd.next_tick - now) >= 0) {
                    continue;
                }

                if (e->params.snd.sound_flags & 2) {
                    e->kind_data.snd.next_tick = now + (e->params.snd.period * 6 + (rand() >> 8));
                }

                if (e->params.snd.sound_flags & 4) {
                    e->kind_data.snd.next_tick = now + (e->params.snd.period * 6 + (rand() >> 6));
                } else {
                    e->kind_data.snd.next_tick = now + e->params.snd.period * 6;
                }

                range = e->params.snd.width << 11;
                d = viewer.position.vx - (e->position.vx + range);
                if (d < 0) {
                    d = -d;
                }

                d = range - d;
                range = e->params.snd.depth << 11;
                dz = viewer.position.vz - (e->position.vz + range);
                if (dz < 0) {
                    dz = -dz;
                }

                dz = range - dz;
                if (dz < d) {
                    d = dz;
                }

                volume = e->params.snd.fade_range << 12;
                if (d >= volume) {
                    volume = e->params.snd.volume;
                } else {
                    if (volume == 0) {
                        continue;
                    }

                    volume = e->params.snd.volume * d / volume;
                }

                if (e->params.snd.sound_flags & 1) {
                    int dy = viewer.position.vy - e->position.vy;

                    if (dy < 0) {
                        dy = -dy;
                    }

                    dy = e->params.snd.volume * dy >> 13;
                    volume -= dy;
                }

                if (volume < 20) {
                    continue;
                }

                if (e->kind_data.snd.voice != -1) {
                    sound_stop(e->kind_data.snd.voice, e->params.snd.sound + 208);
                    e->kind_data.snd.voice = -1;
                }

                e->kind_data.snd.voice = sound_play(e->params.snd.sound + 208, volume);
            } else {
                e->kind_data.snd.next_tick = now + e->params.snd.period * 6;
                if (e->kind_data.snd.voice == -1) {
                    continue;
                }

                sound_stop(e->kind_data.snd.voice, e->params.snd.sound + 208);
                e->kind_data.snd.voice = -1;
            }

            break;
        case OBJECT_KIND_SOUND:
            /* A sound around a point. */
            if (player_in_centred_rect(e->position.vx, e->position.vz, e->params.snd.width << 8,
                        e->params.snd.depth << 8, 0x8000)) {
                if ((s32)(e->kind_data.snd.next_tick - now) >= 0) {
                    continue;
                }

                if (e->params.snd.sound_flags & 2) {
                    e->kind_data.snd.next_tick = now + (e->params.snd.period * 60 + (rand() >> 11));
                }

                if (e->params.snd.sound_flags & 4) {
                    e->kind_data.snd.next_tick = now + (e->params.snd.period * 60 + (rand() >> 9));
                } else {
                    e->kind_data.snd.next_tick = now + e->params.snd.period * 60;
                }

                {
                    int inner = (e->params.snd.width << 7) - (e->params.snd.fade_range << 7);

                    range = e->params.snd.width << 7;
                    if (e->player_dist_xz >= inner && range != inner) {
                        volume = e->params.snd.volume * (range - e->player_dist_xz) /
                                 (range - inner);
                    } else {
                        volume = e->params.snd.volume;
                    }
                }
                if (e->params.snd.sound_flags & 1) {
                    int dy = viewer.position.vy - e->position.vy;

                    if (dy < 0) {
                        dy = -dy;
                    }

                    dy = e->params.snd.volume * dy >> 13;
                    volume -= dy;
                }

                if (volume < 20) {
                    continue;
                }

                if (e->kind_data.snd.voice != -1) {
                    sound_stop(e->kind_data.snd.voice, e->params.snd.sound + 1108);
                    e->kind_data.snd.voice = -1;
                }

                e->kind_data.snd.voice = sound_play(e->params.snd.sound + 1108, volume);
            } else {
                e->kind_data.snd.next_tick = now + e->params.snd.period * 60;
                if (e->kind_data.snd.voice == -1) {
                    continue;
                }

                sound_stop(e->kind_data.snd.voice, e->params.snd.sound + 1108);
                e->kind_data.snd.voice = -1;
            }

            break;
        case 38:
            sp->model_needed[e->type] = 1;
            size = &e->scale;
            id = object_model_slot(e->type);
            anim_get_file(id, &model);
            if (model == NULL) {
                continue;
            }

            sp->model_rot.vx = e->rotation.vx;
            sp->model_rot.vy = e->rotation.vy;
            sp->model_rot.vz = e->rotation.vz;
            sp->ot = world_state.ot_cur + e->depth_bias;
            sp->near_z = 4 - e->depth_bias;
            sp->far_z = 4096 - e->depth_bias;
            model_draw(0, id, &e->position, &sp->model_rot, size, &e->anim_slot,
                    &world_state.view_matrix, e->anim, e->anim_frame, 0, e->light, e->draw_flags,
                    0);
            break;
        default:
            r = &vis_table_b.types[e->type];
            sp->model_needed[e->type] = 1;
            id = object_model_slot(e->type);
            anim_get_file(id, &model);
            size = &e->scale;
            if (model == NULL) {
                continue;
            }

            sp->model_rot.vx = e->rotation.vx;
            sp->model_rot.vy = e->rotation.vy;
            sp->model_rot.vz = e->rotation.vz;
            if (e->flags & 0x40) {
                sp->model_rot.vx = e->rotation.vx;
                sp->model_rot.vy = 0;
                sp->model_rot.vz = e->rotation.vz;
                sp->ot = world_state.ot_cur + e->depth_bias;
                sp->near_z = 4 - e->depth_bias;
                sp->far_z = 4096 - e->depth_bias;
                model_draw(0, id, &e->position, &sp->model_rot, size, &e->anim_slot,
                        &world_state.pitch_matrix, e->anim, e->anim_frame, e->light, e->light,
                        e->draw_flags, 0);
                break;
            }

            {
                VECTOR pos;
                SVECTOR scale = { 4096, 4096, 4096, 0 };

                e->drawn = 1;
                sp->ot = world_state.ot_cur + e->depth_bias;
                sp->near_z = 4 - e->depth_bias;
                sp->far_z = 4096 - e->depth_bias;
                model_draw(0, id, &e->position, &sp->model_rot, size, &e->anim_slot,
                        &world_state.view_matrix, e->anim, e->anim_frame, e->light, e->light,
                        e->draw_flags, 0);
                if (e->flags & 1) {
                    continue;
                }

                pos = e->position;
                if (e->flags & 4) {
                    scale.vx = r->shadow_x * 2 + (r->shadow_x >> 1);
                    scale.vz = r->shadow_z * 2 + (r->shadow_z >> 1);
                } else {
                    scale.vx = r->radius * 2 + (r->radius >> 1);
                    scale.vz = r->radius * 2 + (r->radius >> 1);
                }

                sp->ot = world_state.ot_cur + e->depth_bias - 5;
                sp->near_z = 9 - e->depth_bias;
                sp->far_z = 4101 - e->depth_bias;
                model_draw(0, (r->flags >> 2 & 1) | 44, &pos, &sp->model_rot, &scale, &e->anim_slot,
                        &world_state.view_matrix, 128, 0, e->light, 4096, 4, 0);
            }
            break;
        }
    }

    if (area_state.skip_model_sync == 0) {
        object_models_sync(ARCHIVE_MO, 0, MODEL_SLOT_OBJECTS, 249);
    }

    sp->model_needed_cur = &sp->model_needed[300];
}

ADDRESS(0x800251c8, 0x428)
void world_draw_ground_items(void) {
    ScratchPad *sp = SCRATCHPAD;
    GroundItem *e;
    ItemType *r;
    VECTOR unused;
    StAnimFile *model;
    int i;

    sp->model_needed_cur = ITEM_MODEL_FLAGS(sp);
    sp->unkF4 = sp->unk244;
    fill_words(ITEM_MODEL_FLAGS(sp), 0, MODEL_ITEM_SLOTS / 4);
    i = vis_table_c.count;
    sp->clut_base = 0;
    while (--i != -1) {
        e = &vis_table_c.entries[vis_table_c.list[i]];
        r = &vis_table_c.types[e->item];
        if (e->player_dist_xz >= (s32)world_state.range_near) {
            e->draw_flags |= 0x80;
        }

        switch (e->state) {
        case GROUND_ITEM_NONE:
        case GROUND_ITEM_HIDDEN:
            continue;
        case GROUND_ITEM_FALLING:
        case GROUND_ITEM_RESTING:
        case GROUND_ITEM_PICKED_UP:
        case GROUND_ITEM_SCRIPTED:
            break;
        }

        {
            SVECTOR scale = { 4096, 4096, 4096 };

            ITEM_MODEL_FLAGS(sp)[ITEM_MODEL(r)] = 1;
            anim_get_file(ITEM_MODEL(r) + MODEL_SLOT_ITEMS, &model);
            if (model == NULL) {
                continue;
            }

            sp->model_rot.vx = e->rotation.vx;
            sp->model_rot.vy = e->rotation.vy;
            sp->model_rot.vz = e->rotation.vz;
            if (r->flags & 0x40) {
                MATRIX m;

                sp->ot = world_state.ot_cur + e->depth_bias;
                sp->near_z = 4 - e->depth_bias;
                sp->far_z = 4096 - e->depth_bias;
                model_draw(0, ITEM_MODEL(r) + MODEL_SLOT_ITEMS, &e->position, &sp->model_rot,
                        &scale, &e->anim_slot, &world_state.view_matrix, 128, 0, 0, 4096,
                        e->draw_flags, 0);
                sp->model_rot.vx = sp->model_rot.vy = sp->model_rot.vz = 0;
                sp->ot = world_state.ot_cur + e->depth_bias;
                sp->near_z = 4 - e->depth_bias;
                sp->far_z = 4096 - e->depth_bias;
                m = world_state.pitch_matrix;
                if (e->state != GROUND_ITEM_RESTING) {
                    RotMatrixX(e->rotation.vx, &m);
                }

                model_draw(0, ITEM_MODEL(r) + MODEL_SLOT_ITEMS, &e->position, &sp->model_rot,
                        &scale, &e->anim_slot, &m, 129, 0, 0, 4096, e->draw_flags, 0);
            } else {
                sp->ot = world_state.ot_cur + e->depth_bias;
                sp->near_z = 4 - e->depth_bias;
                sp->far_z = 4096 - e->depth_bias;
                model_draw(0, ITEM_MODEL(r) + MODEL_SLOT_ITEMS, &e->position, &sp->model_rot,
                        &scale, &e->anim_slot, &world_state.view_matrix, 128, 0, 0, 4096,
                        e->draw_flags, 0);
            }
        }
    }

    if (area_state.skip_model_sync == 0) {
        item_models_sync(ARCHIVE_ITEM, 0, MODEL_SLOT_ITEMS, MODEL_ITEM_SLOTS);
    }

    sp->model_needed_cur = &ITEM_MODEL_FLAGS(sp)[MODEL_ITEM_SLOTS];
}

ADDRESS(0x800255f0, 0x634)
void world_draw_effects_placements(void) {
    ScratchPad *sp = SCRATCHPAD;
    StEffect *o;
    PlacedObject *f;
    StAnimFile *model;
    VECTOR *at;
    int mode;
    int kind;
    int i;

    for (o = effects.slots, i = 127; i != -1; o++, i--) {
        if (o->flags == ST_EFFECT_FREE) {
            continue;
        }

        mode = o->draw_mode & 3;
        if (mode == 0) {
            continue;
        }

        *(VECTOR *)&sp->point_x = o->position;
        at = &o->position;
        if (mode != 2 && !view_point_in_near_cone()) {
            continue;
        }

        sp->clut_base = o->clut_base;
        anim_get_file(o->model + 96, &model);
        if (model == NULL) {
            continue;
        }

        switch (o->draw_mode & 0xc) {
        case 0:
            sp->model_rot.vx = o->rotation.vx;
            sp->model_rot.vy = o->rotation.vy;
            sp->model_rot.vz = o->rotation.vz;
            sp->ot = world_state.ot_cur - 7;
            sp->near_z = 11;
            sp->far_z = 4103;
            model_draw(0, o->model + 96, at, &sp->model_rot, &o->scale, &o->anim_slot,
                    &world_state.view_matrix, o->part, o->anim_frame, o->light, o->light,
                    o->draw_flags, 0);
            break;
        case 4:
            sp->near_z = 11;
            sp->far_z = 4103;
            sp->ot = world_state.ot_cur - 7;
            model_draw(0, o->model + 96, at, &o->rotation, &o->scale, &o->anim_slot,
                    &identity_matrix, o->part, o->anim_frame, o->light, o->light, o->draw_flags, 0);
            break;
        case 8:
            sp->near_z = 11;
            sp->far_z = 4103;
            sp->ot = world_state.ot_cur - 7;
            model_draw(0, o->model + 96, at, &o->rotation, &o->scale, &o->anim_slot,
                    &world_state.pitch_matrix, o->part, o->anim_frame, o->light, o->light,
                    o->draw_flags, 0);
            break;
        case 12:
            sp->near_z = -16;
            sp->far_z = 4076;
            sp->ot = world_state.ot_cur + 20;
            model_draw(0, o->model + 96, at, &o->rotation, &o->scale, &o->anim_slot, NULL, o->part,
                    o->anim_frame, o->light, o->light, o->draw_flags, 0);
            break;
        }
    }

    sp->model_rot.vx = sp->model_rot.vy = sp->model_rot.vz = 0;
    sp->clut_base = 0;
    for (f = placement_objects.objects, i = 127; i != -1; f++, i--) {
        if (f->model == 0xffff) {
            continue;
        }

        if (f->model & 0x8000) {
            sp->ot = world_state.ot_cur;
            sp->near_z = 4;
            sp->far_z = 4096;
        } else {
            *(VECTOR *)&sp->point_x = f->position;
            at = &f->position;
            if (view_point_in_near_cone()) {
                kind = f->kind & 0x3f;
                if (kind == 1) {
                    sp->model_rot.vy = (f->kind & 0xc0) << 4;
                    sp->near_z = 24;
                    sp->far_z = 4116;
                    sp->ot = world_state.ot_cur - 20;
                    model_draw(3, f->model + 40, at, &sp->model_rot, NULL, NULL,
                            &world_state.view_matrix, f->frame + 128, 0, 0, 4096, 7, 0);
                    sp->model_rot.vy = 0;
                    model_draw(3, f->model + 40, at, &sp->model_rot, NULL, NULL,
                            &world_state.pitch_matrix, f->frame + 128, 0, 0, 4096, 7, 0);
                } else if (kind == 2) {
                    sp->near_z = 24;
                    sp->far_z = 4116;
                    sp->ot = world_state.ot_cur - 20;
                    model_draw(3, f->model + 40, at, &sp->model_rot, NULL, NULL,
                            &world_state.pitch_matrix, f->frame + 128, 0, 0, 4096, 7, 0);
                } else if (kind == 3) {
                    sp->near_z = 24;
                    sp->far_z = 4116;
                    sp->ot = world_state.ot_cur - 20;
                    model_draw(3, f->model + 40, at, &sp->model_rot, NULL, NULL,
                            &world_state.view_matrix, f->frame + 128, 0, 0, 4096, 7, 0);
                } else {
                    sp->near_z = 4;
                    sp->far_z = 4096;
                    sp->ot = world_state.ot_cur;
                    model_draw(3, f->model + 40, at, &sp->model_rot, NULL, NULL,
                            &world_state.pitch_matrix, f->frame + 128, 0, 0, 4096, 5, 0);
                }
            }
        }

        if (f->frame_period != 0 && placement_objects.frame % f->frame_period == 0) {
            if (++f->frame >= f->frame_count) {
                f->frame = 0;
            }
        }
    }

    placement_objects.frame++;
}
