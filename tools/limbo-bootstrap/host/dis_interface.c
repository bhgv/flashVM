/* Copyright (c) 2026 bhgv
 * EN: Check and traverse bounded Dis interface metadata without executing it.
 * RU: Проверка и обход ограниченных метаданных Dis без исполнения деклараций.
 */
#include "dis_interface.h"
#include <string.h>


/* EN: Read a network-order word from at least four bytes.
 * RU: Прочитать слово в сетевом порядке из четырёх доступных байтов. */
static uint32_t word(const unsigned char *bytes)
{
    return ((uint32_t)bytes[0] << 24) | ((uint32_t)bytes[1] << 16) |
        ((uint32_t)bytes[2] << 8) | bytes[3];
}


/* EN: Validate Unicode scalar encoding, optionally allowing counted NULs in strings.
 * RU: Проверить кодировку скаляров Unicode, разрешая NUL для строк с длиной. */
static int text(const unsigned char *data, size_t size, int counted)
{
    size_t i = 0;
    while (i < size)
    {
        unsigned first = data[i++];
        if (first < 128)
        {
            if (!first && !counted)
            {
                return 0;
            }
            continue;
        }
        unsigned length = first < 224 ? 1 : first < 240 ? 2 : 3;
        if (first < 194 || first > 244 || length > size - i ||
            (first == 224 && data[i] < 160) || (first == 237 && data[i] >= 160) ||
            (first == 240 && data[i] < 144) || (first == 244 && data[i] >= 144))
        {
            return 0;
        }
        for (unsigned j = 0; j < length; ++j)
        {
            if ((data[i++] & 192U) != 128U)
            {
                return 0;
            }
        }
    }
    return 1;
}


/* EN: Check a qualified Limbo identifier without locale-dependent folding.
 * RU: Проверить составное имя Limbo без преобразования регистра по locale. */
static int identifier(const unsigned char *data, size_t length, int qualified)
{
    int initial = 1;
    for (size_t i = 0; i < length; ++i)
    {
        unsigned ch = data[i];
        if (qualified && ch == '.' && !initial)
        {
            initial = 1;
            continue;
        }
        if (!(ch >= 128 || ch == '_' || (ch >= 'A' && ch <= 'Z') ||
            (ch >= 'a' && ch <= 'z') || (!initial && ch >= '0' && ch <= '9')))
        {
            return 0;
        }
        initial = 0;
    }
    return !initial && text(data, length, 0);
}


/* EN: Validate numeric framing; range checking belongs to the typed consumer.
 * RU: Проверить запись числа. Диапазон проверяет типизированный потребитель. */
static int number(const unsigned char *data, size_t length, int real)
{
    if (!length || length > 40)
    {
        return 0;
    }
    size_t i = data[0] == '-' ? 1 : 0;
    size_t start = i;
    while (i < length && data[i] >= '0' && data[i] <= '9')
    {
        ++i;
    }
    if (i == start)
    {
        return 0;
    }
    if (real && i < length && data[i] == '.')
    {
        ++i;
        start = i;
        while (i < length && data[i] >= '0' && data[i] <= '9')
        {
            ++i;
        }
        if (i == start)
        {
            return 0;
        }
    }
    if (real && i < length && (data[i] == 'e' || data[i] == 'E'))
    {
        ++i;
        if (i < length && (data[i] == '+' || data[i] == '-'))
        {
            ++i;
        }
        start = i;
        while (i < length && data[i] >= '0' && data[i] <= '9')
        {
            ++i;
        }
        if (i == start)
        {
            return 0;
        }
    }
    return i == length;
}


/* EN/RU: See dis_interface.h. / См. dis_interface.h. */
int styxrpc_dis_info_tail(const void *tail, size_t size, size_t *extent)
{
    if (!tail || size < STYXRPC_DIS_INFO_TAIL)
    {
        return 0;
    }
    const unsigned char *bytes = (const unsigned char *)tail + size - STYXRPC_DIS_INFO_TAIL;
    if (memcmp(bytes + 4, STYXRPC_DIS_INFO_FOOTER, STYXRPC_DIS_INFO_TAIL - 4))
    {
        return 0;
    }
    uint32_t length = word(bytes);
    if (length < STYXRPC_DIS_INFO_HEADER || length > STYXRPC_DIS_INFO_LIMIT || !extent)
    {
        return -1;
    }
    *extent = length;
    return 1;
}


/* EN/RU: See dis_interface.h. / См. dis_interface.h. */
int styxrpc_dis_info_next(StyxRpcDisBytes *cursor, StyxRpcDisBytes source, StyxRpcDisSymbol *out)
{
    if (!cursor || !out)
    {
        return -1;
    }
    if (!cursor->size)
    {
        return 0;
    }
    const unsigned char *bytes = cursor->data;
    if (!bytes || !source.data || cursor->size < STYXRPC_DIS_SYMBOL_HEADER)
    {
        return -1;
    }
    char kind = bytes[0], type = bytes[1];
    size_t name_size = (size_t)bytes[2] * 256U + bytes[3];
    size_t start = word(bytes + 4), decl_size = word(bytes + 8), value_size = word(bytes + 12);
    size_t room = cursor->size - STYXRPC_DIS_SYMBOL_HEADER;
    if (!kind || !strchr("ctfve", kind) || !name_size || name_size > STYXRPC_DIS_SYMBOL_NAME ||
        name_size > room || value_size > room - name_size || start > source.size ||
        !decl_size || decl_size > source.size - start ||
        (source.data[start] & 192U) == 128U ||
        (start + decl_size < source.size && (source.data[start + decl_size] & 192U) == 128U) ||
        (kind != 'c' && type))
    {
        return -1;
    }
    const unsigned char *name = bytes + STYXRPC_DIS_SYMBOL_HEADER;
    const unsigned char *value = name + name_size;
    if (!identifier(name, name_size, 1) ||
        (type == 's' ? !text(value, value_size, 1) :
            type ? !strchr("ibyf", type) || !number(value, value_size, type == 'f') : value_size != 0))
    {
        return -1;
    }
    *out = (StyxRpcDisSymbol){kind, type, {name, name_size}, {source.data + start, decl_size},
        {value, value_size}};
    cursor->data = value + value_size;
    cursor->size = room - name_size - value_size;
    return 1;
}


/* EN/RU: See dis_interface.h. / См. dis_interface.h. */
int styxrpc_dis_info_parse(const void *input, size_t size, StyxRpcDisInfo *out)
{
    const unsigned char *bytes = input;
    if (!bytes || !out || size < STYXRPC_DIS_INFO_HEADER || size > STYXRPC_DIS_INFO_LIMIT ||
        memcmp(bytes, STYXRPC_DIS_INFO_MAGIC, 4))
    {
        return 0;
    }
    size_t source_size = word(bytes + 4);
    size_t name_size = (size_t)bytes[8] * 256U + bytes[9];
    size_t room = size - STYXRPC_DIS_INFO_HEADER;
    const unsigned char *name = bytes + STYXRPC_DIS_INFO_HEADER;
    if (!name_size || name_size > STYXRPC_DIS_INFO_NAME || name_size > room ||
        !source_size || source_size > room - name_size || !identifier(name, name_size, 0) ||
        !text(name + name_size, source_size, 0))
    {
        return 0;
    }
    const unsigned char *source = name + name_size;
    StyxRpcDisInfo info = {{name, name_size}, {source, source_size},
        {source + source_size, room - name_size - source_size}};
    StyxRpcDisBytes cursor = info.members;
    StyxRpcDisSymbol member;
    size_t count = 0;
    while (cursor.size)
    {
        if (++count > STYXRPC_DIS_SYMBOL_LIMIT || styxrpc_dis_info_next(&cursor, info.source, &member) != 1)
        {
            return 0;
        }
    }
    *out = info;
    return 1;
}


/* EN/RU: See dis_interface.h. / См. dis_interface.h. */
int styxrpc_dis_info_image(const void *image, size_t size, StyxRpcDisInfo *out)
{
    size_t extent;
    int found = styxrpc_dis_info_tail(image, size, &extent);
    if (found <= 0)
    {
        return found;
    }
    return extent <= size - STYXRPC_DIS_INFO_TAIL &&
        styxrpc_dis_info_parse((const unsigned char *)image + size - STYXRPC_DIS_INFO_TAIL - extent,
            extent, out) ? 1 : -1;
}


/* EN/RU: See dis_interface.h. / См. dis_interface.h. */
int styxrpc_dis_info_find(const StyxRpcDisInfo *info, const char *name, size_t length, StyxRpcDisSymbol *out)
{
    if (!info || !name || !length || !out)
    {
        return 0;
    }
    StyxRpcDisBytes cursor = info->members;
    StyxRpcDisSymbol member;
    while (styxrpc_dis_info_next(&cursor, info->source, &member) == 1)
    {
        if (member.name.size == length && !memcmp(member.name.data, name, length))
        {
            *out = member;
            return 1;
        }
    }
    return 0;
}
