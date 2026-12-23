/*
 * ST.EXE equipment screen (src/game/menu/equip.c, equip_draw.c, WIP): its
 * state block and functions. Field names stay address-derived until
 * behaviour is proven.
 */
#ifndef ST_EQUIP_H
#define ST_EQUIP_H

#include <kf/lib/types.h>
#include <kf/lib/port_magic.h>

/* The magic sub-list (opened from the ring slots): a bit word per id from
 * 196, the number of entries listed and the entries (effect definition
 * ids), 255 when unused. */
typedef struct {
    u32 *bits;
    s32 count;
    MAGIC_LIST_ENTRY entries[16];
} EquipMagicList;

/*
 * The state block at 0x801e0ce8: the id shown and the one whose image is
 * loaded, the list index, a frame count that holds the input, the
 * viewer.equipment slot being changed, and the slot sub-list (its bit table,
 * entry count and entries). WIP extent: the slot sub-list follows as its
 * own global equip_magic_list (the magic sub-list), whose 144-byte bit
 * table menu_equip_open allocates and loads (src/game/menu/equip_open.c
 * addresses it apart from this block).
 */
typedef struct {
    s32 shown_id; /* 0x00: id shown, -1 for none */
    s32 loaded_id; /* 0x04: id whose image is loaded */
    s32 list_index; /* 0x08: index in the list, -1 for none */
    s32 input_hold; /* 0x0c: frames the paging input stays cleared */
    u16 *slot; /* 0x10: the viewer.equipment slot being changed */
    u8 unk14[0xc];
} EquipMenuState;

/* 0x801e0d08: the slot sub-list. menu_equip_open allocates its 144-byte bit
 * table (src/game/menu/equip_open.c) and menu_equip_close frees it. */
extern EquipMagicList equip_magic_list;
/* The equipment ids menu_equip_open records (viewer.equipment[3], [4], [16],
 * [17], [6], [12]) for menu_equip_close to compare. */
extern u16 equip_menu_saved_ids[6];
extern EquipMenuState equip_menu_state;
/* 0x8008092c: per effect definition id (the magic sub-list's entries), the
 * number of its name message counted from 916; 255 for none (load data,
 * owner unknown). */
extern u8 magic_name_messages[18];

void menu_equip_recalc_stats(void);
void menu_equip_pick_item(void);
int menu_equip_pick_slot(int *sel);
void menu_equip_pick_magic(void);
void menu_equip_loop(void);
void func_80065020(void);
void menu_equip_draw_frame(void);
void menu_equip_draw_cursor(void);
void menu_equip_draw_item_panel(void);
void menu_equip_draw_slots(void);
void menu_equip_draw_magic_list(void);
void menu_equip_draw_backdrop(void);
void menu_equip_draw(void);
/* src/game/menu/equip.c */
void menu_equip_run(void);
/* src/game/menu/equip_open.c */
void menu_equip_save_vram(void);
void menu_equip_restore_vram(void);
void menu_equip_open(void);
void menu_equip_close(void);
#endif
