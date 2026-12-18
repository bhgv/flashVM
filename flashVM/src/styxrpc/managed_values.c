/* Copyright (c) 2026 bhgv
 * EN: Translate managed by-value records without retaining wire pointers in FlashVM.
 * RU: Перевод управляемых записей по значению без указателей на транспорт в FlashVM.
 */
#include "managed_values.h"
#include "big_limits.h"
#include "channel_private.h"
#include "channel_carrier.h"
#include "styxrpc/named_cell.h"
#include "flashvm/execution.h"
#include "styxrpc/hybrid.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FVM_STYXRPC_SAFE_BIG ((int64_t)FVM_STYXRPC_AS_INTEGER_MAX) /* Bound for returning a big value as Number. */
#define FVM_STYXRPC_INDEX_BYTES 11U /* Decimal index plus NUL on 32-bit unsigned. */


/* EN: Map a scalar schema token to its established record tag.
 * RU: Сопоставить скалярный тип с его действующим тегом. */
static unsigned long integer_tag(char type)
{
    return type == 'i' ? STYXRPC_VALUE_INT : type == 'b' ? STYXRPC_VALUE_BIG : STYXRPC_VALUE_BYTE;
}


/* EN: Verify an exact numeric representation before converting to a signed integer.
 * RU: Проверить точное числовое представление перед преобразованием в целое. */
static int exact_integer(const FVM_Value *value, double low, double high, int64_t *result)
{
    int64_t integral;
    if (value->type != FVM_VALUE_NUMBER || !(value->number >= low && value->number <= high))
    {
        return 0;
    }
    integral = (int64_t)value->number;
    if ((double)integral != value->number)
    {
        return 0;
    }
    *result = integral;
    return 1;
}


/* EN/RU: See managed_values.h. / См. managed_values.h. */
int fvm_styxrpc_read_big(const FVM_Value *value, int64_t *out)
{
    if (value->type == FVM_VALUE_STRING)
    {
        return styxrpc_hybrid_big_parse(value->string, fvm_value_string_size(value), out);
    }
    return exact_integer(value, -(double)FVM_STYXRPC_SAFE_BIG, (double)FVM_STYXRPC_SAFE_BIG, out);
}


/* [GC:] EN/RU: See managed_values.h. / См. managed_values.h. */
FVM_Result fvm_styxrpc_return_big(FVM_Context *context, int64_t number, FVM_Value *out)
{
    char bytes[STYXRPC_HYBRID_BIG_TEXT];
    unsigned short units[STYXRPC_HYBRID_BIG_TEXT];
    size_t size, i;
    if (number >= -FVM_STYXRPC_SAFE_BIG && number <= FVM_STYXRPC_SAFE_BIG)
    {
        fvm_value_number(out, (double)number);
        return FVM_OK;
    }
    size = styxrpc_hybrid_big_format(number, bytes, sizeof(bytes));
    for (i = 0; i < size; ++i)
    {
        units[i] = (unsigned char)bytes[i];
    }
    return size ? fvm_value_string_utf16(context, units, size, out) : FVM_ERROR;
}


/* EN: Encode a checked scalar, string or compound value to the supplied output.
 * RU: Закодировать проверенный скаляр, строку или составное значение в буфер. */
static int encode_value(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs, const char *type,
    unsigned position, const FVM_Value *value, unsigned char *bytes, size_t capacity, size_t *used);


/* EN: Match the declared byte array independently of following shape tokens.
 * RU: Распознать объявленный массив байтов независимо от следующих токенов. */
static int is_byte_array(const char *type)
{
    return !strncmp(type, "a[y]", 4);
}


/* EN: Allow a larger dense byte payload within the same bounded record.
 * RU: Допустить больший плотный массив байтов в той же ограниченной записи. */
static unsigned array_limit(const char *type)
{
    return is_byte_array(type) ? STYXRPC_NAMED_CARRIER_MAX : FVM_STYXRPC_ARRAY_ITEMS;
}


/* [GC:] EN: Snapshot own fields of a named ADT before recursively encoding them.
 * A dense Array of the exact arity is also accepted at this site.
 * RU: Снять собственные поля ADT до рекурсивного кодирования. В этой позиции
 * также допустим плотный Array с точным числом полей. */
static int encode_fields(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs,
    const FVM_Value *value, const char *const *keys, unsigned count, FVM_Value *fields)
{
    unsigned i;
    if (!fvm_styxrpc_ref_snapshot(context, value->object, count, fields))
    {
        if (!fvm_styxrpc_named_snapshot(context, value->object, keys, count, fields))
        {
            return 0;
        }
        ++refs->named_uses;
    }
    for (i = 0; i < count; ++i)
    {
        if (fvm_gc_roots_add(roots, fields + i) != FVM_OK)
        {
            return 0;
        }
    }
    return 1;
}


/* [GC:] EN: Encode a checked collection, tuple or the named fields of a value ADT.
 * RU: Закодировать проверенную коллекцию, кортеж либо именованные поля ADT. */
static int encode_compound(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs, const char *type,
    unsigned position, const FVM_Value *value, unsigned char *bytes, size_t capacity, size_t *used)
{
    FVM_Value length, element;
    FVM_Value fields[STYXRPC_REF_NAMES_FIELDS];
    const char *keys[STYXRPC_REF_NAMES_FIELDS];
    unsigned named = *type == '(' && refs ? styxrpc_ref_names_site(refs->names, position, keys) : 0;
    int packed = is_byte_array(type);
    unsigned long tag = *type == '(' ? STYXRPC_VALUE_TUPLE : packed ? STYXRPC_VALUE_BYTE_ARRAY : STYXRPC_VALUE_ARRAY;
    int64_t count;
    const char *child = type + ((*type == 'a' || *type == 'l') ? 2 : 1);
    unsigned char *body;
    size_t size = 0, placed;
    unsigned i;
    int present, encoded;
    if (value->type != FVM_VALUE_OBJECT)
    {
        return 0;
    }
    if (named)
    {
        if (!encode_fields(context, roots, refs, value, keys, named, fields))
        {
            return 0;
        }
        count = named;
    }
    else if (fvm_object_get(context, value->object, "length", &length) != FVM_OK ||
        !exact_integer(&length, 0, array_limit(type), &count))
    {
        return 0;
    }
    if (*type == 'l' && !count)
    {
        return fvm_srecord_write(STYXRPC_VALUE_NIL, NULL, 0, bytes, capacity, used) == FVM_S_OK;
    }
    body = malloc(capacity ? capacity : 1);
    if (!body)
    {
        return 0;
    }
    for (i = 0; i < (unsigned)count; ++i)
    {
        if (*child == ')')
        {
            break;
        }
        if (named)
        {
            element = fields[i];
        }
        else
        {
            char index[FVM_STYXRPC_INDEX_BYTES];
            sprintf(index, "%u", i);
            if ((!fvm_styxrpc_channel_array(context, value->object) &&
                    (fvm_object_has_own(context, value->object, index, &present) != FVM_OK || !present)) ||
                fvm_object_get(context, value->object, index, &element) != FVM_OK ||
                fvm_gc_roots_add(roots, &element) != FVM_OK)
            {
                break;
            }
        }
        if (packed)
        {
            int64_t byte;
            if (size == capacity || !exact_integer(&element, 0, UINT8_MAX, &byte))
            {
                break;
            }
            body[size++] = (unsigned char)byte;
            continue;
        }
        if (!encode_value(context, roots, refs, child, position + (unsigned)(child - type),
            &element, body + size, capacity - size, &placed))
        {
            break;
        }
        size += placed;
        if (*type == '(')
        {
            child = fvm_styxrpc_type_end(child);
        }
    }
    encoded = i == (unsigned)count && (*type != '(' || *child == ')') &&
        fvm_srecord_write(tag, body, size, bytes, capacity, used) == FVM_S_OK;
    free(body);
    return encoded;
}


/* EN/RU: See declaration above. / См. объявление выше. */
static int encode_value(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs, const char *type,
    unsigned position, const FVM_Value *value, unsigned char *bytes, size_t capacity, size_t *used)
{
    int64_t number;
    if (*type == 'c')
    {
        return refs && refs->encode_channel &&
            refs->encode_channel(context, roots, refs->channel_context, type, value, bytes, capacity, used);
    }
    if (*type == 'r' || *type == 'h')
    {
        return refs && (*type == 'r' || refs->graph) &&
            fvm_styxrpc_ref_encode(context, roots, refs, type, position, value, bytes, capacity, used);
    }
    if ((*type == 's' || *type == 'a' || *type == 'l') && value->type == FVM_VALUE_NULL)
    {
        return fvm_srecord_write(STYXRPC_VALUE_NIL, NULL, 0, bytes, capacity, used) == FVM_S_OK;
    }
    if (*type == 's')
    {
        return value->type == FVM_VALUE_STRING &&
            fvm_srecord_write(STYXRPC_VALUE_STRING, value->string, fvm_value_string_size(value),
                bytes, capacity, used) == FVM_S_OK;
    }
    if (*type == 'f')
    {
        return value->type == FVM_VALUE_NUMBER &&
            styxrpc_value_real(value->number, bytes, capacity, used) == STYXRPC_OK;
    }
    if (is_byte_array(type))
    {
        const unsigned char *body;
        size_t length;
        if (fvm_styxrpc_byte_span(context, value, &body, &length))
        {
            return length <= array_limit(type) &&
                fvm_srecord_write(STYXRPC_VALUE_BYTE_ARRAY, body, length, bytes, capacity, used) == FVM_S_OK;
        }
    }
    if (*type == '(' || *type == 'a' || *type == 'l')
    {
        return encode_compound(context, roots, refs, type, position, value, bytes, capacity, used);
    }
    if (*type == 'b')
    {
        return fvm_styxrpc_read_big(value, &number) &&
            styxrpc_value_integer(STYXRPC_VALUE_BIG, number, bytes, capacity, used) == STYXRPC_OK;
    }
    return exact_integer(value, INT32_MIN, INT32_MAX, &number) &&
        styxrpc_value_integer(integer_tag(*type), number, bytes, capacity, used) == STYXRPC_OK;
}


/* EN/RU: See managed_values.h. / См. managed_values.h. */
int fvm_styxrpc_values_encode_at(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs,
    const char *shape, unsigned position, const FVM_Value *values, unsigned count,
    unsigned char *bytes, size_t capacity, size_t *used)
{
    const char *type = shape + 1;
    size_t size = 0, placed;
    unsigned i;
    for (i = 0; i < count; ++i)
    {
        if (*type == ')' || !encode_value(context, roots, refs, type, position + (unsigned)(type - shape),
            values + i, bytes + size, capacity - size, &placed))
        {
            return 0;
        }
        size += placed;
        type = fvm_styxrpc_type_end(type);
    }
    *used = size;
    return *type == ')';
}


/* [GC:] EN/RU: See managed_values.h. / См. managed_values.h. */
int fvm_styxrpc_values_encode(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs,
    const char *shape, const FVM_Value *values, unsigned count, unsigned char *bytes, size_t capacity, size_t *used)
{
    return fvm_styxrpc_values_encode_at(context, roots, refs, shape, STYXRPC_REF_NAMES_NONE,
        values, count, bytes, capacity, used);
}


/* [GC:] EN/RU: See managed_values.h. / См. managed_values.h. */
FVM_Result fvm_styxrpc_return_text(FVM_Context *context, const char *bytes, size_t size, FVM_Value *value)
{
    FVM_Value borrowed;
    size_t count;
    unsigned short *units = malloc((size ? size : 1) * sizeof(*units));
    FVM_Result status;
    if (!units)
    {
        return FVM_OUT_OF_MEMORY;
    }
    status = fvm_value_string_bytes(&borrowed, bytes, size);
    if (status == FVM_OK)
    {
        status = fvm_value_get_utf16(&borrowed, units, size, &count);
    }
    if (status == FVM_OK)
    {
        status = fvm_value_string_utf16(context, units, count, value);
    }
    free(units);
    return status;
}


/* [GC:] EN: Materialize one tuple or collection as Array, or an ADT as an Object.
 * RU: Собрать кортеж или коллекцию как Array, а ADT как Object. */
static int decode_compound(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs, const char *type,
    unsigned position, FVM_SRecord record, FVM_Value *value)
{
    FVM_SRecord scan = record, child;
    size_t used;
    unsigned count = 0, i;
    const char *shape = type + ((*type == 'a' || *type == 'l') ? 2 : 1);
    FVM_Value *items;
    int ok;
    while (scan.size)
    {
        if (count == array_limit(type) ||
            fvm_srecord_read(scan.payload, scan.size, STYXRPC_MANAGED_LIMIT, &child, &used) != FVM_S_OK)
        {
            return 0;
        }
        ++count;
        scan.payload += used;
        scan.size -= used;
    }
    items = malloc((count ? count : 1) * sizeof(*items));
    if (!items)
    {
        return 0;
    }
    for (i = 0; i < count; ++i)
    {
        if (*shape == ')' || !fvm_styxrpc_value_decode_at(context, roots, refs,
            shape, position + (unsigned)(shape - type), &record, items + i))
        {
            break;
        }
        if (*type == '(')
        {
            shape = fvm_styxrpc_type_end(shape);
        }
    }
    ok = i == count && ((*type == 'a' || *type == 'l') || *shape == ')');
    if (ok)
    {
        const char *keys[STYXRPC_REF_NAMES_FIELDS];
        unsigned named = *type == '(' && refs ? styxrpc_ref_names_site(refs->names, position, keys) : 0;
        if (named)
        {
            ok = named == count && fvm_styxrpc_named_record(context, roots, keys, count, items, value);
            if (ok)
            {
                ++refs->named_uses;
            }
        }
        else
        {
            ok = fvm_exec_literal_array(context, count, items, value) == FVM_OK;
        }
    }
    free(items);
    return ok;
}


/* [GC:] EN/RU: See managed_values.h. / См. managed_values.h. */
int fvm_styxrpc_value_decode_at(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs,
    const char *type, unsigned position, FVM_SRecord *cursor, FVM_Value *value)
{
    FVM_SRecord node;
    int64_t integer;
    const unsigned char *bytes = cursor->payload;
    size_t used;
    if (fvm_srecord_read(cursor->payload, cursor->size, STYXRPC_MANAGED_LIMIT, &node, &used) != FVM_S_OK)
    {
        return 0;
    }
    cursor->payload += used;
    cursor->size -= used;
    if (*type == 'c')
    {
        return refs && refs->decode_channel &&
            refs->decode_channel(context, roots, refs->channel_context, type, position, &node, value);
    }
    if (*type == 'r' || *type == 'h')
    {
        return refs && (*type == 'r' || refs->graph) &&
            fvm_styxrpc_ref_decode(context, roots, refs, type, position, &node, value);
    }
    if (node.tag == STYXRPC_VALUE_NIL && !node.size && (*type == 's' || (*type == 'a' || *type == 'l')))
    {
        fvm_value_undefined(value);
        value->type = FVM_VALUE_NULL;
        return 1;
    }
    if (*type == 's')
    {
        return node.tag == STYXRPC_VALUE_STRING &&
            fvm_styxrpc_return_text(context, (const char *)node.payload, node.size, value) == FVM_OK &&
            fvm_gc_roots_add(roots, value) == FVM_OK;
    }
    if (is_byte_array(type))
    {
        return node.tag == STYXRPC_VALUE_BYTE_ARRAY && node.size <= array_limit(type) &&
            fvm_styxrpc_byte_value(context, node.payload, node.size, value) == FVM_OK &&
            fvm_gc_roots_add(roots, value) == FVM_OK;
    }
    if (*type == '(' || *type == 'a' || *type == 'l')
    {
        return (*type != 'l' || node.size) &&
            node.tag == (*type == '(' ? STYXRPC_VALUE_TUPLE : STYXRPC_VALUE_ARRAY) &&
            decode_compound(context, roots, refs, type, position, node, value) && fvm_gc_roots_add(roots, value) == FVM_OK;
    }
    if (*type == 'f')
    {
        double number;
        if (styxrpc_value_get_real(bytes, used, &number) != STYXRPC_OK)
        {
            return 0;
        }
        fvm_value_number(value, number);
        return 1;
    }
    if (styxrpc_value_get_integer(integer_tag(*type), bytes, used, &integer) != STYXRPC_OK)
    {
        return 0;
    }
    if (*type == 'b')
    {
        return fvm_styxrpc_return_big(context, integer, value) == FVM_OK &&
            (value->type != FVM_VALUE_STRING || fvm_gc_roots_add(roots, value) == FVM_OK);
    }
    fvm_value_number(value, (double)integer);
    return 1;
}


/* [GC:] EN/RU: See managed_values.h. / См. managed_values.h. */
int fvm_styxrpc_values_decode_at(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs,
    const char *shape, unsigned position, const FVM_SRecord *record, FVM_Value *values,
    unsigned capacity, unsigned *count)
{
    const char *type = shape + 1;
    FVM_SRecord cursor = *record;
    unsigned i = 0;
    while (*type != ')')
    {
        if (i == capacity || !fvm_styxrpc_value_decode_at(context, roots, refs, type,
            position + (unsigned)(type - shape), &cursor, values + i))
        {
            return 0;
        }
        ++i;
        type = fvm_styxrpc_type_end(type);
    }
    *count = i;
    return cursor.size == 0;
}



/* [GC:] EN/RU: See managed_values.h. / См. managed_values.h. */
int fvm_styxrpc_values_decode(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs,
    const char *shape, const FVM_SRecord *record, FVM_Value *values, unsigned capacity, unsigned *count)
{
    return fvm_styxrpc_values_decode_at(context, roots, refs, shape, STYXRPC_REF_NAMES_NONE,
        record, values, capacity, count);
}
