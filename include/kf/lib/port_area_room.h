#ifndef KF_PORT_AREA_ROOM_H
#define KF_PORT_AREA_ROOM_H

/*
 * Room in an area for what a port adds. An area file has 64 creatures of 16
 * kinds, and a creature's number says how it lives (below). A port supplies
 * its own copy of this header (searched before include/), as with
 * kf/lib/port_items.h, with longer tables, and answers for the numbers past
 * the disc's. Retail has no such numbers: every macro here is what the code
 * said without it.
 *
 * CREATURE_ROOM and CREATURE_TYPE_ROOM are how many the tables hold (the
 * second a multiple of four), CREATURE_SCRIPT_BYTES the bytes of the kinds'
 * scripts, CREATURES_IN_VIEW how many are drawn. CREATURES_IN_FILE(src) is
 * how many the area file's list at `src` has.
 *
 * Creatures below 32 share out what may live at once (CREATURE_IS_RATIONED),
 * those below 48 count as kills (CREATURE_IS_COUNTED, of a Creature *), and
 * those below 56 do not appear beside the player (CREATURE_COMES_FROM_AFAR);
 * 56 to 63 are the leaves of doors (CREATURE_IS_DOOR_LEAF, asked while the
 * list is loaded, with `left` more to load).
 *
 * CREATURE_SECOND_SLOT(slot) is where the second model of the kind with
 * model slot `slot` goes, CREATURE_EFFECT_MODEL(type) the number its effects
 * know that one by. CREATURE_TEXTURE_TAGS(scratch) are the kinds'
 * columns of textures, CREATURE_MODEL_FLAGS(scratch) which of their models
 * are wanted. CREATURE_SOUNDS(type) is the first of a kind's ten
 * sounds, CREATURE_BANK(type) the slot of their bank, and
 * CREATURE_BANK_LIKE(slot) the disc's slot that has the same buffer.
 *
 * OBJECT_ROOM is how many objects the table holds, OBJECTS_IN_FILE(src) how
 * many the area file's list at `src` has, OBJECTS_IN_VIEW how many are drawn.
 * Whether one was taken away, unlocked or opened for good when its area was
 * left is asked with OBJECT_WAS_REMOVED, _UNLOCKED and _FINISHED.
 *
 * GROUND_ITEM_ROOM is how many items can lie about: the area's first
 * (GROUND_ITEM_IS_PLACED), then what was dropped.
 *
 * ANIM_ROOM is how many models can move at once, MODEL_HEAP_BYTES the memory
 * the models of an area share, FILE_BUFFER_BYTES what the largest file read
 * at once (an area's lists) may have, PACKET_WORDS the words of what is drawn
 * in a frame.
 *
 * AREA_ROOM is how many areas the tables of what has happened in each hold.
 * AREA_IS_SHOP(area) is one of the last, which are shops, or none (AREA_KEEP).
 * AREA_NAME(area) is the message with an area's name. AREA_LISTED_AS(area) is the area whose place
 * one takes in a list that has only the disc's.
 */
#define CREATURE_ROOM 64
#define CREATURE_TYPE_ROOM 16
#define CREATURE_SCRIPT_BYTES 8192
#define CREATURES_IN_VIEW 12
#define CREATURES_IN_FILE(src) 64
#define CREATURE_IS_RATIONED(index) ((index) < 32)
#define CREATURE_IS_COUNTED(creature) ((creature) < &vis_table_a.entries[48])
#define CREATURE_COMES_FROM_AFAR(index) ((index) < 56)
#define CREATURE_IS_DOOR_LEAF(creature, left) (63 - (left) >= 56)
#define CREATURE_SECOND_SLOT(slot) ((slot)-16)
#define CREATURE_EFFECT_MODEL(type) ((type) + 16)
#define CREATURE_TEXTURE_TAGS(scratch) ((scratch)->vram_tags)
#define CREATURE_MODEL_FLAGS(scratch) ((scratch)->model_needed)
#define CREATURE_SOUNDS(type) ((type) * 10 + 48)
#define CREATURE_BANK(type) (8 + (type))
#define CREATURE_BANK_LIKE(slot) (slot)
#define SOUND_ROOM 1232
#define SOUND_BANK_ROOM 322
#define OBJECT_ROOM 240
#define OBJECTS_IN_FILE(src) 240
#define OBJECTS_IN_VIEW 96
#define OBJECT_WAS_REMOVED(area, i) \
    (game_progress.objects_removed[area][(i) / 32] & (1 << ((i) % 32)))
#define OBJECT_WAS_UNLOCKED(area, i) \
    (game_progress.objects_unlocked[area][(i) / 32] & (1 << ((i) % 32)))
#define OBJECT_WAS_FINISHED(area, i) \
    (game_progress.objects_finished[area][(i) / 32] & (1 << ((i) % 32)))
#define GROUND_ITEM_ROOM 64
#define GROUND_ITEM_IS_PLACED(index) ((index) < 32)
#define ANIM_ROOM 16
#define MODEL_HEAP_BYTES 0x56400
#define FILE_BUFFER_BYTES 0x12000
#define PACKET_WORDS (0x20000 / 4)
#define AREA_ROOM 48
#define AREA_IS_SHOP(area) ((area) >= AREA_SHOP_BUY)
#define AREA_NAME(area) MESSAGE(MSG_AREA_NAMES + (area))
#define AREA_LISTED_AS(area) (area)

#endif
