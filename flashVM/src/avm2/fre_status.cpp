/* Copyright (c) 2026 bhgv
 * [GC:] EN: Let AS3 listeners retain a StatusEvent beyond its FRE queue entry.
 * RU: Позволить слушателям AS3 хранить StatusEvent после удаления записи очереди FRE.
 */
#include "fre_status.hpp"
#include "../core/native_lease_internal.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "service_events.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/utf8.h"
#include <cstring>
#include <new>


/* [GC:] EN/RU: See fre_status.hpp. / См. fre_status.hpp. */
const FVM_Value *fvm_fre_call_member(FVM_Context *owner, const FVM_Value &receiver, const FVM_Value &name)
{
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object ||
        receiver.object->resource_kind != FVM_RESOURCE_AVM2_EVENT_DISPATCHER ||
        receiver.object->owner != owner || !fvm_avm2::load_name(name,"call"))
    {
        return 0;
    }
    const FVM_Value *entry = receiver.object->indexed.get(FvmFreCallSlot);
    return entry && entry->type == FVM_VALUE_OBJECT && entry->object && entry->object->owner == owner &&
        fvm_native_lease_function(entry->object) ? entry : 0;
}


/* [GC:] EN/RU: See fre_status.hpp. / См. fre_status.hpp. */
bool fvm_fre_status_target(FVM_Context *owner, FVM_Object *target)
{
    return owner && target && !owner->destroying && !owner->gc_collecting && !owner->gc_releasing &&
        fvm_avm2::loader_instance(owner, fvm_avm2::EventDispatcherType, fvm_movieclip_storage::object(target));
}


/* [GC:] EN/RU: See fre_status.hpp. / См. fre_status.hpp. */
FVM_Result fvm_fre_deliver_status(FVM_Context *owner, FVM_Object *target, const char *code, const char *level)
{
    if (!code || !level || !fvm_fre_status_target(owner, target))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t code_size = std::strlen(code);
    const size_t level_size = std::strlen(level);
    if (fvm_utf8_validate(code, code_size, 0) != FVM_UTF8_OK ||
        fvm_utf8_validate(level, level_size, 0) != FVM_UTF8_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_ObjectRootScope retained(owner, target);
        /* [GC:] EN: Skip VM string ownership when nobody observes the event.
         * RU: Без слушателей не сохранять строки в памяти VM. */
        FVM_Object *table = 0;
        FVM_Value type;
        FVM_Result result = fvm_value_string(&type, "status");
        if (result == FVM_OK)
        {
            result = fvm_avm2::event_table(*target, false, table);
        }
        if (result != FVM_OK || !fvm_avm2::has_listener(table, type))
        {
            return result;
        }
        fvm_detail::vector<FVM_Value> fields(2);
        FVM_ValueVectorRootScope roots(owner, fields);
        result = fvm_native_result(owner, fvm_value_string_bytes(&fields[0], code, code_size), &fields[0]);
        if (result == FVM_OK)
        {
            result = fvm_native_result(owner, fvm_value_string_bytes(&fields[1], level, level_size), &fields[1]);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        return fvm_avm2::service_event(*target, fvm_avm2::NativeStatusEvent, type.string, &fields[0], &fields[1]);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        return FVM_ERROR;
    }
}
