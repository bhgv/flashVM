/* Copyright (c) 2026 bhgv
 * EN: Validate HTTP header permission lists inside the bounded policy parser.
 * RU: Проверка списков допустимых заголовков HTTP при разборе политик.
 */

/* EN: Validate a comma-separated case-insensitive HTTP header list with optional
 * trailing wildcards. Record which outgoing request headers the rule permits.
 * RU: Проверить список заголовков HTTP без учёта регистра со звёздочкой в конце.
 * Отметить заголовки запроса, допущенные правилом. */
bool headers(Slice input, const FVM_CrossDomainRequest &policy, bool granted[], bool host_match)
{
    for (;;)
    {
        spaces(input);
        size_t length = 0;
        while (length < input.size && !white(input.bytes[length]) && input.bytes[length] != ',')
        {
            const char ch = input.bytes[length];
            if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') ||
                std::strchr("!#$%&'+-.^_`|~*", ch)))
            {
                return false;
            }
            ++length;
        }
        if (!length || length > FVM_CROSS_DOMAIN_HEADER_BYTES)
        {
            return false;
        }
        const bool prefix = input.bytes[length - 1] == '*';
        const size_t count = prefix ? length - 1 : length;
        if (std::memchr(input.bytes, '*', count))
        {
            return false;
        }
        for (unsigned int i = 0; host_match && i < policy.header_count; ++i)
        {
            const size_t name_size = std::strlen(policy.headers[i]);
            bool matches = prefix ? name_size >= count : name_size == count;
            for (size_t j = 0; matches && j < count; ++j)
            {
                char a = input.bytes[j], b = policy.headers[i][j];
                a = a >= 'A' && a <= 'Z' ? static_cast<char>(a + ('a' - 'A')) : a;
                b = b >= 'A' && b <= 'Z' ? static_cast<char>(b + ('a' - 'A')) : b;
                matches = a == b;
            }
            granted[i] = granted[i] || matches;
        }
        input.bytes += length;
        input.size -= length;
        spaces(input);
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
