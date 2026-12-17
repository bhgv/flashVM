/* Copyright (c) 2026 bhgv
 * EN: Derive connection domains from native SWF provenance, never script properties.
 * RU: Определять домен соединения из нативного источника SWF, без свойств скрипта.
 */
#include "connections.hpp"
#include "../movieclip_state.hpp"
#include "flashvm/movieclip.h"
#include <cstring>

namespace fvm_connections
{
namespace
{
const size_t max_hostname = 253; /* Maximum DNS name without its optional terminal dot. */


/* EN: Recognize case-insensitive HTTP(S) without allocating or using the process locale.
 * RU: Распознать HTTP(S) без учёта регистра, выделений памяти и локали процесса. */
bool scheme(const FVM_Value &source, const char *name, size_t length)
{
    if (fvm_string_size(source) < length)
    {
        return false;
    }
    for (size_t i = 0; i < length; ++i)
    {
        const char ch = source.string[i];
        if ((ch >= 'A' && ch <= 'Z' ? ch + ('a' - 'A') : ch) != name[i])
        {
            return false;
        }
    }
    return true;
}
}


/* EN/RU: See connections.hpp. / См. connections.hpp. */
fvm_detail::string hostname(const char *text, size_t size)
{
    const bool bracketed = size >= 2 && text[0] == '[' && text[size - 1] == ']';
    if (bracketed)
    {
        ++text;
        size -= 2;
    }
    const bool ipv6 = std::memchr(text, ':', size) != 0;
    if (!ipv6 && size && text[size - 1] == '.')
    {
        --size;
    }
    if (!size || size > max_hostname || (bracketed && !ipv6))
    {
        return fvm_detail::string();
    }
    char host[max_hostname];
    for (size_t i = 0; i < size; ++i)
    {
        const char ch = text[i];
        host[i] = ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch + ('a' - 'A')) : ch;
        const bool letter = host[i] >= 'a' && host[i] <= (ipv6 ? 'f' : 'z');
        const bool number = ch >= '0' && ch <= '9';
        if (!letter && !number && ch != '.' && !(ipv6 ? ch == ':' : ch == '-'))
        {
            return fvm_detail::string();
        }
    }
    return fvm_detail::string(host, size);
}


/* [GC:] EN/RU: See connections.hpp. / См. connections.hpp. */
Origin origin(FVM_Context *context, FVM_Object *clip)
{
    const unsigned int fallback = context->swf_loaded ? context->swf_info.version : FVM_SWF_VERSION_8;
    if (!clip)
    {
        clip = context->avm1_base_clip ? context->avm1_base_clip : context->swf_root;
    }
    FVM_Value url;
    if (!clip || fvm_movieclip_get_source(context, clip, &url) != FVM_OK)
    {
        fvm_value_undefined(&url);
    }
    unsigned int version = 0;
    if (clip && fvm_movieclip_movie_version(context, clip, &version) != FVM_OK)
    {
        version = 0;
    }
    return origin(url, version ? version : fallback);
}


/* EN/RU: See connections.hpp. / См. connections.hpp. */
Origin origin(const FVM_Value &url, unsigned int version)
{
    Origin result;
    result.domain = "localhost";
    result.version = version;
    result.remote = result.secure = false;
    if (url.type != FVM_VALUE_STRING || !url.string)
    {
        return result;
    }
    const char *const end = url.string + fvm_string_size(url);
    result.source = fvm_detail::string(url.string, static_cast<size_t>(end - url.string));
    const bool secure = scheme(url, "https://", 8);
    if (!secure && !scheme(url, "http://", 7))
    {
        return result;
    }
    const char *const authority = url.string + (secure ? 8 : 7);
    const char *host = authority, *host_end = authority;
    for (const char *p = authority; p != end && *p != '/' && *p != '?' && *p != '#'; ++p)
    {
        if (*p == '@')
        {
            host = p + 1;
        }
        host_end = p + 1;
    }
    if (host == host_end)
    {
        return result;
    }
    const char *port = static_cast<const char *>(std::memchr(host, ':', static_cast<size_t>(host_end - host)));
    if (*host == '[')
    {
        const char *bracket =
            static_cast<const char *>(std::memchr(host, ']', static_cast<size_t>(host_end - host)));
        if (!bracket || (bracket + 1 != host_end && bracket[1] != ':'))
        {
            return result;
        }
        port = bracket + 1;
    }
    const char *const stop = port ? port : host_end;
    const fvm_detail::string domain(hostname(host, static_cast<size_t>(stop - host)));
    if (!domain.empty())
    {
        result.domain = domain;
        result.remote = true;
        result.secure = secure;
    }
    return result;
}


/* EN/RU: See connections.hpp. / См. connections.hpp. */
bool same_origin(const Origin &first, const Origin &second)
{
    return first.remote == second.remote && first.secure == second.secure && first.domain == second.domain;
}
}
