/* Copyright (c) 2026 bhgv
 * EN: Native, provider-independent AGAL program storage and CPU invocation.
 * RU: Независимое нативное хранение программ AGAL и выполнение на CPU.
 */
#ifndef FLASHVM_GRAPHICS_PROGRAM_H
#define FLASHVM_GRAPHICS_PROGRAM_H
#include "graphics_sampler.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_GRAPHICS_AGAL_MAX_SHADER_BYTES 4807U /* 7 + 200*24 / Макс. размер AGAL1. */
#define FVM_GRAPHICS_AGAL_ATTRIBUTES 8U  /* Vertex input registers / Атрибуты. */
#define FVM_GRAPHICS_AGAL_CONSTANTS 128U /* Legacy vertex bank / Банк вершин AGAL1. */
#define FVM_GRAPHICS_AGAL2_VERTEX_CONSTANTS 250U /* AGAL2 vertex bank / Банк вершин AGAL2. */
#define FVM_GRAPHICS_AGAL_FRAGMENT_CONSTANTS 28U /* Baseline fragment bank / Константы фрагмента. */
#define FVM_GRAPHICS_AGAL2_FRAGMENT_CONSTANTS 64U /* AGAL2 fragment bank / Константы AGAL2. */
#define FVM_GRAPHICS_AGAL_VARYINGS 8U     /* Inter-stage registers / Между стадиями. */
#define FVM_GRAPHICS_AGAL2_MAX_SHADER_BYTES 24583U /* 7 + 1024*24 / Макс. размер AGAL2. */

/* EN: One invocation selects the vertex or fragment program.
 * RU: Один вызов выбирает вершинную или фрагментную программу. */
typedef enum FVM_GraphicsShaderStage
{
    FVM_GRAPHICS_SHADER_VERTEX = 0,   /* AGAL stage byte zero / Байт стадии 0. */
    FVM_GRAPHICS_SHADER_FRAGMENT = 1  /* AGAL stage byte one / Байт стадии 1. */
} FVM_GraphicsShaderStage;


/* EN: Borrowed finite binary32 register values; only read lanes matter.
 * RU: Заимствованные конечные binary32 регистры; важны только читаемые компоненты. */
typedef struct FVM_GraphicsShaderInputs
{
    size_t struct_size;                                   /* Exact sizeof / Точный размер. */
    float attributes[FVM_GRAPHICS_AGAL_ATTRIBUTES][4];    /* va in vertex / va в вершине. */
    float constants[FVM_GRAPHICS_AGAL_CONSTANTS][4];      /* vc or fc (28/64 by stage version) / vc или fc. */
    float varyings[FVM_GRAPHICS_AGAL_VARYINGS][4];         /* v in fragment / v во фрагменте. */
} FVM_GraphicsShaderInputs;


/* EN: Complete copy-only invocation result. Discard zeros the other fields.
 * RU: Полный копируемый результат. При discard остальные поля нулевые. */
typedef struct FVM_GraphicsShaderOutputs
{
    size_t struct_size;                           /* Exact sizeof / Точный размер. */
    int discarded;                                /* Fragment killed / Фрагмент отброшен. */
    float output[4];                              /* op or oc / Позиция или цвет. */
    float varyings[FVM_GRAPHICS_AGAL_VARYINGS][4]; /* Vertex outputs / Выходы вершины. */
} FVM_GraphicsShaderOutputs;


/* EN: Allocate an empty, device-owned program with a retained header; upload charges decoded records.
 * The output handle is unchanged on failure. No provider callback.
 * RU: Выделить пустую программу устройства с заголовком; upload учитывает команды.
 * При ошибке токен неизменен. Без callback провайдера. */
FVM_API FVM_Result fvm_graphics_program_create(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle *out);


/* EN: Decode exact AGAL1 vertex/fragment byte spans and link varying lanes.
 * Replace the prior pair and retained byte count only on success; borrow sources until return.
 * Baseline RGBA/DXT1/DXT5 tex and relative vertex vc are supported; later AGAL is not.
 * Owner thread only; no provider callbacks or native shader compilation.
 * RU: Декодировать точные диапазоны байтов AGAL1 и связать компоненты varying.
 * Заменить пару и учёт байтов только при успехе; данные нужны до возврата.
 * Базовый RGBA/DXT1/DXT5 tex и косвенные vc вершины поддержаны; поздний AGAL нет.
 * Только поток владельца; без callback и компиляции шейдера провайдером. */
FVM_API FVM_Result fvm_graphics_program_upload(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, const void *vertex, size_t vertex_bytes,
    const void *fragment, size_t fragment_bytes);


/* EN: Explicit historical AGAL1 feature admission.
 * RU: Явный допуск исторического расширения AGAL1. */
#define FVM_GRAPHICS_PROGRAM_FP13_WRAP 1U /* Independent U/V wrapping / Независимый U/V. */


#define FVM_GRAPHICS_PROGRAM_FP11_6_IGNORE 2U /* AGAL ignoresampler / AGAL ignoresampler. */


/* EN: Explicit native AGAL2 subset: 26 temporaries, 250 vc, 64 fc, 1024 tokens.
 * Not a Standard profile capability. Refused on constrained devices.
 * RU: Явное нативное подмножество AGAL2: 26 временных, 250 vc, 64 fc, 1024 команды.
 * Не возможность профиля Standard. На constrained отклоняется. */
#define FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET 4U


/* EN: Same transactional upload, flags zero or the defined bits above.
 * With flag, 2D sampler wrap nibbles 2 and 3 select independent axes.
 * Other reserved bits and cube wrapping remain rejected.
 * RU: Та же транзакционная загрузка, flags ноль либо биты выше. С флагом
 * нибблы 2 и 3 2D-семплера выбирают независимые оси. Остальные резервные
 * биты и wrap cube по-прежнему отклоняются. */
FVM_API FVM_Result fvm_graphics_program_upload_options(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, const void *vertex, size_t vertex_bytes,
    const void *fragment, size_t fragment_bytes, unsigned int flags);


/* EN: Set or read the context's effective fs state. Valid state is copied;
 * slots 0..7, initial repeat/repeat, nearest, no mip. A program bind
 * replaces referenced states except ignoresampler. No provider callback.
 * RU: Установить или прочитать эффективное состояние fs контекста.
 * Копируются проверенные параметры; слоты 0..7, начальные repeat/repeat,
 * nearest, без mip. Привязка программы заменяет состояния кроме ignoresampler.
 * Без callback провайдера. */
FVM_API FVM_Result fvm_graphics_program_set_sampler_state(FVM_GraphicsDevice *device,
    unsigned int slot, const FVM_GraphicsSamplerState *state);
FVM_API FVM_Result fvm_graphics_program_get_sampler_state(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsSamplerState *out);


/* EN: Evaluate one invocation with exact-size input and output records.
 * Result unchanged on error; tex uses device slots and LOD zero plus bias.
 * No rasterization or GPU execution.
 * Reject nonfinite read values and undefined arithmetic. Owner thread only.
 * RU: Вычислить один вызов с точными размерами записей входа/выхода.
 * Результат неизменен при ошибке; tex использует слоты и LOD ноль плюс bias.
 * Без растеризации и GPU.
 * Неконечные входы и неопределённые операции отклоняются. Поток владельца. */
FVM_API FVM_Result fvm_graphics_program_run(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsShaderStage stage,
    const FVM_GraphicsShaderInputs *inputs, FVM_GraphicsShaderOutputs *out);


/* EN: Full explicit constant bank for an extended invocation.
 * RU: Полный явный банк констант расширенного вызова. */
typedef struct FVM_GraphicsShaderConstantBank
{
    size_t struct_size; /* Exact sizeof / Точный размер. */
    float rows[FVM_GRAPHICS_AGAL2_VERTEX_CONSTANTS][4]; /* vc or fc / vc или fc. */
} FVM_GraphicsShaderConstantBank;


/* EN: Same invocation, but use bank instead of inputs.constants. Borrow both
 * records until return; only admitted/read lanes matter. Old stage limits
 * remain enforced by the plan. Result unchanged on error; owner thread.
 * RU: Тот же вызов, но банк bank вместо inputs.constants. Обе записи
 * заимствуются до возврата; важны лишь допущенные читаемые компоненты.
 * Пределы старой стадии сохраняются. Результат неизменен при ошибке. */
FVM_API FVM_Result fvm_graphics_program_run_extended(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsShaderStage stage,
    const FVM_GraphicsShaderInputs *inputs, const FVM_GraphicsShaderConstantBank *bank,
    FVM_GraphicsShaderOutputs *out);


/* EN: Release a live same-device program, invalidating its token.
 * RU: Освободить живую программу своего устройства, аннулировать токен. */
FVM_API FVM_Result fvm_graphics_program_dispose(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle);


/* EN: Select an uploaded same-device program. An all-zero handle unbinds.
 * A rejected selection leaves the previous token unchanged. Disposal/loss
 * clears the binding without retaining or reviving the resource.
 * RU: Выбрать загруженную программу своего устройства. Нулевой токен снимает
 * привязку. При отказе прежний токен сохраняется. Удаление/потеря контекста
 * снимают привязку, не удерживая и не возрождая ресурс. */
FVM_API FVM_Result fvm_graphics_program_bind(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle);


/* EN: Return the live bound token, or NOT_FOUND without modifying out.
 * RU: Вернуть живой привязанный токен либо NOT_FOUND, не меняя out. */
FVM_API FVM_Result fvm_graphics_program_get_bound(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle *out);


/* EN: Copy complete consecutive float4 constants to a device/stage bank.
 * value_count must equal count*4, not bytes. All components must be finite.
 * count=0 permits null values. Rejected ranges/values change nothing.
 * Banks start at zero and persist across binding/reupload/configure; loss clears.
 * RU: Скопировать последовательные float4 в банк устройства/стадии.
 * value_count = count*4 (не байты). Все компоненты конечны.
 * count=0 допускает null. Ошибка диапазона/значений ничего не меняет.
 * Банки нулевые при создании; привязка/загрузка/configure их не сбрасывают,
 * потеря контекста очищает. */
FVM_API FVM_Result fvm_graphics_program_set_constants(FVM_GraphicsDevice *device,
    FVM_GraphicsShaderStage stage, unsigned int first, unsigned int count,
    const float *values, size_t value_count);


/* EN: Same transactional write; flags zero or AGAL2_SUBSET (fragment 0..63).
 * No current program is needed. AGAL2_SUBSET also permits vc0..249.
 * AGAL2_SUBSET on a constrained device is unsupported.
 * RU: Та же транзакционная запись; flags ноль либо AGAL2_SUBSET (fc0..63).
 * Текущая программа не нужна. AGAL2_SUBSET допускает vc0..249.
 * AGAL2_SUBSET на constrained не поддерживается. */
FVM_API FVM_Result fvm_graphics_program_set_constants_options(FVM_GraphicsDevice *device,
    FVM_GraphicsShaderStage stage, unsigned int first, unsigned int count,
    const float *values, size_t value_count, unsigned int flags);


/* EN: Run the bound pair with the selected device constant bank; inputs'
 * constants are ignored. Attributes/varyings and result follow program_run.
 * This is a reference invocation, not a draw or provider submission.
 * RU: Выполнить привязанную пару с выбранным банком устройства; constants
 * в inputs игнорируются. Атрибуты/varying и результат как в program_run.
 * Эталонный вызов, не рисование и не отправка провайдеру. */
FVM_API FVM_Result fvm_graphics_program_run_bound(FVM_GraphicsDevice *device,
    FVM_GraphicsShaderStage stage, const FVM_GraphicsShaderInputs *inputs,
    FVM_GraphicsShaderOutputs *out);


/* EN: Copy static fs state of an uploaded program; out_faces (1 or 6)
 * and exact initialized sampler output are unchanged on failure. NOT_FOUND
 * for unused slot. Bias is per-instruction and emitted in GLSL, not here.
 * RU: Копировать состояние fs загруженной программы; out_faces (1 или 6)
 * и выход с точным размером неизменны при отказе. NOT_FOUND для пустого слота.
 * Bias задаётся командой и выдаётся в GLSL, не здесь. */
FVM_API FVM_Result fvm_graphics_program_sampler(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int slot, unsigned int *out_faces,
    FVM_GraphicsSamplerState *out);


/* EN: Query a referenced fragment slot's logical RGBA/DXT encoding.
 * Invalid/unreferenced slots and unready programs leave out unchanged.
 * RU: Узнать кодировку RGBA/DXT используемого слота фрагмента.
 * Неверный/неиспользуемый слот и неготовая программа оставляют out. */
FVM_API FVM_Result fvm_graphics_program_sampler_encoding(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int slot, FVM_GraphicsTextureEncoding *out);


/* EN: Closed text profiles, independent of provider or device capabilities.
 * RU: Закрытые текстовые профили независимо от возможностей провайдера. */
typedef enum FVM_GraphicsShaderDialect
{
    FVM_GRAPHICS_GLSL_120 = 1, /* Desktop GLSL 1.20 / Настольный GLSL. */
    FVM_GRAPHICS_ESSL_100 = 2  /* GLSL ES 1.00 / Вариант GLES. */
} FVM_GraphicsShaderDialect;


/* EN: Emit GLSL from the retained validated plan, not from caller bytecode.
 * required receives the exact byte count including NUL. Null text with
 * capacity zero is a size query. Too small non-null text returns
 * FVM_OUT_OF_MEMORY and required, leaving text unchanged. All other errors
 * leave both outputs unchanged. Text and required must not overlap.
 * RU: Выдать GLSL из удерживаемого проверенного плана, не из байтов вызывающего.
 * required получает точный объём с NUL. text=null и capacity=0 — запрос.
 * Малый ненулевой буфер даёт FVM_OUT_OF_MEMORY и required, text неизменен.
 * При других ошибках оба выхода неизменны. text и required не пересекаются. */
FVM_API FVM_Result fvm_graphics_program_glsl(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsShaderStage stage, FVM_GraphicsShaderDialect dialect,
    char *text, size_t capacity, size_t *required);

#ifdef __cplusplus
}
#endif
#endif
