/* Copyright (c) 2026 bhgv
 * EN: Decode predefined and numeric XML entities without resolving external text.
 * RU: Декодирование стандартных и числовых ссылок XML без внешних источников.
 */
#include "xml_internal.hpp"
#include "../../core/string_internal.hpp"
#include <cstring>

namespace fvm_xml
{
namespace
{
#define FVM_XML_ENTITY_NAME_MAX 16U /* Maximum supported reference name or numeric field. */
const char *const entity_names[] = {"amp", "lt", "gt", "quot", "apos"}; /* Predefined XML references. */
const char entity_values[] = {'&', '<', '>', '"', '\''}; /* Decoded predefined entities. */


/* EN: Recognize XML whitespace in a reference. / RU: Распознать XML-пробел в ссылке. */
bool whitespace(char ch)
{
    return ch == ' ' || ch == '\r' || ch == '\n' || ch == '\t';
}


/* EN: Test a digit in XML decimal or hexadecimal references.
 * RU: Проверить цифру десятичной или шестнадцатеричной ссылки XML. */
int digit(char ch, unsigned int base)
{
    if (ch >= '0' && ch <= '9')
    {
        return ch - '0';
    }
    if (base == 16 && ch >= 'a' && ch <= 'f')
    {
        return 10 + ch - 'a';
    }
    if (base == 16 && ch >= 'A' && ch <= 'F')
    {
        return 10 + ch - 'A';
    }
    return -1;
}


/* EN: Read a complete entity name to its scalar value, leaving unknown references intact.
 * RU: Преобразовать полную ссылку в символ, сохраняя неизвестные ссылки в исходной строке. */
bool entity(const char *source, size_t size, unsigned long &scalar)
{
    for (size_t i = 0; i < sizeof(entity_values); ++i)
    {
        if (size == std::strlen(entity_names[i]) && !std::memcmp(source, entity_names[i], size))
        {
            scalar = (unsigned char)entity_values[i];
            return true;
        }
    }
    if (size < 2 || source[0] != '#')
    {
        return false;
    }
    const unsigned int base = source[1] == 'x' ? 16U : 10U;
    size_t i = base == 16U ? 2 : 1;
    if (i == size)
    {
        return false;
    }
    scalar = 0;
    while (i < size)
    {
        const int value = digit(source[i++], base);
        if (value < 0 || scalar > (FVM_UNICODE_SCALAR_MAX - (unsigned int)value) / base)
        {
            return false;
        }
        scalar = scalar * base + (unsigned int)value;
    }
    return (scalar >= 32 || whitespace((char)scalar)) &&
        (scalar < FVM_UNICODE_SURROGATE_MIN || scalar > FVM_UNICODE_SURROGATE_MAX) &&
        scalar != 0xfffeUL && scalar != 0xffffUL;
}


}


/* EN: Decode the predefined and numeric entities in a single text or attribute span.
 * RU: Декодировать стандартные и числовые ссылки в тексте или значении атрибута. */
FVM_Result unescape(const char *source, size_t size, fvm_detail::vector<char> &bytes)
{
    for (size_t i = 0; i < size;)
    {
        if (source[i] == '&')
        {
            size_t end = i + 1;
            while (end < size && source[end] != ';' && source[end] != '&' &&
                   !whitespace(source[end]) && end - i <= FVM_XML_ENTITY_NAME_MAX)
            {
                ++end;
            }
            unsigned long scalar = 0;
            if (end < size && source[end] == ';' && entity(source + i + 1, end - i - 1, scalar))
            {
                const FVM_Result result = fvm_string_append(scalar, bytes);
                if (result != FVM_OK)
                {
                    return result;
                }
                i = end + 1;
                continue;
            }
        }
        bytes.push_back(source[i++]);
    }
    return FVM_OK;
}


}
