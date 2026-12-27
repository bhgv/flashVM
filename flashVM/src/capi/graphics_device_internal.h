/* Copyright (c) 2026 bhgv
 * EN: Private device and token table shared by common native command handlers.
 * RU: Закрытое устройство и таблица токенов для общих обработчиков.
 */
#ifndef FLASHVM_GRAPHICS_DEVICE_INTERNAL_H
#define FLASHVM_GRAPHICS_DEVICE_INTERNAL_H
#include "flashvm/graphics_device.h"
#include "flashvm/graphics_buffer.h"
#include "flashvm/graphics_texture.h"


#define TOKEN_MAX 4294967295UL /* Same nonzero token space on ILP32/LP64 / Единый диапазон. */


/* EN: One active entry owns its opaque provider buffer.
 * RU: Одна активная запись владеет непрозрачным буфером провайдера. */
typedef struct DeviceBuffer
{
    void *native;         /* Provider resource, never returned / Ресурс провайдера. */
    unsigned long token;  /* Valid when native is non-null / Действующий токен. */
    size_t bytes;         /* Retained logical bytes / Удерживаемые байты. */
    FVM_GraphicsBufferKind kind; /* Immutable layout; zero RAW / Разметка. */
    size_t elements;      /* Typed element count / Число элементов. */
    unsigned int components; /* Per element / На элемент. */
    size_t stride;        /* Typed element size in bytes / Размер элемента. */
    FVM_GraphicsTextureInfo texture; /* Nonzero faces for texture staging / Разметка текстуры. */
} DeviceBuffer;


/* EN: Owner-thread device; callback state and table survive until destruction.
 * RU: Устройство потока владельца; state и таблица живут до удаления. */
struct FVM_GraphicsDevice
{
    FVM_GraphicsDeviceConfig config; /* Copied bounds / Скопированные пределы. */
    FVM_GraphicsBackend backend;     /* Copied callbacks / Скопированные callback. */
    void *state;                     /* Transferred provider state / Переданный state. */
    DeviceBuffer *buffers;           /* Fixed table, owned / Собственная таблица. */
    FVM_GraphicsDeviceInfo info;     /* Published scalar snapshot / Снимок. */
    unsigned long next_token;        /* Zero until first creation / Последний токен. */
    unsigned long surface_bytes;     /* Two surfaces included in used_bytes / Две поверхности. */
    FVM_GraphicsPipelineBackend pipeline; /* Optional copied extension / Доп. таблица. */
    FVM_GraphicsPipelineState pipeline_state; /* Last accepted state / Последнее состояние. */
    int pipeline_valid;          /* Accepted after current configuration / Принято. */
};


/* EN: Resolve live same-device handle or null, without provider callbacks.
 * RU: Разрешить живой свой токен или null без callback провайдера. */
DeviceBuffer *fvm_graphics_device_lookup(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle);


/* EN: Release one known live storage entry and update common counters.
 * RU: Освободить известную живую запись и обновить общие счётчики. */
void fvm_graphics_device_release_storage(FVM_GraphicsDevice *device, DeviceBuffer *entry);


/* EN: Check whether device has an active surface.
 * RU: Проверить наличие активной поверхности устройства. */
FVM_Result fvm_graphics_device_ready_surface(const FVM_GraphicsDevice *device);

#endif
