/*
 * ST.EXE model slot bases: the anim/model slot numbers (anim_get_file,
 * model_draw, world_state.model_files) where each world table's models
 * start. creature_models_sync, object_models_sync and item_models_sync
 * fill them (src/game/model/model_load.c); Creature.model_slot, AreaObject.type and
 * ItemType.model are offsets from these.
 */
#ifndef ST_MODEL_SLOTS_H
#define ST_MODEL_SLOTS_H

#include <kf/lib/port_items.h>

#define MODEL_SLOT_CREATURES 128 /* 16 slots */
#define MODEL_SLOT_OBJECTS 256
#define MODEL_SLOT_ITEMS 588 /* MODEL_ITEM_SLOTS slots */
#define MODEL_ITEM_SLOTS ITEM_MODEL_ROOM

#endif
