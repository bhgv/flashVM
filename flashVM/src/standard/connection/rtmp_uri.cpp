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


/* EN: Validate the authority and the literal application/play path.
 * RU: Проверить адрес узла и буквальный путь приложения или потока. */
static int valid_url(const char *text, size_t count, int media)
{
    static const char prefix[] = "rtmp://"; /* Exact supported scheme. */
    const size_t host = sizeof(prefix) - 1;
    size_t i = host, label = host;
    unsigned long port = 0;
    if (!text || count <= i || count > FVM_RTMP_URI_MAX || memcmp(text, prefix, i))
    {
        return 0;
    }
    for (; i < count && text[i] != ':' && i - host <= FVM_RTMP_HOST_MAX; ++i)
    {
        if (text[i] == '.')
        {
            if (!host_label(text + label, i - label))
            {
                return 0;
            }
            label = i + 1U;
        }
    }
    if (i == count || text[i] != ':' || i - host > FVM_RTMP_HOST_MAX || !host_label(text + label, i - label) ||
        ++i == count || text[i] == '0')
    {
        return 0;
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
    return text && count >= sizeof(prefix) && !memcmp(text, prefix, sizeof(prefix) - 1) &&
        valid_url(text, count, media);
}


/* EN/RU: See rtmp_uri.h. / См. rtmp_uri.h. */
int fvm_rtmp_endpoint(const char *text, size_t count)
{
    return valid_url(text, count, 0);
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
