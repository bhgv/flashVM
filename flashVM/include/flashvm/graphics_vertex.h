/* Copyright (c) 2026 bhgv
 * EN: Provider read extension and common vertex attribute bindings.
 * RU: Расширение чтения провайдера и общие привязки атрибутов вершин.
 */
#ifndef FLASHVM_GRAPHICS_VERTEX_H
#define FLASHVM_GRAPHICS_VERTEX_H
#include "graphics_buffer.h"
#include "graphics_program.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_GRAPHICS_GEOMETRY_ABI 1UL  /* Geometry extension version / Версия расширения. */
#define FVM_GRAPHICS_VERTEX_MASK 0xFFU /* Eight AGAL va registers / Восемь регистров va. */


/* EN: Optional synchronous copy from an existing provider buffer. The common
 * device has checked offset and bytes; dst holds bytes writable bytes.
 * Non-OK leaves dst and provider state unchanged. No recursive VM/device calls.
 * RU: Необязательное синхронное копирование из существующего буфера.
 * Устройство проверило offset и bytes; dst вмещает bytes байтов.
 * Ошибка сохраняет dst и состояние. Без рекурсивных вызовов VM/устройства. */
typedef struct FVM_GraphicsGeometryBackend
{
    size_t struct_size;  /* Exact sizeof / Точный размер. */
    unsigned long abi;   /* FVM_GRAPHICS_GEOMETRY_ABI / Версия. */
    FVM_Result (*buffer_read)(void *state, const void *buffer, size_t offset,
        void *dst, size_t bytes); /* Copy from provider storage / Копия из буфера. */
} FVM_GraphicsGeometryBackend;


/* EN: Create with the required geometry table and optional pipeline table.
 * Same state transfer and failure contract as device_create; both extensions
 * are copied and validated before ownership transfers. Original ABI unchanged.
 * RU: Создать с обязательной таблицей геометрии и необязательной pipeline.
 * Передача state и ошибки как в device_create; обе таблицы копируются и
 * проверяются до передачи владения. Прежний ABI не меняется. */
FVM_API FVM_Result fvm_graphics_device_create_with_geometry(
    const FVM_GraphicsDeviceConfig *config, const FVM_GraphicsBackend *backend,
    const FVM_GraphicsPipelineBackend *pipeline, const FVM_GraphicsGeometryBackend *geometry,
    void *state, FVM_GraphicsDevice **out);


/* EN: Copy an exact typed element range in little-endian wire order to dst.
 * bytes must equal count*stride; zero count allows null and no callback.
 * Invalid handles/layout/ranges fail before callbacks. Unsupported provider
 * reads return UNSUPPORTED. Non-OK leaves dst unchanged; no storage escapes.
 * RU: Копировать точный диапазон элементов в dst в порядке little endian.
 * bytes = count*stride; ноль допускает null и не вызывает провайдер.
 * Неверные токены/разметка/диапазоны отклоняются до callback. При отсутствии
 * чтения — UNSUPPORTED. Ошибка сохраняет dst; хранилище не выдаётся. */
FVM_API FVM_Result fvm_graphics_buffer_read_elements(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, size_t start, size_t count, void *dst, size_t bytes);


/* EN: Attribute interpretation. Offsets and widths are in 32-bit words.
 * RU: Интерпретация атрибутов. Смещения и ширина — в 32-битных словах. */
typedef enum FVM_GraphicsVertexFormat
{
    FVM_GRAPHICS_VERTEX_NONE = 0,     /* Unbind only / Только отвязка. */
    FVM_GRAPHICS_VERTEX_FLOAT_1 = 1,  /* x / x. */
    FVM_GRAPHICS_VERTEX_FLOAT_2 = 2,  /* xy / xy. */
    FVM_GRAPHICS_VERTEX_FLOAT_3 = 3,  /* xyz / xyz. */
    FVM_GRAPHICS_VERTEX_FLOAT_4 = 4,  /* xyzw / xyzw. */
    FVM_GRAPHICS_VERTEX_BYTES_4 = 5   /* Four unsigned bytes, normalized / 4 нормированных байта. */
} FVM_GraphicsVertexFormat;


/* EN: Copy-only binding record; a weak token never extends buffer lifetime.
 * RU: Копируемая запись привязки; слабый токен не продлевает жизнь буфера. */
typedef struct FVM_GraphicsVertexBinding
{
    size_t struct_size;             /* Exact sizeof / Точный размер. */
    FVM_GraphicsHandle handle;      /* Live typed vertex buffer / Живой буфер вершин. */
    unsigned int offset;            /* 32-bit words from vertex start / Слова от начала вершины. */
    FVM_GraphicsVertexFormat format; /* Interpretation / Интерпретация. */
} FVM_GraphicsVertexBinding;


/* EN: Set va[slot] to a live same-device vertex buffer and valid word span.
 * All-zero handle, offset zero and NONE unbind. Failure preserves the slot.
 * Disposal/loss clears matching slots; no provider call or surface needed.
 * RU: Связать va[slot] с живым своим буфером и допустимым диапазоном слов.
 * Нулевой токен, offset=0 и NONE снимают привязку. Ошибка сохраняет слот.
 * Удаление/потеря очищают связанные слоты; без callback и поверхности. */
FVM_API FVM_Result fvm_graphics_vertex_bind(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle handle, unsigned int offset, FVM_GraphicsVertexFormat format);


/* EN: Copy a bound slot or return NOT_FOUND; out unchanged on error.
 * RU: Копировать связанный слот или вернуть NOT_FOUND; ошибка сохраняет out. */
FVM_API FVM_Result fvm_graphics_vertex_get_binding(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsVertexBinding *out);


/* EN: Fetch selected va slots for one zero-based vertex. Each selected slot
 * must be bound and in range. Absent lanes/unselected slots default to
 * (0,0,0,1); BYTES_4 maps increasing wire byte offsets to xyzw divided by 255.
 * Binary32 bits are preserved; the evaluator checks finite read lanes.
 * Replace only out->attributes on success, never constants or varyings.
 * Mask zero works without provider reads. Owner thread only for all calls.
 * RU: Читать выбранные va для вершины с индексом от нуля. Каждый выбранный
 * слот связан и содержит вершину. Недостающие компоненты и невыбранные слоты
 * по умолчанию (0,0,0,1); BYTES_4 — байты по возрастанию смещения в xyzw / 255.
 * Биты binary32 сохраняются; вычислитель проверяет конечность читаемых значений.
 * При успехе заменить только out->attributes, не constants/varyings.
 * Нулевая маска без чтения провайдера. Все вызовы только в потоке владельца. */
FVM_API FVM_Result fvm_graphics_vertex_read(FVM_GraphicsDevice *device,
    size_t vertex, unsigned int mask, FVM_GraphicsShaderInputs *out);


/* EN: Run one vertex of the selected uploaded AGAL1 program. Derive the
 * required slot mask from the admitted plan, fetch only those slots and use
 * the device vc bank. out unchanged on error. No rasterization/submission.
 * RU: Выполнить одну вершину выбранной загруженной программы AGAL1.
 * Маска слотов из принятого плана; читать только эти слоты и банк vc.
 * Ошибка сохраняет out. Без растеризации/отправки провайдеру. */
FVM_API FVM_Result fvm_graphics_program_run_bound_vertex(FVM_GraphicsDevice *device,
    size_t vertex, FVM_GraphicsShaderOutputs *out);

#ifdef __cplusplus
}
#endif
#endif
