/* Copyright (c) 2026 bhgv
 * EN: Parse explicit, unprivileged RTMP URLs and match a host application grant.
 * RU: Разобрать явные адреса RTMP и сверить с разрешённым приложением.
 */
#include "rtmp_uri.h"
#include <string.h>


/* EN/RU: See rtmp_uri.h. / См. rtmp_uri.h. */
int fvm_rtmp_segment(const char *text, size_t count)
{
    size_t i;
    if (!text || !count || count > FVM_RTMP_SEGMENT_MAX ||
        (text[0] == '.' && (count == 1 || (count == 2 && text[1] == '.'))))
    {
        return 0;
    }
    for (i = 0; i < count; ++i)
    {
        unsigned char ch = (unsigned char)text[i];
        if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
              (ch >= '0' && ch <= '9') || ch == '-' || ch == '_' || ch == '.'))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Validate a nonempty ASCII DNS label without a leading or trailing hyphen.
 * RU: Проверить непустую метку DNS ASCII без дефиса по краям. */
static int host_label(const char *text, size_t count)
{
    if (!count || count > FVM_RTMP_LABEL_MAX || text[0] == '-' || text[count - 1] == '-')
    {
        return 0;
    }
    for (size_t i = 0; i < count; ++i)
    {
        const char ch = text[i];
        if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '-'))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Validate a counted IPv6 literal with at most one compressed run.
 * RU: Проверить литерал IPv6 заданной длины с одним допустимым сокращением. */
static bool ipv6_literal(const char *text, size_t size)
{
    size_t at = 0, groups = 0;
    bool compressed = size >= 2 && text[0] == ':' && text[1] == ':';
    if (compressed)
    {
        at = 2;
    }
    while (at < size)
    {
        const size_t start = at;
        while (at < size && ((text[at] >= '0' && text[at] <= '9') ||
            (text[at] >= 'a' && text[at] <= 'f') || (text[at] >= 'A' && text[at] <= 'F')))
        {
            ++at;
        }
        if (at == start || at - start > 4 || ++groups > 8)
        {
            return false;
        }
        if (at == size)
        {
            break;
        }
        if (text[at++] != ':' || at == size)
        {
            return false;
        }
        if (text[at] == ':')
        {
            if (compressed)
            {
                return false;
            }
            compressed = true;
            ++at;
        }
    }
    return compressed ? groups < 8 : groups == 8;
}


/* EN: Read a literal IPv6 address or a sequence of DNS labels up to the port.
 * RU: Прочитать литерал IPv6 или имя DNS до разделителя порта. */
static bool authority(const char *text, size_t count, size_t &i, FVM_RTMPAddress &address)
{
    if (text[i] == '[')
    {
        const size_t start = ++i;
        while (i < count && text[i] != ']')
        {
            ++i;
        }
        if (i == count || !ipv6_literal(text + start, i - start))
        {
            return false;
        }
        address.host = text + start;
        address.host_size = i++ - start;
        address.ipv6 = 1;
    }
    else
    {
        const size_t start = i;
        size_t label = i;
        for (; i < count && text[i] != ':' && i - start <= FVM_RTMP_HOST_MAX; ++i)
        {
            if (text[i] == '.')
            {
                if (!host_label(text + label, i - label))
                {
                    return false;
                }
                label = i + 1U;
            }
        }
        if (i - start > FVM_RTMP_HOST_MAX || !host_label(text + label, i - label))
        {
            return false;
        }
        address.host = text + start;
        address.host_size = i - start;
    }
    return i < count && text[i++] == ':' && i < count && text[i] != '0';
}


/* EN: Validate the counted authority, port and literal application/media path.
 * RU: Проверить узел, порт, имя приложения и необязательное имя потока. */
static bool valid_url(const char *text, size_t count, int media, FVM_RTMPAddress &address)
{
    static const char plain[] = "rtmp://"; /* Plain RTMP scheme. */
    static const char secure[] = "rtmps://"; /* RTMP enclosed in verified TLS. */
    size_t i = sizeof(plain) - 1;
    unsigned long port = 0;
    if (!text || count <= i || count > FVM_RTMP_URI_MAX)
    {
        return false;
    }
    if (memcmp(text, plain, i))
    {
        i = sizeof(secure) - 1;
        if (count <= i || memcmp(text, secure, i))
        {
            return false;
        }
        address.tls = 1;
    }
    if (!authority(text, count, i, address))
    {
        return false;
    }
    const size_t start = i;
    while (i < count && text[i] >= '0' && text[i] <= '9')
    {
        port = port * 10U + (unsigned long)(text[i++] - '0');
        if (port > FVM_RTMP_PORT_MAX)
        {
            return 0;
        }
    }
    if (i == start || port < FVM_RTMP_PORT_MIN || i == count || text[i++] != '/')
    {
        return 0;
    }
    const size_t app = i;
    while (i < count && text[i] != '/')
    {
        ++i;
    }
    if (!fvm_rtmp_segment(text + app, i - app))
    {
        return 0;
    }
    address.port = (unsigned int)port;
    address.app = text + app;
    address.app_size = i - app;
    if (!media)
    {
        return i == count;
    }
    return i < count && fvm_rtmp_segment(text + i + 1, count - i - 1);
}


/* EN/RU: See rtmp_uri.h. / См. rtmp_uri.h. */
int fvm_rtmp_uri(const char *text, size_t count, int media)
{
    static const char prefix[] = "rtmp://127.0.0.1:"; /* Default grant is numeric loopback only. */
    FVM_RTMPAddress address = FVM_RTMPAddress();
    return text && count >= sizeof(prefix) && !memcmp(text, prefix, sizeof(prefix) - 1) &&
        valid_url(text, count, media, address);
}


/* EN/RU: See rtmp_uri.h. / См. rtmp_uri.h. */
int fvm_rtmp_endpoint(const char *text, size_t count)
{
    FVM_RTMPAddress address;
    return fvm_rtmp_address(text, count, &address);
}


/* EN/RU: See rtmp_uri.h. / См. rtmp_uri.h. */
int fvm_rtmp_address(const char *text, size_t count, FVM_RTMPAddress *out)
{
    FVM_RTMPAddress address = FVM_RTMPAddress();
    if (!out || !valid_url(text, count, 0, address))
    {
        return 0;
    }
    *out = address;
    return 1;
}


/* EN/RU: See rtmp_uri.h. / См. rtmp_uri.h. */
int fvm_rtmp_target(const char *text, size_t count, int media, const char *endpoint)
{
    if (!endpoint)
    {
        return fvm_rtmp_uri(text, count, media);
    }
    const size_t expected = strlen(endpoint);
    if (!text || count < expected || count > FVM_RTMP_URI_MAX || memcmp(text, endpoint, expected))
    {
        return 0;
    }
    return media ? count > expected && text[expected] == '/' &&
        fvm_rtmp_segment(text + expected + 1U, count - expected - 1U) : count == expected;
}
