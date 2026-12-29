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
#define FVM_GRAPHICS_DEVICE_MAX_RESOURCES 4096U   /* Live resource cap / Предел ресурсов. */

typedef struct FVM_GraphicsDevice FVM_GraphicsDevice; /* Opaque host-owned device / Устройство хоста. */


/* EN: Unique resource token for the lifetime of a device; zero is invalid.
 * RU: Уникальный токен ресурса на время жизни устройства; ноль недопустим. */
typedef struct FVM_GraphicsHandle
{
    const FVM_GraphicsDevice *owner; /* Device identity, not a GPU object / Владелец. */
    unsigned long token;            /* Never reused in this device / Не переиспользуется. */
} FVM_GraphicsHandle;


/* EN: Retained logical bytes (two RGBA8 surfaces plus storage entries), not process RSS.
 * RU: Удерживаемые логические байты (две RGBA8 поверхности и буферы), не RSS. */
typedef struct FVM_GraphicsDeviceConfig
{
    size_t struct_size;         /* Exact sizeof / Точный размер. */
    unsigned long byte_limit;   /* Positive, bounded / Положительный предел. */
    unsigned int buffer_limit;  /* Positive, bounded / Предел числа ресурсов. */
} FVM_GraphicsDeviceConfig;


/* EN: Copy-only information; the provider's raw handles do not escape.
 * RU: Копируемая информация; внутренние дескрипторы не выдаются. */
typedef struct FVM_GraphicsDeviceInfo
{
    size_t struct_size;        /* Exact sizeof / Точный размер. */
    int lost;                  /* Explicit context loss / Явная потеря контекста. */
    unsigned int width;        /* Configured side or zero / Ширина или ноль. */
    unsigned int height;       /* Configured side or zero / Высота или ноль. */
    unsigned int buffers;      /* Active storage entries / Записи хранилища. */
    unsigned long used_bytes;  /* Logical payload / Логические данные. */
    unsigned long present_id;  /* Last present, wraps MAX to 1 / Последний показ. */
} FVM_GraphicsDeviceInfo;


/* EN: Non-overlapping logical charges to the device budget, in bytes.
 * RU: Непересекающиеся статьи логического бюджета устройства в байтах. */
typedef struct FVM_GraphicsMemory
{
    size_t struct_size;           /* Exact sizeof / Точный размер. */
    unsigned long limit;          /* Device budget / Бюджет устройства. */
    unsigned long used;           /* Sum of the fields below / Сумма полей ниже. */
    unsigned long raw;            /* Untyped buffers / Буферы без типа. */
    unsigned long vertices;       /* Float vertex buffers / Вершинные буферы. */
    unsigned long indices;        /* Index buffers / Индексные буферы. */
    unsigned long textures;       /* Faces and mip chains / Грани и mip-уровни. */
    unsigned long programs;       /* Program objects and decoded AGAL / Программы и AGAL. */
    unsigned long surfaces;       /* Front and back RGBA8 / Обе поверхности. */
    unsigned long samples;        /* Backbuffer color samples / Цветовые пробы. */
    unsigned long depth;          /* Backbuffer D24S8 / Глубина и трафарет. */
    unsigned long target_colors;  /* Temporary MRT samples / Временные пробы MRT. */
    unsigned long target_depth;   /* Texture-scope D24S8 / D24S8 цели-текстуры. */
} FVM_GraphicsMemory;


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


/* EN: Copy logical resource charges of a borrowed device into exact-size out.
 * Owner thread, no callbacks or allocation. Output unchanged on failure.
 * RU: Записать расходы заимствованного устройства в out точного размера.
 * У владельца без вызовов провайдера и выделений. Ошибка сохраняет out. */
FVM_API FVM_Result fvm_graphics_device_memory(const FVM_GraphicsDevice *device, FVM_GraphicsMemory *out);


/* EN: Atomically replace back/front with zero RGBA8 surfaces within budget.
 * width/height positive pixels; previous surfaces survive failure.
 * RU: Атомарно заменить back/front нулевыми RGBA8 в пределах бюджета.
 * width/height — положительные пиксели; при ошибке старые поверхности живы. */
FVM_API FVM_Result fvm_graphics_device_configure(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height);


/* EN: Clear active target (back or selected texture) with straight RGBA8.
 * RU: Очистить активную цель (back или текстуру) цветом RGBA8. */
FVM_API FVM_Result fvm_graphics_device_clear(FVM_GraphicsDevice *device, FVM_RasterColor color);


/* EN: Present back to front; advance present_id and drop target only on success.
 * RU: Показать back во front; увеличить present_id и снять цель только при успехе. */
FVM_API FVM_Result fvm_graphics_device_present(FVM_GraphicsDevice *device);


/* EN: Copy packed front image, capacity at least width*height*4 bytes.
 * RU: Скопировать плотное front-изображение, capacity не меньше width*height*4. */
FVM_API FVM_Result fvm_graphics_device_readback(FVM_GraphicsDevice *device, void *pixels, size_t capacity);


/* EN: Create zero-filled buffer, a positive byte length; publish token only on success.
 * RU: Создать нулевой буфер положительной длины; токен только при успехе. */
FVM_API FVM_Result fvm_graphics_buffer_create(FVM_GraphicsDevice *device, size_t bytes, FVM_GraphicsHandle *out);


/* EN: Upload a copied range into a live same-device buffer (not textures or programs); zero bytes permits null data.
 * RU: Скопировать диапазон в живой свой буфер (не текстуру/программу); ноль байт допускает null data. */
FVM_API FVM_Result fvm_graphics_buffer_upload(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle,
    size_t offset, const void *data, size_t bytes);


/* EN: Release buffer and invalidate handle; rejects foreign/expired/texture/program handles.
 * RU: Освободить буфер и аннулировать токен; чужие/истёкшие/текстуры/программы отклоняются. */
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


#define FVM_GRAPHICS_MAX_COMMANDS 65535UL /* Counted submission cap / Предел пакета. */


/* EN: Native synchronous command kinds. No guest or provider pointer handles.
 * RU: Виды синхронных нативных команд. Нет указателей гостя или провайдера. */
typedef enum FVM_GraphicsCommandKind
{
    FVM_GRAPHICS_COMMAND_CLEAR = 1,   /* Back clear / Очистка back. */
    FVM_GRAPHICS_COMMAND_UPLOAD = 2,  /* Buffer copy / Копирование в буфер. */
    FVM_GRAPHICS_COMMAND_PRESENT = 3, /* Front publication / Показ. */
    FVM_GRAPHICS_COMMAND_FINISH = 4   /* Synchronize / Синхронизация. */
} FVM_GraphicsCommandKind;


/* EN: Borrowed upload data is valid until synchronous submit returns.
 * RU: Заимствованные данные upload живут до возврата синхронного submit. */
typedef struct FVM_GraphicsUpload
{
    FVM_GraphicsHandle handle; /* Same-device token / Свой токен. */
    size_t offset;             /* Byte offset / Смещение в байтах. */
    const void *data;          /* Borrowed readable bytes / Заимствованные байты. */
    size_t bytes;              /* Exact copy length / Точная длина копии. */
} FVM_GraphicsUpload;


/* EN: One exact-size command; only the union member selected by kind is read.
 * RU: Одна команда точного размера; читается только ветвь union по kind. */
typedef struct FVM_GraphicsCommand
{
    size_t struct_size;            /* Exact sizeof / Точный размер. */
    FVM_GraphicsCommandKind kind;  /* Closed enumeration / Закрытое перечисление. */
    union
    {
        FVM_RasterColor color;      /* CLEAR payload / Данные CLEAR. */
        FVM_GraphicsUpload upload; /* UPLOAD payload / Данные UPLOAD. */
    } args; /* EN: PRESENT and FINISH ignore args. / RU: PRESENT и FINISH игнорируют args. */
} FVM_GraphicsCommand;


/* EN: Submit a counted, immutable command array on the owner thread. Validate
 * every command and range BEFORE calling providers. Zero count permits null;
 * positive counts need commands and may not exceed FVM_GRAPHICS_MAX_COMMANDS.
 * No pointer is retained. On validation failure, do not modify completed or
 * device. Once execution begins, return exact successful prefix in optional
 * completed (including zero on failure), stop at first provider error, and
 * retain prefix effects. This is not an all-or-nothing GPU transaction.
 * RU: Подать неизменяемый массив команд потоку владельца. Проверить каждую
 * команду и диапазон ДО вызова провайдера. Ноль допускает null; положительный
 * count требует commands и не превышает FVM_GRAPHICS_MAX_COMMANDS.
 * Указатели не удерживаются. Ошибка проверки не меняет completed и устройство.
 * После начала исполнения записать точный успешный префикс в необязательный
 * completed (включая ноль при отказе), остановиться на первой ошибке провайдера
 * и сохранить эффекты префикса. Это не атомарная транзакция GPU. */
FVM_API FVM_Result fvm_graphics_device_submit(FVM_GraphicsDevice *device,
    const FVM_GraphicsCommand *commands, size_t count, size_t *completed);


#define FVM_GRAPHICS_PIPELINE_ABI 1UL /* Separate state provider contract / Отдельное ABI. */
#define FVM_GRAPHICS_WRITE_RED 1U     /* R channel / Канал R. */
#define FVM_GRAPHICS_WRITE_GREEN 2U   /* G channel / Канал G. */
#define FVM_GRAPHICS_WRITE_BLUE 4U    /* B channel / Канал B. */
#define FVM_GRAPHICS_WRITE_ALPHA 8U   /* A channel / Канал A. */
#define FVM_GRAPHICS_WRITE_ALL 15U    /* All channels / Все каналы. */


/* EN: Positive, top-left pixel rectangle, inside configured backbuffer.
 * RU: Положительный прямоугольник в пикселях от верхнего левого угла. */
typedef struct FVM_GraphicsRect
{
    unsigned int x;      /* Left / Слева. */
    unsigned int y;      /* Top / Сверху. */
    unsigned int width;  /* Positive width / Положительная ширина. */
    unsigned int height; /* Positive height / Положительная высота. */
} FVM_GraphicsRect;


typedef enum FVM_GraphicsCull
{
    FVM_GRAPHICS_CULL_NONE = 0,  /* No culling / Без отсечения. */
    FVM_GRAPHICS_CULL_FRONT = 1, /* Front-facing / Лицевые. */
    FVM_GRAPHICS_CULL_BACK = 2,  /* Back-facing / Обратные. */
    FVM_GRAPHICS_CULL_FRONT_AND_BACK = 3 /* All faces / Все грани. */
} FVM_GraphicsCull;


/* EN: Normalized source and destination multipliers, including alpha.
 * RU: Нормированные множители источника и назначения, включая alpha. */
typedef enum FVM_GraphicsBlendFactor
{
    FVM_GRAPHICS_FACTOR_ZERO = 0, /* Zero / Ноль. */
    FVM_GRAPHICS_FACTOR_ONE = 1, /* One / Единица. */
    FVM_GRAPHICS_FACTOR_SOURCE_COLOR = 2, /* Source RGBA / RGBA источника. */
    FVM_GRAPHICS_FACTOR_ONE_MINUS_SOURCE_COLOR = 3, /* Complement / Дополнение. */
    FVM_GRAPHICS_FACTOR_SOURCE_ALPHA = 4, /* Source A / A источника. */
    FVM_GRAPHICS_FACTOR_ONE_MINUS_SOURCE_ALPHA = 5, /* Complement / Дополнение. */
    FVM_GRAPHICS_FACTOR_DESTINATION_COLOR = 6, /* Destination RGBA / RGBA назначения. */
    FVM_GRAPHICS_FACTOR_ONE_MINUS_DESTINATION_COLOR = 7, /* Complement / Дополнение. */
    FVM_GRAPHICS_FACTOR_DESTINATION_ALPHA = 8, /* Destination A / A назначения. */
    FVM_GRAPHICS_FACTOR_ONE_MINUS_DESTINATION_ALPHA = 9 /* Complement / Дополнение. */
} FVM_GraphicsBlendFactor;

#define FVM_GRAPHICS_FACTOR_COUNT 10U /* Number of valid factors / Число множителей. */


typedef enum FVM_GraphicsBlend
{
    FVM_GRAPHICS_BLEND_REPLACE = 0, /* Replace / Замена. */
    FVM_GRAPHICS_BLEND_SOURCE_OVER = 1, /* Straight-alpha source over / Прямая альфа. */
    FVM_GRAPHICS_BLEND_FACTORS_BASE = 2, /* base + src * count + dst / Код пары. */
    FVM_GRAPHICS_BLEND_FACTORS_LAST = FVM_GRAPHICS_BLEND_FACTORS_BASE +
        FVM_GRAPHICS_FACTOR_COUNT * FVM_GRAPHICS_FACTOR_COUNT - 1U /* Last pair / Последняя пара. */
} FVM_GraphicsBlend;


typedef enum FVM_GraphicsCompare
{
    FVM_GRAPHICS_COMPARE_NEVER = 0,        /* Never / Никогда. */
    FVM_GRAPHICS_COMPARE_LESS = 1,         /* Less / Меньше. */
    FVM_GRAPHICS_COMPARE_EQUAL = 2,        /* Equal / Равно. */
    FVM_GRAPHICS_COMPARE_LESS_EQUAL = 3,   /* Less or equal / Меньше либо равно. */
    FVM_GRAPHICS_COMPARE_GREATER = 4,      /* Greater / Больше. */
    FVM_GRAPHICS_COMPARE_NOT_EQUAL = 5,    /* Not equal / Не равно. */
    FVM_GRAPHICS_COMPARE_GREATER_EQUAL = 6,/* Greater or equal / Больше либо равно. */
    FVM_GRAPHICS_COMPARE_ALWAYS = 7        /* Always / Всегда. */
} FVM_GraphicsCompare;


/* EN: Copy-only native state, not an Adobe profile or a GPU capability claim.
 * RU: Копируемое нативное состояние, не профиль Adobe и не заявление GPU. */
typedef struct FVM_GraphicsPipelineState
{
    size_t struct_size;           /* Exact sizeof / Точный размер. */
    FVM_GraphicsRect viewport;     /* Positive inside backbuffer / Внутри backbuffer. */
    int scissor_enabled;           /* Canonical 0/1 / Точно 0/1. */
    FVM_GraphicsRect scissor;      /* Enabled: positive or canonical zero / Положительный либо нулевой. */
    FVM_GraphicsCull cull;        /* Closed enum / Закрытый enum. */
    FVM_GraphicsBlend blend;      /* Closed enum / Закрытый enum. */
    int depth_test;               /* Canonical 0/1 / Точно 0/1. */
    int depth_write;              /* Canonical 0/1 / Точно 0/1. */
    FVM_GraphicsCompare compare;  /* Depth compare / Сравнение глубины. */
    unsigned int color_mask;      /* FVM_GRAPHICS_WRITE_* bits / Биты каналов. */
} FVM_GraphicsPipelineState;


/* EN: Optional extension to the existing device provider table. State is the
 * same transferred provider state, not another owner; configure_state copies
 * accepted scalars and preserves the previous state on any error. Reference
 * draw handles factor pairs itself; its provider receives REPLACE instead.
 * A successful
 * surface configure or context loss invalidates previous pipeline state.
 * RU: Необязательное расширение существующей таблицы провайдера. State —
 * то же переданное состояние, не второй владелец; configure_state копирует
 * принятые скаляры и сохраняет старое состояние при любой ошибке. Reference
 * draw сам применяет пары множителей; его провайдер получает REPLACE. Успешная
 * настройка поверхности или потеря контекста аннулирует прежний pipeline. */
typedef struct FVM_GraphicsPipelineBackend
{
    size_t struct_size;    /* Exact sizeof / Точный размер. */
    unsigned long abi;     /* FVM_GRAPHICS_PIPELINE_ABI / Версия расширения. */
    FVM_Result (*configure_state)(void *, const FVM_GraphicsPipelineState *); /* Copy / Копия. */
} FVM_GraphicsPipelineBackend;


/* EN: Initialize generic full-size viewport, scissor off, no cull, replace,
 * depth off, compare always, all color channels; dimensions positive pixels.
 * RU: Установить полный viewport, scissor выключен, без cull, replace,
 * depth выключен, compare always, все каналы; размеры положительные пиксели. */
FVM_API FVM_Result fvm_graphics_pipeline_init(FVM_GraphicsPipelineState *out,
    unsigned int width, unsigned int height);


/* EN: Same ownership/failure rules as device_create, but require a valid
 * separate pipeline table. Existing ABI v1 providers remain unchanged.
 * RU: Правила владения/ошибок как у create, но нужна отдельная таблица
 * pipeline. Существующие провайдеры ABI v1 остаются без изменений. */
FVM_API FVM_Result fvm_graphics_device_create_with_pipeline(const FVM_GraphicsDeviceConfig *config,
    const FVM_GraphicsBackend *backend, const FVM_GraphicsPipelineBackend *pipeline,
    void *state, FVM_GraphicsDevice **out);


/* EN: Validate and publish scalar pipeline state against the configured device.
 * The provider may reject unsupported state; keep previous copy on failure.
 * RU: Проверить и опубликовать скалярное состояние настроенного устройства.
 * Провайдер может отказать; при ошибке сохранять прежнюю копию. */
FVM_API FVM_Result fvm_graphics_device_set_pipeline(FVM_GraphicsDevice *device,
    const FVM_GraphicsPipelineState *state);


/* EN: Copy accepted state into exact-size out; NOT_FOUND until accepted
 * after configure/restore, UNSUPPORTED for a provider without the extension.
 * RU: Скопировать принятое состояние в out точного размера; NOT_FOUND до
 * принятия после configure/restore, UNSUPPORTED без расширения провайдера. */
FVM_API FVM_Result fvm_graphics_device_get_pipeline(const FVM_GraphicsDevice *device,
    FVM_GraphicsPipelineState *out);

/* EN: Change a single field of the current configured pipeline. If no
 * state was set, start with full-surface defaults. On failure retain old state.
 * RU: Изменить одно поле настроенного pipeline. Если состояния нет,
 * взять значения по умолчанию для всей поверхности. При отказе сохранить его. */
FVM_API FVM_Result fvm_graphics_device_set_culling(FVM_GraphicsDevice *device, FVM_GraphicsCull cull);
FVM_API FVM_Result fvm_graphics_device_set_color_mask(FVM_GraphicsDevice *device, unsigned int mask);

/* EN: Set additive component-wise blend factors on the shared reference draw
 * path. Preserve the pipeline ABI; get_pipeline returns the encoded pair.
 * Reject unsupported providers and invalid factors without changing state.
 * RU: Задать покомпонентное аддитивное смешивание эталонного draw.
 * ABI pipeline сохранён; get_pipeline возвращает код пары. Отказ без изменений. */
FVM_API FVM_Result fvm_graphics_device_set_blend_factors(FVM_GraphicsDevice *device,
    FVM_GraphicsBlendFactor source, FVM_GraphicsBlendFactor destination);


/* EN: Set a finite half-open scissor rectangle in active target coordinates.
 * Round left/top down and right/bottom up, clip to the surface; empty or
 * disjoint rectangles become all-zero enabled scissor. enabled=0 resets it
 * and ignores x,y,width,height. Provider rejection preserves old state.
 * RU: Задать конечный полуоткрытый scissor в координатах активной цели.
 * Округление начала вниз, конца вверх, пересечение с поверхностью;
 * пустые/непересекающиеся — включённый нулевой scissor. enabled=0 снимает
 * отсечение, координаты игнорируются. Отказ провайдера сохраняет прежнее. */
FVM_API FVM_Result fvm_graphics_device_set_scissor_rect(FVM_GraphicsDevice *device,
    int enabled, double x, double y, double width, double height);

#ifdef __cplusplus
}
#endif
#endif
