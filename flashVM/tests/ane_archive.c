/* Copyright (c) 2026 bhgv
 * EN: Construct original ZIP32 ANE metadata in memory, test exact decoding,
 * directory/header inconsistencies, and output preservation on rejection.
 * RU: Создать собственные метаданные ZIP32 ANE в памяти, проверить декодирование,
 * ошибки каталога/заголовков и сохранение выходов при отказе.
 */
#include "flashvm/ane.h"
#include "zlib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char name[] = "META-INF/ANE/extension.xml"; /* Canonical path / Канонический путь. */
static const char xml[] = "<extension xmlns=\"http://ns.adobe.com/air/extension/3.5\"><id>org.flashvm.test</id><versionNumber>1.0</versionNumber><platforms><platform name=\"default\"><applicationDeployment/></platform></platforms></extension>"; /* Original bytes / Собственный XML. */
static unsigned char archive[FVM_ANE_DESCRIPTOR_LIMIT + 4096]; /* Generated ZIP / Сгенерированный ZIP. */
static unsigned char plain[FVM_ANE_DESCRIPTOR_LIMIT + 1]; /* Boundary input / Вход на границе. */
static unsigned char output[FVM_ANE_DESCRIPTOR_LIMIT + 1]; /* Tested buffer / Проверяемый буфер. */
static size_t directory; /* Central position / Позиция каталога. */
static size_t end_at; /* EOCD position / Позиция EOCD. */


/* EN: Write a little-endian 16-bit value to the fixture at offset.
 * RU: Записать 16-битное значение little-endian в образец по offset. */
static void put16(size_t offset, unsigned long value)
{
    archive[offset] = (unsigned char)value;
    archive[offset + 1] = (unsigned char)(value >> 8);
}


/* EN: Write a little-endian 32-bit value to the fixture at offset.
 * RU: Записать 32-битное значение little-endian в образец по offset. */
static void put32(size_t offset, unsigned long value)
{
    put16(offset, value);
    put16(offset + 2, value >> 16);
}


/* EN: Build one ZIP entry from bytes of length; method 0 or 8, optional
 * streaming trailer and duplicate directory entry. Return exact archive size.
 * RU: Создать запись ZIP из bytes длиной length; метод 0 или 8, необязательный
 * потоковый хвост и повторная запись каталога. Вернуть точный размер архива. */
static size_t build(const unsigned char *bytes, size_t length, int method,
    int stream, int duplicate)
{
    size_t start = 30 + sizeof(name) - 1;
    size_t packed = length;
    size_t central_size = 46 + sizeof(name) - 1;
    unsigned long crc = crc32(crc32(0, Z_NULL, 0), bytes, (uInt)length);
    memset(archive, 0, sizeof(archive));
    memcpy(archive + 30, name, sizeof(name) - 1);
    if (method == 8)
    {
        z_stream z;
        int result;
        memset(&z, 0, sizeof(z));
        if (deflateInit2(&z, Z_DEFAULT_COMPRESSION, Z_DEFLATED,
            -MAX_WBITS, 8, Z_DEFAULT_STRATEGY) != Z_OK)
        {
            return 0;
        }
        z.next_in = (Bytef *)bytes;
        z.avail_in = (uInt)length;
        z.next_out = archive + start;
        z.avail_out = (uInt)(sizeof(archive) - start - 1024);
        result = deflate(&z, Z_FINISH);
        packed = z.total_out;
        deflateEnd(&z);
        if (result != Z_STREAM_END)
        {
            return 0;
        }
    }
    else
    {
        memcpy(archive + start, bytes, length);
    }
    put32(0, 0x04034b50UL);
    put16(4, 20);
    put16(6, stream ? 8 : 0);
    put16(8, method);
    put16(26, sizeof(name) - 1);
    directory = start + packed;
    if (stream)
    {
        put32(directory, 0x08074b50UL);
        put32(directory + 4, crc);
        put32(directory + 8, packed);
        put32(directory + 12, length);
        directory += 16;
    }
    else
    {
        put32(14, crc);
        put32(18, packed);
        put32(22, length);
    }
    put32(directory, 0x02014b50UL);
    put16(directory + 4, 20);
    put16(directory + 6, 20);
    put16(directory + 8, stream ? 8 : 0);
    put16(directory + 10, method);
    put32(directory + 16, crc);
    put32(directory + 20, packed);
    put32(directory + 24, length);
    put16(directory + 28, sizeof(name) - 1);
    memcpy(archive + directory + 46, name, sizeof(name) - 1);
    if (duplicate)
    {
        memcpy(archive + directory + central_size, archive + directory, central_size);
        central_size *= 2;
    }
    end_at = directory + central_size;
    put32(end_at, 0x06054b50UL);
    put16(end_at + 8, duplicate ? 2 : 1);
    put16(end_at + 10, duplicate ? 2 : 1);
    put32(end_at + 12, central_size);
    put32(end_at + 16, directory);
    return end_at + 22;
}


/* EN: Require status and unchanged output on errors; compare expected bytes
 * on success, including no extra terminator. label names the case.
 * RU: Проверить статус и неизменность выходов при ошибке; при успехе сравнить
 * ожидаемые байты без дополнительного нуля. label обозначает сценарий. */
static int check(const char *label, size_t size, size_t capacity,
    FVM_Result expected, const void *bytes, size_t length)
{
    size_t written = 1234567;
    size_t i;
    FVM_Result result;
    memset(output, 0xa5, sizeof(output));
    result = fvm_ane_read_descriptor(archive, size, output, capacity, &written);
    if (result != expected ||
        (result == FVM_OK && (written != length || memcmp(output, bytes, length))) ||
        (result != FVM_OK && written != 1234567))
    {
        fprintf(stderr, "%s: result %d expected %d, written %lu\n",
            label, (int)result, (int)expected, (unsigned long)written);
        return 0;
    }
    for (i = result == FVM_OK ? length : 0; i < sizeof(output); ++i)
    {
        if (output[i] != 0xa5)
        {
            fprintf(stderr, "%s: unintended output mutation\n", label);
            return 0;
        }
    }
    return 1;
}


/* EN: Exercise both methods, stream trailer, malformed input, caps and duplicates.
 * Return zero only after all checks succeed.
 * RU: Проверить оба метода, потоковый хвост, ошибки, пределы и дубликаты.
 * Вернуть ноль только после всех успешных проверок. */
int main(void)
{
    size_t size;
    size_t length = sizeof(xml) - 1;
    size_t i;
    int ok = 1;
    FVM_ANEInfo metadata;
    size = build((const unsigned char *)xml, length, 0, 0, 0);
    if (!size)
    {
        return 1;
    }
    ok = check("stored", size, length, FVM_OK, xml, length) && ok;
    metadata.struct_size = sizeof(metadata);
    if (fvm_ane_select_platform((const char *)output, length, "default", 7,
        &metadata) != FVM_OK || metadata.deployment != FVM_ANE_APPLICATION ||
        metadata.id.size != 16 || memcmp(metadata.id.data, "org.flashvm.test", 16))
    {
        fputs("archive-to-metadata selection failed\n", stderr);
        return 1;
    }
    ok = check("short output", size, length - 1, FVM_INVALID_ARGUMENT, NULL, 0) && ok;
    ok = check("missing last byte", size - 1, length, FVM_ERROR, NULL, 0) && ok;
    for (i = 0; i < 30; ++i)
    {
        ok = check("short archive", i, length, FVM_ERROR, NULL, 0) && ok;
    }
    archive[30 + sizeof(name) - 1] ^= 1;
    ok = check("wrong CRC", size, length, FVM_ERROR, NULL, 0) && ok;
    size = build((const unsigned char *)xml, length, 0, 0, 0);
    archive[30] = 'm';
    ok = check("local name mismatch", size, length, FVM_ERROR, NULL, 0) && ok;
    archive[directory + 46] = 'm';
    ok = check("wrong case", size, length, FVM_NOT_FOUND, NULL, 0) && ok;
    size = build((const unsigned char *)xml, length, 0, 0, 0);
    put16(directory + 8, 1);
    ok = check("encrypted", size, length, FVM_UNSUPPORTED, NULL, 0) && ok;
    put16(directory + 8, 0);
    put32(directory + 42, 0xffffffffUL);
    ok = check("ZIP64 entry", size, length, FVM_UNSUPPORTED, NULL, 0) && ok;
    size = build((const unsigned char *)xml, length, 0, 0, 0);
    put32(directory + 20, FVM_ANE_DESCRIPTOR_ENCODED_LIMIT + 1);
    ok = check("encoded budget", size, length, FVM_ERROR, NULL, 0) && ok;
    put32(directory + 20, length);
    put32(end_at + 12, 1);
    ok = check("central extent", size, length, FVM_ERROR, NULL, 0) && ok;
    put16(end_at + 4, 1);
    ok = check("multi-disk", size, length, FVM_UNSUPPORTED, NULL, 0) && ok;
    size = build((const unsigned char *)xml, length, 0, 0, 1);
    ok = check("duplicate", size, length, FVM_ERROR, NULL, 0) && ok;
    size = build((const unsigned char *)xml, length, 8, 0, 0);
    if (!size)
    {
        return 1;
    }
    ok = check("deflate", size, length, FVM_OK, xml, length) && ok;
    put16(end_at + 20, 2);
    archive[size] = 'o';
    archive[size + 1] = 'k';
    ok = check("comment", size + 2, length, FVM_OK, xml, length) && ok;
    put16(end_at + 20, 0);
    put32(directory + 24, length - 1);
    put32(22, length - 1);
    ok = check("deflate output overflow", size, length, FVM_ERROR, NULL, 0) && ok;
    size = build((const unsigned char *)xml, length, 8, 1, 0);
    ok = check("stream deflate", size, length, FVM_OK, xml, length) && ok;
    archive[directory - 4] ^= 1;
    ok = check("wrong stream size", size, length, FVM_ERROR, NULL, 0) && ok;
    memset(plain, 'x', sizeof(plain));
    size = build(plain, FVM_ANE_DESCRIPTOR_LIMIT, 8, 0, 0);
    ok = check("exact cap", size, sizeof(output), FVM_OK,
        plain, FVM_ANE_DESCRIPTOR_LIMIT) && ok;
    size = build(plain, sizeof(plain), 8, 0, 0);
    ok = check("one past cap", size, sizeof(output), FVM_ERROR, NULL, 0) && ok;
    if (!ok)
    {
        return 1;
    }
    puts("ANE archive: stored, deflate, streaming, bounds and atomic rejection OK");
    return 0;
}
