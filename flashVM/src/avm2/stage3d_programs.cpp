/* Copyright (c) 2026 bhgv
 * [GC:] EN: Program3D uses the common native AGAL program and context lease.
 * RU: Program3D использует общую нативную программу AGAL и запись контекста.
 */
#include "stage3d_private.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "byte_array_shared.hpp"
#include "core_members.hpp"
#include "caller_api_level.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../gc/common/weak_object.hpp"
#include "../core/object_root_scope.hpp"
#include "flashvm/graphics_program.h"
#include <new>
#include <algorithm>

namespace fvm_avm2
{
namespace
{


/* [GC:] EN: The token and lease own native state. A registered weak edge
 * permits explicit dispose to detach the selected managed wrapper without
 * extending the Context3D lifetime. GC release does not read the target.
 * RU: Токен и запись владеют нативным состоянием. Зарегистрированная слабая
 * ссылка позволяет dispose снять управляемую привязку, не продлевая жизнь
 * Context3D. Освобождение при GC не читает цель. */
struct ProgramResource
{
    Stage3DDeviceLease *lease; /* Retained context identity / Удерживаемая запись. */
    FVM_GraphicsHandle handle; /* Same-device token / Токен устройства. */
    FVM_WeakObjectRef context; /* [GC:] Non-owning managed context / Слабая ссылка. */


    /* [GC:] EN: Observe owner while it is rooted; token is assigned on success.
     * RU: Наблюдать удерживаемого владельца; токен присваивается при успехе. */
    explicit ProgramResource(FVM_Object &owner) : lease(0), handle(), context(owner)
    {
    }
};


/* EN: Dispose exactly once and retire the lease even if device already died.
 * RU: Освободить ровно один раз и снять ссылку, даже если устройство удалено. */
void release_program(void *opaque)
{
    ProgramResource *program = static_cast<ProgramResource *>(opaque);
    if (program->lease->device)
    {
        fvm_graphics_program_dispose(program->lease->device, program->handle);
    }
    release_stage3d_lease(program->lease);
    delete program;
}


/* [GC:] EN: Allocate managed and native sides under current owner lease;
 * maintain a root until the native token and destructor are installed.
 * RU: Выделить управляемую и нативную части через текущую запись владельца;
 * сохранять корень до установки нативного токена и деструктора. */
FVM_Result create(FVM_Object &handle, FVM_Value &out, FVM_ExecutionWorkScope &work)
{
    FVM_Context *context = handle.owner;
    Stage3DDeviceLease *lease = context3d_live_lease(handle);
    if (!lease || !lease->device)
    {
        return context3d_result(context, FVM_NOT_FOUND);
    }
    /* EN: Charge bounded creation work conservatively by maximum pair wire size.
     * Actual retained memory is separately charged by the native device.
     * RU: Учесть ограниченную работу по максимальному размеру пары.
     * Удерживаемую память отдельно учитывает нативное устройство. */
    FVM_Result result = charge_byte_array(work, 2U * (stage3d_standard_caller(context, lease) ?
        FVM_GRAPHICS_AGAL2_MAX_SHADER_BYTES : FVM_GRAPHICS_AGAL_MAX_SHADER_BYTES));
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value value;
    result = new_library_value(context, NativeProgram3D, value);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, value.object);
    ProgramResource *program = new (std::nothrow) ProgramResource(handle);
    if (!program)
    {
        return FVM_OUT_OF_MEMORY;
    }
    result = fvm_graphics_program_create(lease->device, &program->handle);
    if (result != FVM_OK)
    {
        delete program;
        return context3d_result(context, result);
    }
    program->lease = lease;
    ++lease->owners;
    value.object->resource = program;
    value.object->release_resource = release_program;
    out = value;
    return FVM_OK;
}


/* [GC:] EN: Select a live uploaded program, or unbind null. The native
 * operation commits first; only on success replace the reserved GC edge.
 * RU: Выбрать живую загруженную программу либо отвязать null. Сначала
 * выполнить нативный вызов; при успехе заменить зарезервированную GC-связь. */
FVM_Result select(FVM_Object &handle, FVM_Value &value)
{
    FVM_Context *context = handle.owner;
    if (value.type == FVM_VALUE_UNDEFINED)
    {
        value = fvm_movieclip_storage::object(0);
    }
    Stage3DDeviceLease *lease = context3d_live_lease(handle);
    if (!lease || !lease->device)
    {
        return context3d_result(context, FVM_NOT_FOUND);
    }
    FVM_GraphicsHandle token;
    token.owner = 0;
    token.token = 0;
    if (value.type != FVM_VALUE_NULL)
    {
        if (library_value_id(context, value) != NativeProgram3D)
        {
            return raise_error(context, NativeTypeError, "setProgram requires Program3D", 1034);
        }
        const ProgramResource *program = static_cast<const ProgramResource *>(value.object->resource);
        if (!program || program->lease != lease ||
            (lease->standard && !stage3d_standard_caller(context, lease)))
        {
            return context3d_result(context, FVM_INVALID_ARGUMENT);
        }
        token = program->handle;
    }
    const FVM_Result result = fvm_graphics_program_bind(lease->device, token);
    if (result == FVM_OK)
    {
        handle.indexed[ContextProgram] = value;
    }
    return context3d_result(context, result);
}


/* [GC:] EN: Explicit disposal has access to a registered weak context edge.
 * Retire the native token and detach only this program from the GC slot.
 * GC finalization itself never dereferences a weak target.
 * RU: Явному dispose доступна зарегистрированная слабая ссылка на контекст.
 * Удалить нативный токен и снять GC-связь только этой программы.
 * Финализация GC не разыменовывает слабую цель. */
void dispose(FVM_Object &handle)
{
    ProgramResource *program = static_cast<ProgramResource *>(handle.resource);
    if (!program)
    {
        return;
    }
    FVM_Object *owner = program->context.get();
    if (owner && load_object(owner, ContextProgram) == &handle)
    {
        FVM_ObjectRootScope root(handle.owner, owner);
        owner->indexed[ContextProgram] = fvm_movieclip_storage::object(0);
    }
    release_program(program);
    handle.resource = 0;
    handle.release_resource = 0;
}


/* EN: Snapshot a complete visible shader bounded by the format and owner.
 * RU: Снять весь видимый шейдер с лимитом формата и владельца. */
FVM_Result snapshot_program(FVM_ExecutionWorkScope &work,
    const ByteArray &bytes, size_t limit, size_t shader_limit, Bytes &out)
{
    ByteArrayReadAccess access(bytes);
    const size_t size = std::min(bytes.read_end, access.data().size());
    if (!size || size > shader_limit)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return snapshot_byte_range(access, work, 0, size, limit, out);
}


/* [GC:] EN: Read both complete ByteArray spans at absolute zero; the decoder
 * copies plans and never retains guest memory. Position/endian stay unchanged.
 * RU: Читать полные диапазоны ByteArray с абсолютного нуля; декодер
 * копирует планы и не удерживает гостевую память. Position/endian неизменны. */
FVM_Result upload(FVM_Object &handle, fvm_detail::vector<FVM_Value> &values,
    FVM_ExecutionWorkScope &work)
{
    FVM_Context *context = handle.owner;
    ProgramResource *program = static_cast<ProgramResource *>(handle.resource);
    if (!program || !program->lease->device)
    {
        return context3d_result(context, FVM_NOT_FOUND);
    }
    const ByteArray *vertex = byte_array(context, values[0]);
    const ByteArray *fragment = byte_array(context, values[1]);
    if (!vertex || !fragment)
    {
        return raise_error(context, NativeTypeError, "Program3D upload requires ByteArray", 1034);
    }
    Bytes vertex_code, fragment_code;
    const bool standard = stage3d_standard_caller(context, program->lease);
    const size_t shader_limit = standard ? FVM_GRAPHICS_AGAL2_MAX_SHADER_BYTES : FVM_GRAPHICS_AGAL_MAX_SHADER_BYTES;
    const size_t limit = byte_array_limit(context);
    FVM_Result result = snapshot_program(work, *vertex, limit, shader_limit, vertex_code);
    if (result == FVM_OK)
    {
        result = snapshot_program(work, *fragment, limit - vertex_code.capacity(), shader_limit, fragment_code);
    }
    if (result != FVM_OK)
    {
        return context3d_result(context, result);
    }
    const unsigned int flags = (standard ? FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET : 0U) |
        (caller_api_at_least(context, FVM_AVM2_API_FP13) ? FVM_GRAPHICS_PROGRAM_FP13_WRAP : 0U) |
        (caller_api_at_least(context, FVM_AVM2_API_FP11_6) ? FVM_GRAPHICS_PROGRAM_FP11_6_IGNORE : 0U);
    return context3d_result(context, fvm_graphics_program_upload_options(program->lease->device,
        program->handle, vertex_code.begin(), vertex_code.size(), fragment_code.begin(), fragment_code.size(), flags));
}
}


/* EN/RU: Contract/Договор — stage3d_private.hpp. */
size_t stage3d_program_arity(GlobalNative id, const FVM_Value &name)
{
    if (id == NativeContext3D)
    {
        if (core_name(name, "createProgram"))
        {
            return 0;
        }
        if (core_name(name, "setProgram"))
        {
            return 1;
        }
        return stage3d_constant_arity(name);
    }
    if (id == NativeProgram3D)
    {
        if (core_name(name, "upload"))
        {
            return 2;
        }
        if (core_name(name, "dispose"))
        {
            return 0;
        }
    }
    return FVM_AVM2_NO_METHOD;
}


/* EN/RU: Contract/Договор — stage3d_private.hpp. */
size_t stage3d_program_minimum(GlobalNative id, const FVM_Value &name)
{
    const size_t arity = stage3d_program_arity(id, name);
    return id == NativeContext3D && stage3d_constant_arity(name) != FVM_AVM2_NO_METHOD ?
        arity - 1U : arity;
}


/* [GC:] EN/RU: Contract/Договор — stage3d_private.hpp. */
FVM_Result call_stage3d_program(FVM_Object &handle, GlobalNative id, const FVM_Value &name,
    fvm_detail::vector<FVM_Value> &values, FVM_Value &out, FVM_ExecutionWorkScope &work)
{
    if (id == NativeContext3D)
    {
        if (core_name(name, "createProgram"))
        {
            return create(handle, out, work);
        }
        return core_name(name, "setProgram") ? select(handle, values[0]) :
            call_stage3d_constants(handle, name, values, work);
    }
    if (core_name(name, "dispose"))
    {
        dispose(handle);
        return FVM_OK;
    }
    return upload(handle, values, work);
}
}
