/* Copyright (c) 2026 bhgv
 * EN: Validate bounded socket and URL policy grammars without entities, VM objects or external loads.
 * RU: Проверка ограниченной грамматики политик сокетов и URL без сущностей, VM и внешних загрузок.
 */
#include "cross_domain_policy.h"
#include <cstring>

#define FVM_CROSS_DOMAIN_MAX_PORT 65535U /* Highest TCP port representable in a socket rule. */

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
        if (value > (FVM_CROSS_DOMAIN_MAX_PORT - digit) / 10U)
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
    if (!token.size || token.size >= FVM_CROSS_DOMAIN_HOST_BYTES || (ipv6 && suffix) ||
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


/* EN: Find an empty rule's close or consume its matching explicit closing tag.
 * RU: Найти конец пустого правила или поглотить его закрывающий тег. */
bool finish(Slice &input, const char *element)
{
    spaces(input);
    if (take(input, "/>"))
    {
        return true;
    }
    if (!take(input, ">") || !layout(input) || !take(input, "</") || !take(input, element))
    {
        return false;
    }
    spaces(input);
    return take(input, ">");
}


/* EN: Read meta-policy from the one bounded site-control element. An HTTP master
 * can permit alternative locations that this implementation does not consult.
 * RU: Прочитать метаполитику из единственного site-control. Дополнительные
 * расположения, допустимые для HTTP, здесь не используются. */
unsigned int site_control(Slice &input, bool socket)
{
    Slice key, value;
    if (!attribute(input, key, value) || !eq(key, "permitted-cross-domain-policies") ||
        !finish(input, "site-control"))
    {
        return FVM_CROSS_DOMAIN_INVALID;
    }
    if (eq(value, "none"))
    {
        return FVM_CROSS_DOMAIN_NONE;
    }
    if (eq(value, "all"))
    {
        return FVM_CROSS_DOMAIN_ALL;
    }
    return eq(value, "master-only") || (!socket && (eq(value, "by-content-type") || eq(value, "by-ftp-filename"))) ?
        FVM_CROSS_DOMAIN_MASTER : FVM_CROSS_DOMAIN_INVALID;
}


#include "cross_domain_policy_headers.inc"

/* EN: Validate a domain rule and accumulate port or HTTP-header permission.
 * RU: Проверить правило домена и учесть допуск порта или заголовка HTTP. */
bool rule(Slice &input, const FVM_CrossDomainRequest &policy, bool header_rule, bool &allowed, bool granted[])
{
    Slice host = {0, 0}, service = {0, 0}, secure = {0, 0};
    for (;;)
    {
        Slice trailing = input;
        spaces(trailing);
        if (take(trailing, "/>") || take(trailing, ">"))
        {
            if (!finish(input, header_rule ? "allow-http-request-headers-from" : "allow-access-from"))
            {
                return false;
            }
            break;
        }
        Slice key, value;
        if (!attribute(input, key, value))
        {
            return false;
        }
        Slice *field = 0;
        if (eq(key, "domain"))
        {
            field = &host;
        }
        else if (eq(key, "secure"))
        {
            field = &secure;
        }
        else if ((policy.port && eq(key, "to-ports")) || (header_rule && eq(key, "headers")))
        {
            field = &service;
        }
        if (!field || field->bytes)
        {
            return false;
        }
        *field = value;
    }
    bool host_match;
    if (!host.bytes || !domain(host, policy.source, host_match) ||
        (secure.bytes && !eq(secure, "true") && !eq(secure, "false")))
    {
        return false;
    }
    const bool require_secure = secure.bytes ? eq(secure, "true") : policy.destination_secure != 0;
    host_match = host_match && (!require_secure || policy.secure);
    if (header_rule)
    {
        return service.bytes && headers(service, policy, granted, host_match);
    }
    bool port_match = !policy.port;
    if (policy.port && (!service.bytes || !ports(service, policy.port, port_match)))
    {
        return false;
    }
    allowed = allowed || (host_match && port_match);
    return true;
}
}


/* EN/RU: See cross_domain_policy.h. / См. cross_domain_policy.h. */
extern "C" unsigned int fvm_cross_domain_policy_evaluate(const char *bytes, size_t size,
    const FVM_CrossDomainRequest *request, int *allowed)
{
    if (!allowed)
    {
        return FVM_CROSS_DOMAIN_INVALID;
    }
    *allowed = 0;
    if (!bytes || !size || size > FVM_CROSS_DOMAIN_POLICY_BYTES || std::memchr(bytes, 0, size) ||
        !request || !request->source || !*request->source || request->header_count > FVM_CROSS_DOMAIN_MAX_HEADERS)
    {
        return FVM_CROSS_DOMAIN_INVALID;
    }
    for (unsigned int i = 0; i < request->header_count; ++i)
    {
        if (!request->headers[i])
        {
            return FVM_CROSS_DOMAIN_INVALID;
        }
    }
    Slice input = {bytes, size};
    take(input, "\357\273\277"); /* Skip an optional UTF-8 BOM. */
    if (!declaration(input) || !layout(input) || !doctype(input) || !layout(input) || !take(input, "<cross-domain-policy"))
    {
        return FVM_CROSS_DOMAIN_INVALID;
    }
    spaces(input);
    unsigned int mode = request->port ? FVM_CROSS_DOMAIN_ALL : FVM_CROSS_DOMAIN_MASTER;
    if (take(input, "/>"))
    {
        return layout(input) && !input.size ? mode : FVM_CROSS_DOMAIN_INVALID;
    }
    if (!take(input, ">") || !layout(input))
    {
        return FVM_CROSS_DOMAIN_INVALID;
    }
    if (take(input, "<site-control"))
    {
        mode = site_control(input, request->port != 0);
        if (!mode || !layout(input))
        {
            return FVM_CROSS_DOMAIN_INVALID;
        }
    }
    bool matched = false;
    bool granted[FVM_CROSS_DOMAIN_MAX_HEADERS] = {false};
    while (!take(input, "</cross-domain-policy"))
    {
        const bool header_rule = !request->port && take(input, "<allow-http-request-headers-from");
        if ((!header_rule && !take(input, "<allow-access-from")) || !rule(input, *request, header_rule, matched, granted) ||
            !layout(input))
        {
            return FVM_CROSS_DOMAIN_INVALID;
        }
    }
    spaces(input);
    if (!take(input, ">") || !layout(input) || input.size)
    {
        return FVM_CROSS_DOMAIN_INVALID;
    }
    for (unsigned int i = 0; i < request->header_count; ++i)
    {
        matched = matched && granted[i];
    }
    *allowed = matched && mode != FVM_CROSS_DOMAIN_NONE;
    return mode;
}
