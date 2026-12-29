/* Copyright (c) 2026 bhgv
 * EN: Deterministic memory-only graphics provider; no OS window or GL required.
 * RU: Детерминированный графический провайдер в памяти без окна ОС и GL.
 */
#include "graphics_device_internal.h"
#include "graphics_surface_pending.h"
#include <stdlib.h>
#include <string.h>


/* EN: CPU context holds a pair of straight RGBA8 surfaces.
 * RU: CPU-контекст хранит пару RGBA8-поверхностей с прямой альфой. */
typedef struct CpuDevice
{
    unsigned char *back;   /* Writable RGBA8 / Записываемая поверхность. */
    unsigned char *front;  /* Last present / Последний показ. */
    size_t bytes;          /* Exact bytes per surface / Точный размер. */
    FVM_GraphicsPipelineState pipeline; /* Accepted scalar state / Принятое состояние. */
    int pipeline_valid;    /* Set since configure / Задано после configure. */
} CpuDevice;


/* EN: Allocate both replacements before releasing prior surfaces.
 * RU: Выделить обе новые поверхности до удаления предыдущих. */
static FVM_Result cpu_configure(void *state, unsigned int width, unsigned int height)
{
    CpuDevice *cpu = (CpuDevice *)state;
    size_t bytes = (size_t)width * height * 4U;
    unsigned char *back = (unsigned char *)calloc(bytes, 1);
    unsigned char *front = (unsigned char *)calloc(bytes, 1);
    if (!back || !front)
    {
        free(back);
        free(front);
        return FVM_OUT_OF_MEMORY;
    }
    free(cpu->back);
    free(cpu->front);
    cpu->back = back;
    cpu->front = front;
    cpu->bytes = bytes;
    cpu->pipeline_valid = 0;
    return FVM_OK;
}


/* EN: Apply rgba to every back pixel. Width/height are validated by the device.
 * RU: Установить rgba у каждого back-пикселя. Размер проверен устройством. */
static FVM_Result cpu_clear(void *state, FVM_RasterColor color)
{
    CpuDevice *cpu = (CpuDevice *)state;
    size_t offset;
    for (offset = 0; offset < cpu->bytes; offset += 4U)
    {
        cpu->back[offset] = color.r;
        cpu->back[offset + 1U] = color.g;
        cpu->back[offset + 2U] = color.b;
        cpu->back[offset + 3U] = color.a;
    }
    return FVM_OK;
}


/* EN: Copy back to front; retain back contents.
 * RU: Копировать back во front, сохраняя содержимое back. */
static FVM_Result cpu_present(void *state)
{
    CpuDevice *cpu = (CpuDevice *)state;
    memcpy(cpu->front, cpu->back, cpu->bytes);
    return FVM_OK;
}


/* EN: Read exact packed front pixels; dst belongs to the caller.
 * RU: Читать точные плотные front-пиксели; dst принадлежит вызывающему. */
static FVM_Result cpu_readback(void *state, void *dst, size_t bytes)
{
    CpuDevice *cpu = (CpuDevice *)state;
    if (bytes != cpu->bytes)
    {
        return FVM_INVALID_ARGUMENT;
    }
    memcpy(dst, cpu->front, bytes);
    return FVM_OK;
}


/* EN: Copy the current writable surface, not the last present.
 * RU: Копировать текущую записываемую поверхность, не последний present. */
static FVM_Result cpu_read_back(void *state, void *dst, size_t bytes)
{
    CpuDevice *cpu = (CpuDevice *)state;
    if (bytes != cpu->bytes)
    {
        return FVM_INVALID_ARGUMENT;
    }
    memcpy(dst, cpu->back, bytes);
    return FVM_OK;
}


/* EN: Replace the complete back surface after a successful reference draw.
 * RU: Заменить полную back-поверхность после успешной эталонной отрисовки. */
static FVM_Result cpu_replace_back(void *state, const void *src, size_t bytes)
{
    CpuDevice *cpu = (CpuDevice *)state;
    if (bytes != cpu->bytes)
    {
        return FVM_INVALID_ARGUMENT;
    }
    memcpy(cpu->back, src, bytes);
    return FVM_OK;
}


/* EN: Allocate zero-filled buffer, publish ownership on success.
 * RU: Выделить нулевой буфер, передать владение при успехе. */
static FVM_Result cpu_buffer_create(void *state, size_t bytes, void **out)
{
    void *buffer = calloc(bytes, 1);
    (void)state;
    if (!buffer)
    {
        return FVM_OUT_OF_MEMORY;
    }
    *out = buffer;
    return FVM_OK;
}


/* EN: Copy a device-validated range into provider memory.
 * RU: Скопировать проверенный устройством диапазон в память провайдера. */
static FVM_Result cpu_buffer_upload(void *state, void *buffer, size_t offset,
    const void *data, size_t bytes)
{
    (void)state;
    memcpy((unsigned char *)buffer + offset, data, bytes);
    return FVM_OK;
}


/* EN: Copy a checked provider range into caller-owned memory.
 * RU: Копировать проверенный диапазон провайдера в память вызывающего. */
static FVM_Result cpu_buffer_read(void *state, const void *buffer, size_t offset,
    void *dst, size_t bytes)
{
    (void)state;
    memcpy(dst, (const unsigned char *)buffer + offset, bytes);
    return FVM_OK;
}


/* EN: Release one previously allocated buffer.
 * RU: Освободить один выделенный ранее буфер. */
static void cpu_buffer_dispose(void *state, void *buffer)
{
    (void)state;
    free(buffer);
}


/* EN: Memory operations are synchronous; nothing remains queued.
 * RU: Операции в памяти синхронны; очередь пуста. */
static FVM_Result cpu_finish(void *state)
{
    (void)state;
    return FVM_OK;
}


/* EN: Release both surfaces and clear the provider's extent.
 * RU: Удалить обе поверхности и сбросить их размер. */
static void cpu_drop(void *state)
{
    CpuDevice *cpu = (CpuDevice *)state;
    free(cpu->back);
    free(cpu->front);
    cpu->back = NULL;
    cpu->front = NULL;
    cpu->bytes = 0;
    cpu->pipeline_valid = 0;
}


/* EN: No additional native context remains after buffers/surfaces are released.
 * RU: После удаления буферов/поверхностей дополнительного контекста нет. */
static void cpu_lose(void *state)
{
    (void)state;
}


/* EN: The CPU provider can restore an empty context without allocating.
 * RU: CPU-провайдер восстанавливает пустой контекст без выделения памяти. */
static FVM_Result cpu_restore(void *state)
{
    (void)state;
    return FVM_OK;
}


/* EN: Device loss has already reclaimed all payload; free only the state.
 * RU: Потеря устройства уже освободила данные; удалить только state. */
static void cpu_dispose(void *state)
{
    free(state);
}


/* EN: Retain the accepted state; common device validates and owns D24S8.
 * Full-surface clear/present retain their prior contracts.
 * RU: Удержать принятое состояние; устройство проверяет и владеет D24S8.
 * Clear/present сохраняют прежний договор. */
static FVM_Result cpu_pipeline(void *state, const FVM_GraphicsPipelineState *pipeline)
{
    CpuDevice *cpu = (CpuDevice *)state;
    cpu->pipeline = *pipeline;
    cpu->pipeline_valid = 1;
    return FVM_OK;
}


static const FVM_GraphicsPipelineBackend CpuPipeline = {
    sizeof(FVM_GraphicsPipelineBackend), FVM_GRAPHICS_PIPELINE_ABI, cpu_pipeline
}; /* EN: CPU state extension. / RU: Расширение состояния CPU. */


static const FVM_GraphicsReferenceDrawBackend CpuDraw = {
    sizeof(FVM_GraphicsReferenceDrawBackend), FVM_GRAPHICS_REFERENCE_DRAW_ABI,
    cpu_read_back, cpu_replace_back
}; /* EN: CPU reference surface. / RU: Эталонная поверхность CPU. */


static const FVM_GraphicsGeometryBackend CpuGeometry = {
    sizeof(FVM_GraphicsGeometryBackend), FVM_GRAPHICS_GEOMETRY_ABI, cpu_buffer_read
}; /* EN: CPU geometry extension. / RU: Расширение геометрии CPU. */


static const FVM_GraphicsBackend CpuBackend = {
    sizeof(FVM_GraphicsBackend), FVM_GRAPHICS_DEVICE_ABI,
    cpu_configure, cpu_clear, cpu_present, cpu_readback,
    cpu_buffer_create, cpu_buffer_upload, cpu_buffer_dispose,
    cpu_finish, cpu_drop, cpu_lose, cpu_restore, cpu_dispose
}; /* EN: CPU provider v1. / RU: CPU-провайдер v1. */


/* EN: Create host-only CPU state and transfer it on successful device creation.
 * On failure, destroy local state; *out stays unchanged.
 * RU: Создать CPU-state хоста и передать его при успехе создания устройства.
 * При ошибке удалить локальный state; *out не изменяется. */
FVM_API FVM_Result fvm_graphics_device_create_cpu(const FVM_GraphicsDeviceConfig *config,
    FVM_GraphicsDevice **out)
{
    CpuDevice *cpu;
    FVM_Result result;
    if (!config || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    cpu = (CpuDevice *)calloc(1, sizeof(*cpu));
    if (!cpu)
    {
        return FVM_OUT_OF_MEMORY;
    }
    result = fvm_graphics_device_create_with_reference_draw(config, &CpuBackend, &CpuPipeline, &CpuGeometry, &CpuDraw, cpu, out);
    if (result != FVM_OK)
    {
        free(cpu);
    }
    else
    {
        (*out)->reference_multisample_cpu = 1;
    }
    return result;
}


/* EN/RU: Contract/Договор — graphics_surface_pending.h. */
FVM_Result fvm_graphics_cpu_replacement(FVM_PendingSurface *pending)
{
    CpuDevice *cpu;
    FVM_Result result;
    if (pending->device->backend.configure != cpu_configure)
    {
        return FVM_UNSUPPORTED;
    }
    cpu = (CpuDevice *)calloc(1, sizeof(*cpu));
    if (!cpu)
    {
        return FVM_OUT_OF_MEMORY;
    }
    result = cpu_configure(cpu, pending->width, pending->height);
    if (result != FVM_OK)
    {
        free(cpu);
        return result;
    }
    pending->state = cpu;
    return FVM_OK;
}
