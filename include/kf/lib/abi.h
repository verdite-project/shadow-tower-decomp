#ifndef KF_ABI_H
#define KF_ABI_H

/*
 * What the PS1's calling convention and 32-bit pointers decide in a few
 * functions, spelled so the retail build compiles them as before. Each macro
 * expands to exactly what the source spelled before it was introduced. A port
 * to a host with another calling convention or 64-bit pointers supplies its
 * own copy of this header (searched before include/), as with
 * kf/lib/memory_layout.h.
 */

/*
 * Arguments after the last named one, read as an array of argument words:
 * retail spills the register arguments to their home slots and indexes from
 * the last named one (effect_spawn). KF_VARARGS(args, last) declares `args`;
 * KF_VARARG(args, n) is word n as an int (word 0 is `last` itself) and
 * KF_VARARG_PTR(type, args, n) the same word as a pointer.
 */
#define KF_VARARGS(args, last) int *args = (int *)&last
#define KF_VARARG(args, n) ((args)[n])
#define KF_VARARG_PTR(type, args, n) ((type)(args)[n])

/*
 * An integer type that holds an address, for a pointer retail adds to as an
 * integer (menu_equip_draw_magic_list's text base).
 */
#define KF_ADDR u32

/*
 * A pointer returned as an int whose callers only test it against zero
 * (anim_pose, anim_set_pose).
 */
#define KF_PTR_RESULT(p) ((int)(p))

/*
 * A call whose value retail's function returns by leaving it in v0 and
 * falling off the end, without a return statement (sound_play_at): an
 * explicit return would re-extend it.
 */
#define KF_RETURN_LEFT_IN_V0(call) (call)

/*
 * A pointer retail reads through even when a caller passes NULL, for a value
 * nothing then uses: on the PS1 address 0 is kernel RAM and the read is
 * harmless (ui_draw_image's CLUT, which a 16-bit image does not use;
 * menu_use_item_draw passes none; anim_node_command's parent record, for a
 * parent key with no node).
 */
#define KF_NULL_READ(p) (p)

/*
 * A pointer retail reads through for a value it uses, though one caller
 * passes a small number in its place: VS.EXE's effect_spawn_attack gives
 * effect_spawn 1 for the rotation of the kinds 0x7c to 0xa9, so on the PS1
 * their rotation is the 8 bytes at address 1, what the kernel left there (a
 * copy of its exception vector's code). A port reads the same bytes from a
 * copy of its own.
 */
#define KF_LOW_READ(p) (p)

/*
 * The body of a loop that spins until the controller interrupt changes what
 * it polls (the card screens' "press a button" waits), or until the CD's
 * has finished the queued reads (menu_arrange_list_close): on the PS1 the
 * interrupt runs meanwhile, so the loop's body is empty. A port that runs
 * the vertical blank on the game's own thread lets one pass here.
 */
#define KF_BUSY_WAIT()

/*
 * A variable retail reaches by its fixed address rather than by its name
 * (END.EXE's play_staff_roll clears its own .sbss word staff_roll_word as
 * 0x8002fd7c, with an absolute lui pair a name of the unit's small data would
 * not get). A port with its own memory layout names the variable instead.
 */
#define KF_FIXED_ADDRESS(type, address, name) ((type *)(address))

/*
 * A row a table's code reads past its end (END.EXE's play_staff_roll reads
 * staff_page_frames[7] after the last page: on the PS1 the next 8 bytes of
 * .data, LIBCD's CD register pointers). The PS1 build leaves it out, so the
 * table keeps its retail size; a port, whose data lies elsewhere, defines it.
 * It follows the table's last row, before that row's comma.
 */
#define KF_PAST_END_ROW(a, b)

/*
 * The address of a record retail forms past its table's end and never reads
 * through (effects_run points effects.def at &effects.defs[kind] for every
 * live effect; the kinds from 176 up, the drawn parts of creature spells,
 * have no definition, so on the PS1 the address lands inside effects.slots,
 * and only effect_emit reads effects.def, for kinds below 176). A port, whose
 * records there are laid out differently, gets a record that nothing may
 * read. n is the table's length.
 */
#define KF_PAST_END_ADDRESS(table, i, n) (&(table)[i])

/*
 * A record retail indexes outside its table and reads
 * (menu_equip_info_draw_slots tests the category of the left hand's and its
 * reserve's item types, also when the slot is empty, 0xffff: on the PS1 the
 * address wraps in RAM's mirror into ST.EXE's library .data, a zero byte in
 * the image; vis_collect_sources takes the cell masks of any position, so
 * below the map, from cell 128 on, it reads those of the next axis). A port,
 * whose memory there is not the PS1's, reads a record of zeros. n is the
 * table's length.
 */
#define KF_PAST_END_RECORD(table, i, n) ((table)[i])

/*
 * An element retail stores to without checking its index: the bit of a killed
 * creature of no kind, 0xffff (creature_take_damage), the sound of voice -1,
 * SsUtKeyOn's failure (sound_key_on), an id past the end of a full list
 * (vis_lists), an eighth row of the card file list (card_draw_file_list). On
 * the PS1 the store lands in whatever lies there. A port stores outside the
 * table to an element nothing uses. n is the table's length.
 */
#define KF_UNCHECKED_STORE(table, i, n) ((table)[i])

/*
 * After a list has grown: the count is at most n, its room. Retail does not
 * check, and the list runs on into what follows it (card_read_directory lists
 * up to 15 save files of a card in room for the 7 the game can write;
 * vis_lists). A port cuts the count to n.
 */
#define KF_LIST_ROOM(count, n)

/*
 * An index read from a memory card file, which retail trusts: the number in
 * its name (card_read_directory), the area in its title
 * (card_draw_file_list). In every file the game writes it is below n. A port
 * takes `other` for one that is not.
 */
#define KF_CARD_INDEX(i, n, other) (i)

/*
 * One of the two display buffers (world_state.draw), by an index retail lets
 * leave 0..1: loading_screen_show runs before the first gfx_flip, while
 * world_state.frame is still gfx_init's 255, so it reads draw[255] and
 * draw[-254], bytes past and before the table that only feed the GPU the
 * loading overlay's drawing area. A port, whose memory there holds something
 * else, keeps the index in range.
 */
#define KF_DRAW_INDEX(i) (i)

/*
 * A pointer in a stack record that retail never sets and then writes through
 * (anim_node_command's scratch node, for a command whose key has no node: a
 * relative transform sets its record's relative_set, a parent command its
 * parent). On the PS1 the writes land wherever the stack's leftover word
 * points. A port points it at a record of its own that nothing reads.
 */
#define KF_UNSET_POINTER(p)

/*
 * A pointer retail turns into a 32-bit integer of `type`: an ordering-table
 * link's low 24 bits (mesh_set_ot), a seed (effect_random_offset), a word
 * passed for a parameter the callee ignores (player_kill), an offset kept in
 * a pointer field until it is relocated (creature scripts). A port with
 * 64-bit pointers narrows through an address-sized integer.
 */
#define KF_PTR_INT(type, p) ((type)(p))

/*
 * The end of a non-void function retail leaves without a return statement:
 * the value is whatever v0 holds, and no caller uses it (main, texanim_start,
 * world_run_frame). A `return` would add an instruction. A port returns 0.
 */
#define KF_END_WITHOUT_RETURN()

/*
 * va_start used only to give an argument a home slot: retail reads `last`
 * back from its stack slot (player_fire_magic_shot's kind), and `ap` is never
 * read. A port, whose argument is not `last`'s neighbour, only takes its
 * address.
 */
#define KF_HOME_SLOT(ap, last) va_start(ap, last)

#endif
