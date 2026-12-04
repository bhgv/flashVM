/* Copyright (c) 2026 bhgv
 * EN: Accept only explicit, unprivileged RTMP URLs on numeric IPv4 loopback.
 * RU: Принимать только явные RTMP-адреса на непривилегированных портах IPv4 loopback.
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


/* EN/RU: See rtmp_uri.h. / См. rtmp_uri.h. */
int fvm_rtmp_uri(const char *text, size_t count, int media)
{
    static const char prefix[] = "rtmp://127.0.0.1:"; /* Exact scheme, address and port delimiter. */
    size_t i = sizeof(prefix) - 1, start = i;
    size_t app;
    unsigned long port = 0;
    if (!text || count <= i || count > FVM_RTMP_URI_MAX || memcmp(text, prefix, i) || text[i] == '0')
    {
        return 0;
    }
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
    app = i;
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
