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
 * ITEM_ICON is an item's picture in the ICON archive (0xff none), which
 * ItemType has a byte for; ITEM_USE_ICON(id, table) is the one the use page
 * shows. ITEM_NAME and ITEM_DESCRIPTION(messages, id) are its texts, in a
 * loaded table of them.
 */
#define ITEM_ROOM ITEM_TYPES
#define ITEM_LIMIT ITEM_TYPES
#define ITEM_GEAR_LIMIT ITEM_CUNES
#define ITEM_IS_GEAR(id) ((id) < ITEM_CUNES)
#define ITEM_GEAR_ONLY(id)
#define ITEM_LIST_BYTES(n) (n)
#define ITEM_ICON(id) (vis_table_c.types[id].icon)
#define ITEM_USE_ICON(id, table) ((table)[(id)-266])
#define ITEM_NAME(messages, id) MESSAGE_IN(messages, id)
#define ITEM_DESCRIPTION(messages, id) MESSAGE_IN(messages, 374 + (id))
/* Words of a bit per item: those on the ground or dropped, and those collected */
#define ITEM_PLACED_WORDS 10
#define ITEM_COLLECTED_WORDS 9

#endif
