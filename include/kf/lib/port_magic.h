#ifndef KF_PORT_MAGIC_H
#define KF_PORT_MAGIC_H

/*
 * Magic a port adds to the player's. A magic's number is what viewer.equipment
 * holds and its index in effects.defs; on the disc it is the kind of effect
 * it casts as well, a byte. A port supplies its own copy of this header
 * (searched before include/), as with kf/lib/port_items.h, where an added one
 * has a number past every kind and casts the kind of the disc's magic it is
 * like. Retail has no such numbers: every macro here is what the code said
 * without it.
 *
 * MAGIC_ROOM is how many definitions there is room for, MAGIC_LIST_ENTRY the
 * type of a number in the equip screen's list. MAGIC_LIKE(id) is the disc's
 * magic. MAGIC_FILE(id, kind, part) is the file of the FDAT archive with its
 * models (part 0), pictures (1) or sounds (2). MAGIC_IN_HAND(kind, hand) is the number of
 * what a hand casts as `kind`, MAGIC_OF_EFFECT(e) of what an effect came of.
 *
 * The two screens that list a ring's magic: MAGIC_IS_IN(bits, id) asks
 * whether the ring has it, MAGIC_NAME(id, own) and MAGIC_NAME_WIDE(id, own)
 * are its name, `own` being the disc's. The status screen's grid has a cell
 * for each of the disc's: MAGIC_CELL(id) is the cell one has and
 * MAGIC_IN_CELL(cell) the one a cell has, MAGIC_CELL_IS_LIT(bits, cell)
 * whether the ring has it. MAGIC_WORDS_FILE(cell) and
 * MAGIC_SLOT_FILE(id, first) are files of the EQUIP archive, the words about
 * it and its picture in the slot. WORN_CATEGORY(slot, id) is the kind of item
 * in a slot, asked of the magic slots too, whose numbers are no items'.
 */
#define MAGIC_ROOM 176
#define MAGIC_LIST_ENTRY u8
#define MAGIC_LIKE(id) (id)
#define MAGIC_FILE(id, kind, part) ((kind)*4 + 740 + (part))
#define MAGIC_IN_HAND(kind, hand) (kind)
#define MAGIC_OF_EFFECT(e) ((e)->kind)
#define MAGIC_IS_IN(bits, id) (*(bits) & (1 << (id)))
#define MAGIC_NAME(id, own) (own)
#define MAGIC_NAME_WIDE(id, own) (own)
#define MAGIC_CELL(id) (id)
#define MAGIC_IN_CELL(cell) (cell)
#define MAGIC_CELL_IS_LIT(bits, cell) (*(bits) & (1 << (cell)))
#define MAGIC_WORDS_FILE(cell) ((cell) + 995)
#define MAGIC_SLOT_FILE(id, first) ((id) + (first))
#define WORN_CATEGORY(slot, id) (vis_table_c.types[id].category)

#endif
