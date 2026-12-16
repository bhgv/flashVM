/* FlashVM: nonmutating keyboard validation shared by polling publication and notifications. */
#ifndef FVM_CORE_KEYBOARD_STATE_HPP
#define FVM_CORE_KEYBOARD_STATE_HPP /* Guard the private snapshot validation helpers. */
#include "runtime.hpp"


/* [GC:] EN: Set the Stage's logical focus on the owner thread. A detached target
 * remains selected until it joins the current scene or the selection changes.
 * RU: Установить логический фокус Stage в потоке владельца. Отсоединённая цель
 * сохраняется до входа в сцену или смены фокуса. */
FVM_Result fvm_stage_focus_set(FVM_Context *context, FVM_Object *target);


/* [GC:] EN: Borrow the logical focus in out, including an offstage selection.
 * RU: Заимствовать в out логический фокус, в том числе вне сцены. */
FVM_Result fvm_stage_focus_get(FVM_Context *context, FVM_Object **out);


/* EN: Acknowledge newly staged focus before ADDED callbacks can remove it.
 * RU: Отметить вход цели фокуса в сцену до её возможного удаления в ADDED. */
void fvm_stage_focus_attached(FVM_Context *context);


/* [GC:] EN: Retire an attached selection inside the removed subtree, whose
 * descendants still retain their local parent edges.
 * RU: Снять фокус сцены в удалённом поддереве, чьи потомки сохраняют
 * собственные связи с родителями. */
void fvm_stage_focus_detached(FVM_Context *context, FVM_Object *subtree);


/* Reject teardown/collector reentry before reading or publishing host input. */
inline bool fvm_keyboard_context_usable(FVM_Context *context)
{
    return context && !context->destroying && !context->gc_collecting && !context->gc_releasing;
}


/* Check all native scalar fields without retaining pointers or modifying old state. */
inline bool fvm_keyboard_state_valid(const FVM_KeyboardState *state)
{
    if (!state || state->struct_size != sizeof(*state) || state->down[0] ||
        state->last_code >= FVM_KEYBOARD_CODE_COUNT || state->last_ascii > FVM_KEYBOARD_ASCII_MAX ||
        (state->caps_lock != 0 && state->caps_lock != 1) || (state->num_lock != 0 && state->num_lock != 1))
    {
        return false;
    }
    for (size_t code = 0; code < FVM_KEYBOARD_CODE_COUNT; ++code)
    {
        if (state->down[code] > 1)
        {
            return false;
        }
    }
    return true;
}
#endif
