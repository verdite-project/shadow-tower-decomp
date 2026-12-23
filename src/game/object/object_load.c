/*
 * ST.EXE: setting up table B (vis_table_b.entries) from an area file's
 * 240 24-byte entries (WIP module).
 */
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <game/cd/cd.h>
#include <game/core/data.h>
#include <game/core/memory.h>
#include <game/world/vis.h>
#include <game/object/object.h>
#include <kf/lib/countof.h>

/* Each entry takes its record, position and parameters from the file; the
 * record's kind (byte 0) sets its state, unknown kinds go to the area's
 * handler. */
ADDRESS(0x8004eebc, 0x680)
void objects_load(u8 *src) {
    AreaObject *e;
    AreaObjectType *rec;
    int now;
    int i;
    u16 n;
    u16 secs;
    int kind;
    int state;

    {
        AreaObjectTable *table = &vis_table_b;

        now = cd_state.vsync_count;
        e = table->entries;
        table->push_z = 0;
        table->push_y = 0;
        table->push_x = 0;
    }
    KF_PORT_HOOK(objects_load);
    for (i = OBJECTS_IN_FILE(src) - 1; i != -1; i--) {
        if (*(u16 *)(src + 4) == 0xffff) {
            e->type = 0xffff;
        } else {
            e->type = *(u16 *)(src + 4);
        }

        e->kind = OBJECT_KIND_NONE;
        if (e->type != 0xffff) {
            u16 parameter = *(u16 *)(src + 14);
            u16 yaw;

            e->state = 0;
            e->examined = 0;
            e->anim = 0x80;
            e->anim_frame = 0;
            e->draw_flags = 0;
            e->rotation.vz = 0;
            e->rotation.vx = 0;
            e->block = parameter;
            yaw = *(u16 *)(src + 6);
            e->scale.vz = 4096;
            e->scale.vy = 4096;
            e->scale.vx = 4096;
            e->rotation.vy = yaw & 0xfff;
            rec = &vis_table_b.types[e->type];
            e->visibility = 0;
            e->flags = rec->flags;
            e->depth_bias = rec->depth_bias;
            e->unk06 = 0xff;
            e->light = 0;
            if (e->flags & 0x10) {
                e->height = (rec->height * src[16]) >> 7;
                e->scale.vx = e->scale.vy = e->scale.vz = src[16] << 5;
            } else {
                e->height = rec->height;
            }

            e->position.vx = src[0] * 4096 + *(s16 *)(src + 8);
            e->position.vy = src[1] * 4096 + *(s16 *)(src + 10);
            e->position.vz = src[2] * 4096 + *(s16 *)(src + 12);
            copy_words(e->params.words, (src + 16), WORD_COUNT(e->params.words));
            fill_words(e->kind_data.words, 0xff, WORD_COUNT(e->kind_data.words));
            kind = rec->kind;
            switch (kind) {
            case OBJECT_KIND_DOOR:
            case OBJECT_KIND_MODEL_DOOR:
                n = e->params.door.n_blocks;
                while (n--) {
                    u8 t = vis_records[e->params.door.block_b + n].part;

                    vis_records[e->params.door.block_b + n].part =
                            vis_records[e->params.door.block_a + n].part;
                    vis_records[e->params.door.block_a + n].part = t;
                }

                e->kind = rec->kind;
                if (!(e->params.door.mode & DOOR_MODE_REVERSE)) {
                    e->anim = e->params.door.mode;
                } else {
                    e->anim = 0;
                }

                state = e->params.door.mode;
                if (state == DOOR_MODE_STAY_OPEN || state == DOOR_MODE_AUTO_STAY_OPEN ||
                        state == DOOR_MODE_AUTO) {
                    e->state = DOOR_STATE_SHUT;
                } else if (state == 0xf8) {
                    e->state = 11;
                } else {
                    e->state = DOOR_STATE_SHUT;
                }

                break;
            case OBJECT_KIND_GATE:
            case OBJECT_KIND_ITEM_GATE:
                e->kind = kind;
                if (!(e->params.door.mode & DOOR_MODE_REVERSE)) {
                    e->anim = e->params.door.mode;
                } else {
                    e->anim = 0;
                }

                state = e->params.door.mode;
                if (state == 0xfe) {
                    e->state = 4;
                } else if (state == 0xfd) {
                    e->state = 5;
                } else if (state == DOOR_MODE_STAY_OPEN || state == DOOR_MODE_AUTO_STAY_OPEN ||
                           state == DOOR_MODE_AUTO) {
                    e->state = DOOR_STATE_SHUT;
                } else if (state == 0xfb) {
                    e->visibility = 2;
                    e->state = 9;
                } else if (state == 0xf8) {
                    e->state = 11;
                } else {
                    e->state = DOOR_STATE_SHUT;
                }

                e->kind_data.part.h50 = 0;
                break;
            case OBJECT_KIND_GROUP_GATE:
                e->kind = OBJECT_KIND_GROUP_GATE;
                e->state = DOOR_STATE_SHUT;
                e->anim_frame = 0;
                e->anim = 0;
                break;
            case 2:
                e->kind = 2;
                e->state = 0;
                e->scale.vx = 0;
                e->scale.vy = 0;
                e->scale.vz = 0;
                e->draw_flags = 5;
                e->kind_data.b[0] = 0;
                e->flags |= 0x40;
                break;
            case 7:
                e->kind = 7;
                e->visibility = 2;
                break;
            case OBJECT_KIND_SEQUENCE:
                e->rotation.vy = 0;
                e->kind = OBJECT_KIND_SEQUENCE;
                e->unk01 = 0;
                if ((e->params.words[0] & 0xffffff) == 0xffffff) {
                    e->position.vx = src[0] * 4096 + *(s16 *)(src + 8) + 2048;
                    e->position.vy = src[1] * 4096 + *(s16 *)(src + 10);
                    e->position.vz = src[2] * 4096 + *(s16 *)(src + 12) + 2048;
                    e->kind_data.b[2] = 127;
                    e->kind_data.b[1] = 127;
                    e->kind_data.b[0] = 127;
                } else {
                    e->position.vx = src[0] * 4096 + *(s16 *)(src + 8) + 2048;
                    e->position.vy = src[1] * 4096 + *(s16 *)(src + 10);
                    e->position.vz = src[2] * 4096 + *(s16 *)(src + 12) + 2048;
                    e->kind_data.b[0] = e->params.b[0] - (u8)(src[0] - 64);
                    e->kind_data.b[1] = e->params.b[1] - (u8)(src[1] - 64);
                    e->kind_data.b[2] = e->params.b[2] - (u8)(src[2] - 64);
                    e->params.b[7] -= *(s16 *)(src + 10) / 128;
                }

                break;
            case OBJECT_KIND_WARP:
            case OBJECT_KIND_WALK_IN_WARP:
                e->kind = kind;
                e->kind_data.b[0] = 1;
                break;
            case OBJECT_KIND_SOUND:
                secs = e->params.snd.period;
                e->kind = OBJECT_KIND_SOUND;
                e->kind_data.snd.voice = -1;
                e->kind_data.snd.next_tick = now + secs * 60;
                break;
            case 31:
                secs = e->params.snd.period;
                e->unk01 = 0;
                e->kind_data.snd.voice = -1;
                e->kind = 31;
                e->kind_data.snd.next_tick = now + secs * 60;
                break;
            case 0xfe:
                e->kind = 0xfe;
                e->state = 0;
                break;
            case 3:
            case 5:
            case OBJECT_KIND_SAVE_POINT:
            case OBJECT_KIND_MESSAGE:
                e->kind = kind;
                break;
            case OBJECT_KIND_NONE:
                break;
            default:
                ((void (*)(AreaObject *, AreaObjectType *))area_state.hooks->load_object)(e, rec);
                break;
            }
        }

        src += 24;
        e++;
    }
}
