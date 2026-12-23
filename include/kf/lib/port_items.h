#ifndef KF_PORT_ITEMS_H
#define KF_PORT_ITEMS_H

/*
 * Room for items a port adds. The disc has ITEM_TYPES kinds of item, and the
 * game tells what one is by its number: one below ITEM_CUNES is gear, worn or
 * wielded, listed by the equip and shop screens and collected once a game. A
 * port supplies its own copy of this header (searched before include/), as
 * with kf/lib/port_hook.h, with longer tables, and answers for the numbers
 * past the disc's. Retail has no such numbers: every macro here is what the
 * code said without it, or nothing.
 *
 * ITEM_ROOM is how many the tables hold, ITEM_LIMIT one past the last there
 * is, ITEM_GEAR_LIMIT one past the last that may be gear. ITEM_GEAR_ONLY(id),
 * in a loop up to that, goes on to the next when `id` is not gear.
 * ITEM_LIST_BYTES(n) is a menu list's size, n bytes in retail: a port's must
 * hold every item that is carried.
 *
 * ITEM_LIKE is the disc's item that one is a copy of, itself for the disc's:
 * what it does when used goes by that. ITEM_EQUIP_PICTURE(id, first) is where
 * its pictures in the EQUIP archive are, in threes; `first` is added for the
 * kind of gear.
 * ITEM_MODEL(type) is the number of an ItemType's model on the ground, which
 * the record has a byte for; there is room for ITEM_MODEL_ROOM of them, and
 * ITEM_MODEL_FLAGS are the bytes that say which a frame needs.
 * ITEM_PICTURE_SLOT(model) takes a place in video memory for its picture.
 * ITEM_RING_BITS(table, id) is a ring's word of spells, in the disc's table.
 *
 * ITEM_ICON is an item's picture in the ICON archive (0xff none), which
 * ItemType has a byte for; ITEM_USE_ICON(id, table) is the one the use page
 * shows. ITEM_NAME and ITEM_DESCRIPTION(messages, member, id) are its texts, in
 * a loaded table of them, which is that member of the STAT archive.
 */
#define ITEM_ROOM ITEM_TYPES
#define ITEM_LIMIT ITEM_TYPES
#define ITEM_GEAR_LIMIT ITEM_CUNES
#define ITEM_IS_GEAR(id) ((id) < ITEM_CUNES)
#define ITEM_GEAR_ONLY(id)
#define ITEM_LIST_BYTES(n) (n)
#define ITEM_LIKE(id) (id)
#define ITEM_EQUIP_PICTURE(id, first) ((id) + (first))
#define ITEM_MODEL(type) ((type)->model)
#define ITEM_MODEL_ROOM 128
#define ITEM_MODEL_FLAGS(scratch) ((scratch)->model_needed)
#define ITEM_PICTURE_SLOT(model) (vis_table_c.next_model_slot++)
#define ITEM_RING_BITS(table, id) (&(table)[(id) - 196])
#define ITEM_ICON(id) (vis_table_c.types[id].icon)
#define ITEM_USE_ICON(id, table) ((table)[(id)-266])
#define ITEM_NAME(messages, member, id) MESSAGE_IN(messages, id)
#define ITEM_DESCRIPTION(messages, member, id) MESSAGE_IN(messages, 374 + (id))
/* Words of a bit per item: those on the ground or dropped, and those collected */
#define ITEM_PLACED_WORDS 10
#define ITEM_COLLECTED_WORDS 9

#endif
