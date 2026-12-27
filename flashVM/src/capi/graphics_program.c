/* Copyright (c) 2026 bhgv
 * EN: Transactional native AGAL program pairs in the common device registry.
 * RU: Транзакционные пары AGAL в общей таблице ресурсов устройства.
 */
#include "graphics_device_internal.h"
#include "agal_private.h"
#include <stdlib.h>


/* EN: Fixed retained logical storage; empty has no admitted pair.
 * RU: Фиксированное удерживаемое хранилище; пустое без принятой пары. */
typedef struct GraphicsProgram
{
    int ready;              /* Uploaded linked pair / Загруженная связанная пара. */
    AgalPlan vertex;        /* Immutable vertex IR / Неизменное IR вершины. */
    AgalPlan fragment;      /* Immutable fragment IR / Неизменное IR фрагмента. */
} GraphicsProgram;


/* EN: Release the owner's complete program payload, no provider work.
 * RU: Освободить весь ресурс программы владельца, без работы провайдера. */
static void release_program(void *payload)
{
    free(payload);
}


/* EN: Borrow only an active program entry of the same device.
 * RU: Заимствовать только живую запись программы своего устройства. */
static DeviceBuffer *program_entry(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle)
{
    DeviceBuffer *entry = fvm_graphics_device_lookup(device, handle);
    return entry && entry->local_dispose == release_program && entry->local ? entry : NULL;
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_create(FVM_GraphicsDevice *device, FVM_GraphicsHandle *out)
{
    DeviceBuffer *entry;
    GraphicsProgram *program;
    FVM_Result result;
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_graphics_device_prepare_storage(device, sizeof(GraphicsProgram), &entry);
    if (result != FVM_OK)
    {
        return result;
    }
    program = (GraphicsProgram *)calloc(1, sizeof(*program));
    if (!program)
    {
        return FVM_OUT_OF_MEMORY;
    }
    entry->local = program;
    entry->local_dispose = release_program;
    fvm_graphics_device_publish_storage(device, entry, sizeof(*program), out);
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_upload(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, const void *vertex, size_t vertex_bytes,
    const void *fragment, size_t fragment_bytes)
{
    DeviceBuffer *entry = program_entry(device, handle);
    GraphicsProgram *scratch;
    FVM_Result result;
    unsigned int i;
    if (!entry || !vertex || !fragment)
    {
        return FVM_INVALID_ARGUMENT;
    }
    scratch = (GraphicsProgram *)malloc(sizeof(*scratch));
    if (!scratch)
    {
        return FVM_OUT_OF_MEMORY;
    }
    result = fvm_agal_decode(vertex, vertex_bytes, FVM_GRAPHICS_SHADER_VERTEX, &scratch->vertex);
    if (result == FVM_OK)
    {
        result = fvm_agal_decode(fragment, fragment_bytes, FVM_GRAPHICS_SHADER_FRAGMENT,
            &scratch->fragment);
    }
    if (result == FVM_OK)
    {
        for (i = 0; i < FVM_GRAPHICS_AGAL_VARYINGS; ++i)
        {
            if ((scratch->vertex.writes[i] & scratch->fragment.reads[i]) != scratch->fragment.reads[i])
            {
                result = FVM_INVALID_ARGUMENT;
                break;
            }
        }
    }
    if (result == FVM_OK)
    {
        scratch->ready = 1;
        release_program(entry->local);
        entry->local = scratch;
    }
    else
    {
        free(scratch);
    }
    return result;
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_run(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsShaderStage stage,
    const FVM_GraphicsShaderInputs *inputs, FVM_GraphicsShaderOutputs *out)
{
    DeviceBuffer *entry = program_entry(device, handle);
    const GraphicsProgram *program;
    if (!entry || !inputs || !out || inputs->struct_size != sizeof(*inputs) ||
        out->struct_size != sizeof(*out) ||
        (stage != FVM_GRAPHICS_SHADER_VERTEX && stage != FVM_GRAPHICS_SHADER_FRAGMENT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    program = (const GraphicsProgram *)entry->local;
    if (!program->ready)
    {
        return FVM_ERROR;
    }
    return fvm_agal_evaluate(stage == FVM_GRAPHICS_SHADER_VERTEX ?
        &program->vertex : &program->fragment, inputs, out);
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_dispose(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle)
{
    DeviceBuffer *entry = program_entry(device, handle);
    if (!entry)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_graphics_device_release_storage(device, entry);
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_glsl(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsShaderStage stage, FVM_GraphicsShaderDialect dialect,
    char *text, size_t capacity, size_t *required)
{
    DeviceBuffer *entry = program_entry(device, handle);
    const GraphicsProgram *program;
    const AgalPlan *plan;
    size_t bytes;
    if (!entry || !required || (!text && capacity) ||
        (stage != FVM_GRAPHICS_SHADER_VERTEX && stage != FVM_GRAPHICS_SHADER_FRAGMENT) ||
        (dialect != FVM_GRAPHICS_GLSL_120 && dialect != FVM_GRAPHICS_ESSL_100))
    {
        return FVM_INVALID_ARGUMENT;
    }
    program = (const GraphicsProgram *)entry->local;
    if (!program->ready)
    {
        return FVM_ERROR;
    }
    plan = stage == FVM_GRAPHICS_SHADER_VERTEX ? &program->vertex : &program->fragment;
    bytes = fvm_agal_glsl(plan, dialect, NULL);
    if (text && capacity < bytes)
    {
        *required = bytes;
        return FVM_OUT_OF_MEMORY;
    }
    if (text)
    {
        fvm_agal_glsl(plan, dialect, text);
    }
    *required = bytes;
    return FVM_OK;
}
