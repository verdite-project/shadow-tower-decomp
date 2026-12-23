#ifndef KF_PORT_BOOK_H
#define KF_PORT_BOOK_H

/*
 * The creature book's pages for what a port adds. The disc has 151 kinds with
 * a page each. A port supplies its own copy of this header (searched before
 * include/), as with kf/lib/port_area_room.h, and answers for the kinds past
 * the disc's. Retail has no such kinds: every macro here is what the code
 * said without it.
 *
 * BookKind holds the number of a kind, BOOK_ROOM how many the book lists at
 * most, BOOK_PAGES the number the list shows as all there are.
 *
 * BOOK_NAME(names, kind) is the kind's name, BOOK_FIGURES(entries, kind) its
 * record, BOOK_CELL(kind) and BOOK_PAGE(kind) the members of the archive with
 * its picture in the list and those of its page.
 *
 * CREATURE_KIND_MET(type, kind) is the kind whose bit is set as a creature of
 * the type (its number) is drawn, 0xffff for none.
 */
#define BookKind u8
#define BOOK_ROOM 151
#define BOOK_PAGES 150
#define BOOK_NAME(names, kind) ((u16 *)((names)->text + (names)->offsets[kind]))
#define BOOK_FIGURES(entries, kind) (&(entries)[kind])
#define BOOK_CELL(kind) (kind)
#define BOOK_PAGE(kind) ((kind) + 200)
#define CREATURE_KIND_MET(type, kind) (kind)

#endif
