/* Copyright (c) 2026 bhgv
 * EN: Validate ZIP directory and locate exact ANE members; the
 * archive itself is never installed, unpacked or executed.
 * RU: Проверить каталог ZIP и найти точные записи
 * ANE; архив не устанавливается, не распаковывается на диск и не исполняется.
 */
#include "ane_archive_private.h"
#include <limits.h>
#include "zlib.h"
#include <stdlib.h>
#include <string.h>

#define ZIP_END 0x06054b50UL /* EOCD signature / Сигнатура конца каталога. */
#define ZIP_CENTRAL 0x02014b50UL /* Central entry signature / Сигнатура записи каталога. */
#define ZIP_LOCAL 0x04034b50UL /* Local entry signature / Сигнатура локальной записи. */
#define ZIP_DATA 0x08074b50UL /* Optional data descriptor signature / Сигнатура описателя данных. */
#define ZIP_END_SIZE 22U /* Fixed EOCD bytes / Размер фиксированной части EOCD. */
#define ZIP_CENTRAL_SIZE 46U /* Fixed central record bytes / Размер записи каталога. */
#define ZIP_LOCAL_SIZE 30U /* Fixed local record bytes / Размер локальной записи. */
#define ZIP_COMMENT_LIMIT 65535U /* ZIP32 16-bit comment limit / Предел комментария ZIP32. */
#define ZIP_U32_MAX 0xffffffffUL /* ZIP64 sentinel / Маркер ZIP64. */

#define ZIP_STREAMED 8UL       /* Trailing CRC and lengths / CRC и размеры в хвосте. */
#define ZIP_DEFLATE 8UL        /* Raw DEFLATE / Поток DEFLATE. */
#define ZIP_ALLOWED 0x080eUL   /* UTF-8, stream and DEFLATE options / Поддержанные флаги. */
#define ZIP_OPTIONS 6UL        /* DEFLATE compression hints / Режимы сжатия. */
#define ZIP_ENTRY_MAX 65535U   /* ZIP64 count marker / Маркер числа записей ZIP64. */
#define ZIP_TRAILER 12U        /* CRC and two sizes / CRC и два размера. */
#define ZIP_SIGNED_TRAILER 16U /* Trailer with signature / Хвост с сигнатурой. */

static const char descriptor_name[] = "META-INF/ANE/extension.xml"; /* Exact ANE path / Точный путь ANE. */


/* EN: Read checked, unaligned ZIP little-endian bytes at p.
 * RU: Прочитать проверенные невыравненные байты ZIP little-endian по p. */
static unsigned long zip16(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8);
}


/* EN: Read four checked little-endian bytes at p.
 * RU: Прочитать четыре проверенных байта little-endian по p. */
static unsigned long zip32(const unsigned char *p)
{
    return zip16(p) | (zip16(p + 2) << 16);
}


/* EN: Check whether count bytes at offset fit into the exclusive end bound.
 * RU: Проверить попадание count байтов с offset до исключающей границы end. */
static int fits(size_t offset, size_t count, size_t end)
{
    return offset <= end && count <= end - offset;
}


/* EN: Locate one EOCD ending at size, including its declared comment. Return
 * zero on missing or ambiguous end records; out is updated only on success.
 * RU: Найти единственный EOCD с концом size, включая объявленный комментарий.
 * При отсутствии или неоднозначности вернуть ноль без изменения out. */
static int find_end(const unsigned char *data, size_t size, size_t *out)
{
    size_t at;
    size_t low;
    size_t found = 0;
    int seen = 0;
    if (size < ZIP_END_SIZE)
    {
        return 0;
    }
    at = size - ZIP_END_SIZE;
    low = at > ZIP_COMMENT_LIMIT ? at - ZIP_COMMENT_LIMIT : 0;
    for (;;)
    {
        if (zip32(data + at) == ZIP_END &&
            zip16(data + at + 20) == size - at - ZIP_END_SIZE)
        {
            if (seen)
            {
                return 0;
            }
            seen = 1;
            found = at;
        }
        if (at == low)
        {
            break;
        }
        --at;
    }
    if (seen)
    {
        *out = found;
    }
    return seen;
}


/* EN: Read central records within [directory,end), requiring one exact path
 * and exact directory framing. Does not verify payloads of other entries.
 * RU: Прочитать записи в [directory,end), требуя один точный путь и точные
 * границы каталога. Содержимое прочих записей не проверяется. */
static FVM_Result find_member(const unsigned char *data, size_t directory,
    size_t end, unsigned long entries, FVM_ANESpan path, const unsigned char **out)
{
    size_t at = directory;
    const unsigned char *found = NULL;
    unsigned long i;
    for (i = 0; i < entries; ++i)
    {
        const unsigned char *record;
        size_t name;
        size_t extra;
        size_t comment;
        size_t length;
        if (!fits(at, ZIP_CENTRAL_SIZE, end))
        {
            return FVM_ERROR;
        }
        record = data + at;
        if (zip32(record) != ZIP_CENTRAL)
        {
            return FVM_ERROR;
        }
        name = (size_t)zip16(record + 28);
        extra = (size_t)zip16(record + 30);
        comment = (size_t)zip16(record + 32);
        length = ZIP_CENTRAL_SIZE + name + extra + comment;
        if (!name || !fits(at, length, end))
        {
            return FVM_ERROR;
        }
        if (name == path.size && !memcmp(record + ZIP_CENTRAL_SIZE, path.data, name))
        {
            if (found)
            {
                return FVM_ERROR;
            }
            found = record;
        }
        at += length;
    }
    if (at != end)
    {
        return FVM_ERROR;
    }
    if (!found)
    {
        return FVM_NOT_FOUND;
    }
    *out = found;
    return FVM_OK;
}


/* EN: For bit-3 ZIP streaming records, validate the trailing 12/16 bytes
 * against central values. Signature is optional. No reads beyond directory.
 * RU: Для потоковой записи ZIP с битом 3 проверить последние 12/16 байтов
 * по центральным значениям. Сигнатура необязательна. Не читать за каталогом. */
static size_t stream_descriptor(const unsigned char *data, size_t at,
    size_t directory, const unsigned char *central)
{
    if (fits(at, ZIP_SIGNED_TRAILER, directory) && zip32(data + at) == ZIP_DATA &&
        zip32(data + at + 4) == zip32(central + 16) &&
        zip32(data + at + 8) == zip32(central + 20) &&
        zip32(data + at + 12) == zip32(central + 24))
    {
        return ZIP_SIGNED_TRAILER;
    }
    return fits(at, ZIP_TRAILER, directory) &&
        zip32(data + at) == zip32(central + 16) &&
        zip32(data + at + 4) == zip32(central + 20) &&
        zip32(data + at + 8) == zip32(central + 24) ? ZIP_TRAILER : 0;
}


/* EN: Locate the selected payload and its local extent. Validate selected ZIP32 headers,
 * sizes, flags, name, optional stream trailer and bounded payload extent.
 * RU: Найти данные и границы выбранной записи. Проверить заголовки ZIP32, размеры,
 * флаги, имя, необязательный потоковый хвост и границы данных. */
static FVM_Result payload(const unsigned char *data, size_t directory,
    const unsigned char *central, int descriptor, ANE_Member *member)
{
    unsigned long flags = zip16(central + 8);
    unsigned long method = zip16(central + 10);
    unsigned long compressed = zip32(central + 20);
    unsigned long plain = zip32(central + 24);
    unsigned long offset = zip32(central + 42);
    const unsigned char *local;
    size_t name;
    size_t extra;
    size_t start;
    if (zip16(central + 34) || compressed == ZIP_U32_MAX ||
        plain == ZIP_U32_MAX || offset == ZIP_U32_MAX)
    {
        return FVM_UNSUPPORTED;
    }
    if ((flags & ~ZIP_ALLOWED) || (method != 0 && method != ZIP_DEFLATE) ||
        (method == 0 && (flags & ZIP_OPTIONS)))
    {
        return FVM_UNSUPPORTED;
    }
    if (!plain || plain > (descriptor ? FVM_ANE_DESCRIPTOR_LIMIT : FVM_ANE_LIBRARY_LIMIT) ||
        compressed > (descriptor ? FVM_ANE_DESCRIPTOR_ENCODED_LIMIT : FVM_ANE_PACKED_LIMIT) ||
        plain >= UINT_MAX || compressed > UINT_MAX)
    {
        return FVM_ERROR;
    }
    if (method == 0 && compressed != plain)
    {
        return FVM_ERROR;
    }
    if (offset > directory || !fits((size_t)offset, ZIP_LOCAL_SIZE, directory))
    {
        return FVM_ERROR;
    }
    local = data + offset;
    if (zip32(local) != ZIP_LOCAL || zip16(local + 6) != flags ||
        zip16(local + 8) != method)
    {
        return FVM_ERROR;
    }
    if (flags & ZIP_STREAMED)
    {
        if ((zip32(local + 14) && zip32(local + 14) != zip32(central + 16)) ||
            (zip32(local + 18) && zip32(local + 18) != compressed) ||
            (zip32(local + 22) && zip32(local + 22) != plain))
        {
            return FVM_ERROR;
        }
    }
    else if (zip32(local + 14) != zip32(central + 16) ||
        zip32(local + 18) != compressed || zip32(local + 22) != plain)
    {
        return FVM_ERROR;
    }
    name = (size_t)zip16(local + 26);
    extra = (size_t)zip16(local + 28);
    start = (size_t)offset + ZIP_LOCAL_SIZE;
    if (!fits(start, name + extra, directory) ||
        name != zip16(central + 28) || memcmp(data + start, central + ZIP_CENTRAL_SIZE, name))
    {
        return FVM_ERROR;
    }
    start += name + extra;
    if (!fits(start, (size_t)compressed, directory))
    {
        return FVM_ERROR;
    }
    member->begin = (size_t)offset;
    member->end = start + (size_t)compressed;
    if (flags & ZIP_STREAMED)
    {
        size_t trailer = stream_descriptor(data, member->end, directory, central);
        if (!trailer)
        {
            return FVM_ERROR;
        }
        member->end += trailer;
    }
    member->data = data + start;
    member->size = (size_t)plain;
    return FVM_OK;
}


/* EN: Inflate one exact raw DEFLATE stream to the unpublished buffer of
 * plain+1 bytes. Require exact input consumption and output length.
 * RU: Распаковать один точный raw DEFLATE в неопубликованный буфер plain+1
 * байтов. Требовать полного расходования входа и точной длины выхода. */
static FVM_Result decode(const unsigned char *input, size_t compressed,
    unsigned char *output, size_t plain)
{
    z_stream stream;
    int status;
    memset(&stream, 0, sizeof(stream));
    status = inflateInit2(&stream, -MAX_WBITS);
    if (status != Z_OK)
    {
        return status == Z_MEM_ERROR ? FVM_OUT_OF_MEMORY : FVM_ERROR;
    }
    stream.next_in = (Bytef *)input;
    stream.avail_in = (uInt)compressed;
    stream.next_out = output;
    stream.avail_out = (uInt)(plain + 1);
    status = inflate(&stream, Z_FINISH);
    if (status == Z_STREAM_END && stream.total_in == compressed &&
        stream.total_out == plain)
    {
        inflateEnd(&stream);
        return FVM_OK;
    }
    inflateEnd(&stream);
    return status == Z_MEM_ERROR ? FVM_OUT_OF_MEMORY : FVM_ERROR;
}


/* EN: Validate one exact path (NULL selects the descriptor) within archive_size
 * bytes. Publish up to capacity bytes as an owned or borrowed member after CRC.
 * RU: Проверить точный путь (NULL выбирает дескриптор) в archive_size байтах.
 * После CRC вернуть до capacity байтов с владением или заимствованием. */
FVM_Result fvm_ane_member(const void *archive, size_t archive_size,
    const char *name, size_t capacity, ANE_Member *out)
{
    ANE_Member member;
    FVM_ANESpan path;
    const unsigned char *data = (const unsigned char *)archive;
    const unsigned char *central = NULL;
    const unsigned char *end;
    size_t end_at;
    unsigned long directory;
    unsigned long directory_size;
    unsigned long entries;
    FVM_Result result;
    path.data = name ? name : descriptor_name;
    path.size = strlen(path.data);
    if (!find_end(data, archive_size, &end_at))
    {
        return FVM_ERROR;
    }
    end = data + end_at;
    entries = zip16(end + 10);
    directory_size = zip32(end + 12);
    directory = zip32(end + 16);
    if (zip16(end + 4) || zip16(end + 6) || zip16(end + 8) != entries ||
        entries == ZIP_ENTRY_MAX || directory == ZIP_U32_MAX ||
        directory_size == ZIP_U32_MAX)
    {
        return FVM_UNSUPPORTED;
    }
    if (directory > end_at || directory_size != end_at - directory)
    {
        return FVM_ERROR;
    }
    result = find_member(data, (size_t)directory, end_at, entries, path, &central);
    if (result != FVM_OK)
    {
        return result;
    }
    result = payload(data, (size_t)directory, central, !name, &member);
    if (result != FVM_OK)
    {
        return result;
    }
    if (capacity < member.size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    member.scratch = NULL;
    if (zip16(central + 10) == ZIP_DEFLATE)
    {
        member.scratch = (unsigned char *)malloc(member.size + 1);
        if (!member.scratch)
        {
            return FVM_OUT_OF_MEMORY;
        }
        result = decode(member.data, (size_t)zip32(central + 20), member.scratch, member.size);
        member.data = member.scratch;
    }
    if (result == FVM_OK &&
        crc32(crc32(0L, Z_NULL, 0), member.data, (uInt)member.size) != zip32(central + 16))
    {
        result = FVM_ERROR;
    }
    if (result != FVM_OK)
    {
        free(member.scratch);
        return result;
    }
    *out = member;
    return FVM_OK;
}


/* EN: Copy the descriptor to output only after full validation. See ane.h
 * for the borrowed archive, capacity and separate byte count.
 * RU: Скопировать дескриптор в output только после проверки. Заимствование
 * архива, ёмкость и отдельный счётчик описаны в ane.h. */
FVM_Result fvm_ane_read_descriptor(const void *archive, size_t archive_size,
    void *output, size_t capacity, size_t *written)
{
    ANE_Member member;
    FVM_Result result;
    if (!archive || !output || !written)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_ane_member(archive, archive_size, NULL, capacity, &member);
    if (result == FVM_OK)
    {
        memmove(output, member.data, member.size);
        *written = member.size;
        free(member.scratch);
    }
    return result;
}
