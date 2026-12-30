/* Copyright (c) 2026 bhgv
 * EN: Private device and token table shared by common native command handlers.
 * RU: Закрытое устройство и таблица токенов для общих обработчиков.
 */
#ifndef FLASHVM_GRAPHICS_DEVICE_INTERNAL_H
#define FLASHVM_GRAPHICS_DEVICE_INTERNAL_H
#include "flashvm/graphics_device.h"
#include "flashvm/stage3d_renderer.h"
#include "flashvm/graphics_buffer.h"
#include "flashvm/graphics_sampler.h"
#include "flashvm/graphics_program2.h"
#include "flashvm/graphics_vertex.h"
#include "flashvm/graphics_stencil.h" /* Includes reference draw / Содержит draw. */

#define TOKEN_MAX 4294967295UL /* Same nonzero token space on ILP32/LP64 / Единый диапазон. */


/* EN: One active entry owns either a provider buffer or a common resource.
 * A nonzero token denotes a live entry, regardless of provider storage.
 * RU: Одна активная запись владеет буфером провайдера или общим ресурсом.
 * Ненулевой токен означает живую запись независимо от хранилища. */
typedef struct DeviceBuffer
{
    void *native;                 /* Provider buffer or null / Буфер провайдера или null. */
    void *local;                  /* Common payload or null / Общие данные или null. */
    void (*local_dispose)(void *); /* Releases common payload / Удаляет общие данные. */
    unsigned long token;          /* Nonzero for live entry / Ненулевой для живой записи. */
    size_t bytes;         /* Retained logical bytes / Удерживаемые байты. */
    FVM_GraphicsBufferKind kind; /* Immutable layout; zero RAW / Разметка. */
    size_t elements;      /* Typed element count / Число элементов. */
    unsigned int components; /* Per element / На элемент. */
    size_t stride;        /* Typed element size in bytes / Размер элемента. */
    FVM_GraphicsBufferUsage usage; /* Immutable typed hint / Неизменяемая подсказка. */
    FVM_GraphicsTextureEncoding encoding; /* Immutable texture encoding / Кодировка текстуры. */
    FVM_GraphicsTextureInfo texture; /* Nonzero faces for texture staging / Разметка текстуры. */
    unsigned int streaming_level; /* Positive threshold, zero legacy / Порог или обычная текстура. */
    unsigned int resident_levels[FVM_GRAPHICS_TEXTURE_CUBE]; /* Per-face uploaded mask / Маска mip грани. */
    int rectangle; /* Single-level NPOT restriction / Одноуровневое ограничение NPOT. */
} DeviceBuffer;


/* EN: Auxiliary color slot in the active CPU scope. No managed pointers.
 * RU: Дополнительный цветовой слот активной области CPU без ссылок VM. */
typedef struct FvmAuxColor
{
    FVM_GraphicsHandle texture; /* Weak token / Слабый токен. */
    unsigned int face;          /* Base face / Грань. */
    FVM_GraphicsTextureLevel span; /* Mip zero / Уровень ноль. */
    unsigned char *colors;      /* Owned samples / Собственные пробы. */
    size_t bytes;               /* Sample bytes / Байт в пробах. */
    int dirty;                  /* Reload resolved level / Перечитать уровень. */
} FvmAuxColor;


/* EN: Scoped texture framebuffer. RU: Временная поверхность одной грани текстуры. */
typedef struct FvmTextureTarget
{
    FVM_GraphicsHandle texture; /* Weak token, zero when inactive / Слабый токен. */
    unsigned int face; /* Base face / Базовая грань. */
    FVM_GraphicsTextureLevel span; /* Immutable face layout / Разметка грани. */
    unsigned char *depth; /* Owned temporary D24S8 / Собственная временная D24S8. */
    size_t depth_bytes; /* Included in used_bytes / Входит в used_bytes. */
    unsigned char *colors; /* Owned temporary RGBA samples / Временные пробы RGBA. */
    size_t color_bytes; /* Additional retained bytes / Дополнительные байты. */
    unsigned int sample_count; /* Active sample count / Число проб цели. */
    int half_color; /* Native RGBA16F face / Нативная грань RGBA16F. */
    FvmAuxColor aux[FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS - 1U]; /* oc1..3 / Выходы. */
    size_t aux_bytes; /* Total extra sample storage / Объём дополнительных проб. */
    unsigned int aux_mask; /* Active output bits except oc0 / Маска без oc0. */
    int colors_dirty; /* Resolved upload not yet expanded / Upload ещё не развёрнут. */
    FVM_GraphicsPipelineState pipeline; /* Isolated scope / Отдельная область. */
    FVM_GraphicsStencilState stencil; /* Isolated scope / Отдельная область. */
} FvmTextureTarget;


/* EN: Owner-thread device; callback state and table survive until destruction.
 * RU: Устройство потока владельца; state и таблица живут до удаления. */
struct FVM_GraphicsDevice
{
    struct FvmAccelerator *accelerator; /* Optional owned GLES state / Собственный GLES. */
    FVM_Stage3DRendererInfo renderer;   /* Scalar diagnostics / Диагностика устройства. */
    FVM_GraphicsDeviceConfig config; /* Copied bounds / Скопированные пределы. */
    FVM_GraphicsBackend backend;     /* Copied callbacks / Скопированные callback. */
    void *state;                     /* Transferred provider state / Переданный state. */
    DeviceBuffer *buffers;           /* Fixed table, owned / Собственная таблица. */
    FVM_GraphicsDeviceInfo info;     /* Published scalar snapshot / Снимок. */
    unsigned long next_token;        /* Zero until first creation / Последний токен. */
    unsigned char *reference_depth; /* Common back D24S8 / Общая D24S8 back. */
    unsigned long depth_bytes; /* Included in used_bytes / Входит в used_bytes. */
    unsigned long surface_bytes;     /* Two surfaces included in used_bytes / Две поверхности. */
    unsigned char *reference_colors; /* Persistent RGBA8 samples, or NULL / Постоянные пробы. */
    unsigned long sample_color_bytes; /* Retained additional color bytes / Дополнительные байты. */
    unsigned int reference_sample_count; /* Configured count, 0 without surface / Число проб. */
    int standard_constrained; /* FP16 AGAL2 subset / Подмножество AGAL2 FP16. */
    int constrained_profile; /* AGAL1 constrained admission / Ограниченный допуск AGAL1. */
    int reference_multisample_cpu; /* Built-in CPU provider admission / Допуск CPU-провайдера. */
    FVM_GraphicsPipelineBackend pipeline; /* Optional copied extension / Доп. таблица. */
    FVM_GraphicsStencilState stencil_state; /* Reference S8 / Эталон S8. */
    FVM_GraphicsPipelineState pipeline_state; /* Last accepted state / Последнее состояние. */
    unsigned long texture_bindings[FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS]; /* Weak fs tokens / Слабые fs. */
    FVM_GraphicsSamplerState sampler_states[FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS]; /* Effective fs bank; zero size is initial / Банк fs, нулевой размер — начальный. */
    unsigned long bound_program; /* Live token or zero / Токен или ноль. */
    float vertex_constants[FVM_GRAPHICS_AGAL2_VERTEX_CONSTANTS][4]; /* vc bank / Банк vc. */
    float fragment_constants[FVM_GRAPHICS_AGAL2_FRAGMENT_CONSTANTS][4]; /* fc bank / Банк fc. */
    FVM_GraphicsReferenceDrawBackend draw; /* Optional surface copy / Копия поверхности. */
    FVM_GraphicsGeometryBackend geometry; /* Optional read extension / Расширение чтения. */
    FVM_GraphicsVertexBinding vertex_bindings[FVM_GRAPHICS_AGAL_ATTRIBUTES]; /* Weak slots / Слабые слоты. */
    FvmTextureTarget target; /* Optional reference texture scope / Область текстуры. */
    int pipeline_valid;          /* Accepted after current configuration / Принято. */
};


/* EN: Validate a complete copy-only sampler record.
 * RU: Проверить полную копируемую запись семплера. */
int fvm_graphics_sampler_valid(const FVM_GraphicsSamplerState *sampler);


/* EN: Resolve live same-device handle or null, without provider callbacks.
 * RU: Разрешить живой свой токен или null без callback провайдера. */
DeviceBuffer *fvm_graphics_device_lookup(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle);


/* EN: Preflight bytes and a vacant entry in an active owner-thread device.
 * Return borrowed entry in out only on success. No allocation, reservation or
 * provider callback; caller must not re-enter or mutate device before publish.
 * RU: Проверить байты и свободную запись активного устройства потока владельца.
 * Передать заимствованную запись в out только при успехе. Без выделения,
 * резервирования или callback; до публикации нельзя менять устройство. */
FVM_Result fvm_graphics_device_prepare_storage(FVM_GraphicsDevice *device,
    size_t bytes, DeviceBuffer **out);


/* EN: Publish a previously checked entry after successful resource creation.
 * Caller sets exactly one owned native buffer or local payload with destructor.
 * bytes is the preflighted retained size; out receives a new monotonic handle.
 * No callback, allocation or failure. Only the device owner may call.
 * RU: Опубликовать проверенную запись после успешного создания ресурса.
 * Вызывающий задаёт ровно один нативный буфер или общие данные с деструктором.
 * bytes — проверенный размер; out получает новый монотонный токен.
 * Без callback, выделения и ошибок. Только поток владельца устройства. */
void fvm_graphics_device_publish_storage(FVM_GraphicsDevice *device,
    DeviceBuffer *entry, size_t bytes, FVM_GraphicsHandle *out);


/* EN: Release one known live storage entry and update common counters.
 * RU: Освободить известную живую запись и обновить общие счётчики. */
void fvm_graphics_device_release_storage(FVM_GraphicsDevice *device, DeviceBuffer *entry);


/* EN: Validate bindings and effective state; estimate total texel reads and
 * helper record visits. Optional quad receives aligned-quad admission flag.
 * All outputs unchanged on failure; no provider data access.
 * RU: Проверить привязки и эффективное состояние; оценить чтения текселей
 * и команды соседей. Необязательный quad — флаг выровненного квадрата.
 * При ошибке выходы неизменны; без чтения данных провайдера. */
FVM_Result fvm_graphics_program_preflight_textures(FVM_GraphicsDevice *device, FVM_GraphicsHandle program,
    const unsigned long *forbidden_textures, unsigned int forbidden_count,
    unsigned int *reads_per_fragment, unsigned int *helper_steps, unsigned int *quad);


/* EN: Report static stage counts for a ready pair containing AGAL2,
 * or zero/zero for AGAL1-only, plus depth-writing flag; outputs unchanged on error.
 * RU: Выдать числа команд готовой пары с AGAL2 или нули для чистой AGAL1;
 * также флаг записи глубины; при ошибке выходы неизменны. */
FVM_Result fvm_graphics_program_draw_steps(FVM_GraphicsDevice *device, FVM_GraphicsHandle program,
    unsigned int *vertex_steps, unsigned int *fragment_steps, unsigned int *depth,
    unsigned int color_mask);


/* EN: Validate a pipeline snapshot against explicit target dimensions.
 * RU: Проверить снимок pipeline для явных размеров цели. */
int fvm_graphics_pipeline_valid(unsigned int width, unsigned int height,
    const FVM_GraphicsPipelineState *state);


/* EN: Check whether device has an active surface.
 * RU: Проверить наличие активной поверхности устройства. */
FVM_Result fvm_graphics_device_ready_surface(const FVM_GraphicsDevice *device);

#define FVM_FRAGMENT_SAMPLES 3U /* Center, x+1, y+1 / Центр и два соседа. */
#define FVM_DERIVATIVE_SAMPLES 4U /* Aligned 2x2 quad / Квадрат 2x2. */
#define FVM_FRAGMENT_CENTER 1U /* Valid center bit / Бит действительного центра. */


/* EN: Compact per-sample fragment input; constants are device-owned.
 * RU: Компактный вход фрагмента на пробу; константы устройства. */
typedef struct FvmRasterInput
{
    float varyings[FVM_GRAPHICS_AGAL2_VARYINGS][4]; /* Perspective values / Перспективные значения. */
} FvmRasterInput;


/* EN: Run the bound fragment plan over center and optional helper inputs with
 * shared device constants. Only the center result is published; valid is a
 * bit mask for the initialized input records, including center bit zero.
 * Optional depth_out receives raw od or zero; required for a depth plan.
 * RU: Выполнить fragment-план центра и соседей с константами устройства.
 * Публикуется только центр; valid — маска заполненных входов, включая бит 0.
 * depth_out получает od или ноль; для плана с od обязателен. */
FVM_Result fvm_graphics_program_run_raster(FVM_GraphicsDevice *device,
    const FvmRasterInput *inputs, unsigned int valid, FVM_GraphicsShaderOutputs2 *out, float *depth_out, float (*extra_out)[4]);

/* EN: Evaluate an aligned 2x2 raster quad with shared fragment constants;
 * depth_out follows run_raster.
 * RU: Вычислить выровненный квадрат 2x2 с общими константами фрагментов;
 * depth_out — как в run_raster. */
FVM_Result fvm_graphics_program_run_quad(FVM_GraphicsDevice *device,
    const FvmRasterInput *inputs, unsigned int center, FVM_GraphicsShaderOutputs2 *out, float *depth_out, float (*extra_out)[4]);

#endif
