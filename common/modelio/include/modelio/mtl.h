/* Copyright (c) 2026 bhgv
 * EN: Bounded Wavefront MTL properties and opaque texture references.
 * RU: Ограниченные свойства Wavefront MTL и непрозрачные ссылки на текстуры.
 */
#ifndef MODELIO_MTL_H
#define MODELIO_MTL_H
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum modelio_mtl_status {
    MODELIO_MTL_OK = 0,
    MODELIO_MTL_ARGUMENT,
    MODELIO_MTL_MALFORMED,
    MODELIO_MTL_LIMIT,
    MODELIO_MTL_MEMORY,
    MODELIO_MTL_UNSUPPORTED,
    MODELIO_MTL_NOT_FOUND,
    MODELIO_MTL_AMBIGUOUS
} modelio_mtl_status;

/* EN/RU: Explicitly supplied properties / явно заданные свойства. */
#define MODELIO_MTL_KA (1u << 0)
#define MODELIO_MTL_KD (1u << 1)
#define MODELIO_MTL_KS (1u << 2)
#define MODELIO_MTL_KE (1u << 3)
#define MODELIO_MTL_TF (1u << 4)
#define MODELIO_MTL_NS (1u << 5)
#define MODELIO_MTL_NI (1u << 6)
#define MODELIO_MTL_OPACITY (1u << 7)
#define MODELIO_MTL_ILLUM (1u << 8)

/* EN/RU: Named simple texture paths / простые именованные пути текстур. */
typedef enum modelio_mtl_map_kind {
    MODELIO_MTL_MAP_AMBIENT = 0,
    MODELIO_MTL_MAP_DIFFUSE,
    MODELIO_MTL_MAP_SPECULAR,
    MODELIO_MTL_MAP_EMISSIVE,
    MODELIO_MTL_MAP_SHININESS,
    MODELIO_MTL_MAP_OPACITY,
    MODELIO_MTL_MAP_BUMP,
    MODELIO_MTL_MAP_DISPLACEMENT,
    MODELIO_MTL_MAP_DECAL,
    MODELIO_MTL_MAP_COUNT
} modelio_mtl_map_kind;

typedef struct modelio_mtl_span {
    size_t offset; /* Into library text / В общий текст библиотеки. */
    size_t size;   /* Bytes, no NUL; zero for absent map / Байты без NUL; ноль при отсутствии. */
} modelio_mtl_span;

/* EN/RU: Map option presence (also switch value bits) / Наличие опций (также значения переключателей). */
#define MODELIO_MTL_OPT_OFFSET (1u << 0)    /* -o / смещение. */
#define MODELIO_MTL_OPT_SCALE (1u << 1)     /* -s / масштаб. */
#define MODELIO_MTL_OPT_TURBULENCE (1u << 2) /* -t / турбулентность. */
#define MODELIO_MTL_OPT_MM (1u << 3)        /* -mm / база и усиление. */
#define MODELIO_MTL_OPT_BUMP (1u << 4)      /* -bm / множитель bump. */
#define MODELIO_MTL_OPT_CLAMP (1u << 5)     /* -clamp / ограничение. */
#define MODELIO_MTL_OPT_BLENDU (1u << 6)    /* -blendu / смешивание U. */
#define MODELIO_MTL_OPT_BLENDV (1u << 7)    /* -blendv / смешивание V. */
#define MODELIO_MTL_OPT_CHANNEL (1u << 8)   /* -imfchan / канал. */
#define MODELIO_MTL_OPT_RESOLUTION (1u << 9) /* -texres / разрешение. */
#define MODELIO_MTL_OPT_CC (1u << 10)       /* -cc / коррекция цвета. */

typedef struct modelio_mtl_map_options {
    unsigned present;     /* MODELIO_MTL_OPT_* / Флаги наличия. */
    unsigned switches;    /* Explicit on bits (clamp, blendu/v, cc) / Биты on. */
    float offset[3];      /* -o, omitted components 0 / Пропущенные компоненты 0. */
    float scale[3];       /* -s, omitted components 1 / Пропущенные компоненты 1. */
    float turbulence[3];  /* -t, omitted components 0 / Пропущенные компоненты 0. */
    float base_gain[2];   /* -mm base gain / База и усиление. */
    float bump_multiplier; /* -bm, bump only / Только bump. */
    unsigned resolution; /* -texres, positive integer / Положительное целое. */
    char channel;        /* -imfchan r,g,b,m,l,z / Выбор канала. */
} modelio_mtl_map_options;


typedef struct modelio_mtl_material {
    modelio_mtl_span name; /* Nonempty newmtl name / Непустое имя newmtl. */
    unsigned present;     /* MODELIO_MTL_* property flags / Флаги свойств. */
    float ambient[3];     /* Ka RGB / RGB Ka. */
    float diffuse[3];     /* Kd RGB / RGB Kd. */
    float specular[3];    /* Ks RGB / RGB Ks. */
    float emissive[3];    /* Ke RGB / RGB Ke. */
    float transmission[3]; /* Tf RGB / RGB Tf. */
    float shininess;      /* Ns, 0..1000 / Ns, 0..1000. */
    float optical_density; /* Ni, positive / Ni, положительная. */
    float opacity;       /* d or 1-Tr; default 1 / d или 1-Tr; по умолчанию 1. */
    unsigned illumination; /* illum, 0..10 / illum, 0..10. */
    modelio_mtl_span maps[MODELIO_MTL_MAP_COUNT]; /* Opaque paths / Непрозрачные пути. */
    modelio_mtl_map_options map_options[MODELIO_MTL_MAP_COUNT]; /* Per-map metadata / Метаданные каждой карты. */
} modelio_mtl_material;

typedef struct modelio_mtl_library {
    modelio_mtl_material *materials; /* Declaration order / Порядок объявления. */
    size_t material_count;          /* Number of declarations / Число объявлений. */
    char *text;                     /* Names and paths / Имена и пути. */
    size_t text_size;                /* Retained bytes / Сохранённые байты. */
} modelio_mtl_library;

/* EN: Decode stable borrowed bytes in two linear passes. The limit includes
 * the public library and all retained arrays. No filesystem, URI, GPU or
 * texture loading. On failure *out is unchanged. Release with modelio_mtl_free.
 * RU: Прочитать стабильные заимствованные байты в два линейных прохода.
 * Лимит включает библиотеку и все сохраняемые массивы. Без файлов, URI,
 * GPU и загрузки текстур. При ошибке *out неизменен. Освободить modelio_mtl_free.
 */
modelio_mtl_status modelio_mtl_decode(const void *data, size_t size,
    size_t max_library_bytes, modelio_mtl_library **out);

/* EN: Serialize a stable library in canonical LF-terminated text, preserving
 * declaration order, supplied property bits and opaque names/map paths.
 * max_bytes bounds the exact output allocation; no NUL terminator.
 * On failure both outputs remain unchanged; release successful *out with free.
 * No filesystem or resource resolution; caller owns stable readable arrays.
 * RU: Записать стабильную библиотеку каноническим текстом с LF, сохраняя
 * порядок, заданные свойства, непрозрачные имена и пути. max_bytes ограничивает
 * точное выделение вывода; без NUL. При отказе оба результата неизменны;
 * освободить успешный *out через free. Без файлов и разрешения ресурсов.
 * Вызывающий владеет стабильными доступными массивами.
 */
modelio_mtl_status modelio_mtl_encode(const modelio_mtl_library *library,
    size_t max_bytes, void **out, size_t *out_size);

/* EN: Resolve an exact byte name (e.g. OBJ usemtl) in a decoded library.
 * Duplicate declarations are ambiguous, not first/last wins. On failure
 * *out_index is unchanged. No allocation; linear in material count.
 * RU: Найти точное имя в байтах (например, OBJ usemtl) в прочитанной библиотеке.
 * Повторные объявления неоднозначны, без first/last wins. При ошибке
 * *out_index неизменен. Без выделения памяти; линейный поиск.
 */
modelio_mtl_status modelio_mtl_find(const modelio_mtl_library *library,
    const void *name, size_t name_size, size_t *out_index);

/* EN/RU: Release a decoded library or NULL / освободить библиотеку или NULL. */
void modelio_mtl_free(modelio_mtl_library *library);

#ifdef __cplusplus
}
#endif
#endif
