/*
 * The attribute totals the menu pages show: totalling the attribute rows
 * from the viewer's figures and equipment, and recomputing the derived
 * figures (or copying them into the viewer).
 * Part of ST.EXE object st.menu (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <game/core/memory.h>
#include <game/core/data.h>
#include <game/world/vis.h>
#include <game/effect/effect.h>
#include <game/menu/menu.h>
#include <game/menu/menu_main.h>
#include <game/player/stats.h>
#include <kf/lib/countof.h>
#include <kf/lib/port_magic.h>
#include <game/player/player_ids.h>

/*
 * Totals the attribute rows from the viewer's figures and equipment, and
 * fills one record per shown equipment slot with its figures and kind.
 */
ADDRESS(0x80059dc0, 0x5ac)
void player_total_attributes(void) {
    MenuAttrScratch *at = MENU_ATTR;
    u16 *id;
    ItemType *rec;
    int i;
    int j;

    for (i = 0; i < ATTRIBUTES; i++) {
        at->bonus_changes[i] = 0;
        at->base_attributes[i] = viewer.base_attributes[i];
        at->prev_attribute_bonuses[i] = viewer.attribute_bonuses[i];
        at->attribute_bonuses[i] = 0;
    }

    id = viewer.equipment;
    for (i = 0; i < 11; i++) {
        if (*id != 0xffff) {
            for (j = 0; j < ATTRIBUTES; j++) {
                at->attribute_bonuses[j] += vis_table_c.types[*id].attributes[j];
            }
        }

        if (i == 3) {
            id += 4;
        } else if (i == 7) {
            id += 3;
        } else if (i == 9) {
            id += 2;
        } else {
            id += 1;
        }
    }

    if (viewer.status_flags & STATUS_SLOW) {
        at->attribute_bonuses[1] >>= 1;
        at->base_attributes[1] >>= 1;
    }

    for (i = 0; i < ATTRIBUTES; i++) {
        at->bonus_changes[i] = at->attribute_bonuses[i] - at->prev_attribute_bonuses[i];
    }

    for (i = 0; i < ATTRIBUTES; i++) {
        at->attributes[i] = at->base_attributes[i] + at->attribute_bonuses[i];
        if (at->attributes[i] >= 1000) {
            at->attributes[i] = 999;
        }

        if (at->attributes[i] < 0) {
            at->attributes_clamped[i] = 0;
        } else {
            at->attributes_clamped[i] = at->attributes[i];
        }

        if (at->attribute_bonuses[i] < 0) {
            at->attribute_bonuses_clamped[i] = 0;
        } else {
            at->attribute_bonuses_clamped[i] = at->attribute_bonuses[i];
        }
    }

    id = viewer.equipment;
    at->next_rec = at->recs;
    at->equip_weight = 0;
    for (i = 0; i < 21; i++, id++) {
        if ((u32)(i - 4) < 3 || i == 11 || i == 12 || i == 15 || i >= 17) {
            continue;
        }

        if (*id == 0xffff) {
            fill_words(at->next_rec, 0, WORD_COUNT(*at->next_rec));
        } else {
            rec = &vis_table_c.types[*id];
            at->next_rec->weight = rec->weight;
            for (j = 0; j < ATTRIBUTES; j++) {
                at->next_rec->attributes[j] = rec->attributes[j];
            }

            at->next_rec->element_amount = 0;
            at->next_rec->element = 0;
            if (rec->kind2 >= 9) {
                at->next_rec->element = rec->kind2 - 9;
                at->next_rec->element_amount = rec->amount2;
            }

            if (i != 4 && i != 17) {
                at->equip_weight += rec->weight;
            }
        }

        at->next_rec++;
    }

    if (viewer.equipment[EQUIP_SLOT_RIGHT_MAGIC] != EQUIP_NONE) {
        at->right_magic_attr = MAGIC_LIKE(viewer.equipment[EQUIP_SLOT_RIGHT_MAGIC]) / 3;
        at->right_magic_bonus =
                *(at->right_magic_attr +
                        effects.defs[viewer.equipment[EQUIP_SLOT_RIGHT_MAGIC]].element_damage);
    } else {
        at->right_magic_attr = 0xffff;
        at->right_magic_bonus = 0;
    }

    if (viewer.equipment[EQUIP_SLOT_LEFT_MAGIC] != EQUIP_NONE) {
        at->left_magic_attr = MAGIC_LIKE(viewer.equipment[EQUIP_SLOT_LEFT_MAGIC]) / 3;
        at->left_magic_bonus =
                *(at->left_magic_attr +
                        effects.defs[viewer.equipment[EQUIP_SLOT_LEFT_MAGIC]].element_damage);
    } else {
        at->left_magic_attr = 0xffff;
        at->left_magic_bonus = 0;
    }

    for (i = 0; i < ARRAY_COUNT(at->armour_elements); i++) {
        at->armour_elements[i] = 0;
        at->accessory_elements[i] = 0;
    }

    at->accessory_elements[at->recs[0].element] += at->recs[0].element_amount;
    at->accessory_elements[at->recs[8].element] += at->recs[8].element_amount;
    at->accessory_elements[at->recs[1].element] += at->recs[1].element_amount;
    at->accessory_elements[at->recs[9].element] += at->recs[9].element_amount;
    at->accessory_elements[at->recs[4].element] += at->recs[4].element_amount;
    at->armour_elements[at->recs[5].element] += at->recs[5].element_amount;
    at->armour_elements[at->recs[6].element] += at->recs[6].element_amount;
    at->armour_elements[at->recs[2].element] += at->recs[2].element_amount;
    at->armour_elements[at->recs[7].element] += at->recs[7].element_amount;
    at->armour_elements[at->recs[1].element] += at->recs[1].element_amount;
    at->armour_elements[at->recs[9].element] += at->recs[9].element_amount;
}

/* Copies the two recomputed figure rows into the viewer. */
ADDRESS(0x8005a36c, 0x3c)
void player_store_attributes(void) {
    StatsScratch *sp = STATS_SCRATCH;
    int i;

    for (i = 0; i < ATTRIBUTES; i++) {
        viewer.attributes[i] = sp->attributes[i];
        viewer.attribute_bonuses[i] = sp->attribute_bonuses[i];
    }
}

/*
 * Recomputes the viewer's derived figures from the attribute rows
 * player_total_attributes totals (after equip_apply_slot_change applies a slot change when
 * `apply` is set), then restores the slots (`apply`) or copies the rows
 * into the viewer.
 */
ADDRESS(0x8005a3a8, 0x6d8)
void player_compute_derived_stats(int apply) {
    MenuAttrScratch *at = MENU_ATTR;
    u16 physical;
    u16 magic;
    u16 *p = NULL;
    u16 min;
    u16 max;
    int i;

    if (apply) {
        equip_apply_slot_change(0);
    }

    player_total_attributes();
    viewer.max_hp = at->attributes_clamped[0] * 5 + at->attributes_clamped[1] +
                    at->attributes_clamped[2] + at->attributes_clamped[3] +
                    at->attributes_clamped[4] + at->attributes_clamped[5] +
                    at->attributes_clamped[6];
    viewer.max_mp = at->attributes_clamped[7] * 5 + at->attributes_clamped[8] +
                    at->attributes_clamped[9] + at->attributes_clamped[10] +
                    at->attributes_clamped[11] + at->attributes_clamped[12] +
                    at->attributes_clamped[13];
    viewer.physical_base = viewer.max_hp / 80;
    viewer.magic_base = viewer.max_mp / 80;
    if (viewer.status_flags & STATUS_CURSED) {
        physical = viewer.physical_base;
        viewer.physical_base = physical / 2;
        magic = viewer.magic_base;
        viewer.magic_base = magic / 2;
    }

    if (viewer.max_hp == 0) {
        viewer.max_hp = 1;
    }

    if (viewer.max_mp == 0) {
        viewer.max_mp = 1;
    }

    if (viewer.physical_base == 0) {
        viewer.physical_base = 1;
    }

    if (viewer.magic_base == 0) {
        viewer.magic_base = 1;
    }

    if (viewer.equipment[EQUIP_SLOT_RIGHT_HAND] != EQUIP_NONE) {
        viewer.weapon_attack[0] = viewer.physical_base + (at->attribute_bonuses_clamped[4] >> 1);
        viewer.weapon_attack[1] = viewer.physical_base + (at->attribute_bonuses_clamped[5] >> 1);
        viewer.weapon_attack[2] = viewer.physical_base + (at->attribute_bonuses_clamped[6] >> 1);
        p = viewer.weapon_element_attack;
        for (i = 0; i < 6; i++) {
            if (at->recs[3].element == i) {
                *p = viewer.magic_base + (at->recs[3].element_amount >> 1);
                if (at->recs[1].element == i) {
                    *p += at->recs[1].element_amount >> 2;
                }

                if (at->recs[9].element == i) {
                    *p += at->recs[9].element_amount >> 2;
                }
            } else {
                *p = 0;
            }
        }
        KF_PORT_HOOK(fix_weapon_element);
    } else {
        viewer.weapon_attack[0] = viewer.weapon_attack[1] = viewer.weapon_attack[2] =
                viewer.weapon_element_attack[0] = viewer.weapon_element_attack[1] =
                        viewer.weapon_element_attack[2] = viewer.weapon_element_attack[3] =
                                viewer.weapon_element_attack[4] = viewer.weapon_element_attack[5] =
                                        0;
    }

    if (at->right_magic_attr != 0xffff) {
        viewer.magic_attack_right = viewer.magic_base + at->right_magic_bonus +
                                    at->attributes_clamped[at->right_magic_attr + 11] / 6;
    } else {
        viewer.magic_attack_right = 0;
    }

    if (at->left_magic_attr != 0xffff) {
        viewer.magic_attack_left = viewer.magic_base + at->left_magic_bonus +
                                   at->attributes_clamped[at->left_magic_attr + 11] / 6;
    } else {
        viewer.magic_attack_left = 0;
    }
    KF_PORT_HOOK(fix_magic_attack_display);

    viewer.armour_defence =
            viewer.physical_base + ((at->attributes_clamped[2] - at->recs[10].attributes[2]) >> 2);
    viewer.magic_defence =
            viewer.magic_base + ((at->attributes_clamped[9] - at->recs[10].attributes[9]) >> 2);
    viewer.shield_defence = at->recs[10].attributes[2];
    viewer.shield_magic_defence = at->recs[10].attributes[9];
    viewer.impact_resistance = (at->attributes_clamped[3] >> 4) + 50;
    viewer.status_recovery = (at->attributes_clamped[10] >> 4) + 50;
    viewer.attack_speed = (at->attributes_clamped[1] >> 3) + 100;
    viewer.magic_speed = (at->attributes_clamped[8] >> 3) + 100;
    viewer.accessory_element_bonus[0] = at->accessory_elements[0] / 5;
    viewer.accessory_element_bonus[1] = at->accessory_elements[1] / 5;
    viewer.accessory_element_bonus[2] = at->accessory_elements[2] / 5;
    viewer.accessory_element_bonus[3] = at->accessory_elements[3] / 5;
    viewer.accessory_element_bonus[4] = at->accessory_elements[4] / 5;
    viewer.accessory_element_bonus[5] = at->accessory_elements[5] / 5;
    viewer.element_defence[0] = ((at->attributes_clamped[11] >> 2) + at->armour_elements[0]) / 7;
    viewer.element_defence[1] = ((at->attributes_clamped[11] >> 2) + at->armour_elements[1]) / 7;
    viewer.element_defence[2] = ((at->attributes_clamped[12] >> 2) + at->armour_elements[2]) / 7;
    viewer.element_defence[3] = ((at->attributes_clamped[12] >> 2) + at->armour_elements[3]) / 7;
    viewer.element_defence[4] = ((at->attributes_clamped[13] >> 2) + at->armour_elements[4]) / 7;
    viewer.element_defence[5] = ((at->attributes_clamped[13] >> 2) + at->armour_elements[5]) / 7;
    for (i = 0; i < 6; i++) {
        if (at->recs[10].element == i) {
            viewer.shield_element_defence =
                    at->attributes_clamped[i / 2 + 11] + (at->recs[10].element_amount >> 1);
        }
    }

    min = 0xffff;
    max = 0;
    if (max < viewer.weapon_attack[0]) {
        max = viewer.weapon_attack[0];
    }

    if (viewer.weapon_attack[0] < min) {
        min = viewer.weapon_attack[0];
    }

    if (max < viewer.weapon_attack[1]) {
        max = viewer.weapon_attack[1];
    }

    if (viewer.weapon_attack[1] < min) {
        min = viewer.weapon_attack[1];
    }

    if (max < viewer.weapon_attack[2]) {
        max = viewer.weapon_attack[2];
    }

    if (viewer.weapon_attack[2] < min) {
        min = viewer.weapon_attack[2];
    }

    viewer.weapon_attack_min = min;
    viewer.weapon_attack_max = max;
    viewer.equip_weight = at->equip_weight;
    viewer.equip_weight_limit = viewer.max_hp / 12 + 120;
    if (apply) {
        equip_restore_slots();
    } else {
        player_store_attributes();
    }
}
