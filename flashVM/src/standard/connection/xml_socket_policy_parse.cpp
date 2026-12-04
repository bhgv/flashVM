/* Copyright (c) 2026 bhgv
 * EN: Validate the bounded XMLSocket policy grammar without entities, VM objects or external loads.
 * RU: Проверка ограниченной грамматики политики XMLSocket без сущностей, VM и внешних загрузок.
 */
#ifdef OS_PORTS
#include "xml_socket_policy.hpp"
#include <cstring>

namespace
{

/* EN: Borrow one token from the policy document. / RU: Заимствовать лексему из документа политики. */
struct Slice
{
    const char *bytes; /* Start within the borrowed document. */
    size_t size;     /* Number of bytes, excluding any delimiter. */
};


/* EN: Compare a counted token to a literal. / RU: Сравнить лексему со строкой. */
bool eq(const Slice &token, const char *literal)
{
    return token.size == std::strlen(literal) && !std::memcmp(token.bytes, literal, token.size);
}


/* EN: Accept only XML whitespace. / RU: Принять только пробельные символы XML. */
bool white(char byte)
{
    return byte == ' ' || byte == '\r' || byte == '\n' || byte == '\t';
}


/* EN: Advance a counted slice over spaces. / RU: Пропустить пробельные символы в диапазоне. */
void spaces(Slice &input)
{
    while (input.size && white(*input.bytes))
    {
        ++input.bytes;
        --input.size;
    }
}


/* EN: Consume a literal if it fits and matches. / RU: Поглотить совпавшую строку в пределах диапазона. */
bool take(Slice &input, const char *literal)
{
    const size_t size = std::strlen(literal);
    if (size > input.size || std::memcmp(input.bytes, literal, size))
    {
        return false;
    }
    input.bytes += size;
    input.size -= size;
    return true;
}


/* EN: Read whitespace and complete comments between elements.
 * RU: Прочитать пробелы и завершённые комментарии между элементами. */
bool layout(Slice &input)
{
    spaces(input);
    while (take(input, "<!--"))
    {
        while (input.size >= 2 && std::memcmp(input.bytes, "--", 2))
        {
            ++input.bytes;
            --input.size;
        }
        if (!take(input, "-->"))
        {
            return false;
        }
        spaces(input);
    }
    return true;
}


/* EN: Borrow a quoted ASCII value. Reject markup, controls and entity references.
 * RU: Заимствовать ASCII-значение в кавычках, отвергнув разметку, коды управления и сущности. */
bool quoted(Slice &input, Slice &out)
{
    if (!input.size || (*input.bytes != '\'' && *input.bytes != '"'))
    {
        return false;
    }
    const char quote = *input.bytes++;
    --input.size;
    size_t length = 0;
    while (length < input.size && input.bytes[length] != quote)
    {
        const unsigned char byte = static_cast<unsigned char>(input.bytes[length++]);
        if (byte == '<' || byte == '&' || byte >= 127 || (byte < ' ' && !white(static_cast<char>(byte))))
        {
            return false;
        }
    }
    if (length == input.size)
    {
        return false;
    }
    const Slice value = {input.bytes, length};
    out = value;
    input.bytes += length + 1U;
    input.size -= length + 1U;
    return true;
}


/* EN: Read one complete attribute of this ASCII grammar with required leading whitespace.
 * RU: Прочитать один полный ASCII-атрибут с обязательным начальным пробелом. */
bool attribute(Slice &input, Slice &name, Slice &value)
{
    if (!input.size || !white(*input.bytes))
    {
        return false;
    }
    spaces(input);
    size_t length = 0;
    while (length < input.size && ((input.bytes[length] >= 'a' && input.bytes[length] <= 'z') ||
        input.bytes[length] == '-'))
    {
        ++length;
    }
    const Slice key = {input.bytes, length};
    name = key;
    input.bytes += length;
    input.size -= length;
    spaces(input);
    if (!length || !take(input, "="))
    {
        return false;
    }
    spaces(input);
    return quoted(input, value);
}


/* EN: Accept an optional XML 1.0 declaration with an optional UTF-8 encoding.
 * RU: Принять необязательное объявление XML 1.0 с необязательной кодировкой UTF-8. */
bool declaration(Slice &input)
{
    if (!take(input, "<?xml"))
    {
        return true;
    }
    Slice key, value;
    if (!attribute(input, key, value) || !eq(key, "version") || !eq(value, "1.0"))
    {
        return false;
    }
    Slice trailing = input;
    spaces(trailing);
    if (!take(trailing, "?>"))
    {
        if (!attribute(input, key, value) || !eq(key, "encoding") || (!eq(value, "UTF-8") && !eq(value, "utf-8")))
        {
            return false;
        }
        spaces(input);
        return take(input, "?>");
    }
    input = trailing;
    return true;
}


/* EN: Recognize the optional root DOCTYPE without internal declarations or external I/O.
 * RU: Распознать необязательный DOCTYPE корня без внутренних объявлений или внешнего ввода. */
bool doctype(Slice &input)
{
    if (!take(input, "<!DOCTYPE"))
    {
        return true;
    }
    if (!input.size || !white(*input.bytes))
    {
        return false;
    }
    spaces(input);
    if (!take(input, "cross-domain-policy"))
    {
        return false;
    }
    const bool separated = input.size && white(*input.bytes);
    spaces(input);
    if (separated && take(input, "SYSTEM"))
    {
        if (!input.size || !white(*input.bytes))
        {
            return false;
        }
        spaces(input);
        Slice location;
        if (!quoted(input, location) || !location.size)
        {
            return false;
        }
        spaces(input);
    }
    return take(input, ">");
}


/* EN: Parse a bounded positive decimal port number from input.
 * RU: Прочитать положительный десятичный порт с проверкой диапазона. */
bool read_port(Slice &input, unsigned int &value)
{
    spaces(input);
    value = 0;
    while (input.size && *input.bytes >= '0' && *input.bytes <= '9')
    {
        const unsigned int digit = static_cast<unsigned int>(*input.bytes - '0');
        if (value > (FVM_XML_SOCKET_LAST_PORT - digit) / 10U)
        {
            return false;
        }
        value = value * 10U + digit;
        ++input.bytes;
        --input.size;
    }
    spaces(input);
    return value != 0;
}


/* EN: Validate a whole port expression and report whether it includes port.
 * RU: Проверить целое выражение портов и сообщить, включает ли оно port. */
bool ports(Slice input, unsigned int port, bool &match)
{
    spaces(input);
    if (take(input, "*"))
    {
        spaces(input);
        match = true;
        return !input.size;
    }
    match = false;
    for (;;)
    {
        unsigned int first, last;
        if (!read_port(input, first))
        {
            return false;
        }
        last = first;
        if (take(input, "-") && (!read_port(input, last) || last < first))
        {
            return false;
        }
        match = match || (first <= port && port <= last);
        if (!input.size)
        {
            return true;
        }
        if (!take(input, ","))
        {
            return false;
        }
    }
}


/* EN: Validate and compare an ASCII domain, wildcard or label suffix.
 * RU: Проверить и сравнить доменное имя ASCII, звёздочку или суффикс меток. */
bool domain(Slice token, const char *source, bool &match)
{
    match = false;
    if (eq(token, "*"))
    {
        match = true;
        return true;
    }
    const bool suffix = take(token, "*.");
    const bool ipv6 = std::memchr(token.bytes, ':', token.size) != 0;
    if (!token.size || token.size >= FVM_XML_SOCKET_HOST_BYTES || (ipv6 && suffix) ||
        (!ipv6 && (token.bytes[0] == '.' || token.bytes[token.size - 1] == '.')))
    {
        return false;
    }
    const size_t length = std::strlen(source);
    const size_t offset = length >= token.size ? length - token.size : 0;
    match = length == token.size || (suffix && offset > 1 && source[offset - 1] == '.');
    bool numeric = true;
    for (size_t i = 0; i < token.size; ++i)
    {
        const char ch = token.bytes[i];
        const char lower = ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch + ('a' - 'A')) : ch;
        if (!((lower >= 'a' && lower <= (ipv6 ? 'f' : 'z')) || (lower >= '0' && lower <= '9') ||
            (lower == '.' && (!i || token.bytes[i - 1] != '.')) || lower == (ipv6 ? ':' : '-')))
        {
            return false;
        }
        numeric = numeric && (lower == '.' || (lower >= '0' && lower <= '9'));
        match = match && lower == source[offset + i];
    }
    return !suffix || !numeric;
}


/* EN: Check both required attributes, optional HTTPS source condition and a complete empty rule.
 * RU: Проверить обязательные атрибуты, необязательное условие HTTPS и завершённое пустое правило. */
bool rule(Slice &input, const FVM_XmlSocketPolicyProbe &policy, unsigned int port, bool &allowed)
{
    Slice host = {0, 0}, service = {0, 0}, secure = {0, 0};
    for (;;)
    {
        Slice trailing = input;
        spaces(trailing);
        if (take(trailing, "/>"))
        {
            input = trailing;
            break;
        }
        if (take(trailing, ">"))
        {
            if (!layout(trailing) || !take(trailing, "</allow-access-from"))
            {
                return false;
            }
            spaces(trailing);
            if (!take(trailing, ">"))
            {
                return false;
            }
            input = trailing;
            break;
        }
        Slice key, value;
        if (!attribute(input, key, value))
        {
            return false;
        }
        Slice *field = eq(key, "domain") ? &host : eq(key, "to-ports") ? &service : eq(key, "secure") ? &secure : 0;
        if (!field || field->bytes)
        {
            return false;
        }
        *field = value;
    }
    bool host_match, port_match;
    if (!host.bytes || !service.bytes || !domain(host, policy.source, host_match) ||
        !ports(service, port, port_match) || (secure.bytes && !eq(secure, "true") && !eq(secure, "false")))
    {
        return false;
    }
    allowed = allowed || (host_match && port_match && (!secure.bytes || !eq(secure, "true") || policy.secure));
    return true;
}
}


/* EN/RU: See xml_socket_policy.hpp. / См. xml_socket_policy.hpp. */
bool fvm_xml_socket_policy_allows(const char *bytes, size_t size, const FVM_XmlSocketPolicyProbe &policy,
    unsigned int port)
{
    Slice input = {bytes, size};
    take(input, "\357\273\277"); /* Skip an optional UTF-8 BOM. */
    if (!declaration(input) || !layout(input) || !doctype(input) || !layout(input) || !take(input, "<cross-domain-policy"))
    {
        return false;
    }
    spaces(input);
    if (!take(input, ">") || !layout(input))
    {
        return false;
    }
    bool allowed = false;
    while (take(input, "<allow-access-from"))
    {
        if (!rule(input, policy, port, allowed) || !layout(input))
        {
            return false;
        }
    }
    if (!take(input, "</cross-domain-policy"))
    {
        return false;
    }
    spaces(input);
    return take(input, ">") && layout(input) && !input.size && allowed;
}
#endif
