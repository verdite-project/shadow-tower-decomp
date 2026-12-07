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
 * close): it only observes; a port may hide the pictures of the load and
 * stop pacing it to real time; the game runs the same.
 *
 * The other exception is examine_object, in player_examine as it reaches
 * each table B entry: an opt-in port convenience (a door locked with a key
 * the player carries) may first use that key as the item menu would, by
 * calling the game's own item_use, so the object's state is what the menu
 * would leave. With the convenience off it changes nothing.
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
 * The GNU spelling `args...` is used because the retail preprocessors (GCC
 * 2.5.7 to 2.7.2) do not accept C99's `...`/__VA_ARGS__; a call with only the
 * name, KF_PORT_HOOK(frame_begin), is fine.
 */
#define KF_PORT_HOOK(name, args...)

#endif
