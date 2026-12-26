/* Copyright (c) 2026 bhgv
 * EN: Validate the SWF envelope and the required OpenType CFF table directory.
 * RU: Проверить оболочку SWF и каталог обязательных таблиц OpenType CFF.
 */
#include "flashvm/swf_font4.h"
#include "flashvm/utf8.h"
#include "../standard/text_constants.h"
#include <cstring>

namespace
{
const size_t MaxFontBytes = 32UL * 1024UL * 1024UL; /* Native face limit / Лимит одного шрифта. */
const size_t MaxTables = 256; /* Bound directory comparisons / Предел сравнения таблиц. */


/* EN: Read two bytes from a checked big-endian OpenType field at p.
 * RU: Прочитать два байта проверенного поля OpenType по адресу p. */
unsigned int word(const unsigned char *p)
{
    return (static_cast<unsigned int>(p[0]) << 8) | p[1];
}


/* EN: Read a checked four-byte OpenType field at p, independent of host alignment.
 * RU: Прочитать проверенное четырёхбайтовое поле p без требований к выравниванию. */
unsigned long dword(const unsigned char *p)
{
    return (static_cast<unsigned long>(word(p)) << 16) | word(p + 2);
}


/* EN: Require an admitted Unicode encoding with a subtable inside the supplied cmap.
 * RU: Найти разрешённую кодировку Unicode с подтаблицей в пределах cmap. */
bool unicode_map(const unsigned char *data, size_t size)
{
    if (size < 4 || word(data))
    {
        return false;
    }
    const size_t count = word(data + 2);
    if (count > (size - 4) / 8)
    {
        return false;
    }
    for (size_t i = 0; i < count; ++i)
    {
        const unsigned char *entry = data + 4 + 8 * i;
        const unsigned int platform = word(entry);
        const unsigned int encoding = word(entry + 2);
        const unsigned long offset = dword(entry + 4);
        if (offset >= 4 + count * 8 && offset <= size - 2 &&
            ((!platform && (encoding == 3 || encoding == 4)) ||
             (platform == 3 && (encoding == 0 || encoding == 1 || encoding == 10))))
        {
            return true;
        }
    }
    return false;
}


/* EN: Validate non-overlapping table ranges in size bytes at data. FreeType
 * then opens the actual face and selects its Unicode mapping.
 * RU: Проверить непересекающиеся таблицы в size байтах data. Затем FreeType
 * открывает сам шрифт и выбирает таблицу символов Unicode. */
FVM_Result directory(const unsigned char *data, size_t size)
{
    if (size < 12 || std::memcmp(data, "OTTO", 4))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t count = word(data + 4);
    if (count > (size - 12) / 16)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (count > MaxTables)
    {
        return FVM_UNSUPPORTED;
    }
    const char *const names[] = {"CFF ", "cmap", "head", "maxp", "OS/2", "post", "hhea", "hmtx",
                                 "vhea", "vmtx", "VORG"};
    unsigned int found = 0;
    for (size_t i = 0; i < count; ++i)
    {
        const unsigned char *entry = data + 12 + i * 16;
        const unsigned long start = dword(entry + 8);
        const unsigned long length = dword(entry + 12);
        if (!length || start < 12 + 16 * count || start > size || length > size - start)
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (size_t j = 0; j < i; ++j)
        {
            const unsigned char *prior = data + 12 + j * 16;
            const unsigned long offset = dword(prior + 8);
            if (!std::memcmp(prior, entry, 4) || (start < offset + dword(prior + 12) && offset < start + length))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        for (size_t k = 0; k < sizeof(names) / sizeof(*names); ++k)
        {
            if (!std::memcmp(entry, names[k], 4))
            {
                if (k == 1 && !unicode_map(data + start, length))
                {
                    return FVM_INVALID_ARGUMENT;
                }
                found |= 1U << k;
            }
        }
    }
    const unsigned int common = 0x3fU;
    const unsigned int horizontal = 0xc0U;
    const unsigned int vertical = 0x700U;
    return (found & common) == common && ((found & horizontal) == horizontal ||
        (found & vertical) == vertical) ? FVM_OK : FVM_INVALID_ARGUMENT;
}
}


/* EN/RU: See swf_font4.h. / См. swf_font4.h. */
extern "C" FVM_Result fvm_swf_font4_open(const unsigned char *body, size_t size, double pixels, FVM_SWFFont4 *out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_SWFFont4 empty = {0, 0, 0, 0, 0};
    *out = empty;
    if (!body || size < 5 || !(pixels > 0 && pixels <= 4096) || (body[2] & 0xf8U) || (!body[0] && !body[1]))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const char *name = reinterpret_cast<const char *>(body + 3);
    const size_t limit = size - 3 > FVM_TEXT_FONT_MAX_NAME + 1 ? FVM_TEXT_FONT_MAX_NAME + 1 : size - 3;
    const char *end = static_cast<const char *>(std::memchr(name, 0, limit));
    if (!end || end == name || fvm_utf8_validate(name, end - name, 0) != FVM_UTF8_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t offset = 4 + (end - name);
    if (!(body[2] & 4U))
    {
        return offset == size ? FVM_UNSUPPORTED : FVM_INVALID_ARGUMENT;
    }
    if (size - offset > MaxFontBytes)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Result status = directory(body + offset, size - offset);
    if (status == FVM_OK)
    {
        status = fvm_font_read(body + offset, size - offset, 0, pixels, &out->font);
    }
    if (status == FVM_OK)
    {
        out->id = body[0] | (static_cast<unsigned int>(body[1]) << 8);
        out->bold = body[2] & 1U;
        out->italic = (body[2] >> 1) & 1U;
        out->name = name;
    }
    return status;
}
