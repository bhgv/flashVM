/* Copyright (c) 2026 bhgv
 * EN: C ABI for bounded single-section STEP inspection and native exchange.
 * RU: C ABI ограниченной проверки и нативного обмена односекционным STEP.
 */
#ifndef MODELIO_STEP_H
#define MODELIO_STEP_H
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* EN: Supported EXPRESS schemas; probe can identify a disabled profile.
 * RU: Поддерживаемые схемы EXPRESS; probe распознаёт и отключённый профиль.
 */
typedef enum modelio_step_profile {
    MODELIO_STEP_AP203 = 1,   /* CONFIG_CONTROL_DESIGN / механические детали. */
    MODELIO_STEP_AP203E2,     /* AP203 edition 2 MIM LF / вторая редакция. */
    MODELIO_STEP_AP214,       /* AUTOMOTIVE_DESIGN / автомобильные модели. */
    MODELIO_STEP_AP242        /* AP242 MIM LF / современное представление CAD. */
} modelio_step_profile;


/* EN: Failure leaves all caller outputs unchanged.
 * RU: При отказе все выходные значения вызывающего кода неизменны.
 */
typedef enum modelio_step_status {
    MODELIO_STEP_OK = 0,       /* Success / успех. */
    MODELIO_STEP_ARGUMENT,     /* Null or invalid limits / неверные аргументы. */
    MODELIO_STEP_MALFORMED,    /* Syntax, duplicate or absent ID / синтаксис, ID. */
    MODELIO_STEP_LIMIT,        /* Resource bound exceeded / превышение лимита. */
    MODELIO_STEP_MEMORY,       /* Allocation failure / отказ выделения. */
    MODELIO_STEP_UNSUPPORTED,  /* Unknown or disabled profile / профиль. */
    MODELIO_STEP_CODEC         /* STEPcode rejected the exchange / отказ кодека. */
} modelio_step_status;


/* EN: Mandatory caller limits; hard ceilings also protect native int/recursion.
 * RU: Обязательные лимиты хоста; жёсткие пределы защищают int/рекурсию.
 */
typedef struct modelio_step_limits {
    size_t max_input_bytes;    /* Size of borrowed input / объём входа. */
    size_t max_output_bytes;   /* Size of allocated exchange / объём выхода. */
    size_t max_instances;      /* DATA records / количество записей DATA. */
    size_t max_entity_id;      /* Largest positive #ID / максимальный #ID. */
    size_t max_depth;          /* Parenthesized nesting / глубина скобок. */
    size_t max_token_bytes;    /* String, comment, numeral / длина токена. */
} modelio_step_limits;

#define MODELIO_STEP_ID_CEILING 16777215UL /* Native ID/bitmap ceiling / предел ID. */
#define MODELIO_STEP_DEPTH_CEILING 64U    /* Recursive grammar cap / предел вложенности. */
#define MODELIO_STEP_WORD_CEILING 255U    /* Native identifier cap / предел имени. */


/* EN: Parsed structural information, not a geometry validity certificate.
 * RU: Сведения о структуре, не свидетельство корректности геометрии.
 */
typedef struct modelio_step_info {
    modelio_step_profile profile;  /* FILE_SCHEMA selection / выбранная схема. */
    size_t instance_count;         /* Unique record count / число записей. */
    size_t largest_id;             /* Maximum defined #ID (0 if empty) / ID. */
} modelio_step_info;


/* EN: Inspect stable data/size under limits, returning profile and DATA counts.
 * Accepts the documented strict Part 21 subset. No STEPcode or file access.
 * RU: Проверить стабильные data/size с limits, вернуть схему и количество DATA.
 * Допускается описанное подмножество Part 21. Без STEPcode и доступа к файлам.
 */
modelio_step_status modelio_step_probe(const void *data, size_t size,
    const modelio_step_limits *limits, modelio_step_info *out);


/* EN: Return nonzero when profile is linked into modelio_step; no allocation.
 * RU: Вернуть ненулевое значение для профиля, включённого в modelio_step.
 */
int modelio_step_profile_enabled(modelio_step_profile profile);


/* EN: Read trusted, stable bytes, resolve native entities, validate and serialize
 * to a newly allocated buffer of *out_size (not NUL terminated). Return info
 * if requested; all outputs unchanged on failure. Calls are serialized within
 * this adapter; not safe for untrusted guest input or direct concurrent STEPcode.
 * RU: Прочитать доверенные стабильные байты, разрешить нативные сущности,
 * проверить и записать в новый буфер *out_size (без NUL). info необязателен;
 * при отказе выходы неизменны. Вызовы адаптера последовательны; не для
 * недоверенного гостевого ввода или параллельного прямого STEPcode.
 */
modelio_step_status modelio_step_transcode(const void *data, size_t size,
    const modelio_step_limits *limits, void **out, size_t *out_size,
    modelio_step_info *info);


/* EN: Release transcode output; NULL allowed. / RU: Освободить результат, NULL допустим. */
void modelio_step_free(void *buffer);

#ifdef __cplusplus
}
#endif
#endif
