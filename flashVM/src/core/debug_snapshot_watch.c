/* Copyright (c) 2026 bhgv
 * EN: Copy a bounded AVM1 watch graph without evaluating properties or sending addresses.
 * RU: Копировать ограниченный граф AVM1 без вычисления свойств и передачи адресов.
 */
#define _POSIX_C_SOURCE 200809L /* Declare counted snprintf in C89 builds. */
#include "debug_snapshot.h"
#include "flashvm/debug.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>

#define WATCH_INITIAL_OBJECTS 16U /* Maximum identities in the initial graph. */
#define WATCH_PAGE_FIELDS 8U /* Copied edges per explicitly requested page. */
#define WATCH_PAGE_SCAN 64U /* Raw slots visited by one page, including hidden names. */
#define WATCH_FIELDS 32U /* Maximum fields explored per object or frame. */
#define WATCH_SCAN 256U /* Maximum entries visited when skipping compiler temporaries. */
#define WATCH_TEXT 40U /* Preview bytes per name or value. */
#define WATCH_TRAILER (sizeof("debug.watch.complete=ffff\n") + sizeof("debug.watch.partial=1\n"))


/* EN: Select the table segment to read with the same own-field encoding.
 * RU: Выбрать часть таблицы с единым кодированием собственных полей. */
typedef enum WatchFields
{
    WATCH_NAMED,   /* Initial named-field budget. */
    WATCH_INDEXED, /* Independent initial indexed-field budget. */
    WATCH_ALL     /* One cursor across both segments. */
} WatchFields;


typedef struct Watch
{
    char *bytes;                    /* Borrowed bounded output. */
    size_t length;                  /* Valid bytes in output. */
    size_t capacity;                /* Capacity including terminator. */
    FVM_Context *context;            /* Owner whose stop is being copied. */
    FVM_DebugWatchIndex *index;     /* Owner-local object identities. */
    unsigned int object_limit;      /* Discovery budget for this capture. */
    int page;                       /* Page rows omit the .state prefix. */
    unsigned int complete;          /* Bit id - 1 marks a complete object's member names. */
    int partial;                    /* Some fields or bytes were omitted. */
    int full;                       /* No room for a complete additional record. */
    int unlinked;                   /* A child reference could not acquire an identity. */
} Watch;


/* EN: Encode a short counted preview for a whitespace-free record field.
 * RU: Закодировать короткий фрагмент с длиной для поля записи без пробелов. */
static void hex_preview(Watch *watch, char *out, const char *text, size_t size)
{
    static const char digits[] = "0123456789abcdef";
    size_t i;
    if (size > WATCH_TEXT)
    {
        watch->partial = 1;
        size = WATCH_TEXT;
    }
    if (!size)
    {
        strcpy(out, "-");
        return;
    }
    for (i = 0; i < size; ++i)
    {
        unsigned char byte = (unsigned char)text[i];
        out[2 * i] = digits[byte >> 4];
        out[2 * i + 1] = digits[byte & 15];
    }
    out[2 * size] = 0;
}


/* EN: Map a borrowed identity to a stop-local object ID shared by all aliases.
 * RU: Сопоставить объекту номер данной остановки, одинаковый для всех ссылок. */
static unsigned int object_id(Watch *watch, const FVM_Value *value, int entry)
{
    unsigned int i;
    for (i = 0; i < watch->index->count; ++i)
    {
        if (watch->index->objects[i] == value->object)
        {
            return i + 1;
        }
    }
    if (watch->index->count == watch->object_limit ||
        (watch->index->roots && fvm_gc_roots_add(watch->index->roots, value) != FVM_OK))
    {
        watch->partial = 1;
        watch->unlinked = 1;
        return 0;
    }
    watch->index->objects[watch->index->count] = value->object;
    watch->index->entries[watch->index->count] = entry != 0;
    ++watch->index->count;
    return watch->index->count;
}


/* EN: Hide FIR value temporaries from the user's copied variable graph.
 * RU: Исключить временные значения FIR из копии пользовательского графа. */
static int authored(const char *text, size_t length)
{
    static const char prefix[] = "__fir1$";
    return length < sizeof(prefix) - 1 || memcmp(text, prefix, sizeof(prefix) - 1) != 0;
}


/* EN: Append one copied root or edge, leaving space for the completeness flag.
 * RU: Дописать корень или связь, сохранив место для признака полноты. */
static void field_kind(Watch *watch, char parent_kind, unsigned int parent,
                  const char *name, size_t size, const FVM_Value *value, int entry)
{
    static const char *const types[] = {"undefined", "null", "boolean", "number", "string", "object"};
    char name_hex[2 * WATCH_TEXT + 1], value_hex[2 * WATCH_TEXT + 1], scalar[WATCH_TEXT + 1];
    char target[16] = "-";
    size_t capacity = watch->capacity - watch->length;
    int count;
    const char *type;
    if ((unsigned int)value->type >= sizeof(types) / sizeof(types[0]))
    {
        watch->partial = 1;
        return;
    }
    type = types[value->type];
    hex_preview(watch, name_hex, name, size);
    scalar[0] = 0;
    if (value->type == FVM_VALUE_NUMBER)
    {
        snprintf(scalar, sizeof(scalar), "%.17g", value->number);
    }
    else if (value->type == FVM_VALUE_BOOLEAN)
    {
        strcpy(scalar, value->boolean ? "true" : "false");
    }
    else if (value->type == FVM_VALUE_OBJECT && value->object)
    {
        unsigned int id = object_id(watch, value, entry);
        char kind = entry ? 'e' : fvm_debug_watch_kind(watch->context, value->object);
        unsigned long serial = fvm_debug_watch_identity(watch->context, value->object);
        if (serial)
        {
            snprintf(scalar, sizeof(scalar), "@%c%lu", kind, serial);
        }
        if (kind == 'd' || kind == 'e')
        {
            type = kind == 'd' ? "dictionary" : "entry";
        }
        if (id)
        {
            snprintf(target, sizeof(target), "o%u", id);
        }
    }
    if (value->type == FVM_VALUE_STRING)
    {
        hex_preview(watch, value_hex, value->string, fvm_value_string_size(value));
    }
    else
    {
        hex_preview(watch, value_hex, scalar, strlen(scalar));
    }
    count = snprintf(watch->bytes + watch->length, capacity, "%s%c%u %s %s %s %s%c",
        watch->page ? "" : "debug.watch=", parent_kind, parent, target, type,
        name_hex, value_hex, watch->page ? ';' : '\n');
    if (count < 0 || (size_t)count >= capacity)
    {
        watch->partial = 1;
        watch->full = 1;
        return;
    }
    watch->length += (size_t)count;
}


/* EN: Write an ordinary field without changing its object's Watch role.
 * RU: Записать обычное поле, сохраняя роль объекта в Watch. */
static void field(Watch *watch, char parent_kind, unsigned int parent,
                  const char *name, size_t size, const FVM_Value *value)
{
    field_kind(watch, parent_kind, parent, name, size, value, 0);
}


#include "debug_snapshot_dictionary.inc"


/* EN: Visit materialized locals, using argument slots where no name is available.
 * RU: Обойти существующие локальные значения, добавив позиции аргументов без имён. */
static void frame_fields(Watch *watch, FVM_Context *context, unsigned int frame)
{
    FVM_Value value;
    FVM_DebugFrame info;
    const char *name;
    size_t size;
    unsigned int i, captured = 0;
    for (i = 0; i < WATCH_SCAN && captured < WATCH_FIELDS && !watch->full; ++i)
    {
        if (fvm_crash_local(context, frame, i, &name, &size, &value) != FVM_OK)
        {
            break;
        }
        if (authored(name, size))
        {
            field(watch, 'f', frame, name, size, &value);
            ++captured;
        }
    }
    watch->partial |= i == WATCH_SCAN || captured == WATCH_FIELDS;
    if (!frame && !watch->full && fvm_debug_snapshot_return(context, &value))
    {
        field(watch, 'f', frame, "$return", sizeof("$return") - 1, &value);
    }
    if (!frame && !watch->full && fvm_debug_snapshot_target(context, &value))
    {
        field(watch, 'f', frame, "target", sizeof("target") - 1, &value);
    }
    if (fvm_debug_frame_at(context, frame, &info) == FVM_OK)
    {
        for (i = 0; i < info.argc && i < WATCH_FIELDS && !watch->full; ++i)
        {
            char label[16];
            if (fvm_crash_argument(context, frame, i, &value) == FVM_OK)
            {
                snprintf(label, sizeof(label), "arg[%u]", i);
                field(watch, 'f', frame, label, strlen(label), &value);
            }
        }
        watch->partial |= info.argc > WATCH_FIELDS;
    }
    if (!frame && !watch->full && fvm_debug_snapshot_receiver(context, &value))
    {
        field(watch, 'f', frame, "this", sizeof("this") - 1, &value);
    }
}


/* EN: Scan own fields from ordinal cursor, skipping compiler temporaries and
 * borrowing raw indexed values. Mark names incomplete when a preview was clipped.
 * RU: Сканировать собственные поля от cursor, пропуская служебные имена и
 * заимствуя числовые записи. Помечать обрезанные имена как неполные. */
static unsigned long object_fields(Watch *watch, FVM_Context *context, unsigned int id,
    unsigned long cursor, unsigned int field_limit, unsigned int scan_limit, WatchFields segment, int *exact)
{
    FVM_Object *object = watch->index->objects[id - 1];
    size_t named, indexed, names;
    size_t properties;
    unsigned int scanned = 0, captured = 0;
    if (watch->index->entries[id - 1])
    {
        return dictionary_pair_fields(watch, id, object, cursor, segment, exact);
    }
    if (fvm_debug_watch_kind(context, object) == 'd')
    {
        return dictionary_fields(watch, id, object, cursor, field_limit, scan_limit, segment, exact);
    }
    properties = fvm_debug_snapshot_clip_field_count(context, object);
    if (fvm_table_named_count(context, object, &named) != FVM_OK ||
        fvm_table_indexed_count(context, object, &indexed) != FVM_OK)
    {
        *exact = 0;
        return 0;
    }
    names = named + properties;
    if (segment == WATCH_NAMED)
    {
        indexed = 0;
    }
    if (segment == WATCH_INDEXED)
    {
        cursor = names < FVM_DEBUG_WATCH_CURSOR_MAX ? (unsigned long)names : FVM_DEBUG_WATCH_CURSOR_MAX;
    }
    for (; cursor < FVM_DEBUG_WATCH_CURSOR_MAX && scanned < scan_limit && captured < field_limit;
        ++cursor, ++scanned)
    {
        FVM_Value value;
        const char *name;
        size_t size;
        char label[32];
        if (cursor < named)
        {
            if (fvm_table_named_at_bytes(context, object, cursor, &name, &size, &value) != FVM_OK)
            {
                *exact = 0;
                continue;
            }
            if (!authored(name, size))
            {
                continue;
            }
        }
        else if (cursor < names)
        {
            if (!fvm_debug_snapshot_clip_field(context, object, cursor - named, &name, &value))
            {
                continue;
            }
            size = strlen(name);
        }
        else
        {
            unsigned long key;
            if (cursor - names >= indexed)
            {
                return 0;
            }
            if (fvm_debug_indexed_at(context, object, cursor - names, &key, &value) != FVM_OK)
            {
                *exact = 0;
                continue;
            }
            snprintf(label, sizeof(label), "[%lu]", key);
            name = label;
            size = strlen(label);
        }
        field(watch, 'o', id, name, size, &value);
        if (watch->full)
        {
            break;
        }
        *exact = *exact && size <= WATCH_TEXT;
        ++captured;
    }
    if (cursor >= names && cursor - names >= indexed)
    {
        return 0;
    }
    if (cursor == FVM_DEBUG_WATCH_CURSOR_MAX)
    {
        *exact = 0;
        return 0;
    }
    return cursor;
}


/* EN: Append the initial copied graph while retaining identities on the owner.
 * RU: Дописать исходную копию графа, сохраняя номера у владельца. */
void fvm_debug_capture_watch(FVM_DebugSnapshot *debug, FVM_Context *context, size_t frames,
    FVM_DebugWatchIndex *index)
{
    static const char partial[] = "debug.watch.partial=1\n";
    Watch watch;
    unsigned int i;
    index->count = 0;
    index->roots = NULL;
    if (WATCH_TRAILER >= sizeof(debug->snapshot) - debug->length)
    {
        return;
    }
    memset(&watch, 0, sizeof(watch));
    fvm_gc_roots_begin(context, &index->roots);
    watch.bytes = debug->snapshot;
    watch.length = debug->length;
    watch.capacity = sizeof(debug->snapshot) - WATCH_TRAILER;
    watch.index = index;
    watch.context = context;
    watch.object_limit = WATCH_INITIAL_OBJECTS;
    watch.partial = frames > FVM_DEBUG_FRAMES_MAX;
    for (i = 0; i < frames && i < FVM_DEBUG_FRAMES_MAX && !watch.full; ++i)
    {
        frame_fields(&watch, context, i);
    }
    for (i = 1; i <= index->count && !watch.full; ++i)
    {
        int exact = 1;
        unsigned long more_names, more_indexes = 0;
        watch.unlinked = 0;
        more_names = object_fields(&watch, context, i, 0, WATCH_FIELDS, WATCH_SCAN, WATCH_NAMED, &exact);
        if (!watch.full)
        {
            more_indexes = object_fields(&watch, context, i, 0, WATCH_FIELDS, WATCH_FIELDS, WATCH_INDEXED, &exact);
        }
        if (!more_names && !more_indexes && exact && !watch.full && !watch.unlinked)
        {
            watch.complete |= 1U << (i - 1);
        }
        else
        {
            watch.partial = 1;
        }
    }
    debug->length = watch.length;
    if (watch.complete)
    {
        int count = snprintf(debug->snapshot + debug->length, sizeof(debug->snapshot) - debug->length,
            "debug.watch.complete=%04x\n", watch.complete);
        if (count > 0 && (size_t)count < WATCH_TRAILER - sizeof(partial))
        {
            debug->length += (size_t)count;
        }
    }
    if (watch.partial)
    {
        memcpy(debug->snapshot + debug->length, partial, sizeof(partial));
        debug->length += sizeof(partial) - 1;
    }
}


/* EN/RU: See debug_snapshot.h. / См. debug_snapshot.h. */
void fvm_debug_watch_release(FVM_DebugWatchIndex *index)
{
    if (index->roots)
    {
        fvm_gc_roots_end(index->roots);
    }
}


/* EN/RU: See debug_snapshot.h. / См. debug_snapshot.h. */
int fvm_debug_watch_page(FVM_Context *context, FVM_DebugWatchIndex *index,
    const FVM_DebugWatchQuery *query, FVM_DebugWatchPage *out)
{
    Watch watch;
    if (!index || !index->roots || !query->object || query->object > index->count ||
        query->cursor >= FVM_DEBUG_WATCH_CURSOR_MAX)
    {
        return 0;
    }
    memset(&watch, 0, sizeof(watch));
    watch.bytes = out->rows;
    watch.capacity = sizeof(out->rows);
    watch.index = index;
    watch.context = context;
    watch.object_limit = FVM_DEBUG_WATCH_OBJECTS;
    watch.page = 1;
    out->exact = 1;
    out->next = object_fields(&watch, context, (unsigned int)query->object, query->cursor,
        WATCH_PAGE_FIELDS, WATCH_PAGE_SCAN, WATCH_ALL, &out->exact);
    out->length = watch.length;
    out->exact = out->exact && !watch.unlinked && (!watch.full || out->next != 0);
    return 1;
}


/* EN/RU: See debug_snapshot.h. / См. debug_snapshot.h. */
size_t fvm_debug_watch_page_text(const FVM_DebugWatchQuery *query, const FVM_DebugWatchPage *page,
    char *bytes, size_t capacity)
{
    int header = snprintf(bytes, capacity, "%lu %lu %lu %lu %lu %d\t", query->task, query->stop,
        query->object, query->cursor, page->next, page->exact);
    if (header <= 0 || (size_t)header >= capacity || page->length > capacity - (size_t)header)
    {
        return 0;
    }
    memcpy(bytes + header, page->rows, page->length);
    return (size_t)header + page->length;
}


/* EN/RU: See debug_snapshot.h. / См. debug_snapshot.h. */
int fvm_debug_watch_query(FVM_DebugWatchQuery *query, const char *bytes, size_t size)
{
    unsigned long fields[4];
    size_t i;
    for (i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i)
    {
        unsigned long value = 0;
        if (!size || *bytes < '0' || *bytes > '9')
        {
            return 0;
        }
        while (size && *bytes >= '0' && *bytes <= '9')
        {
            unsigned long digit = (unsigned long)(*bytes - '0');
            if (value > (ULONG_MAX - digit) / 10UL)
            {
                return 0;
            }
            value = value * 10UL + digit;
            ++bytes;
            --size;
        }
        fields[i] = value;
        if (i + 1 < sizeof(fields) / sizeof(fields[0]))
        {
            if (!size || *bytes != ' ')
            {
                return 0;
            }
            ++bytes;
            --size;
        }
    }
    query->task = fields[0];
    query->stop = fields[1];
    query->object = fields[2];
    query->cursor = fields[3];
    return !size && query->stop && query->object && query->object <= FVM_DEBUG_WATCH_OBJECTS &&
        query->cursor < FVM_DEBUG_WATCH_CURSOR_MAX;
}
