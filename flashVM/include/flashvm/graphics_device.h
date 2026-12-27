/* Copyright (c) 2026 bhgv
 * EN: Host-independent graphics device ABI; native providers never enter AVM2.
 * RU: ABI графического устройства без зависимости от хоста; провайдеры не входят в AVM2.
 */
#ifndef FLASHVM_GRAPHICS_DEVICE_H
#define FLASHVM_GRAPHICS_DEVICE_H
#include "raster.h"
#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_GRAPHICS_DEVICE_ABI 1UL          /* Provider contract / Договор провайдера. */
#define FVM_GRAPHICS_DEVICE_MAX_DIM 4096U   /* Maximum side in pixels / Макс. сторона. */
#define FVM_GRAPHICS_DEVICE_MAX_BYTES 268435456UL /* Retained payload cap / Предел данных. */
#define FVM_GRAPHICS_DEVICE_MAX_RESOURCES 4096U   /* Live buffer cap / Предел буферов. */

typedef struct FVM_GraphicsDevice FVM_GraphicsDevice; /* Opaque host-owned device / Устройство хоста. */


/* EN: Unique buffer token for the lifetime of a device; zero is invalid.
 * RU: Уникальный токен буфера на время жизни устройства; ноль недопустим. */
typedef struct FVM_GraphicsHandle
{
    const FVM_GraphicsDevice *owner; /* Device identity, not a GPU object / Владелец. */
    unsigned long token;            /* Never reused in this device / Не переиспользуется. */
} FVM_GraphicsHandle;


/* EN: Retained logical bytes (two RGBA8 surfaces plus buffers), not process RSS.
 * RU: Удерживаемые логические байты (две RGBA8 поверхности и буферы), не RSS. */
typedef struct FVM_GraphicsDeviceConfig
{
    size_t struct_size;         /* Exact sizeof / Точный размер. */
    unsigned long byte_limit;   /* Positive, bounded / Положительный предел. */
    unsigned int buffer_limit;  /* Positive, bounded / Предел числа буферов. */
} FVM_GraphicsDeviceConfig;


/* EN: Copy-only information; the provider's raw handles do not escape.
 * RU: Копируемая информация; внутренние дескрипторы не выдаются. */
typedef struct FVM_GraphicsDeviceInfo
{
    size_t struct_size;        /* Exact sizeof / Точный размер. */
    int lost;                  /* Explicit context loss / Явная потеря контекста. */
    unsigned int width;        /* Configured side or zero / Ширина или ноль. */
    unsigned int height;       /* Configured side or zero / Высота или ноль. */
    unsigned int buffers;      /* Active buffers / Активные буферы. */
    unsigned long used_bytes;  /* Logical payload / Логические данные. */
    unsigned long present_id;  /* Last present, wraps MAX to 1 / Последний показ. */
} FVM_GraphicsDeviceInfo;


/* EN: Synchronous, owner-thread-only callback table. The device copies this
 * table; state transfers only after successful creation and is disposed once.
 * Providers must not call device/VM APIs recursively. Non-OK configure,
 * buffer creation/upload, clear/present/readback must preserve prior state.
 * readback copies packed RGBA8 straight-alpha, top row first, from the last
 * presented image (initially transparent); bytes is exactly width*height*4.
 * A buffer_create success publishes a non-null owned resource, zero-filled.
 * buffer_upload copies all bytes before return. finish waits for submitted
 * work, if any. drop releases backbuffer; lose releases provider context after
 * all resources have been released; restore creates an empty new context.
 * RU: Синхронная таблица callback только для потока владельца. Устройство
 * копирует таблицу; state передаётся только при успехе создания и удаляется
 * ровно один раз. Провайдер не входит повторно в API устройства/VM.
 * Ошибки configure, buffer_create/upload, clear/present/readback сохраняют
 * прежнее состояние. readback копирует плотный RGBA8 с прямой альфой сверху
 * вниз из последней показанной поверхности (изначально прозрачной); bytes
 * точно width*height*4. Успешный buffer_create выдаёт ненулевой нулевой буфер.
 * buffer_upload копирует данные до возврата. finish ждёт отправленные работы.
 * drop удаляет поверхность; lose теряет контекст после удаления всех
 * ресурсов; restore создаёт новый пустой контекст. */
typedef struct FVM_GraphicsBackend
{
    size_t struct_size;       /* Exact sizeof / Точный размер. */
    unsigned long abi;        /* FVM_GRAPHICS_DEVICE_ABI / Версия ABI. */
    FVM_Result (*configure)(void *, unsigned int, unsigned int); /* Back/front pair / Пара. */
    FVM_Result (*clear)(void *, FVM_RasterColor);                  /* Back color / Очистка. */
    FVM_Result (*present)(void *);                                /* Back to front / Показ. */
    FVM_Result (*readback)(void *, void *, size_t);                /* Front RGBA8 / Снимок. */
    FVM_Result (*buffer_create)(void *, size_t, void **);           /* New resource / Буфер. */
    FVM_Result (*buffer_upload)(void *, void *, size_t, const void *, size_t); /* Copy / Копия. */
    void (*buffer_dispose)(void *, void *);                        /* Release / Освободить. */
    FVM_Result (*finish)(void *);                                  /* Synchronize / Синхронизация. */
    void (*drop)(void *);                                          /* Release surfaces / Поверхности. */
    void (*lose)(void *);                                          /* Release context / Контекст. */
    FVM_Result (*restore)(void *);                                 /* Empty context / Восстановление. */
    void (*dispose)(void *);                                      /* Release state / Удалить state. */
} FVM_GraphicsBackend;


/* EN: Initialize config with 32 MiB/256 buffers; null is invalid.
 * RU: Установить 32 МиБ/256 буферов; null недопустим. */
FVM_API FVM_Result fvm_graphics_device_config_init(FVM_GraphicsDeviceConfig *config);


/* EN: Create an empty device from an admitted callback table and state.
 * On failure *out and ownership are unchanged. Owner destroys before state
 * or callback code can disappear. No implicit OS window or VM context.
 * RU: Создать пустое устройство из таблицы и state. При ошибке *out и
 * владение не меняются. Владелец удаляет до исчезновения state/callback.
 * Нет неявного окна ОС или контекста VM. */
FVM_API FVM_Result fvm_graphics_device_create(const FVM_GraphicsDeviceConfig *config,
    const FVM_GraphicsBackend *backend, void *state, FVM_GraphicsDevice **out);


/* EN: Create the in-memory CPU reference provider with the same device ABI.
 * RU: Создать эталонный CPU-провайдер в памяти с тем же ABI. */
FVM_API FVM_Result fvm_graphics_device_create_cpu(const FVM_GraphicsDeviceConfig *config,
    FVM_GraphicsDevice **out);


/* EN: Destroy device and provider resources; null allowed. All handles expire.
 * RU: Удалить устройство и ресурсы провайдера; null разрешён. Токены истекают. */
FVM_API void fvm_graphics_device_destroy(FVM_GraphicsDevice *device);


/* EN: Copy current info into exact-size out without invoking provider callbacks.
 * RU: Скопировать info в out точного размера без вызовов провайдера. */
FVM_API FVM_Result fvm_graphics_device_info(const FVM_GraphicsDevice *device, FVM_GraphicsDeviceInfo *out);


/* EN: Atomically replace back/front with zero RGBA8 surfaces within budget.
 * width/height positive pixels; previous surfaces survive failure.
 * RU: Атомарно заменить back/front нулевыми RGBA8 в пределах бюджета.
 * width/height — положительные пиксели; при ошибке старые поверхности живы. */
FVM_API FVM_Result fvm_graphics_device_configure(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height);


/* EN: Clear only the back surface with straight RGBA8 color.
 * RU: Очистить только back-поверхность цветом RGBA8 с прямой альфой. */
FVM_API FVM_Result fvm_graphics_device_clear(FVM_GraphicsDevice *device, FVM_RasterColor color);


/* EN: Present back to front; advance present_id only on success.
 * RU: Показать back во front; увеличивать present_id только при успехе. */
FVM_API FVM_Result fvm_graphics_device_present(FVM_GraphicsDevice *device);


/* EN: Copy packed front image, capacity at least width*height*4 bytes.
 * RU: Скопировать плотное front-изображение, capacity не меньше width*height*4. */
FVM_API FVM_Result fvm_graphics_device_readback(FVM_GraphicsDevice *device, void *pixels, size_t capacity);


/* EN: Create zero-filled buffer, a positive byte length; publish token only on success.
 * RU: Создать нулевой буфер положительной длины; токен только при успехе. */
FVM_API FVM_Result fvm_graphics_buffer_create(FVM_GraphicsDevice *device, size_t bytes, FVM_GraphicsHandle *out);


/* EN: Upload a copied range into a live same-device buffer; zero bytes permits null data.
 * RU: Скопировать диапазон в живой свой буфер; ноль байт допускает null data. */
FVM_API FVM_Result fvm_graphics_buffer_upload(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle,
    size_t offset, const void *data, size_t bytes);


/* EN: Release buffer and invalidate handle; rejects foreign/expired handles.
 * RU: Освободить буфер и аннулировать токен; чужие/истёкшие отклоняются. */
FVM_API FVM_Result fvm_graphics_buffer_dispose(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle);


/* EN: Synchronize provider work; no guest callbacks are delivered.
 * RU: Синхронизировать провайдер; callback гостя не доставляются. */
FVM_API FVM_Result fvm_graphics_device_finish(FVM_GraphicsDevice *device);


/* EN: Explicit, idempotent loss: expire buffers, drop surfaces and native context.
 * RU: Явная идемпотентная потеря: аннулировать буферы, удалить поверхности и контекст. */
FVM_API FVM_Result fvm_graphics_device_lose(FVM_GraphicsDevice *device);


/* EN: Restore an empty device after loss; on failure remain lost.
 * RU: Восстановить пустое устройство после потери; при ошибке оставить lost. */
FVM_API FVM_Result fvm_graphics_device_restore(FVM_GraphicsDevice *device);

#ifdef __cplusplus
}
#endif
#endif
