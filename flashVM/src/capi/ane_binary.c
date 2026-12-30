/* Copyright (c) 2026 bhgv
 * EN: Inspect a borrowed native ANE image as little-endian bytes. Check ABI
 * markers and bounded file ranges without OS loaders, mapped structs or I/O.
 * RU: Проверить заимствованный образ ANE как байты little-endian. Проверка
 * признаков ABI и границ файла без загрузчиков ОС, наложения структур и I/O.
 */
#include "ane_binary_private.h"
#include <string.h>


/* EN: Read two already-bounded little-endian bytes at p.
 * RU: Прочитать два проверенных байта little-endian по p. */
static unsigned long word(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8);
}


/* EN: Read four already-bounded little-endian bytes at p.
 * RU: Прочитать четыре проверенных байта little-endian по p. */
static unsigned long dword(const unsigned char *p)
{
    return word(p) | (word(p + 2) << 16);
}


/* EN: Convert eight checked little-endian bytes at p to a native size.
 * Return zero without writing out if the host cannot represent the value.
 * RU: Преобразовать восемь проверенных байтов little-endian по p в размер.
 * Если он не представим на хосте, вернуть ноль без записи в out. */
static int elf_size(const unsigned char *p, size_t *out)
{
    size_t value = 0;
    unsigned i = 8;
    while (i)
    {
        if (value > ((size_t)-1 >> 8))
        {
            return 0;
        }
        value = (value << 8) | p[--i];
    }
    *out = value;
    return 1;
}


/* EN: Require length bytes at offset inside size without summing input fields.
 * RU: Проверить length байтов с offset внутри size без сложения полей входа. */
static int extent(size_t offset, size_t length, size_t size)
{
    return offset <= size && length <= size - offset;
}


/* EN: Check the optional section table framing in the ELF header at data.
 * Only entries fully contained in size are admitted. No section contents read.
 * RU: Проверить границы необязательной таблицы секций ELF в data. Все записи
 * должны помещаться в size. Содержимое секций не читается. */
static FVM_Result elf_sections(const unsigned char *data, size_t size)
{
    size_t offset;
    size_t count = (size_t)word(data + 60);
    size_t names = (size_t)word(data + 62);
    if (!elf_size(data + 40, &offset))
    {
        return FVM_ERROR;
    }
    if (!offset)
    {
        return !count && !names ? FVM_OK : FVM_ERROR;
    }
    if (!count || names == ANE_ELF_EXTENDED)
    {
        return FVM_UNSUPPORTED;
    }
    if (offset < ANE_ELF_HEADER || offset > size || names >= count ||
        word(data + 58) != ANE_ELF_SECTION || count > (size - offset) / ANE_ELF_SECTION)
    {
        return FVM_ERROR;
    }
    return FVM_OK;
}


/* EN: Require a terminating DT_NULL within the dynamic array at p of size
 * bytes. Reject flags identifying a position-independent executable.
 * RU: Требовать завершающий DT_NULL в динамической таблице p из size байтов.
 * Отклонить флаг позиционно-независимой исполняемой программы. */
static FVM_Result elf_dynamic(const unsigned char *p, size_t size)
{
    if (size % ANE_ELF_DYNAMIC)
    {
        return FVM_ERROR;
    }
    while (size)
    {
        if (!dword(p + 4))
        {
            unsigned long tag = dword(p);
            if (!tag)
            {
                return FVM_OK;
            }
            if (tag == ANE_ELF_DT_FLAGS_1 && (dword(p + 8) & ANE_ELF_DF_1_PIE))
            {
                return FVM_UNSUPPORTED;
            }
        }
        p += ANE_ELF_DYNAMIC;
        size -= ANE_ELF_DYNAMIC;
    }
    return FVM_ERROR;
}


/* EN: Verify all non-null program file ranges within data of size bytes.
 * Require one mapped dynamic table and a nonempty executable load segment.
 * Table points to count complete ELF64 program headers.
 * RU: Проверить файловые границы всех ненулевых сегментов в data длиной size.
 * Нужны одна отображённая динамическая таблица и непустой исполняемый сегмент.
 * table указывает на count полных заголовков сегментов ELF64. */
static FVM_Result elf_programs(const unsigned char *data, size_t size,
    const unsigned char *table, size_t count)
{
    size_t dyn_offset = 0;
    size_t dyn_length = 0;
    size_t dyn_vaddr = 0;
    size_t i;
    int executable = 0;
    for (i = 0; i < count; ++i)
    {
        const unsigned char *p = table + i * ANE_ELF_PROGRAM;
        unsigned long type = dword(p);
        size_t offset;
        size_t length;
        size_t mem;
        size_t vaddr;
        size_t align;
        if (!type)
        {
            continue;
        }
        if (type == ANE_ELF_PT_INTERP)
        {
            return FVM_UNSUPPORTED;
        }
        if (!elf_size(p + 8, &offset) || !elf_size(p + 32, &length) ||
            !extent(offset, length, size))
        {
            return FVM_ERROR;
        }
        if (type != ANE_ELF_PT_LOAD && type != ANE_ELF_PT_DYNAMIC)
        {
            continue;
        }
        if (!elf_size(p + 40, &mem) || length > mem || !elf_size(p + 16, &vaddr) ||
            mem > (size_t)-1 - vaddr || !elf_size(p + 48, &align) ||
            (align && ((align & (align - 1)) || offset % align != vaddr % align)))
        {
            return FVM_ERROR;
        }
        if (type == ANE_ELF_PT_DYNAMIC)
        {
            if (dyn_length || !length)
            {
                return FVM_ERROR;
            }
            dyn_offset = offset;
            dyn_length = length;
            dyn_vaddr = vaddr;
        }
        else if (length && (dword(p + 4) & ANE_ELF_EXECUTE))
        {
            executable = 1;
        }
    }
    if (!executable || !dyn_length)
    {
        return FVM_UNSUPPORTED;
    }
    for (i = 0; i < count; ++i)
    {
        const unsigned char *p = table + i * ANE_ELF_PROGRAM;
        size_t offset;
        size_t length;
        size_t vaddr;
        if (dword(p) == ANE_ELF_PT_LOAD && elf_size(p + 8, &offset) &&
            elf_size(p + 32, &length) && elf_size(p + 16, &vaddr) &&
            dyn_offset >= offset && dyn_vaddr >= vaddr &&
            dyn_offset - offset == dyn_vaddr - vaddr &&
            extent(dyn_offset - offset, dyn_length, length))
        {
            return elf_dynamic(data + dyn_offset, dyn_length);
        }
    }
    return FVM_ERROR;
}


/* EN: Require the selected Linux ELF64 machine in data of size bytes, with
 * shared-object flags, native ELF64 table widths and bounded records.
 * RU: Проверить Linux ELF64 для нужной машины machine в data длиной size,
 * тип библиотеки, размеры записей ELF64 и их границы. */
static FVM_Result elf_image(const unsigned char *data, size_t size, unsigned machine)
{
    size_t offset;
    size_t count;
    FVM_Result status;
    if (size < 16 || memcmp(data, "\177ELF", 4))
    {
        return FVM_ERROR;
    }
    if (data[4] != ANE_ELF_CLASS64 || data[5] != ANE_ELF_LITTLE ||
        data[6] != ANE_ELF_CURRENT || (data[7] != ANE_ELF_SYSV && data[7] != ANE_ELF_GNU) ||
        data[8])
    {
        return FVM_UNSUPPORTED;
    }
    if (size < ANE_ELF_HEADER)
    {
        return FVM_ERROR;
    }
    count = (size_t)word(data + 56);
    if (word(data + 16) != ANE_ELF_DYN || word(data + 18) != machine ||
        dword(data + 20) != ANE_ELF_CURRENT || dword(data + 48) ||
        count == ANE_ELF_EXTENDED)
    {
        return FVM_UNSUPPORTED;
    }
    if (!elf_size(data + 32, &offset) || offset < ANE_ELF_HEADER || offset > size ||
        word(data + 52) != ANE_ELF_HEADER || word(data + 54) != ANE_ELF_PROGRAM ||
        !count || count > (size - offset) / ANE_ELF_PROGRAM)
    {
        return FVM_ERROR;
    }
    status = elf_sections(data, size);
    return status == FVM_OK ? elf_programs(data, size, data + offset, count) : status;
}


/* EN: Check count PE section records starting at table against the optional
 * header opt and actual file size. Require file-backed executable content.
 * RU: Проверить count записей секций PE от table по заголовку opt и размеру
 * файла size. Нужен непустой исполняемый участок из файла. */
static FVM_Result pe_sections(const unsigned char *table, size_t count,
    const unsigned char *opt, size_t size)
{
    unsigned long section_align = dword(opt + 32);
    unsigned long file_align = dword(opt + 36);
    unsigned long image = dword(opt + 56);
    unsigned long headers = dword(opt + 60);
    unsigned long next = headers;
    size_t i;
    int executable = 0;
    if (file_align < ANE_PE_MIN_ALIGN || file_align > ANE_PE_MAX_ALIGN ||
        (file_align & (file_align - 1)) || section_align < file_align ||
        (section_align & (section_align - 1)) || (section_align < ANE_PE_PAGE &&
            section_align != file_align) || headers % file_align ||
        image < headers || image % section_align)
    {
        return FVM_ERROR;
    }
    for (i = 0; i < count; ++i)
    {
        const unsigned char *p = table + i * ANE_PE_SECTION;
        unsigned long memory = dword(p + 8);
        unsigned long address = dword(p + 12);
        unsigned long length = dword(p + 16);
        unsigned long offset = dword(p + 20);
        size_t j;
        if (memory < length)
        {
            memory = length;
        }
        if (address < next || address % section_align || address > image ||
            memory > image - address)
        {
            return FVM_ERROR;
        }
        next = address + memory;
        if (!length)
        {
            continue;
        }
        if (offset < headers || offset % file_align || length % file_align ||
            !extent(offset, length, size))
        {
            return FVM_ERROR;
        }
        for (j = 0; j < i; ++j)
        {
            const unsigned char *prior = table + j * ANE_PE_SECTION;
            unsigned long previous = dword(prior + 20);
            unsigned long span = dword(prior + 16);
            if (span && (offset >= previous ? offset - previous < span : previous - offset < length))
            {
                return FVM_ERROR;
            }
        }
        if (dword(p + 36) & ANE_PE_EXECUTE)
        {
            executable = 1;
        }
    }
    return executable ? FVM_OK : FVM_UNSUPPORTED;
}


/* EN: Match DOS/COFF/PE framing in data of size bytes to the Windows machine.
 * Validate the directory array extent, without resolving directory contents.
 * RU: Проверить структуру DOS/COFF/PE в data длиной size для машины Windows
 * machine. Проверить границы массива каталогов, не читая их содержимое. */
static FVM_Result pe_image(const unsigned char *data, size_t size, unsigned machine)
{
    const unsigned char *coff;
    const unsigned char *opt;
    size_t at;
    size_t count;
    size_t optional;
    size_t fixed = machine == ANE_PE_I386 ? ANE_PE_FIXED32 : ANE_PE_FIXED64;
    unsigned magic = machine == ANE_PE_I386 ? ANE_PE_MAGIC32 : ANE_PE_MAGIC64;
    unsigned long flags;
    size_t headers;
    if (size < ANE_PE_DOS || memcmp(data, "MZ", 2))
    {
        return FVM_ERROR;
    }
    at = (size_t)dword(data + 60);
    if (at < ANE_PE_DOS || !extent(at, ANE_PE_COFF, size) || memcmp(data + at, "PE\0\0", 4))
    {
        return FVM_ERROR;
    }
    coff = data + at;
    flags = word(coff + 22);
    if (word(coff + 4) != machine || !(flags & ANE_PE_EXECUTABLE) || !(flags & ANE_PE_DLL) ||
        (machine != ANE_PE_I386 && (flags & ANE_PE_32BIT)))
    {
        return FVM_UNSUPPORTED;
    }
    count = (size_t)word(coff + 6);
    optional = (size_t)word(coff + 20);
    at += ANE_PE_COFF;
    if (!count || count > ANE_PE_MAX_SECTIONS || optional < fixed || !extent(at, optional, size))
    {
        return FVM_ERROR;
    }
    opt = data + at;
    if (word(opt) != magic)
    {
        return FVM_UNSUPPORTED;
    }
    at += optional;
    headers = (size_t)dword(opt + 60);
    if (dword(opt + fixed - 4) > (optional - fixed) / ANE_PE_DIRECTORY ||
        headers > size || at > headers || count > (headers - at) / ANE_PE_SECTION)
    {
        return FVM_ERROR;
    }
    return pe_sections(data + at, count, opt, size);
}


/* EN: Compare the bounded platform span with a case-sensitive literal name.
 * RU: Сравнить ограниченное имя platform с литералом name с учётом регистра. */
static int target(FVM_ANESpan platform, const char *name)
{
    return platform.size == strlen(name) && !memcmp(platform.data, name, platform.size);
}


/* EN: Dispatch the borrowed data of size bytes by exact target platform.
 * RU: Проверить заимствованные data длиной size по точному имени platform. */
FVM_Result fvm_ane_check_binary(const void *data, size_t size, FVM_ANESpan platform)
{
    const unsigned char *bytes = (const unsigned char *)data;
    unsigned machine;
    if (!data || !platform.data || !platform.size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (target(platform, "Linux-x86-64") || target(platform, "Linux-ARM64"))
    {
        machine = target(platform, "Linux-x86-64") ? ANE_ELF_X64 : ANE_ELF_A64;
        if (size >= 2 && !memcmp(bytes, "MZ", 2))
        {
            return FVM_UNSUPPORTED;
        }
        return elf_image(bytes, size, machine);
    }
    if (target(platform, "Windows-x86") || target(platform, "Windows-x86-64") ||
        target(platform, "Windows-ARM64"))
    {
        machine = target(platform, "Windows-x86") ? ANE_PE_I386 :
            (target(platform, "Windows-x86-64") ? ANE_PE_X64 : ANE_PE_A64);
        if (size >= 4 && !memcmp(bytes, "\177ELF", 4))
        {
            return FVM_UNSUPPORTED;
        }
        return pe_image(bytes, size, machine);
    }
    return FVM_UNSUPPORTED;
}
