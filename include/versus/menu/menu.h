/*
 * VS.EXE menu screens: the scratchpad block they share and the message
 * table. The record types are ST.EXE's (game/menu/menu.h); VS's scratchpad block
 * places the colours and rectangles lower than ST's MenuScratch.
 */
#ifndef VS_MENU_H
#define VS_MENU_H

#include <kf/lib/types.h>
#include <kf/lib/memory_layout.h>
#include <kf/lib/offsetof.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/menu/menu.h>
#include <versus/save/card.h>

/* A lineup: three creature slots, -1 for an empty one (VS band 6). */
typedef struct {
    s32 slot[3];
} VsLineup;

/* The creature select screen's edit record (a local of menu_creature_select_loop): the slot
 * picked (held_slot) and a copy of the lineup being edited. */
typedef struct {
    u8 holding; /* 0x00: a slot is held (menu_creature_select_loop) */
    u8 unk1[3];
    s32 held_slot; /* 0x04: the picked slot */
    VsLineup lineup; /* 0x08 */
} VsLineupEdit;

/* Both players' lineups (bss, 0x801624b8). */
extern VsLineup lineups[2];

/* The menu screens' scratchpad block; only proven fields are spelled. */
typedef struct {
    union {
        MenuState menu; /* the menu screens' state */
        VsCardState card; /* the memory card screens' state (versus/save/card.h) */
        struct {
            u8 unk00[4];
            u8 *kinds; /* 0x04: the item grid, four per row (menu_creature_book_draw_entry) */
            s16 count; /* 0x08: items in the grid (menu_creature_select_draw_grid) */
            s16 rows; /* 0x0a: its last row */
            s16 last; /* 0x0c: items on the last row */
            u8 unk0E[2];
            DVECTOR pos
                    [16]; /* 0x10: VRAM positions; [12..14] the lineup slot pictures, [15] the detail image */
            CreatureBookEntry
                    *entries; /* 0x50: item records by kind (menu_creature_book_draw_entry) */
        } creature_select; /* the creature select screen (menu_creature_select_pick_up_slot) */
    } state; /* 0x000 */
    VsCardDirectory *card; /* 0x1b8: the card slot being scanned */
    s16 port; /* 0x1bc: its card port */
    s16 row_count; /* 0x1be: the save file count, for the file list */
    u16 has_new_row; /* 0x1c0 */
    s16 file_row; /* 0x1c2: the file list cursor row, -1 on cancel */
    s16 first_row; /* 0x1c4: the file list scroll */
    u16 dialog_choice; /* 0x1c6 (ST MenuScratch.dialog_choice) */
    s16 free_file_number; /* 0x1c8: the first free save number */
    s16 show_backdrop; /* 0x1ca: card_screen_run's mode (menu_vs_setup_run clears it) */
    u16 mode; /* 0x1cc (ST unk2DC); card_screen_run shifts its step bit through it */
    s16 main_row; /* 0x1ce: the versus setup cursor line (menu_vs_setup_draw_options) */
    s16 cursor; /* 0x1d0: the list cursor row (ST cursor) */
    s16 scroll; /* 0x1d2: the item grid row (menu_creature_book_draw_entry) */
    u8 blink_phase; /* 0x1d4: cursor blink phase (ST blink_phase) */
    u8 font_mode; /* 0x1d5: font mode (ST font_mode) */
    u8 holding; /* 0x1d6: a lineup slot is picked up (menu_creature_select_draw_grid) */
    u8 unk1D7;
    DVECTOR message_font_vram; /* 0x1d8: the message/menu font page's VRAM position (card_screen_run, menu_creature_select_run) */
    DVECTOR message_font_clut; /* 0x1dc: its CLUT position */
    DVECTOR item_font_vram; /* 0x1e0: the item name page's VRAM position (card_screen_run) */
    DVECTOR item_font_clut; /* 0x1e4: its CLUT position */
    DVECTOR picture_vram; /* 0x1e8: the setup page picture's VRAM position (menu_vs_setup_run) */
    u8 unk1EC[0x1f0 - 0x1ec];
    CVECTOR style[8]; /* 0x1f0: text colours (ST 0x300) */
    u8 unk210[4];
    CVECTOR cursor_color; /* 0x214: highlight colour (ST cursor_color) */
    RECT cursor_rect; /* 0x218: highlight bar (ST cursor_rect) */
    CVECTOR border_color; /* 0x220 (ST border_color) */
    RECT rect; /* 0x224 (ST rect) */
    CVECTOR fill_color; /* 0x22c (ST fill_color) */
    RECT inner_rect; /* 0x230 (ST inner_rect) */
    RECT image_rect; /* 0x238 (ST image_rect) */
    DVECTOR tex_pos; /* 0x240: texture position in VRAM (ST tex_pos) */
    DVECTOR clut_pos; /* 0x244: CLUT position in VRAM (ST clut_pos) */
    u16 blink_level; /* 0x248: blink offset (ST blink_level) */
} VsMenuScratch;

/* Layout check: the offset the code proves. */
KF_RETAIL_LAYOUT(VsMenuScratchCardAt0x1B8, offsetof(VsMenuScratch, card) == 0x1b8);
KF_RETAIL_LAYOUT(VsMenuScratchStyleAt0x1F0, offsetof(VsMenuScratch, style) == 0x1f0);
KF_RETAIL_LAYOUT(VsMenuScratchClutPosAt0x244, offsetof(VsMenuScratch, clut_pos) == 0x244);

#define VS_MENU_SCRATCH ((VsMenuScratch *)KF_SCRATCHPAD_ADDR)

/* A 21504-byte message table: byte offsets of each message from text,
 * then the messages (ST.EXE's MenuMessages layout). */
typedef struct {
    u16 offsets[1536];
    u8 text[0x5400 - 0xc00];
} VsMessages;

KF_LAYOUT(VsMessagesSize, sizeof(VsMessages) == 0x5400);

/* The two message tables at 0x80196230 (bss): the menus' and the item
 * names'. */
extern VsMessages vs_menu_messages[2];

#define VS_MESSAGE(i) ((u16 *)(vs_menu_messages[0].text + vs_menu_messages[0].offsets[i]))
#define VS_ITEM_NAME(i) ((u16 *)(vs_menu_messages[1].text + vs_menu_messages[1].offsets[i]))

/* src/versus/menu/creature_book_entry.c */
void menu_creature_book_draw_entry(int page); /* ST menu_creature_book_draw_entry */
/* src/versus/menu/creature_select_draw.c */
void menu_creature_select_draw(int page);
/* src/versus/menu/creature_select_grid.c */
void menu_creature_select_draw_grid(int page);
/* src/versus/menu/item_request.c */
int item_request_any_available(int player);
void menu_item_request_run(int player);
/* src/versus/menu/item_request_draw.c */
void menu_item_request_draw(int page);
/* src/versus/menu/item_request_list.c */
void menu_item_request_draw_list(void);
void menu_item_request_draw_details(int page);
/* src/versus/menu/lineup_draw.c */
void lineup_screen_draw(void);
/* src/versus/menu/setup.c */
int menu_vs_setup_run(void);
void lineup_screen_show(void);
void menu_creature_select_clear_parked(void);
void menu_creature_select_pick_up_slot(VsMenuScratch *sp, int player, VsLineupEdit *edit);
void menu_creature_select_swap_slots(VsMenuScratch *sp, int player, VsLineupEdit *edit);
void menu_creature_select_remove_slot(VsMenuScratch *sp, int player, VsLineupEdit *edit);
void tim_load_image_at(u_long *tim, DVECTOR *pos, DVECTOR *clut_pos);
void menu_creature_select_loop(VsMenuScratch *sp, int player);
void menu_creature_select_run(int player);
/* src/versus/menu/setup_draw.c */
void menu_vs_setup_draw_choice(int page);
void menu_vs_setup_draw_notice(int page);
void menu_vs_setup_draw_no_item_notice(void);
void menu_vs_setup_draw(int page);
/* src/versus/menu/setup_options.c */
void menu_vs_setup_draw_options(void);
#endif
