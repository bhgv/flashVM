/* Copyright (c) 2026 bhgv
 * EN: Copy a bounded AVM1 watch graph without evaluating properties or sending addresses.
 * RU: Копировать ограниченный граф AVM1 без вычисления свойств и передачи адресов.
 */
#define _POSIX_C_SOURCE 200809L /* Declare counted snprintf in C89 builds. */
#include "debug_snapshot.h"
#include "flashvm/debug.h"
#include <stdio.h>
#include <string.h>

#define WATCH_OBJECTS 16U /* Maximum identities in one stop. */
#define WATCH_FIELDS 32U /* Maximum fields explored per object or frame. */
#define WATCH_SCAN 256U /* Maximum entries visited when skipping compiler temporaries. */
#define WATCH_TEXT 40U /* Preview bytes per name or value. */
#define WATCH_TRAILER (sizeof("debug.watch.complete=ffff\n") + sizeof("debug.watch.partial=1\n"))

/* Borrow the current action's rooted display target, during a stop only. */

typedef struct Watch
{
    FVM_DebugSnapshot *debug;            /* Owner-local snapshot writer. */
    FVM_Object *objects[WATCH_OBJECTS]; /* Borrowed within the synchronous stop. */
    unsigned int object_count;      /* Identities are one-based on the wire. */
    unsigned int complete;          /* Bit id - 1 marks a complete object's member names. */
    int partial;                    /* Some fields or bytes were omitted. */
    int full;                       /* No room for a complete additional record. */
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
static unsigned int object_id(Watch *watch, FVM_Object *object)
{
    unsigned int i;
    for (i = 0; i < watch->object_count; ++i)
    {
        if (watch->objects[i] == object)
        {
            return i + 1;
        }
    }
    if (watch->object_count == WATCH_OBJECTS)
    {
        watch->partial = 1;
        return 0;
    }
    watch->objects[watch->object_count++] = object;
    return watch->object_count;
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
static void field(Watch *watch, char parent_kind, unsigned int parent,
                  const char *name, size_t size, const FVM_Value *value)
{
    static const char *const types[] = {"undefined", "null", "boolean", "number", "string", "object"};
    FVM_DebugSnapshot *debug = watch->debug;
    char name_hex[2 * WATCH_TEXT + 1], value_hex[2 * WATCH_TEXT + 1], scalar[WATCH_TEXT + 1];
    char target[16] = "-";
    size_t capacity = sizeof(debug->snapshot) - debug->length - WATCH_TRAILER;
    int count;
    if ((unsigned int)value->type >= sizeof(types) / sizeof(types[0]))
    {
        watch->partial = 1;
        return;
    }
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
        unsigned int id = object_id(watch, value->object);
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
    count = snprintf(debug->snapshot + debug->length, capacity, "debug.watch=%c%u %s %s %s %s\n",
        parent_kind, parent, target, types[value->type], name_hex, value_hex);
    if (count < 0 || (size_t)count >= capacity)
    {
        watch->partial = 1;
        watch->full = 1;
        return;
    }
    debug->length += (size_t)count;
}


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
}


/* EN: Follow owned data edges one object at a time. Accessors and prototypes are
 * outside this view. The only numeric reader used here never resolves bindings.
 * RU: Обойти собственные данные объекта. Аксессоры и прототипы вне этого
 * представления. Чтение числовых записей не разрешает живые привязки. */
static void object_fields(Watch *watch, FVM_Context *context, unsigned int id)
{
    FVM_Object *object = watch->objects[id - 1];
    FVM_Value value;
    const char *name;
    size_t size, named, indexed, i, captured = 0;
    unsigned long key;
    int complete = 1;
    if (fvm_table_named_count(context, object, &named) != FVM_OK ||
        fvm_table_indexed_count(context, object, &indexed) != FVM_OK)
    {
        watch->partial = 1;
        return;
    }
    for (i = 0; i < named && i < WATCH_SCAN && captured < WATCH_FIELDS && !watch->full; ++i)
    {
        if (fvm_table_named_at_bytes(context, object, i, &name, &size, &value) == FVM_OK)
        {
            if (authored(name, size))
            {
                complete = complete && size <= WATCH_TEXT;
                field(watch, 'o', id, name, size, &value);
                ++captured;
            }
        }
        else
        {
            complete = 0;
        }
    }
    watch->partial |= i < named;
    complete = complete && i == named;
    for (i = 0; i < indexed && i < WATCH_FIELDS && !watch->full; ++i)
    {
        char label[32];
        if (fvm_debug_indexed_at(context, object, i, &key, &value) == FVM_OK)
        {
            snprintf(label, sizeof(label), "[%lu]", key);
            field(watch, 'o', id, label, strlen(label), &value);
        }
        else
        {
            complete = 0;
        }
    }
    watch->partial |= i < indexed;
    if (complete && i == indexed && !watch->full)
    {
        watch->complete |= 1U << (id - 1);
    }
}


/* EN: Publish only copied bytes from the current stop. Temporary identities
 * exist only on the owner stack and disappear before processing control I/O.
 * RU: Опубликовать только копии байтов текущей остановки. Временные номера
 * существуют у владельца и исчезают до обработки команд. */
void fvm_debug_capture_watch(FVM_DebugSnapshot *debug, FVM_Context *context, size_t frames)
{
    static const char partial[] = "debug.watch.partial=1\n";
    Watch watch;
    unsigned int i;
    if (WATCH_TRAILER >= sizeof(debug->snapshot) - debug->length)
    {
        return;
    }
    memset(&watch, 0, sizeof(watch));
    watch.debug = debug;
    watch.partial = frames > FVM_DEBUG_FRAMES_MAX;
    for (i = 0; i < frames && i < FVM_DEBUG_FRAMES_MAX && !watch.full; ++i)
    {
        frame_fields(&watch, context, i);
    }
    for (i = 1; i <= watch.object_count && !watch.full; ++i)
    {
        object_fields(&watch, context, i);
    }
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
