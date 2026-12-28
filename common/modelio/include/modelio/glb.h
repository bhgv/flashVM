/* Copyright (c) 2026 bhgv
 * EN: Memory-only glTF binary container exchange, not a scene decoder.
 * RU: Обмен бинарным контейнером glTF в памяти, не декодер сцен.
 */
#ifndef MODELIO_GLB_H
#define MODELIO_GLB_H
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum modelio_glb_status {
    MODELIO_GLB_OK = 0,     /* Success / Успех. */
    MODELIO_GLB_ARGUMENT,   /* Missing required pointer / Нет указателя. */
    MODELIO_GLB_MALFORMED,  /* Incorrect framing or JSON / Ошибка контейнера или JSON. */
    MODELIO_GLB_LIMIT,      /* Wire, output or nesting limit / Лимит формата, буфера или вложенности. */
    MODELIO_GLB_MEMORY,     /* Allocation failure / Отказ выделения. */
    MODELIO_GLB_UNSUPPORTED /* Other container version / Иная версия контейнера. */
} modelio_glb_status;


/* EN/RU: Maximum object/array nesting including root / Максимум вложенных
 * объектов/массивов, считая корень. */
#define MODELIO_GLB_JSON_DEPTH 128u

typedef struct modelio_glb_info {
    size_t json_offset; /* Offset into original bytes / Смещение во входе. */
    size_t json_size;   /* Includes wire padding / Включая выравнивание. */
    size_t bin_offset;  /* Zero when absent / Ноль при отсутствии. */
    size_t bin_size;    /* Includes wire padding / Включая выравнивание. */
    unsigned has_bin;   /* Distinguishes empty from absent / Отличает пустой от отсутствующего. */
    size_t unknown_chunks; /* Count skipped, not interpreted / Число пропущенных, не интерпретируются. */
} modelio_glb_info;


/* EN: Probe one exact complete GLB 2.0 container. Validate framing and one
 * syntactically valid UTF-8 JSON object at bounded depth; skip unknown chunks
 * after JSON (and optional BIN). No asset version/schema, URI or BIN semantic
 * validation. Offsets borrow stable input. No allocation, I/O or result change
 * on failure. JSON/BIN sizes include padding.
 * RU: Проверить один полный контейнер GLB 2.0 точного размера, структуру и
 * синтаксис объекта JSON UTF-8 с пределом вложенности; пропустить неизвестные
 * чанки после JSON (и необязательного BIN). Без проверки asset.version,
 * схемы, URI и смысла BIN. Смещения в стабильном входном буфере, без
 * выделений/I/O, при ошибке результат неизменен. Размеры с выравниванием. */
modelio_glb_status modelio_glb_probe(const void *data, size_t size,
    modelio_glb_info *out);


/* EN: Encode one stable JSON object and optionally a BIN chunk; NULL bin
 * with zero size omits BIN, non-NULL with zero size writes an empty chunk.
 * Pad JSON with spaces, BIN with zeros; no unknown chunks or final NUL byte.
 * max_bytes bounds exact allocation, wire length fits uint32. Caller owns
 * result (modelio_glb_free_bytes); both outputs unchanged on failure.
 * RU: Записать стабильный объект JSON и необязательный BIN: NULL и нулевой
 * размер пропускают BIN, не-NULL и нулевой размер создают пустой чанк.
 * Дополнение JSON пробелами, BIN нулями; без неизвестных чанков и NUL.
 * max_bytes ограничивает точное выделение, длина помещается в uint32.
 * Освободить через modelio_glb_free_bytes; при ошибке результаты неизменны. */
modelio_glb_status modelio_glb_encode(const void *json, size_t json_size,
    const void *bin, size_t bin_size, size_t max_bytes, void **out,
    size_t *out_size);


/* EN/RU: Release encoded bytes or NULL / Освободить байты или NULL. */
void modelio_glb_free_bytes(void *bytes);

#ifdef __cplusplus
}
#endif
#endif
