/* Copyright (c) 2026 bhgv
 * [GC:] EN: Program3D uses the common native AGAL program and context lease.
 * RU: Program3D использует общую нативную программу AGAL и запись контекста.
 */
#include "stage3d_private.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../core/object_root_scope.hpp"
#include "flashvm/graphics_program.h"
#include <new>

namespace fvm_avm2
{
namespace
{


/* EN: Native resource only, never retains a pointer into managed storage.
 * RU: Только нативный ресурс, не удерживает указатель на управляемую память. */
struct ProgramResource
{
    Stage3DDeviceLease *lease; /* Retained context identity / Удерживаемая запись. */
    FVM_GraphicsHandle handle; /* Same-device token / Токен устройства. */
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
    FVM_Result result = charge_byte_array(work, 2U * FVM_GRAPHICS_AGAL_MAX_SHADER_BYTES);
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
    ProgramResource *program = new (std::nothrow) ProgramResource;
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
    const size_t vsize = vertex->read_end < vertex->data.size() ? vertex->read_end : vertex->data.size();
    const size_t fsize = fragment->read_end < fragment->data.size() ? fragment->read_end : fragment->data.size();
    if (!vsize || !fsize || vsize > FVM_GRAPHICS_AGAL_MAX_SHADER_BYTES ||
        fsize > FVM_GRAPHICS_AGAL_MAX_SHADER_BYTES)
    {
        return context3d_result(context, FVM_INVALID_ARGUMENT);
    }
    FVM_Result result = charge_byte_array(work, vsize + fsize);
    if (result != FVM_OK)
    {
        return result;
    }
    return context3d_result(context, fvm_graphics_program_upload(program->lease->device,
        program->handle, &vertex->data[0], vsize, &fragment->data[0], fsize));
}
}


/* EN/RU: Contract/Договор — stage3d_private.hpp. */
size_t stage3d_program_arity(GlobalNative id, const FVM_Value &name)
{
    if (id == NativeContext3D && core_name(name, "createProgram"))
    {
        return 0;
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


/* [GC:] EN/RU: Contract/Договор — stage3d_private.hpp. */
FVM_Result call_stage3d_program(FVM_Object &handle, GlobalNative id, const FVM_Value &name,
    fvm_detail::vector<FVM_Value> &values, FVM_Value &out, FVM_ExecutionWorkScope &work)
{
    if (id == NativeContext3D)
    {
        return create(handle, out, work);
    }
    if (core_name(name, "dispose"))
    {
        if (handle.resource)
        {
            release_program(handle.resource);
            handle.resource = 0;
            handle.release_resource = 0;
        }
        return FVM_OK;
    }
    return upload(handle, values, work);
}
}
