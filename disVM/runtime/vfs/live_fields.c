/* Copyright (c) 2026 bhgv
 * [GC:] EN: Pin a caller's ADTs and service exact field operations during the call.
 * RU: Удерживать ADT владельца и обслуживать обращения к точным полям во время вызова.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "kernel.h"
#include "live_fields.h"
#include "disvm/managed_reference.h"
#include "disvm/refcount.h"
#include "managed_owner.h"
#include "managed_ref.h"
#include "channel_value.h"
#include "walk_boot.h"
#include <stdlib.h>
#include <string.h>

typedef struct LiveFieldOwner
{
    void *object; /* Borrowed original, pinned by root for every operation. */
    unsigned char key[STYX_CHANNEL_FIELD_KEY_SIZE]; /* Private published capability. */
    DVM_OwnerTransfer root; /* Owned managed root, released on rollback or call end. */
    DVM_LiveFieldLayout layout; /* Immutable field offsets and types. */
    char shape[STYX_SHAPE_MAX + 1]; /* Canonical ADT type bound to this key. */
} LiveFieldOwner;

struct DVM_LiveFields
{
    size_t count; /* Live entries in publication order. */
    size_t capacity; /* Allocated entries, never more than STYX_CALL_REF_KEYS. */
    LiveFieldOwner *entries; /* Accessed only on the active owner of this table. */
};


/* EN: Return the exact scalar tag, or zero for a type without a field codec.
 * RU: Вернуть точный тег скаляра либо ноль для неподдерживаемого поля. */
static unsigned long field_tag(char kind)
{
    switch (kind)
    {
    case 'y': return STYX_CALL_BYTE_TAG;
    case 'i': return STYX_CALL_INT_TAG;
    case 'b': return STYX_CALL_BIG_TAG;
    case 'f': return STYX_CALL_REAL_TAG;
    default: return 0;
    }
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
int dvm_live_field_layout(const char *shape, DVM_LiveFieldLayout *layout)
{
    DVM_LiveFieldLayout result = {0};
    char fields[STYX_SHAPE_MAX + 1];
    if (!styxmanaged_result_ref_fields(shape, fields) || !styxmanaged_layout(fields, &result.frame) ||
        !result.frame.count)
    {
        return 0;
    }

    size_t slot = 0;
    for (const char *field = fields; *field; field++)
    {
        if (*field == '(' || *field == ')')
        {
            continue;
        }
        if ((!field_tag(*field) && *field != 's') || slot == result.frame.count)
        {
            return 0;
        }
        result.kind[slot++] = *field;
    }
    if (slot != result.frame.count)
    {
        return 0;
    }
    *layout = result;
    return 1;
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
int dvm_live_fields_enable(DVM_CallChannels *channels, DVM_ChannelBus *bus)
{
    for (size_t i = 0; i < channels->count; i++)
    {
        if (strchr(channels->schemas[i].shape, 'r'))
        {
            channels->live_fields = calloc(1, sizeof(DVM_LiveFields));
            if (!channels->live_fields)
            {
                return 0;
            }
            dvm_channel_bus_allow_live_fields(bus);
            break;
        }
    }
    return 1;
}


/* EN: Match the declared complete type to an already admitted key.
 * RU: Сверить полную схему объявленного типа с уже выданным ключом. */
static int same_shape(const char *stored, const char *type, size_t length)
{
    return strlen(stored) == length && !memcmp(stored, type, length);
}


/* EN: Resolve a published opaque key inside its exact owner table.
 * RU: Найти опубликованный непрозрачный ключ в точной таблице владельца. */
static const LiveFieldOwner *lookup_key(const DVM_LiveFields *fields, const unsigned char *key)
{
    for (size_t i = 0; fields && i < fields->count; i++)
    {
        if (!memcmp(fields->entries[i].key, key, STYX_CHANNEL_FIELD_KEY_SIZE))
        {
            return &fields->entries[i];
        }
    }
    return NULL;
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
int dvm_live_fields_export(DVM_LiveFields *fields, void *object, const char *shape,
    unsigned char key[STYX_CHANNEL_FIELD_KEY_SIZE])
{
    const char *end = styxshape_end(shape);
    if (!end || end - shape > STYX_SHAPE_MAX)
    {
        return 0;
    }
    size_t extent = (size_t)(end - shape);
    for (size_t i = 0; i < fields->count; i++)
    {
        if (fields->entries[i].object == object)
        {
            if (!same_shape(fields->entries[i].shape, shape, extent))
            {
                return 0;
            }
            memcpy(key, fields->entries[i].key, STYX_CHANNEL_FIELD_KEY_SIZE);
            return 1;
        }
    }
    if (fields->count == STYX_CALL_REF_KEYS)
    {
        return 0;
    }

    if (fields->count == fields->capacity)
    {
        size_t capacity = fields->capacity ? 2 * fields->capacity : STYX_CALL_VALUES;
        if (capacity > STYX_CALL_REF_KEYS)
        {
            capacity = STYX_CALL_REF_KEYS;
        }
        LiveFieldOwner *entries = realloc(fields->entries, capacity * sizeof(*entries));
        if (!entries)
        {
            return 0;
        }
        fields->entries = entries;
        fields->capacity = capacity;
    }

    static const unsigned char empty[STYX_CHANNEL_FIELD_KEY_SIZE]; /* Leave the absent identity unissued. */
    LiveFieldOwner entry = {.object = object};
    if (!dvm_live_field_layout(shape, &entry.layout) || !dvm_vfs_entropy(entry.key, sizeof(entry.key)) ||
        !memcmp(entry.key, empty, sizeof(entry.key)) || lookup_key(fields, entry.key) ||
        !dvm_managed_owner_capture(object, &entry.root))
    {
        return 0;
    }
    memcpy(entry.shape, shape, extent);
    fields->entries[fields->count++] = entry;
    memcpy(key, entry.key, sizeof(entry.key));
    return 1;
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
size_t dvm_live_fields_count(const DVM_LiveFields *fields)
{
    return fields ? fields->count : 0;
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
void dvm_live_fields_truncate(DVM_LiveFields *fields, size_t count)
{
    while (fields && fields->count > count)
    {
        LiveFieldOwner *entry = &fields->entries[--fields->count];
        entry->root.ops->drop(entry->root.object);
        *entry = (LiveFieldOwner){0};
    }
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
void dvm_live_fields_destroy(DVM_LiveFields *fields)
{
    if (fields)
    {
        dvm_live_fields_truncate(fields, 0);
        free(fields->entries);
        free(fields);
    }
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
void *dvm_live_fields_original(const DVM_LiveFields *fields, const char *shape,
    const unsigned char key[STYX_CHANNEL_FIELD_KEY_SIZE])
{
    const char *end = styxshape_end(shape);
    const LiveFieldOwner *entry = lookup_key(fields, key);
    if (!end || !entry)
    {
        return NULL;
    }
    void *object = entry->object;
    return same_shape(entry->shape, shape, (size_t)(end - shape)) &&
        dvm_refcount_retain_u(&D2H(object)->ref) == DVM_REFCOUNT_LIVE ? object : NULL;
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
int dvm_live_field_encode(char kind, const void *slot, void *bytes, size_t capacity, size_t *used)
{
    unsigned long tag = field_tag(kind);
    int64_t bits;
    if (!tag)
    {
        return 0;
    }
    if (kind == 'y')
    {
        bits = *(const unsigned char *)slot;
    }
    else
    {
        memcpy(&bits, slot, sizeof(bits));
    }
    return (kind != 'i' || (bits >= INT32_MIN && bits <= INT32_MAX)) &&
        styxscalarwrite(tag, STYX_SCALAR_VALUE, bits, bytes, capacity, used);
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
int dvm_live_field_decode(char kind, const void *bytes, size_t size, void *slot)
{
    unsigned long tag = field_tag(kind);
    int64_t bits;
    StyxScalarKind value;
    if (!tag || !styxscalarread(tag, bytes, size, &value, &bits) || value != STYX_SCALAR_VALUE ||
        (kind == 'i' && (bits < INT32_MIN || bits > INT32_MAX)) ||
        (kind == 'y' && (bits < 0 || bits > UINT8_MAX)))
    {
        return 0;
    }
    if (kind == 'y')
    {
        *(unsigned char *)slot = (unsigned char)bits;
    }
    else
    {
        memcpy(slot, &bits, sizeof(bits));
    }
    return 1;
}


/* EN: Check the complete bounded string record, including the nil representation.
 * RU: Проверить полную строковую запись с ограничением длины и представлением nil. */
static int live_string_record(const void *bytes, size_t size)
{
    FVM_SRecord record;
    size_t used;
    return fvm_srecord_read(bytes, size, STYX_LIVE_STRING_FRAME, &record, &used) == FVM_S_OK &&
        used == size && record.size <= STYX_LIVE_STRING_LIMIT &&
        (record.tag == STYX_MANAGED_STRING_TAG || (record.tag == STYX_MANAGED_NIL_TAG && !record.size));
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
int dvm_live_string_snapshot(const void *slot, DVM_StyxValueFrame *frame)
{
    return dvm_channel_value_empty("(s)", frame) && dvm_styx_value_snapshot(slot, frame) && dvm_channel_value_root(frame);
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
int dvm_live_string_decode(const void *bytes, size_t size, DVM_StyxValueFrame *frame)
{
    DVM_StyxRefTable refs = {0};
    return live_string_record(bytes, size) && dvm_styx_result_fields_read(&refs, "(s)", bytes, size, frame);
}


/* [GC:] EN: Encode the borrowed rooted string inside the VM exception boundary.
 * RU: Кодировать заимствованную укоренённую строку внутри границы исключений VM. */
typedef struct StringEncode
{
    const DVM_StyxValueFrame *frame; /* Borrowed rooted source spelling. */
    void *bytes; /* Borrowed destination capacity bytes. */
    size_t capacity; /* Extent of the destination. */
    size_t *used; /* Output extent on success. */
} StringEncode;


/* EN: Run the common managed codec on the pinned string in staged storage.
 * RU: Запустить общий кодек с закреплённой строкой во временном буфере. */
static int encode_string(void *opaque)
{
    StringEncode *encode = opaque;
    void *value;
    memcpy(&value, encode->frame->words, sizeof(value));
    return dvm_styx_managed_write("s", value, encode->bytes, encode->capacity, encode->used);
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
int dvm_live_string_encode(const DVM_StyxValueFrame *frame, void *bytes, size_t capacity, size_t *used)
{
    StringEncode encode = {frame, bytes, capacity, used};
    return kprotect(encode_string, &encode) && live_string_record(bytes, *used);
}


/* [GC:] EN: Move one string using the ordinary guard and rooted frame transfer.
 * RU: Перенести строку под обычной блокировкой через кадр с корнем. */
static int access_string(const DVM_ChannelOperation *operation, void *slot, void *reply, size_t *size)
{
    DVM_StyxValueFrame frame = {0};
    int valid;
    if (operation->live_write)
    {
        const DVM_ChannelChoice *value = &operation->choices[0];
        valid = !operation->live_compare &&
            dvm_live_string_decode(operation->bytes + value->offset, value->size, &frame) &&
            dvm_styx_value_frame_move(&frame, slot, sizeof(void *));
    }
    else
    {
        valid = dvm_live_string_snapshot(slot, &frame) &&
            dvm_live_string_encode(&frame, reply, DVM_LIVE_FIELD_RECORD_CAPACITY, size);
    }
    dvm_styx_value_frame_clear(&frame);
    return valid;
}


/* EN: Validate the replacement and optional expected value before taking the field guard.
 * RU: Проверить новое и необязательное ожидаемое значение до блокировки поля. */
static int decode_write(char kind, const DVM_ChannelOperation *operation, void *expected, void *replacement)
{
    const DVM_ChannelChoice *value = &operation->choices[0];
    const unsigned char *bytes = operation->bytes + value->offset;
    size_t remaining = value->size;
    if (operation->live_compare)
    {
        FVM_SRecord record;
        size_t used;
        if (fvm_srecord_read(bytes, remaining, STYX_SCALAR_RECORD_CAPACITY, &record, &used) != FVM_S_OK ||
            !dvm_live_field_decode(kind, bytes, used, expected))
        {
            return 0;
        }
        bytes += used;
        remaining -= used;
    }
    return dvm_live_field_decode(kind, bytes, remaining, replacement);
}


/* EN: Read or change an exact field under the same guard domain as its owner.
 * A conditional update compares and commits within the single guarded range.
 * RU: Прочитать или записать поле под той же блокировкой, что у владельца.
 * Условное обновление сверяет и меняет значение под одной блокировкой. */
static DVM_LiveFieldResult access_field(const LiveFieldOwner *entry, const DVM_ChannelOperation *operation,
    void *reply, size_t *size)
{
    unsigned ordinal = operation->live_slot;
    if (ordinal >= entry->layout.frame.count)
    {
        return DVM_LIVE_FIELD_FAILED;
    }
    const char kind = entry->layout.kind[ordinal];
    const size_t width = entry->layout.frame.width[ordinal];
    unsigned char *field = (unsigned char *)entry->object + entry->layout.frame.offset[ordinal];
    if (kind == 's')
    {
        return access_string(operation, field, reply, size) ? DVM_LIVE_FIELD_OK : DVM_LIVE_FIELD_FAILED;
    }
    uint64_t scalar = 0, expected = 0;
    int write = operation->live_write;
    if (write && !decode_write(kind, operation, &expected, &scalar))
    {
        return DVM_LIVE_FIELD_FAILED;
    }
    DVM_RangeAccess access = {0};
    DVM_CellResult claim = dvm_managed_ranges_begin(write ? NULL : field, write ? 0 : width,
        write ? field : NULL, write ? width : 0, &access);
    if (claim != DVM_CELL_ACQUIRED)
    {
        return claim == DVM_CELL_BUSY ? DVM_LIVE_FIELD_BUSY : DVM_LIVE_FIELD_FAILED;
    }

    int conflict = operation->live_compare && memcmp(field, &expected, width);
    if (!write)
    {
        memcpy(&scalar, field, width);
    }
    else if (!conflict)
    {
        memcpy(field, &scalar, width);
    }
    if (!dvm_range_access_end(&access))
    {
        abort();
    }
    if (conflict)
    {
        return DVM_LIVE_FIELD_CONFLICT;
    }
    return (write || dvm_live_field_encode(kind, &scalar, reply, DVM_LIVE_FIELD_RECORD_CAPACITY, size)) ?
        DVM_LIVE_FIELD_OK : DVM_LIVE_FIELD_FAILED;
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
void dvm_live_fields_progress(DVM_LiveFields *fields, DVM_ChannelBus *bus, const DVM_ChannelOperation *operation)
{
    if (!dvm_channel_bus_pending(bus, operation->sequence))
    {
        return;
    }
    unsigned char reply[DVM_LIVE_FIELD_RECORD_CAPACITY];
    size_t used = 0;
    const LiveFieldOwner *entry = lookup_key(fields, operation->live_key);
    DVM_LiveFieldResult result = entry ? access_field(entry, operation, reply, &used) : DVM_LIVE_FIELD_FAILED;
    if (result != DVM_LIVE_FIELD_BUSY)
    {
        dvm_channel_bus_finish(bus, operation, result != DVM_LIVE_FIELD_FAILED, 0,
            result == DVM_LIVE_FIELD_CONFLICT ? 0 : 1, reply, used);
    }
}
