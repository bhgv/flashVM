/* Copyright (c) 2026 bhgv
 * EN: Bounds-checked native continuation encoding. Only value bytes use the ABI tag.
 * RU: Кодирование продолжения с проверкой границ. Только байты значений зависят от ABI.
 */
#include "lib9.h"
#include "interp.h"
#include "state.h"
#include <stdlib.h>
#include <string.h>

/* EN/RU: See state.h. / См. state.h. */
uint32_t dvm_migration_abi(void)
{
    uint16_t endian = 1;
    return sizeof(WORD) == 8 && sizeof(void *) == 8 && sizeof(REAL) == 8 && sizeof(Rune) == 4 &&
        *(const unsigned char *)&endian == 1 ? 1 : 0;
}


/* EN/RU: See state.h. / См. state.h. */
int dvm_migration_append(MigrationBytes *buffer, const void *data, size_t size)
{
    if (size > SIZE_MAX - buffer->size)
    {
        return 0;
    }
    size_t end = buffer->size + size;
    if (end > buffer->capacity)
    {
        size_t capacity = buffer->capacity;
        capacity = capacity <= SIZE_MAX / 2 ? capacity * 2 : SIZE_MAX;
        capacity = capacity < 256 ? 256 : capacity;
        capacity = capacity < end ? end : capacity;
        void *bytes = realloc(buffer->data, capacity);
        if (!bytes)
        {
            return 0;
        }
        buffer->data = bytes;
        buffer->capacity = capacity;
    }
    if (size)
    {
        memcpy(buffer->data + buffer->size, data, size);
    }
    buffer->size = end;
    return 1;
}


/* EN/RU: See state.h. / См. state.h. */
int dvm_migration_put(MigrationBytes *buffer, uint32_t value)
{
    unsigned char bytes[4] = {value, value >> 8, value >> 16, value >> 24};
    return dvm_migration_append(buffer, bytes, sizeof(bytes));
}


/* EN/RU: See state.h. / См. state.h. */
const unsigned char *dvm_migration_take(MigrationRead *cursor, size_t size)
{
    if (size > cursor->size)
    {
        return NULL;
    }
    const unsigned char *result = cursor->data;
    cursor->size -= size;
    cursor->data += size;
    return result;
}


/* EN/RU: See state.h. / См. state.h. */
int dvm_migration_get(MigrationRead *cursor, uint32_t *value)
{
    const unsigned char *bytes = dvm_migration_take(cursor, 4);
    if (!bytes)
    {
        return 0;
    }
    *value = bytes[0] | (uint32_t)bytes[1] << 8 | (uint32_t)bytes[2] << 16 | (uint32_t)bytes[3] << 24;
    return 1;
}


/* EN/RU: See state.h. / См. state.h. */
int dvm_migration_mapped(const Type *type, size_t offset)
{
    size_t slot = offset / sizeof(void *);
    return type && !(offset % sizeof(void *)) && slot / 8 < (size_t)type->np &&
        (type->map[slot / 8] & (0x80U >> (slot % 8)));
}
