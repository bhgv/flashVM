/* Copyright (c) 2026 bhgv
 * EN: Verify compiler field-name provenance on the same shapes used for calls.
 * RU: Проверка имён полей компилятора по тем же схемам, что и у вызовов.
 */
#include "ref_names.h"
#include "load_profile.h"
#include "call_scope.h"
#include "scalar_record.h"
#include "scalar_verify.h"
#include "flashvm/srecord.h"
#include "flashvm/utf8.h"
#include <string.h>

#define EXPORT_FIXED_BYTES 6U /* Signature and counted site-list length. */
#define FILE_MARKER_BYTES (sizeof(STYXRPC_REF_NAMES_MAGIC) - 1U) /* Exact marker extent. */


/* EN/RU: See ref_names.h. / См. ref_names.h. */
int styxrpc_ref_names_open(StyxRpcRefNames file, StyxRpcRefNames *cursor)
{
    if (!cursor || !file.bytes || file.size <= FILE_MARKER_BYTES || file.size > STYXRPC_REF_NAMES_LIMIT ||
        memcmp(file.bytes, STYXRPC_REF_NAMES_MAGIC, FILE_MARKER_BYTES))
    {
        return 0;
    }
    *cursor = (StyxRpcRefNames){file.bytes + FILE_MARKER_BYTES, file.size - FILE_MARKER_BYTES};
    return 1;
}


/* EN/RU: See ref_names.h. / См. ref_names.h. */
int styxrpc_ref_names_next(StyxRpcRefNames *cursor, StyxRpcRefNamesEntry *entry)
{
    if (!cursor || !entry)
    {
        return -1;
    }
    if (!cursor->size)
    {
        return 0;
    }
    if (!cursor->bytes || cursor->size <= EXPORT_FIXED_BYTES)
    {
        return -1;
    }
    const unsigned char *bytes = cursor->bytes;
    uint32_t signature = 0;
    for (unsigned i = 0; i < 4; ++i)
    {
        signature = signature * UINT32_C(256) + bytes[i];
    }
    size_t sites = (size_t)bytes[4] * 256U + bytes[5];
    const unsigned char *name = bytes + EXPORT_FIXED_BYTES;
    const unsigned char *end = memchr(name, 0, cursor->size - EXPORT_FIXED_BYTES);
    if (!signature || !sites || !end || end == name || (size_t)(end - name) > INTERFACE_NAME_LIMIT ||
        !styxscalar_name_length((const char *)name) || sites > cursor->size - (size_t)(end + 1 - bytes))
    {
        return -1;
    }
    size_t extent = (size_t)(end + 1 - bytes) + sites;
    *entry = (StyxRpcRefNamesEntry){(const char *)name, signature, {end + 1, sites}, {bytes, extent}};
    cursor->bytes += extent;
    cursor->size -= extent;
    return 1;
}


/* EN: Recognize one identifier suitable for a named AS property.
 * RU: Проверить идентификатор, пригодный для именованного свойства AS. */
static int valid_key(const unsigned char *name, size_t size)
{
    for (size_t i = 0; i < size; ++i)
    {
        unsigned ch = name[i];
        if (!(ch >= 128 || (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
              ch == '_' || (i && ch >= '0' && ch <= '9')))
        {
            return 0;
        }
    }
    return fvm_utf8_validate((const char *)name, size, NULL) == FVM_UTF8_OK;
}


/* EN: Consume one position and expose its field keys. Return zero on refusal.
 * RU: Прочитать одну позицию и выдать имена полей. Ноль при отказе. */
static unsigned read_site(StyxRpcRefNames *cursor, unsigned *position,
    const char *fields[STYXRPC_REF_NAMES_FIELDS])
{
    if (cursor->size < 2 || !cursor->bytes[1] || cursor->bytes[1] > STYXRPC_REF_NAMES_FIELDS)
    {
        return 0;
    }
    unsigned count = cursor->bytes[1];
    *position = cursor->bytes[0];
    cursor->bytes += 2;
    cursor->size -= 2;
    for (unsigned i = 0; i < count; ++i)
    {
        const unsigned char *start = cursor->bytes;
        const unsigned char *end = memchr(start, 0, cursor->size);
        if (!end || end == start || (size_t)(end - start) > STYXRPC_REF_NAMES_KEY ||
            !valid_key(start, (size_t)(end - start)))
        {
            return 0;
        }
        fields[i] = (const char *)start;
        for (unsigned prior = 0; prior < i; ++prior)
        {
            if (!strcmp(fields[prior], fields[i]))
            {
                return 0;
            }
        }
        cursor->bytes = end + 1;
        cursor->size -= (size_t)(end + 1 - start);
    }
    return count;
}


/* EN: Match required ref sites and optional value ADTs in exact shape order.
 * RU: Сопоставить обязательные ref и необязательные ADT-значения по порядку схемы. */
static int check_sites(StyxRpcRefNames *cursor, const char *shape, unsigned base)
{
    if (*shape != '(')
    {
        return 0;
    }
    for (const char *type = shape + 1; *type; ++type)
    {
        unsigned expected = base + (unsigned)(type - shape);
        if (cursor->size && cursor->bytes[0] < expected)
        {
            return 0;
        }
        if (*type != 'r' && (!cursor->size || cursor->bytes[0] != expected))
        {
            continue;
        }
        const char *fields[STYXRPC_REF_NAMES_FIELDS];
        unsigned position;
        unsigned count = read_site(cursor, &position, fields);
        if (!count || position != expected || (*type != 'r' && *type != '('))
        {
            return 0;
        }
        const char *child = type + (*type == 'r' ? 2 : 1);
        for (unsigned i = 0; i < count; ++i)
        {
            child = styxshape_end(child);
            if (!child)
            {
                return 0;
            }
        }
        if (*child != (*type == 'r' ? ']' : ')'))
        {
            return 0;
        }
    }
    return 1;
}


/* EN/RU: See ref_names.h. / См. ref_names.h. */
int styxrpc_ref_names_shape(StyxRpcRefNames sites, const char *arguments, const char *result)
{
    return sites.bytes && sites.size && arguments && result && check_sites(&sites, arguments, 0) &&
        check_sites(&sites, result, STYXRPC_REF_NAMES_RESULT) && !sites.size;
}


/* EN: Locate an exact shaped export in the compiled profile, and verify its sites.
 * RU: Найти точный экспорт в скомпилированном профиле и проверить позиции. */
static int check_export(const StyxRpcRefNamesEntry *entry, const void *profile, size_t size)
{
    const unsigned char *cursor = profile;
    while (size)
    {
        FVM_SRecord record;
        size_t used;
        if (fvm_srecord_read(cursor, size, STYX_SHAPED_OFFER_MAX, &record, &used) != FVM_S_OK)
        {
            return 0;
        }
        if (record.tag == STYX_SHAPED_OFFER_TAG || record.tag == STYX_SCOPED_RECORD_OFFER_TAG)
        {
            StyxCallShape shape;
            uint32_t signature;
            char name[INTERFACE_NAME_LIMIT + 1];
            if (styxshapedpayload(record.payload, record.size, name, &signature, &shape) &&
                signature == entry->signature && !strcmp(name, entry->name))
            {
                return styxrpc_ref_names_shape(entry->sites, shape.arguments, shape.result);
            }
        }
        cursor += used;
        size -= used;
    }
    return 0;
}


/* EN/RU: See ref_names.h. / См. ref_names.h. */
int styxrpc_ref_names_profile(StyxRpcRefNames file, const void *profile, size_t size)
{
    StyxRpcRefNames cursor;
    const char *names[STYX_MOUNTED_EXPORT_LIMIT];
    size_t count = 0;
    if (!profile || !size || !styxrpc_ref_names_open(file, &cursor))
    {
        return 0;
    }
    while (cursor.size)
    {
        StyxRpcRefNamesEntry entry;
        if (count == STYX_MOUNTED_EXPORT_LIMIT || styxrpc_ref_names_next(&cursor, &entry) != 1 ||
            !check_export(&entry, profile, size))
        {
            return 0;
        }
        for (size_t i = 0; i < count; ++i)
        {
            if (!strcmp(names[i], entry.name))
            {
                return 0;
            }
        }
        names[count++] = entry.name;
    }
    return 1;
}


/* EN/RU: See ref_names.h. / См. ref_names.h. */
StyxRpcRefNames styxrpc_ref_names_method(StyxRpcRefNames file, const char *name, uint32_t signature)
{
    StyxRpcRefNames cursor;
    StyxRpcRefNamesEntry entry;
    if (name && styxrpc_ref_names_open(file, &cursor))
    {
        while (styxrpc_ref_names_next(&cursor, &entry) == 1)
        {
            if (signature == entry.signature && !strcmp(name, entry.name))
            {
                return entry.sites;
            }
        }
    }
    return (StyxRpcRefNames){0};
}


/* EN/RU: See ref_names.h. / См. ref_names.h. */
unsigned styxrpc_ref_names_site(StyxRpcRefNames sites, unsigned position,
    const char *fields[STYXRPC_REF_NAMES_FIELDS])
{
    if (!sites.bytes || !fields || position >= STYXRPC_REF_NAMES_NONE)
    {
        return 0;
    }
    while (sites.size)
    {
        unsigned current;
        const char *names[STYXRPC_REF_NAMES_FIELDS];
        unsigned count = read_site(&sites, &current, names);
        if (!count || current > position)
        {
            return 0;
        }
        if (current == position)
        {
            memcpy(fields, names, count * sizeof(*fields));
            return count;
        }
    }
    return 0;
}


/* EN/RU: See ref_names.h. / См. ref_names.h. */
int styxrpc_ref_names_same(StyxRpcRefNames sites, unsigned first, unsigned second, size_t width)
{
    if (first == second)
    {
        return 1;
    }
    for (size_t i = 0; i < width; ++i)
    {
        const char *left[STYXRPC_REF_NAMES_FIELDS];
        const char *right[STYXRPC_REF_NAMES_FIELDS];
        unsigned count = styxrpc_ref_names_site(sites, first + (unsigned)i, left);
        if (count != styxrpc_ref_names_site(sites, second + (unsigned)i, right))
        {
            return 0;
        }
        for (unsigned field = 0; field < count; ++field)
        {
            if (strcmp(left[field], right[field]))
            {
                return 0;
            }
        }
    }
    return 1;
}
