/* Copyright (c) 2026 bhgv
 * EN: NC64 layout for verified tables, strings and their matched Bigtable imports.
 * RU: Раскладка NC64 для таблиц и строк с соответствующим импортом Bigtable. */
#ifndef FIR_DIS_TABLE_H
#define FIR_DIS_TABLE_H
#include "image.h"

#define MAP_BYTES ((3U * FIR_LIMIT + 32U + 7U) / 8U) /* GC map for three-cell locations. */

enum
{
    HAS_IMPORTS = 64,   /* HASLDT module flag. */
    MODULE_SLOT = 64,   /* [GC:] Loaded Bigtable module in the entry frame. */
    ARGUMENTS = 64,     /* First parameter slot in a builtin frame, in bytes. */
    RETURN_ADDRESS = 32 /* Return destination pointer in a builtin frame. */
};


/* EN: Stable ordinal positions in the Bigtable import interface.
 * RU: Постоянные номера функций в интерфейсе импорта Bigtable. */
enum
{
    CREATE,        /* Create a new table owner. */
    GET_INDEX,     /* Read a numeric location. */
    GET_TEXT,      /* Read a string location. */
    INDEX_CHECK,   /* Validate eager numeric-index construction. */
    KEY_LEN,       /* Count an immutable snapshot. */
    KEYS_OF,       /* Copy all keys. */
    LENGTH,        /* Read contiguous sequence length. */
    RANGE_CHECK,   /* Validate eager half-open bounds. */
    REQUIRE_OK,    /* Raise on a failed get/set status. */
    SET_INDEX,     /* Write a numeric location. */
    SET_TEXT,      /* Write a string location. */
    KEY_CHECK,     /* Validate a snapshot position eagerly. */
    GET_KEY,       /* Read with a snapshot-owned key identity. */
    SET_KEY,       /* Write with a snapshot-owned key identity. */
    BIG_FROM_TEXT, /* Exact checked decimal parsing. */
    TEXT_FROM_BIG, /* Exact canonical decimal formatting. */
    KEY_BIG,       /* Convert the actual snapshot key to big. */
    KEY_TEXT,      /* Copy text from the actual snapshot key. */
    TYPE_NAME,     /* Reflect a supported static type tag. */
    KEY_TYPE,      /* Reflect the actual kind of an immutable snapshot key. */
    SLICE,         /* Copy a numeric sequence slice. */
    COUNT,         /* Count all table entries. */
    DEL_INDEX,     /* Delete a numeric location. */
    DEL_TEXT,      /* Delete a copied text location. */
    DEL_KEY,       /* Delete through a snapshot-owned key. */
    PRESENT,       /* Convert get/delete statuses to a normalized bool. */
    RESOLVE_INDEX, /* Capture negative numeric indexes against prefix length. */
    SLICE_RANGE,   /* Normalize and capture absolute bounds at the receiver. */
    SPLICE,        /* Replace a captured range, preserving owner identity. */
    STRING_RANGE,  /* Capture normalized Unicode rune bounds. */
    STRING_SPLICE, /* Build a resized independent string. */
    STRING_INDEX,  /* Capture a scalar index as a one-rune range. */
    RUNE_TEXT,     /* Validate and allocate one Unicode scalar. */
    ACQUIRE,       /* Retain this process's recursive table ownership. */
    RELEASE        /* Leave one retained level after publishing the store. */
};


/* EN: Borrowed layout plans and one owned image during a table compilation.
 * RU: Раскладки и один образ в процессе компиляции модуля с таблицами. */
typedef struct
{
    DisImage image;             /* Owned machine FIR and local labels. */
    unsigned import_count;       /* Old table programs retain the original 21-function interface. */
    unsigned offsets[FIR_LIMIT]; /* Frame offsets of typed SSA values. */
    unsigned strings[FIR_LIMIT]; /* MP offsets of live copied string constants. */
    unsigned call_frame;         /* Raw prepared stack-frame pointer, not a heap/GC root. */
    unsigned status;             /* Scalar first result cell for native status/value tuples. */
    unsigned frame_size;         /* Complete native entry-frame byte size. */
    unsigned data_size;          /* Module data size, including numeric captures and string roots. */
    DisIntLayout integers;       /* Plain module cells and operand order for i32 normalization. */
    unsigned plain_cells;        /* Unmapped numeric module data cells before strings. */
    unsigned nil_reference;      /* [GC:] Mapped canonical nil module cell, zero when not required. */
    unsigned next_trace;         /* Index of the next trace result in module data. */
    unsigned traces;             /* Scalar capture count; executed flags follow the values. */
    unsigned char frame_map[MAP_BYTES];     /* [GC:] Only genuine entry-frame heap references are marked. */
    unsigned char data_map[2U * MAP_BYTES]; /* [GC:] Module path and live constant String roots. */
} TableEmitter;



/* EN: Construct frame and module root maps for verified FIR, reporting unsupported ABI.
 * RU: Построить карты корней кадра и модуля, сообщив о неподдерживаемой раскладке. */
int table_layout(TableEmitter *emitter, const FirModule *module, char *error, size_t capacity);


/* EN: Follow a verified location value to its borrowed table-index definition.
 * RU: Найти определение индекса таблицы для проверенного значения адреса. */
const FirInstruction *table_location(const FirModule *module, int value);


/* EN: Return the number of NC64 cells for a verified value.
 * RU: Вернуть число ячеек NC64 для проверенного значения. */
unsigned table_cells(const FirModule *module, int value);


/* EN: Copy typed source cells to destination, retaining the rooted owners.
 * RU: Скопировать типизированные ячейки из source в destination с удержанием ссылок. */
void table_copy(TableEmitter *emitter, const FirModule *module, int destination, int source);


/* EN: Retain a selected numeric, rooted value or control operation. Return 0 when absent.
 * RU: Сохранить числовую, ссылочную или управляющую операцию. Вернуть 0 для другой операции. */
int table_value(TableEmitter *emitter, const FirModule *module, const FirInstruction *instruction);


/* EN: Retain an operation that needs a Bigtable call. Return 0 for other operations.
 * RU: Сохранить операцию с вызовом Bigtable. Вернуть 0 для других операций. */
int table_operation(TableEmitter *emitter, const FirModule *module, const FirInstruction *instruction);
#endif
