/* Copyright (c) 2026 bhgv
 * [GC:] EN: Initialize and resolve persistent globals in a rooted AVM2 movie domain.
 * RU: Инициализировать и разрешать постоянные глобалы удерживаемого домена AVM2.
 */
#include "library_values.hpp"
#include "activation.hpp"
#include "instance.hpp"
#include "domain_references.hpp"
#include "../gc/background/epoch.hpp"
#include "../core/value_compare.hpp"
#include "../avm1/encoding_constants.h"
#include "../standard/movieclip_storage.hpp"
#include <new>

namespace fvm_avm2
{


/* EN/RU: See activation.hpp. / См. activation.hpp. */
Script::Script(FVM_Context *owner, FVM_AVM2Movie &code, size_t entry, FVM_Object *clip,
               FVM_ExecutionWorkScope &budget)
    : entry_(code.entries[entry]), index(entry), root(clip), context(owner), movie(code), work(budget)
{
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Script::initialize(size_t available, unsigned int depth)
{
    ScriptState &state = entry_.state;
    if (state.ready || state.initializing)
    {
        return FVM_OK;
    }
    if (depth >= FVM_AVM1_MAX_SCRIPT_DEPTH)
    {
        return FVM_ERROR;
    }
    if (state.fault != FVM_OK)
    {
        return state.fault;
    }
    FVM_Result result;
    try
    {
        result = prepare_global(available);
        if (result == FVM_OK)
        {
            // EN: Publish defaults to recursive lookups during initialization.
            // RU: Показать значения по умолчанию рекурсивному поиску при инициализации.
            state.initializing = true;
            FVM_Value ignored;
            result = Activation::invoke(*this, entry_.method, global(), 0, 0, available, depth, ignored);
        }
    }
    catch (const std::bad_alloc &)
    {
        result = FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        result = FVM_ERROR;
    }
    // EN: An ABC script that threw has still run. Later lookups use its existing global.
    // RU: Скрипт ABC, бросивший исключение, уже запускался. Поздний поиск использует его глобал.
    state.ready = result == FVM_OK || (state.initializing && result == FVM_EXCEPTION);
    state.initializing = false;
    state.fault = state.ready ? FVM_OK : result;
    return result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Script::prepare_global(size_t available)
{
    ScriptState &state = entry_.state;
    const size_t used = (entry_.slot_count + 1) * sizeof(FVM_Value) + sizeof(fvm_detail::map<uintptr_t, size_t>::entry);
    if (movie.state_bytes > available || used > available - movie.state_bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    movie.state_bytes += used;
    state.values.resize(entry_.slot_count + 1);
    FVM_Object *object = 0;
    FVM_Result result = fvm_object_create(context, &object);
    if (result != FVM_OK)
    {
        return result;
    }
    store_script_value(movie, index, 0, fvm_movieclip_storage::object(object));
    if (movie.resource)
    {
        object->resource_result = fvm_movieclip_storage::object(movie.resource);
        object->resource_result_valid = true;
    }
    for (size_t i = 0; i < entry_.slot_count; ++i)
    {
        const Slot &slot = movie.slots[entry_.slots + i];
        FVM_Value value = slot.initial;
        store_script_value(movie, index, i + 1, value);
        if (slot.initialized)
        {
            result = slot.namespace_initial ? namespace_constant(context, value) : FVM_OK;
            if (result == FVM_OK)
            {
                result = fvm_native_result(context, coerce_linked(movie, value, slot.type, slot.value_class), &value);
            }
            store_script_value(movie, index, i + 1, value);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    movie.global_owners[reinterpret_cast<uintptr_t>(object)] = index;
    return FVM_OK;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Script::resolve(size_t entry, size_t available, unsigned int depth, FVM_Value &out)
{
    if (entry == FVM_AVM2_NO_ENTRY || entry == index)
    {
        out = global();
        return FVM_OK;
    }
    if (entry >= movie.visible)
    {
        return FVM_NOT_FOUND;
    }
    Script other(context, movie, entry, root, work);
    const FVM_Result result = other.initialize(available, depth);
    if (result == FVM_OK)
    {
        out = other.global();
    }
    return result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
const FVM_Value &Script::global() const
{
    return entry_.state.values[0];
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
bool Script::owns(const FVM_Value &receiver) const
{
    return owns_entry(index, receiver);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
bool Script::owns_entry(size_t entry, const FVM_Value &receiver) const
{
    if (entry >= movie.visible || receiver.type != FVM_VALUE_OBJECT)
    {
        return false;
    }
    const ScriptState &state = movie.entries[entry].state;
    return !state.values.empty() && state.values[0].type == FVM_VALUE_OBJECT &&
        state.values[0].object == receiver.object;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Script::get(size_t slot, FVM_Value &out) const
{
    if (!entry_.state.isolated.empty() && entry_.state.isolated[slot])
    {
        return FVM_UNSUPPORTED;
    }
    const Slot &definition = movie.slots[entry_.slots + slot];
    if (entry_.state.initializing && !definition.initialized && definition.klass != FVM_AVM2_NO_CLASS)
    {
        // EN: A class initializer can read the class that newclass is still creating.
        // RU: Инициализатор может читать класс, создание которого newclass ещё не завершила.
        const Class &klass = movie.classes[definition.klass];
        if (!klass.scope.empty())
        {
            out = klass.scope.back();
            return FVM_OK;
        }
    }
    out = entry_.state.values[slot + 1];
    return FVM_OK;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Script::set(size_t index, const FVM_Value &value, bool init)
{
    Slot &slot = movie.slots[entry_.slots + index];
    if (slot.type != AnyType || slot.constant)
    {
        context->gc_background.frame = 0;
    }
    if (slot.constant && (!init || slot.initialized))
    {
        // EN: Flex can repeat a trait's pool default in its script initializer.
        // RU: Flex может повторить константу пула в инициализаторе скрипта.
        const FVM_Value &current = entry_.state.values[index + 1];
        const bool same = current.type == FVM_VALUE_NUMBER && value.type == FVM_VALUE_NUMBER ?
            !std::memcmp(&current.number, &value.number, sizeof(value.number)) : fvm_values_strict_equal(current, value);
        return init && entry_.state.initializing && same ? FVM_OK : FVM_ERROR;
    }
    if (slot.klass != FVM_AVM2_NO_CLASS && class_index(movie, value) != slot.klass)
    {
        return FVM_ERROR;
    }
    FVM_Value converted = value;
    const FVM_Result result = coerce_slot(*this, slot, converted);
    if (result == FVM_OK)
    {
        fvm_gc_background_store(context, converted);
        store_script_value(movie, this->index, index + 1, converted);
        if (!entry_.state.isolated.empty())
        {
            entry_.state.isolated[index] = false;
        }
        slot.initialized = true;
    }
    return result;
}
}
