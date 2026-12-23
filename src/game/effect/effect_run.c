/*
 * ST.EXE: clearing and running the effect pool (WIP module, after the
 * per-kind effect update, st.effect_update).
 */
#include <kf/lib/abi.h>
#include <kf/lib/address.h>
#include <kf/lib/countof.h>
#include <kf/lib/types.h>
#include <kf/lib/port_magic.h>
#include <kf/lib/port_hook.h>
#include <game/effect/effect.h>

ADDRESS(0x8003bc10, 0x30)
void effects_clear(void) {
    StEffect *e = effects.slots;
    u16 i;

    for (i = 0; i < ST_EFFECT_SLOTS; i++) {
        e->flags = ST_EFFECT_FREE;
        e++;
    }
}

/* Runs every live effect for one frame through the interpreter, freeing
 * those whose time is up. A kind from 176 up has no definition: its
 * effects.def lies past the table, in effects.slots, and is never read
 * (effect_emit reads it, for kinds below 176 only). */
ADDRESS(0x8003bc40, 0xd4)
void effects_run(void) {
    StEffect *e = effects.slots;

    for (effects.index = 0; effects.index < ST_EFFECT_SLOTS; effects.index++) {
        if (e->flags != ST_EFFECT_FREE) {
            effects.cur = e;
            effects.def = KF_PAST_END_ADDRESS(
                    effects.defs, MAGIC_OF_EFFECT(e), ARRAY_COUNT(effects.defs));
            if (--e->life == -1) {
                e->flags = ST_EFFECT_FREE;
            } else {
                effect_update();
            }
        }

        e++;
    }

    KF_PORT_HOOK(effects_ran);
}
