/* Copyright (c) 2026 bhgv
 * [GC:] EN: Protect native Player 9 service callbacks and deliver bounded heap metadata.
 * RU: Защищать вызовы служб Player 9 и передавать ограниченные сведения о куче.
 */
#include "player9_services.hpp"
#include "activation.hpp"
#include "byte_array.hpp"
#include "host_bindings.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/value_vector_root_scope.hpp"
#include <algorithm>
#include <cstdio>

namespace
{
const size_t SnapshotObjects = 4096; /* Maximum entries transferred to the diagnostic host. */
const size_t SnapshotLine = 160;    /* Space for one bounded metadata entry. */


/* EN: Append exactly the formatted bytes, excluding the terminator.
 * RU: Добавить байты форматированной строки без завершающего нуля. */
void append_line(fvm_detail::vector<char> &target, const char *line, size_t size)
{
    for (size_t i = 0; i < size; ++i)
    {
        target.push_back(line[i]);
    }
}


/* EN: Restore callback admission after native return or exception.
 * RU: Восстановить допуск обработчиков после возврата или исключения. */
class CallbackGuard
{
    bool &active_; /* Context-owned reentry flag. */

  public:

    /* EN: Mark the call active. / RU: Отметить начало вызова. */
    explicit CallbackGuard(bool &active) : active_(active) { active_ = true; }

    /* EN: Restore admission. / RU: Восстановить допуск. */
    ~CallbackGuard() { active_ = false; }
};
}


/* EN/RU: See flashvm/player9.h. / См. flashvm/player9.h. */
extern "C" FVM_Result fvm_player9_set_callback(FVM_Context *context, FVM_Player9Callback callback, void *userdata)
{
    if (!context || context->destroying || context->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (context->player9_callback_active || context->script_depth || context->avm2_running ||
        context->avm1_execution_depth || context->gc_native_depth)
    {
        return FVM_ERROR;
    }
    context->player9_callback = callback;
    context->player9_system_paused = false;
    context->player9_userdata = userdata;
    ++context->player9_revision;
    return FVM_OK;
}


namespace fvm_avm2
{
/* [GC:] EN/RU: See player9_services.hpp. / См. player9_services.hpp. */
FVM_Result player9_host(FVM_Context *context, FVM_Player9Operation operation, size_t count,
                        const FVM_Value *args, FVM_Value &out)
{
    fvm_value_undefined(&out);
    if (!context->player9_callback)
    {
        return FVM_UNSUPPORTED;
    }
    if (context->player9_callback_active)
    {
        return FVM_ERROR;
    }
    CallbackGuard active(context->player9_callback_active);
    FVM_NativeCallGuard native(context);
    try
    {
        const FVM_Result result = context->player9_callback(context, operation, count, args, &out, context->player9_userdata);
        return fvm_native_result(context, result, &out);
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


/* [GC:] EN/RU: See player9_services.hpp. / См. player9_services.hpp. */
FVM_Result dump_player9_heap(Script &script, const FVM_Value &label)
{
    FVM_Context *context = script.context;
    if (!context->player9_callback)
    {
        return FVM_OK;
    }
    const size_t capacity = byte_array_limit(script) / SnapshotLine;
    if (!capacity)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t total = context->objects.size();
    const size_t count = std::min(total, std::min(SnapshotObjects, capacity - 1));
    FVM_Result result = charge_byte_array(script, count * SnapshotLine);
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_detail::vector<char> snapshot;
    snapshot.reserve((count + 1) * SnapshotLine);
    char line[SnapshotLine];
    int written = ::snprintf(line, sizeof(line), "FlashVM heap metadata v1\nobjects=%lu listed=%lu\n",
                               static_cast<unsigned long>(total), static_cast<unsigned long>(count));
    if (written < 0 || static_cast<size_t>(written) >= sizeof(line))
    {
        return FVM_ERROR;
    }
    append_line(snapshot, line, written);
    for (size_t i = 0; i < count; ++i)
    {
        const FVM_Object &value = *context->objects[i];
        written = ::snprintf(line, sizeof(line), "%lu kind=%d properties=%lu slots=%lu\n", static_cast<unsigned long>(i),
                               value.resource_kind, static_cast<unsigned long>(value.properties.size()),
                               static_cast<unsigned long>(value.indexed.size()));
        if (written < 0 || static_cast<size_t>(written) >= sizeof(line))
        {
            return FVM_ERROR;
        }
        append_line(snapshot, line, written);
    }
    fvm_detail::vector<FVM_Value> values(2);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = label;
    result = fvm_value_string_bytes(&values[1], snapshot.begin(), snapshot.size());
    if (result == FVM_OK)
    {
        FVM_Value ignored;
        result = player9_host(context, FVM_PLAYER9_HEAP_DUMP, values.size(), values.begin(), ignored);
    }
    return result == FVM_UNSUPPORTED ? FVM_OK : result;
}
}
