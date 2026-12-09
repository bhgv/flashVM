/* Copyright (c) 2026 bhgv
 * EN: Own one eager entry's global scope and integrate its lifetime with SWF playback.
 * RU: Удерживать глобальную область немедленного скрипта и запускать её на шкале SWF.
 */
#include "activation.hpp"
#include <new>

namespace fvm_avm2
{


/* EN/RU: See activation.hpp. / См. activation.hpp. */
Script::Script(FVM_Context *owner, FVM_AVM2Movie &code, const Entry &entry, FVM_ExecutionWorkScope &budget)
    : entry_(entry), values_(entry.slot_count + 1), roots_(owner, values_), initialized_(entry.slot_count),
      display_roots_(owner, display_), class_roots_(owner, class_scope_), base_constructed_(false),
      context(owner), movie(code), work(budget)
{
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Script::run()
{
    const unsigned long configured = context->runtime->config.memory_limit_bytes;
    const size_t limit = configured ? (size_t)configured : (size_t)FVM_SWF_DEFAULT_LIMIT;
    const DocumentClass *link = document();
    const size_t base_count = link ? NativeMovieClip - NativeObject + 1 : 0;
    const size_t enclosing = link ? movie.methods[link->instance_init].outer : 0;
    const size_t used = (values_.size() + base_count + enclosing) * sizeof(FVM_Value) + initialized_.size() +
        sizeof(Script);
    if (used > limit)
    {
        return FVM_OUT_OF_MEMORY;
    }
    display_.resize(base_count);
    FVM_Object *object = 0;
    FVM_Result result = fvm_object_create(context, &object);
    if (result != FVM_OK)
    {
        return result;
    }
    values_[0].type = FVM_VALUE_OBJECT;
    values_[0].object = object;
    for (size_t i = 0; i < entry_.slot_count; ++i)
    {
        const Slot &slot = movie.slots[entry_.slots + i];
        values_[i + 1] = slot.initial;
        initialized_[i] = slot.initialized;
        if (slot.initialized)
        {
            result = coerce(context, values_[i + 1], slot.type);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    FVM_Value ignored;
    result = Activation::invoke(*this, entry_.method, global(), 0, 0, limit - used, 0, ignored);
    return result == FVM_OK && link ? run_document(*link, limit - used) : result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
const FVM_Value &Script::global() const
{
    return values_[0];
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
bool Script::owns(const FVM_Value &receiver) const
{
    return receiver.type == FVM_VALUE_OBJECT && receiver.object == values_[0].object;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
const FVM_Value &Script::get(size_t slot) const
{
    return values_[slot + 1];
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Script::set(size_t index, const FVM_Value &value, bool init)
{
    const Slot &slot = movie.slots[entry_.slots + index];
    if (slot.constant && (!init || initialized_[index]))
    {
        return FVM_ERROR;
    }
    const DocumentClass *link = document();
    if (link && index == link->slot && (class_scope_.empty() || value.type != FVM_VALUE_OBJECT ||
        value.object != class_scope_.back().object))
    {
        return FVM_ERROR;
    }
    FVM_Value converted = value;
    const FVM_Result result = coerce(context, converted, slot.type);
    if (result == FVM_OK)
    {
        values_[index + 1] = converted;
        initialized_[index] = true;
    }
    return result;
}
}


/* EN/RU: See initializer.hpp. / См. initializer.hpp. */
FVM_Result fvm_avm2_enter_frame(FVM_Context *context, FVM_Object *root, unsigned long frame,
                               FVM_ExecutionWorkScope &work)
{
    FVM_AVM2Movie *movie = context->avm2_movie;
    if (!movie || root != context->swf_root)
    {
        return FVM_OK;
    }
    if (movie->active)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (movie->fault != FVM_OK)
    {
        return movie->fault;
    }
    movie->active = true;
    try
    {
        while (movie->next < movie->entries.size() && movie->entries[movie->next].frame <= frame)
        {
            const fvm_avm2::Entry &entry = movie->entries[movie->next++];
            fvm_avm2::Script script(context, *movie, entry, work);
            movie->fault = script.run();
            if (movie->fault != FVM_OK)
            {
                break;
            }
        }
    }
    catch (const std::bad_alloc &)
    {
        movie->fault = FVM_OUT_OF_MEMORY;
    }
    movie->active = false;
    return movie->fault;
}
