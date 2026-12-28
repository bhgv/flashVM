/* Copyright (c) 2026 bhgv
 * EN: Typed geometry-buffer layout over the provider-independent graphics ABI.
 * RU: Типизированная разметка буферов геометрии поверх независимого ABI.
 */
#ifndef FLASHVM_GRAPHICS_BUFFER_H
#define FLASHVM_GRAPHICS_BUFFER_H
#include "graphics_device.h"
#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_GRAPHICS_VERTEX_MAX_COMPONENTS 64U /* 32-bit components per vertex / Компоненты вершины. */


/* EN: Native byte storage types; rows are always packed, little endian.
 * RU: Типы нативного хранилища; строки всегда плотные, little endian. */
typedef enum FVM_GraphicsBufferKind
{
    FVM_GRAPHICS_BUFFER_RAW = 0,          /* Legacy untyped bytes / Прежние байты. */
    FVM_GRAPHICS_BUFFER_VERTEX_F32 = 1,   /* IEEE binary32 components / Компоненты. */
    FVM_GRAPHICS_BUFFER_INDEX_U16 = 2     /* Unsigned 16-bit index / Индекс. */
} FVM_GraphicsBufferKind;


/* EN: Geometry usage hint, independent of mutability and byte layout.
 * RU: Подсказка использования геометрии, независимо от изменяемости и разметки. */
typedef enum FVM_GraphicsBufferUsage
{
    FVM_GRAPHICS_BUFFER_STATIC_DRAW = 0,  /* Infrequent updates / Редкие обновления. */
    FVM_GRAPHICS_BUFFER_DYNAMIC_DRAW = 1  /* Frequent updates / Частые обновления. */
} FVM_GraphicsBufferUsage;


/* EN: Copy-only, immutable layout of a live buffer. RAW has zero element fields.
 * RU: Копируемая неизменяемая разметка живого буфера. У RAW поля элементов нулевые. */
typedef struct FVM_GraphicsBufferInfo
{
    size_t struct_size;             /* Exact sizeof / Точный размер. */
    FVM_GraphicsBufferKind kind;    /* Closed enum / Закрытое перечисление. */
    size_t elements;                /* Vertex or index count / Число вершин/индексов. */
    unsigned int components;        /* F32 per vertex, 1 for U16 / Компоненты. */
    size_t stride;                  /* Bytes per element / Байт на элемент. */
    size_t bytes;                   /* Total logical bytes / Полный объём. */
} FVM_GraphicsBufferInfo;


/* EN: Allocate a zero-filled typed buffer. VERTEX_F32 components 1..64;
 * INDEX_U16 requires exactly one. Positive count, bounded byte product.
 * No provider ABI changes. out and existing buffers remain unchanged on failure.
 * Only the owner thread may use the live device.
 * RU: Выделить нулевой типизированный буфер. VERTEX_F32: components 1..64;
 * INDEX_U16 требует ровно 1. Положительное count, ограниченный объём.
 * ABI провайдера не изменён. При отказе out и старые буферы неизменны.
 * Живое устройство использует только владелец. */
FVM_API FVM_Result fvm_graphics_buffer_create_typed(FVM_GraphicsDevice *device,
    FVM_GraphicsBufferKind kind, size_t count, unsigned int components, FVM_GraphicsHandle *out);


/* EN: Same typed creation, with an explicit immutable use hint. Both usages
 * permit writes; CPU and legacy providers have identical storage semantics.
 * Reject any other enum before allocation. Owner thread; out unchanged on error.
 * RU: То же типизированное создание с неизменяемой подсказкой использования.
 * Обе допускают запись; CPU и прежние провайдеры имеют одинаковую семантику.
 * Другие значения отвергаются до выделения. Владелец; out неизменен при ошибке. */
FVM_API FVM_Result fvm_graphics_buffer_create_typed_usage(FVM_GraphicsDevice *device,
    FVM_GraphicsBufferKind kind, size_t count, unsigned int components,
    FVM_GraphicsBufferUsage usage, FVM_GraphicsHandle *out);


/* EN: Copy the hint of a live typed geometry buffer. No callbacks; raw,
 * foreign, lost or non-buffer handles fail; out unchanged on error.
 * RU: Скопировать подсказку живого типизированного буфера. Без callback;
 * RAW, чужой, потерянный или небуферный токен отклоняется; out неизменен. */
FVM_API FVM_Result fvm_graphics_buffer_usage(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsBufferUsage *out);


/* EN: Copy the immutable layout for a live same-device handle, including RAW, excluding textures and programs.
 * out has exact struct_size and is unchanged on any error. No provider callbacks.
 * RU: Скопировать неизменяемую разметку живого своего токена, включая RAW, кроме текстур и программ.
 * Точный struct_size, out неизменен при ошибке. Без callback провайдера. */
FVM_API FVM_Result fvm_graphics_buffer_info(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsBufferInfo *out);


/* EN: Upload a whole-element range. data holds exactly count*stride packed bytes
 * in little-endian wire order: binary32 or uint16. A zero count permits null.
 * start is destination element index; data begins at source element zero.
 * Validate size and bounds before provider call; copy synchronously. RAW rejects
 * this operation; trusted native callers can still use the legacy byte API.
 * RU: Загрузить диапазон целых элементов. data содержит точно count*stride
 * плотных байтов little endian: binary32 или uint16. Ноль допускает null.
 * start — индекс назначения, data начинается с исходного элемента 0.
 * Проверка размеров и границ до callback; копирование синхронное. RAW
 * отклоняется; доверенный нативный код может применять старый байтовый API. */
FVM_API FVM_Result fvm_graphics_buffer_upload_elements(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, size_t start, size_t count, const void *data, size_t bytes);

#ifdef __cplusplus
}
#endif
#endif
