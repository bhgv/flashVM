/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve rooted ShaderJob inputs, run common C plan, publish raw
 * output only after success. No renderer, worker or AS callback in the run.
 * RU: Разрешить удержанные входы ShaderJob, выполнить общий C-план, выдать
 * сырой результат только при успехе. Без рендерера, worker и вызова AS.
 */
#include "shader_job.hpp"
#include "shader_job_bitmap.hpp"
#include "shader_grid.hpp"
#include "bitmap.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "domain_memory.hpp"
#include "instance.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "vector_value.hpp"
#include "../standard/array_generic.hpp"
#include <algorithm>
#include <cfloat>
#include <cstring>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Write raw binary32 little endian from offset zero. Preserve existing
 * trailing bytes, cursor and endian. No partial data on failure.
 * RU: Записать сырой binary32 LE с нулевого смещения. Сохранить хвост,
 * позицию и порядок байтов. При ошибке нет частичной записи. */
FVM_Result publish_bytes(FVM_Context *context, FVM_ExecutionWorkScope &work,
                         ByteArray &target, const fvm_detail::vector<float> &output)
{
    const size_t size = output.size() * sizeof(float);
    const size_t length = std::max(size, target.data.size());
    const size_t limit = byte_array_limit(context);
    if (size > limit || length > limit - size)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result status = check_domain_memory_length(context, target, length);
    if (status != FVM_OK)
    {
        return status;
    }
    /* EN: Confirm the host's float bit layout before using memcpy.
     * RU: Подтвердить разметку float хоста перед memcpy. */
    const float one = 1.0f;
    uint32_t bits = 0;
    std::memcpy(&bits, &one, sizeof(bits));
    if (bits != 0x3f800000UL)
    {
        return FVM_UNSUPPORTED;
    }
    Bytes staged;
    status = resize_amf_bytes(work, staged, length, limit - size);
    if (status != FVM_OK)
    {
        return status;
    }
    if (target.data.size())
    {
        std::memcpy(staged.begin(), target.data.begin(), target.data.size());
    }
    for (size_t i = 0; i < output.size(); ++i)
    {
        std::memcpy(&bits, &output[i], sizeof(bits));
        write_byte_word(staged.begin() + i * sizeof(bits), sizeof(bits), true, bits);
    }
    target.data.swap(staged);
    return FVM_OK;
}


/* EN: Replace numeric Vector contents after successful staging.
 * RU: Заменить элементы числового Vector после успешной подготовки. */
FVM_Result publish_vector(FVM_Context *context, FVM_ExecutionWorkScope &work,
                          VectorValue &target, const fvm_detail::vector<float> &output)
{
    if (target.fixed && target.elements.size() != output.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t limit = byte_array_limit(context);
    if (output.size() > limit / (sizeof(float) + sizeof(FVM_Value)))
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result status = charge_byte_array(work, output.size() * sizeof(FVM_Value));
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_detail::vector<FVM_Value> staged(output.size());
    for (size_t i = 0; i < output.size(); ++i)
    {
        staged[i] = number(output[i]);
    }
    target.elements.swap(staged);
    return FVM_OK;
}


/* EN: Map semantic errors to explicit ActionScript errors, preserve OOM/budget.
 * RU: Преобразовать семантические ошибки в явные ошибки AS, сохранить OOM/бюджет. */
FVM_Result invalid(FVM_Context *context, FVM_Result status)
{
    if (status == FVM_INVALID_ARGUMENT)
    {
        return raise_error(context, NativeArgumentError, "Invalid ShaderJob input or target", 2004);
    }
    if (status == FVM_UNSUPPORTED)
    {
        return raise_error(context, NativeIllegalOperationError, "ShaderJob program or target outside finite CPU profile",
                           FVM_AVM2_UNIMPLEMENTED_METHOD_ERROR);
    }
    return status;
}
}


/* EN/RU: See shader_job.hpp. / См. shader_job.hpp. */
FVM_Result run_shader_job(FVM_Object &job)
{
    FVM_Context *context = job.owner;
    const FVM_Value shader = load_slot(&job, LibraryFirst);
    const FVM_Value target = load_slot(&job, LibrarySecond);
    const FVM_Value width = load_slot(&job, LibraryThird);
    const FVM_Value height = load_slot(&job, LibraryFourth);
    if (library_value_id(context, shader) != NativeShader)
    {
        return invalid(context, FVM_INVALID_ARGUMENT);
    }
    ByteArray *bytes = byte_array(context, target);
    VectorValue *vector = vector_value(context, target);
    FVM_BitmapState *bitmap = bitmap_value_type(context, target) == BitmapDataType ?
        fvm_bitmap_pixels(target.object) : 0;
    if (bitmap && (bitmap->disposed || bitmap->deferred || !bitmap->width || !bitmap->height))
    {
        return raise_error(context, NativeArgumentError, "Invalid BitmapData", 2015);
    }
    if (!bitmap && ((!bytes || bytes->read_end != static_cast<size_t>(-1)) &&
        (!vector || vector->type != VectorNumberType)))
    {
        return invalid(context, FVM_INVALID_ARGUMENT);
    }
    if (!bitmap && (width.number <= 0 || height.number <= 0))
    {
        return invalid(context, FVM_INVALID_ARGUMENT);
    }
    FVM_ExecutionWorkScope work(context);
    ShaderGrid plan;
    FVM_Result status = plan.open(context, shader, work);
    if (status != FVM_OK)
    {
        return invalid(context, status);
    }
    FVM_PbjFloatGrid grid;
    grid.width = bitmap ? bitmap->width : static_cast<size_t>(width.number);
    grid.height = bitmap ? bitmap->height : static_cast<size_t>(height.number);
    if (bitmap && (plan.info().output_count < 3 || plan.info().output_count > 4))
    {
        return raise_error(context, NativeArgumentError, "Shader output incompatible with BitmapData", 2162);
    }
    grid.coordinate = FVM_PBJ_GRID_NO_COORDINATE;
    grid.origin_x = 0.5;
    grid.origin_y = 0.5;
    grid.step_x = 1.0;
    grid.step_y = 1.0;
    const size_t limit = byte_array_limit(context);
    size_t count = 0;
    status = plan.cell_count(grid, limit, count);
    if (status != FVM_OK)
    {
        return invalid(context, status);
    }
    if (vector && vector->fixed && vector->elements.size() != count)
    {
        return invalid(context, FVM_INVALID_ARGUMENT);
    }
    if (bytes && std::max(count * sizeof(float), bytes->data.size()) > limit - count * sizeof(float))
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (bitmap && (bitmap->pixels.size() != grid.width * grid.height * 4 ||
        bitmap->pixels.size() > limit - count * sizeof(float)))
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (vector && count > limit / (sizeof(float) + sizeof(FVM_Value)))
    {
        return FVM_OUT_OF_MEMORY;
    }
    /* EN: Share the staging cap between target and all texture snapshots.
     * RU: Разделить бюджет подготовки между целью и снимками всех текстур. */
    const size_t target_bytes = bytes ? std::max(count * sizeof(float), bytes->data.size()) :
        bitmap ? bitmap->pixels.size() : count * sizeof(FVM_Value);
    fvm_detail::vector<float> output;
    status = plan.run(work, grid, target_bytes, 0, output);
    if (status != FVM_OK)
    {
        return invalid(context, status);
    }
    status = bitmap ? publish_shader_bitmap(*target.object, *bitmap, work, output,
        static_cast<unsigned int>(plan.info().output_count)) :
        bytes ? publish_bytes(context, work, *bytes, output) : publish_vector(context, work, *vector, output);
    if (status == FVM_OK)
    {
        job.indexed[LibraryFifth] = number(1);
    }
    return invalid(context, status);
}
}
