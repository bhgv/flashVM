/* Copyright (c) 2026 bhgv
 * EN: Build structural ELF64 and PE examples in memory. An optional local
 * library can also be inspected as file bytes without loading it.
 * RU: Построить структурные примеры ELF64 и PE в памяти. Дополнительно можно
 * проверить байты локальной библиотеки без исполнения.
 */
#include "../src/capi/ane_binary_private.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ELF_BYTES       256U /* Compact file size / Размер тестового файла. */
#define ELF_LOAD         64U /* First program record / Первая запись программы. */
#define ELF_DYN         120U /* Second program record / Вторая запись программы. */
#define ELF_TABLE       192U /* Dynamic entries / Динамические записи. */
#define PE_DOS_END       64U /* Start of NT header / Начало заголовка NT. */
#define PE_OPTIONAL      88U /* Optional header offset / Смещение заголовка PE. */
#define PE_TABLE        200U /* Section table for PE32+ / Таблица секций PE32+. */
#define PE_ALIGNMENT    512U /* Raw file alignment / Выравнивание в файле. */
#define PE_PAGE        4096U /* Section alignment / Выравнивание секции. */
#define PE_BYTES       1024U /* Smallest PE fixture / Минимальный образец PE. */

static unsigned char image[PE_PAGE + 96U * PE_ALIGNMENT]; /* File under test / Проверяемый файл. */


/* EN: Write a little-endian fixture word at the given image offset.
 * RU: Записать слово little-endian в образец по смещению offset. */
static void put16(size_t offset, unsigned long value)
{
    image[offset] = (unsigned char)value;
    image[offset + 1] = (unsigned char)(value >> 8);
}


/* EN: Write a little-endian fixture doubleword at the given image offset.
 * RU: Записать двойное слово little-endian по смещению offset образца. */
static void put32(size_t offset, unsigned long value)
{
    put16(offset, value);
    put16(offset + 2, value >> 16);
}


/* EN: Construct a metadata-only ELF64 shared-object layout for machine.
 * RU: Построить только структуру заголовков библиотеки ELF64 для machine. */
static void make_elf(unsigned machine)
{
    memset(image, 0, sizeof(image));
    memcpy(image, "\177ELF", 4);
    image[4] = 2;
    image[5] = 1;
    image[6] = 1;
    put16(16, 3);
    put16(18, machine);
    put32(20, 1);
    put32(32, ELF_LOAD);
    put16(52, 64);
    put16(54, 56);
    put16(56, 2);
    put32(ELF_LOAD, 1);
    put32(ELF_LOAD + 4, 5);
    put32(ELF_LOAD + 32, ELF_BYTES);
    put32(ELF_LOAD + 40, ELF_BYTES);
    put32(ELF_LOAD + 48, 4096);
    put32(ELF_DYN, 2);
    put32(ELF_DYN + 8, ELF_TABLE);
    put32(ELF_DYN + 16, ELF_TABLE);
    put32(ELF_DYN + 32, ELF_BYTES - ELF_TABLE);
    put32(ELF_DYN + 40, ELF_BYTES - ELF_TABLE);
    put32(ELF_DYN + 48, 8);
    put32(ELF_TABLE, 11);
    put32(ELF_TABLE + 8, 24);
}


/* EN: Build headers for a PE DLL with machine and count sections (1..96).
 * Return its file size. The synthetic sections contain zero-filled data.
 * RU: Построить заголовки DLL PE для machine с count секциями (1..96).
 * Вернуть размер файла. Синтетические секции заполнены нулями. */
static size_t make_pe(unsigned machine, unsigned count)
{
    unsigned width = machine == 0x14cU ? 96 : 112;
    size_t table = PE_OPTIONAL + width;
    size_t headers = (table + count * 40 + PE_ALIGNMENT - 1) / PE_ALIGNMENT * PE_ALIGNMENT;
    unsigned i;
    memset(image, 0, sizeof(image));
    memcpy(image, "MZ", 2);
    put32(60, PE_DOS_END);
    memcpy(image + PE_DOS_END, "PE", 2);
    put16(PE_DOS_END + 4, machine);
    put16(PE_DOS_END + 6, count);
    put16(PE_DOS_END + 20, width);
    put16(PE_DOS_END + 22, machine == 0x14cU ? 0x2102U : 0x2002U);
    put16(PE_OPTIONAL, machine == 0x14cU ? 0x10bU : 0x20bU);
    put32(PE_OPTIONAL + 32, PE_PAGE);
    put32(PE_OPTIONAL + 36, PE_ALIGNMENT);
    put32(PE_OPTIONAL + 56, (count + 1UL) * PE_PAGE);
    put32(PE_OPTIONAL + 60, headers);
    for (i = 0; i < count; ++i)
    {
        size_t at = table + 40U * i;
        put32(at + 8, PE_ALIGNMENT);
        put32(at + 12, (i + 1UL) * PE_PAGE);
        put32(at + 16, PE_ALIGNMENT);
        put32(at + 20, headers + i * PE_ALIGNMENT);
        put32(at + 36, 0x60000020UL);
    }
    return headers + count * PE_ALIGNMENT;
}


/* EN: Check the result for length bytes of data under platform and report
 * the named scenario on mismatch. The inputs stay owned by the caller.
 * RU: Проверить результат для length байтов data под platform и вывести имя
 * сценария при расхождении. Входы остаются у вызывающего. */
static int check(const char *scenario, const void *data, size_t length,
    const char *platform, FVM_Result expected)
{
    FVM_ANESpan span;
    FVM_Result result;
    span.data = platform;
    span.size = platform ? strlen(platform) : 0;
    result = fvm_ane_check_binary(data, length, span);
    if (result != expected)
    {
        fprintf(stderr, "%s at %lu bytes returned %d, expected %d\n",
            scenario, (unsigned long)length, (int)result, (int)expected);
        return 0;
    }
    return 1;
}


/* EN: Exercise ABI markers, bounded ELF tables, PIE exclusions and mapping.
 * Return zero on any mismatch.
 * RU: Проверить ABI, границы таблиц ELF, отказ от PIE и отображение сегментов.
 * Вернуть ноль при любом несоответствии. */
static int test_elf(void)
{
    const char *linux64 = "Linux-x86-64";
    size_t i;
    int ok = 1;
    make_elf(183);
    ok = check("arm64", image, ELF_BYTES, "Linux-ARM64", FVM_OK) && ok;
    ok = check("wrong ELF machine", image, ELF_BYTES, linux64, FVM_UNSUPPORTED) && ok;
    make_elf(62);
    ok = check("x86-64", image, ELF_BYTES, linux64, FVM_OK) && ok;
    ok = check("wrong platform", image, ELF_BYTES, "Windows-x86-64", FVM_UNSUPPORTED) && ok;
    ok = check("unknown platform", image, ELF_BYTES, "default", FVM_UNSUPPORTED) && ok;
    ok = check("missing platform", image, ELF_BYTES, NULL, FVM_INVALID_ARGUMENT) && ok;
    ok = check("empty platform", image, ELF_BYTES, "", FVM_INVALID_ARGUMENT) && ok;
    ok = check("missing bytes", NULL, ELF_BYTES, linux64, FVM_INVALID_ARGUMENT) && ok;
    for (i = 0; i < ELF_BYTES; ++i)
    {
        ok = check("truncated ELF", image, i, linux64, FVM_ERROR) && ok;
    }
    image[4] = 1;
    ok = check("ELF32", image, ELF_BYTES, linux64, FVM_UNSUPPORTED) && ok;
    image[4] = 2;
    image[5] = 2;
    ok = check("big endian", image, ELF_BYTES, linux64, FVM_UNSUPPORTED) && ok;
    image[5] = 1;
    image[7] = 3;
    ok = check("GNU", image, ELF_BYTES, linux64, FVM_OK) && ok;
    image[7] = 9;
    ok = check("foreign OS ABI", image, ELF_BYTES, linux64, FVM_UNSUPPORTED) && ok;
    make_elf(62);
    put32(36, 1);
    ok = check("nonzero high offset", image, ELF_BYTES, linux64, FVM_ERROR) && ok;
    put32(36, 0);
    put16(56, 0xffffU);
    ok = check("extended program count", image, ELF_BYTES, linux64, FVM_UNSUPPORTED) && ok;
    put16(56, 2);
    put32(ELF_LOAD + 40, ELF_BYTES - 1);
    ok = check("short memory mapping", image, ELF_BYTES, linux64, FVM_ERROR) && ok;
    put32(ELF_LOAD + 40, ELF_BYTES);
    put32(ELF_LOAD + 48, 3);
    ok = check("bad alignment", image, ELF_BYTES, linux64, FVM_ERROR) && ok;
    make_elf(62);
    put32(ELF_DYN + 16, 0);
    ok = check("inconsistent mapping", image, ELF_BYTES, linux64, FVM_ERROR) && ok;
    put32(ELF_DYN, 3);
    ok = check("interpreter", image, ELF_BYTES, linux64, FVM_UNSUPPORTED) && ok;
    make_elf(62);
    put32(ELF_TABLE, 0x6ffffffbUL);
    put32(ELF_TABLE + 8, 0x08000000UL);
    ok = check("PIE", image, ELF_BYTES, linux64, FVM_UNSUPPORTED) && ok;
    put32(ELF_TABLE + 8, 0);
    for (i = ELF_TABLE + 16; i < ELF_BYTES; i += 16)
    {
        put32(i, 1);
    }
    ok = check("unterminated dynamic table", image, ELF_BYTES, linux64, FVM_ERROR) && ok;
    make_elf(62);
    put32(40, ELF_BYTES);
    put16(58, 64);
    put16(60, 1);
    ok = check("past EOF sections", image, ELF_BYTES, linux64, FVM_ERROR) && ok;
    ok = check("section extent", image, ELF_BYTES + 64, linux64, FVM_OK) && ok;
    return ok;
}


/* EN: Check DLL flags, machine, directory framing, section bounds and count.
 * Return zero on any mismatch.
 * RU: Проверить флаги DLL, тип машины, границы каталогов, число и границы
 * секций. Вернуть ноль при любом несоответствии. */
static int test_pe(void)
{
    const char *win64 = "Windows-x86-64";
    size_t i;
    size_t size;
    int ok = 1;
    size = make_pe(0x14cU, 1);
    ok = check("PE32", image, size, "Windows-x86", FVM_OK) && ok;
    ok = check("PE32 machine", image, size, win64, FVM_UNSUPPORTED) && ok;
    size = make_pe(0xaa64U, 1);
    ok = check("PE arm64", image, size, "Windows-ARM64", FVM_OK) && ok;
    size = make_pe(0x8664U, 1);
    ok = check("PE32+", image, size, win64, FVM_OK) && ok;
    ok = check("DLL on Linux", image, size, "Linux-x86-64", FVM_UNSUPPORTED) && ok;
    for (i = 0; i < PE_BYTES; ++i)
    {
        ok = check("truncated PE", image, i, win64, FVM_ERROR) && ok;
    }
    put32(60, 0xffffffffUL);
    ok = check("invalid e_lfanew", image, size, win64, FVM_ERROR) && ok;
    put32(60, PE_DOS_END);
    put16(PE_DOS_END + 22, 2);
    ok = check("no DLL flag", image, size, win64, FVM_UNSUPPORTED) && ok;
    put16(PE_DOS_END + 22, 0x2002U);
    put16(PE_OPTIONAL, 0x10bU);
    ok = check("optional magic", image, size, win64, FVM_UNSUPPORTED) && ok;
    put16(PE_OPTIONAL, 0x20bU);
    put32(PE_OPTIONAL + 108, 1);
    ok = check("missing directory", image, size, win64, FVM_ERROR) && ok;
    put32(PE_OPTIONAL + 108, 0);
    put32(PE_OPTIONAL + 36, 0);
    ok = check("zero alignment", image, size, win64, FVM_ERROR) && ok;
    put32(PE_OPTIONAL + 36, PE_ALIGNMENT);
    put32(PE_TABLE + 20, 0);
    ok = check("overlaps headers", image, size, win64, FVM_ERROR) && ok;
    put32(PE_TABLE + 20, PE_ALIGNMENT);
    put32(PE_TABLE + 36, 0);
    ok = check("no executable section", image, size, win64, FVM_UNSUPPORTED) && ok;
    size = make_pe(0x8664U, 2);
    put32(PE_TABLE + 40 + 20, PE_ALIGNMENT);
    ok = check("overlapping raw sections", image, size, win64, FVM_ERROR) && ok;
    size = make_pe(0x8664U, 96);
    ok = check("maximum sections", image, size, win64, FVM_OK) && ok;
    put16(PE_DOS_END + 6, 97);
    ok = check("section limit", image, size, win64, FVM_ERROR) && ok;
    return ok;
}


/* EN: Read an optional local fixture path for the requested platform. Free
 * the input after the check and return zero on I/O or verification failure.
 * RU: Прочитать дополнительный файл path для platform. Освободить вход после
 * проверки и вернуть ноль при ошибке ввода-вывода или проверки. */
static int test_file(const char *path, const char *platform)
{
    FILE *file = fopen(path, "rb");
    long length;
    unsigned char *data;
    int ok;
    if (!file)
    {
        return 0;
    }
    if (fseek(file, 0, SEEK_END) || (length = ftell(file)) <= 0 ||
        (unsigned long)length > (size_t)-1 || fseek(file, 0, SEEK_SET))
    {
        fclose(file);
        return 0;
    }
    data = (unsigned char *)malloc((size_t)length);
    ok = data && fread(data, 1, (size_t)length, file) == (size_t)length &&
        check(path, data, (size_t)length, platform, FVM_OK);
    free(data);
    fclose(file);
    return ok;
}


/* EN: Run both synthetic suites and, for two arguments, inspect the supplied
 * compiled library path and platform. Return nonzero on any failure.
 * RU: Запустить оба набора и при двух аргументах проверить указанный файл
 * собранной библиотеки и платформу. При ошибке вернуть ненулевой код. */
int main(int argc, char **argv)
{
    if (!test_elf() || !test_pe())
    {
        return 1;
    }
    if (argc != 1 && (argc != 3 || !test_file(argv[1], argv[2])))
    {
        fputs("Expected readable library path and matching ANE platform\n", stderr);
        return 1;
    }
    puts("ANE binary preflight passed");
    return 0;
}
