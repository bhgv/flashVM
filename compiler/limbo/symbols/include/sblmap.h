/* Caller-owned source-map views of the Limbo .sbl 2.1 PC prefix. */
#ifndef LIMBO_SBLMAP_H
#define LIMBO_SBLMAP_H
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif
/* Distinguish malformed input, representation limits and unsupported versions. */
typedef enum SblResult
{
    SBL_OK,
    SBL_INVALID,
    SBL_LIMIT,
    SBL_NOMEM,
    SBL_UNSUPPORTED,
    SBL_NOT_FOUND
} SblResult;
/* Owns copied module/file names and expanded PC entries; release with sblmap_destroy. */
typedef struct SblMap SblMap;


/* Source coordinates are producer values; zero is preserved, not invented source. */
typedef struct SblEntry
{
    uint32_t start_file;   /* Zero-based file-table index at the start. */
    uint32_t start_line;   /* Authored source line, usually one-based; zero is unknown. */
    uint32_t start_column; /* Authored start position; no editor coordinate conversion. */
    uint32_t stop_file;    /* Zero-based file-table index at the stop. */
    uint32_t stop_line;    /* Authored stop line; may differ from the start. */
    uint32_t stop_column;  /* Authored stop position. */
    uint32_t statement;    /* Producer block/statement grouping identity. */
} SblEntry;


/* Copy a bounded text map. Preserve *out on all failures; error is optional caller storage.
     * Input/output/diagnostic storage must be accessible and disjoint.
     * Generated parser calls require external serialization. No callbacks or VM access.
     * Function names are decoded when available. Success validates the prefix, not the entire tail. */
SblResult sblmap_parse(const void *data, size_t size, SblMap **out, char *error, size_t capacity);


/* Release owned storage; null is safe. Do not query a map concurrently with destruction. */
void sblmap_destroy(SblMap *map);


/* Borrow a NUL-terminated module name until destroy; null map returns null. */
const char *sblmap_module(const SblMap *map);


/* Return file-table cardinality; null map returns zero. */
size_t sblmap_files(const SblMap *map);


/* Borrow one file spelling; invalid map/index returns null without filesystem access. */
const char *sblmap_file(const SblMap *map, size_t index);


/* Return logical Dis-PC cardinality; null map returns zero. */
size_t sblmap_count(const SblMap *map);


/* Return bytes through the PC prefix, including its last line terminator. */
size_t sblmap_prefix_bytes(const SblMap *map);


/* Copy one entry; invalid arguments or NOT_FOUND preserve output. PC is a logical index. */
SblResult sblmap_entry(const SblMap *map, size_t pc, SblEntry *out);


/* EN: Borrow the function or qualified method name for logical pc until map
 * destruction. Return NULL if the map or the function data are unavailable.
 * RU: Заимствовать имя функции или метода для логического pc до уничтожения
 * map. Вернуть NULL при отсутствии карты или данных функций. */
const char *sblmap_function(const SblMap *map, size_t pc);


/* EN: Borrow the declared parameter or local at a frame's byte offset in
 * the function covering pc. Return NULL for unavailable or ambiguous slots.
 * RU: Заимствовать имя параметра или локальной переменной по байтовому
 * смещению в кадре функции с pc. Для неизвестного или неоднозначного поля вернуть NULL. */
const char *sblmap_local(const SblMap *map, size_t pc, uint32_t offset);


/* EN: Borrow one declared slot view until its source map is destroyed.
 * RU: Заимствовать описание поля до уничтожения карты исходника. */
typedef struct SblSlot
{
    const char *name; /* Borrowed identifier. */
    uint32_t offset;  /* Byte offset from the native frame base. */
    char kind;        /* First .sbl declared type tag. */
    char element;     /* First element tag when kind is A. */
} SblSlot;


/* EN: Count named declarations for the function covering pc, including reused slots.
 * RU: Посчитать именованные объявления функции по pc, включая переиспользованные смещения. */
size_t sblmap_slots(const SblMap *map, size_t pc);


/* EN: Copy slot metadata in declaration order. Invalid inputs leave *out untouched.
 * RU: Скопировать метаданные поля по порядку объявлений. При ошибке *out сохраняется. */
SblResult sblmap_slot(const SblMap *map, size_t pc, size_t index, SblSlot *out);


/* EN: Immutable declared layout, borrowed until the owning map is destroyed.
 * RU: Неизменяемая объявленная раскладка до уничтожения карты. */
typedef struct SblType SblType;
typedef struct SblField
{
    const char *name;     /* Source member name. */
    uint32_t offset;      /* Byte offset within the enclosing layout. */
    const SblType *type;  /* Declared member layout. */
} SblField;

typedef struct SblVariant
{
    const char *name;      /* Source spelling of the numeric tag. */
    const SblType *layout; /* Extra fields of the selected variant. */
} SblVariant;

struct SblType
{
    char kind;              /* Standard SBL tag. */
    uint32_t size;          /* Declared record/tuple extent or indexed type ID. */
    const SblType *element; /* Nested layout of a reference or container. */
    const SblField *fields; /* Declaration order for an inline layout. */
    size_t count;           /* Number of declared fields. */
    const char *name;       /* Named record or pick type. */
    const SblVariant *variants; /* Pick layouts in numeric tag order. */
    size_t variant_count;   /* Number of variants. */
};


/* EN: Borrow an unambiguous slot's type, or NULL if unavailable.
 * RU: Заимствовать тип однозначного поля либо вернуть NULL. */
const SblType *sblmap_slot_type(const SblMap *map, size_t pc, size_t index);


/* EN: Resolve an indexed type; return NULL for an unknown or cyclic declaration.
 * RU: Разрешить тип из таблицы либо вернуть NULL для неизвестной или циклической записи. */
const SblType *sblmap_resolve_type(const SblMap *map, const SblType *type);


/* Find first entry at/after first_pc whose start file/line match exactly.
     * NOT_FOUND and argument errors preserve *pc; no nearest-line or breakpoint policy is implied.
     */
SblResult sblmap_find(const SblMap *map, size_t file, uint32_t line, size_t first_pc, size_t *pc);


/* Find the first PC >= first_pc containing an authored position (inclusive endpoints).
     * Only ordered spans within one file and with nonzero endpoint lines participate.
     * Line must be nonzero; column zero is a valid producer position.
     * INVALID/NOT_FOUND preserve *pc. No path basename matching or filesystem access. */
SblResult sblmap_position(const SblMap *map, size_t file, uint32_t line, uint32_t column, size_t first_pc, size_t *pc);
/* Resolve an editor line to the earliest authored start line >= line and <= last_line.
     * Among equal lines choose the smallest PC >= first_pc. Zero lines never participate.
     * Explicit inclusive last_line bounds forward sliding; no hidden 80-line heuristic.
     * INVALID/NOT_FOUND preserve *pc. This selects a candidate, not an installed breakpoint. */
SblResult
sblmap_breakpoint(const SblMap *map, size_t file, uint32_t line, uint32_t last_line, size_t first_pc, size_t *pc);


/* Find the first later PC with a different producer statement identity.
     * This is a linear map query, NOT runtime stepping, control-flow traversal or StepOver.
     * The host must observe actual execution/frame/module changes through Dis debug controls.
     * INVALID/NOT_FOUND preserve *next_pc; an absent starting PC returns NOT_FOUND. */
SblResult sblmap_next_statement(const SblMap *map, size_t pc, size_t *next_pc);
#ifdef __cplusplus
}
#endif
#endif
