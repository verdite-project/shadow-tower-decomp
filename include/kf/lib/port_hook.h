#ifndef KF_PORT_HOOK_H
#define KF_PORT_HOOK_H

/*
 * A point where a port observes the game: KF_PORT_HOOK(name, args...) marks
 * a moment the port's renderer (or other host code) wants to know about,
 * such as the start of a new picture. The retail build expands it to nothing,
 * so each site compiles as before. A port supplies its own copy of this
 * header (searched before include/), as with kf/lib/abi.h, and maps `name`,
 * an identifier, to a function of its own (port_hook_<name>); `args` are
 * expressions evaluated only in the port.
 *
 * A hook only observes: it never returns early, changes its arguments or
 * otherwise alters what the game does next, so the game behaves the same
 * with or without it. The one exception is an input hook, where a port feeds
 * input the PS1 had no device for (a mouse turning the view at the end of
 * player_update_look): it changes only what that input stands for, as the
 * controller's buttons do, and with no such input it changes nothing.
 * menu_page_flip marks a screen whose only sideways input is its two pages,
 * flipped by L1 and R1 (the area list, a creature's entry), so that a port's
 * keyboard can flip them with its left and right keys too.
 *
 * player_turn_speed, player_look_speed and player_walk_velocity are input
 * hooks too, for a controller's analog sticks: each runs once the held
 * buttons have moved a speed (viewer.yaw_speed and viewer.pitch_speed in
 * player_update_look, viewer.walk_velocity in player_update_walk) and
 * before the speed is used, so that a port can set it to the stick's share
 * of the game's own top speed. With the sticks at rest they change nothing.
 *
 * menu_screen(screen) marks the menu screen being drawn, at the start of
 * each screen's per-frame draw function (the pause menu and its pages, the
 * equipment, equip info, arrange, creature book, shop, memory card and
 * dialog screens): `screen` is one of the port's PORT_MENU_* names, which
 * only a port defines (retail drops the argument with the hook). It only
 * observes; a port's mouse uses it to know which screen's entries are
 * under the pointer.
 *
 * menu_load marks the start of a pause-menu page's load (the arrange item
 * list and icons, the creature book and the equip info screens open and
 * close, and the equip screen's close when it reloads changed equipment):
 * it only observes; a port may hide the pictures of the load and
 * stop pacing it to real time; the game runs the same.
 *
 * The other exception is examine_object, in player_examine as it reaches
 * each table B entry: an opt-in port convenience (a door locked with a key
 * the player carries) may first use that key as the item menu would, by
 * calling the game's own item_use, so the object's state is what the menu
 * would leave. With the convenience off it changes nothing.
 *
 * void_hall_loaded(&hall, &knight_scene, &lizard_beaten), at the end of
 * the Void's map_restore_progress (src/maps/302_void/map.c), and
 * void_hall_back(&hall), in its map_update_events after the last hall moves
 * forward, also act: they pass the overlay's own words so that a port can
 * fix the hall. The PS1 has no save point in the Void, so the area is never
 * loaded with the player already in the hall; a port that saves anywhere
 * may rebuild the words from the creatures killed there. The hall word has
 * no floor, so walking back drives it ever lower; a port may hold it at 0.
 * A port that leaves them alone changes nothing.
 *
 * creature_model_wait(file), in creature_finish_fade_in's wait for a
 * creature's model (src/maps/common/creature_scenes.c), runs on each pass
 * with the file found, NULL while it loads. The PS1's CD interrupts finish
 * the load under the loop; a port without interrupts must let time pass
 * here while file is NULL, or the loop never ends. It is a hook and not
 * KF_BUSY_WAIT (kf/lib/abi.h) so that a model already loaded costs no time.
 *
 * menu_focus(screen, id) marks what a menu screen shows in focus as it is
 * drawn (the equipment, shop, arrange, equip info, item use, attribute point
 * and creature book screens): `screen` is one of the port's PORT_FOCUS_*
 * names, which only a port defines (retail drops the arguments with the
 * hook), and `id` the item, row or creature kind under the cursor, -1 for
 * none. ground_item_held(c) and ground_item_released(take) bracket
 * ground_item_pick_up's hold of a ground item, so that a port can name the
 * item while it is held. All three only observe.
 *
 * The fix_* hooks are opt-in gameplay fixes a port offers as switches, off
 * by default; with a switch off its hook changes nothing.
 * fix_weapon_element, at the end of player_compute_derived_stats's weapon
 * element loop, may write each element into its own slot of
 * weapon_element_attack; fix_magic_attack_display, after the two magic
 * attack figures (read only by the stats page), may set them as the damage
 * code works them out; fix_focus_speed_magic (the magic gauge's refill in
 * player_update_cast, before its clamp) and fix_focus_speed_weapon(&inc)
 * (the weapon gauge's refill step in player_update_hand_action) may add the
 * FOCUS and SPEED parts that the integer division leaves at 0.
 *
 * The mods' hooks tell a port's scripts what happens, and with a mod that
 * asks for it may change a number before the game uses it: player_hurt(&n)
 * (player_take_damage, and an effect that drains the player) and
 * creature_hurt(e, kind, &damage) (creature_take_damage, `kind` 1 for magic)
 * the hit points about to be lost; item_used(id, &result) (item_use, not for
 * the keys) whether the item is used up. creature_spawned(e) and
 * creature_gone(e) follow a creature, item_picked_up(id) and magic_cast(magic, hand) only observe.
 *
 * player_limits (player_update.c, once this tick's walk_speed_max and
 * yaw_speed_max are worked out and before the player moves) may change them
 * and move the player; player_vertical_speed (player_update_motion, after its
 * step of viewer.vertical_speed) may set it.
 *
 * book_listed(kinds, &count) in menu_creature_book_run, once the kinds the
 * player has met are listed, may add kinds of the port's (kf/lib/port_book.h);
 * book_text(kind, color) is where a page's text, which is a picture, was drawn.
 *
 * KF_PORT_SKIP(hud_records) in hud_draw_records: a mod has the game's HUD
 * hidden, and shows its own.
 *
 * VS.EXE's hooks (src/versus) let a port add a computer opponent and open
 * the setup to either controller. vs_pads(), at the top of
 * pad_update_buttons, may change the two pad buffers before they are
 * decoded (both controllers' buttons on both pads outside a match).
 * vs_setup_frame(), each pass of menu_vs_setup_run's loop before it reads
 * the buttons, may take buttons and move the cursor to a line of its own,
 * and vs_setup_draw(), before menu_vs_setup_draw_options in
 * menu_vs_setup_draw, may draw that line. vs_round_start() runs at the top
 * of round_play, and vs_fight_frame() before its two fighter_update calls,
 * where a port may write a pad's held and pressed buttons for a fighter it
 * plays. A port that leaves them alone changes nothing. Its menus' other
 * loops have the same kind of hook, each pass before they read the buttons,
 * for a port's mouse: vs_creature_frame(player, holding) in
 * menu_creature_select_loop, after it notes the scroll (what a port scrolls
 * is loaded as by the game's own keys), vs_item_frame(player) in
 * menu_item_request_run, vs_card_port_frame(port) in card_choose_port and
 * vs_choice_frame(&choice) in the pause menu and the match end's question.
 * vs_item_picture() follows the request for an item's picture, which a port
 * may finish at once.
 *
 * More let a port change a match's rules, each through what it is passed
 * or by the state around it; left alone they change nothing.
 * vs_fighters_loaded() follows fighters_load_round, where a port may change
 * the two fighters' own copies of their data. vs_round_time(&round_timer)
 * follows the start of the 30 second clock; vs_clock_value(&value) and
 * vs_clock_digit(p, i, still) may change what the clock shows (each digit's
 * packet before it is linked; `still`: the opening's). vs_damage(id, &total)
 * comes before fighter id's damage is taken off the opponent.
 * vs_fight_frame_end() follows the two fighter_update calls, and
 * vs_fighter_draw(i) and vs_fighter_drawn(i) bracket the drawing of fighter
 * i, whose facing a port may turn for the picture alone.
 *
 * VS.EXE's other hooks only observe the fight's drawing, for a port with a
 * renderer of its own. vs_frame_begin() and vs_frame_draw() bracket a frame
 * of round_draw_frame (its ordering table cleared; about to be drawn).
 * vs_mesh_begin() and vs_mesh_draw_part(part) bracket the face loops of
 * mesh_draw_part_nccs, with the scratchpad and the GTE as they use them;
 * vs_model_node(i) (model_draw_list's node) and vs_effect_part(pos)
 * (effect_draw_model_part's effect) say whose part comes next.
 * vs_ground_quad(n, r, p, z) follows the packet of fighter n's shadow or
 * opening glow at OT depth z, vs_ring(...) the opening's ring of light and
 * vs_guard_flash(id, c) the guard flash, whose packets start at
 * vs_prims_begin(). vs_sparks() comes before sparks_update builds its
 * tiles, vs_prims_end() after.
 *
 * The GNU spelling `args...` is used because the retail preprocessors (GCC
 * 2.5.7 to 2.7.2) do not accept C99's `...`/__VA_ARGS__; a call with only the
 * name, KF_PORT_HOOK(frame_begin), is fine.
 */
#define KF_PORT_HOOK(name, args...)

/*
 * A point where a port may take over a whole function:
 * KF_PORT_TAKE_OVER(name, args...), at the top of an int function's body,
 * lets the port run its own version of the function in place of the
 * game's. A port's copy of this header maps it to a call of its own
 * function (port_take_over_<name>) that reports whether it took over and,
 * if it did, the value the function returns, which it then returns at
 * once; when the port does not take over, the game's body runs as it is.
 * The retail build expands it to nothing.
 *
 * held_model(id, &model) (player_load_equipment_model) may give an item another
 * model in the hand than its own number's; held_model_read(id, file, room)
 * (the same) may change that model's file, which was just read.
 *
 * creature_choice(e), in creature_pick_weighted_script, is where every area's
 * creatures choose what to do next: a port that starts one of e's scripts
 * itself returns 1, as the function does.
 *
 * card_screen(arg), at the top of card_screen_run, is ST.EXE's site: a port
 * that keeps its saves in files of its own shows its own load and save
 * screens there, in normal play, and returns what the game's screen would
 * (1 after a load or a save, 0 when the player backs out; a save also sets
 * viewer.save_point and viewer.card_screen_done as card_save_game and the
 * screen's end do). Each caller already does its own work after a 1 or a
 * 0, so the one site covers the title's CONTINUE, the save point, the save
 * prompt, the pause menu's LOAD DATA and the game over's load. A port that
 * leaves it alone, or does not take over (replays, tests, a memory card in
 * use), runs the memory card screen as the PlayStation does.
 *
 * VS.EXE's three sites (src/versus/save/card.c) let the same port load and
 * save each player's game from its own files. vs_card_choose(port), at the
 * top of card_choose_port (the card screen's LOAD or SAVE choice): the port
 * may run the choice itself, do the load or the save, and return 0, which
 * card_screen_run takes as backed out: it reloads the setup page's
 * pictures and leaves. vs_card_overwrite(save), at the top of
 * card_overwrite_player_save: 1 when the player's save was written, 0 when
 * not. vs_card_check(), at the top of card_check_saves_changed: 0 when both
 * players' saves can still be written, 1 when not.
 * vs_cd_read_member(pos, start, sectors, buf), in cd_read_member once it
 * knows where the member is: a port that has the disc at hand reads it
 * without the drive's waits. The value is the member's sector count.
 */
#define KF_PORT_TAKE_OVER(name, args...)

/*
 * KF_PORT_SKIP(name, args...), at the top of a void function's body: a port may
 * do without the call. model_offset_textures(model) is the one site: a model
 * whose textures the port keeps outside VRAM is not to be moved in it.
 * creature_examined(e), in player_examine, is not at a top but where the
 * function has nothing left to do but talk to e, the creature the player
 * faces: a mod's own talk may stand in its place.
 */
#define KF_PORT_SKIP(name, args...)

#endif
