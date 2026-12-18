/* Copyright (c) 2026 bhgv
 * EN: Partition local shared objects by the requesting movie's origin and path scope.
 * RU: Разделение локальных общих объектов по источнику и пути вызывающего фильма.
 */
#include "shared_object.hpp"
#include "../../core/string_internal.hpp"
#include "../../avm2/movie_security.hpp"
#include "../connection/local_connection.hpp"
#include "../movieclip_state.hpp"
#include "flashvm/execution.h"
#include "flashvm/movieclip.h"
#include <cstring>

namespace
{
const size_t max_name = 1024U;        /* Maximum storage name in counted UTF-8 bytes. */
const char legacy_web[] = "legacy-web:"; /* Separate the opt-in scope from exact-domain records. */
const char separator = '\x1f';       /* Internal key delimiter excluded from URL, name and path input. */


/* EN: Append an exact source span to a private key builder.
 * RU: Добавить байты заданной длины в закрытый буфер ключа. */
void append(fvm_detail::vector<char> &bytes, const char *data, size_t count)
{
    const size_t offset = bytes.size();
    bytes.resize(offset + count);
    if (count)
    {
        std::memcpy(bytes.begin() + offset, data, count);
    }
}


/* EN: Accept only nonempty counted input without control bytes or embedded NUL.
 * RU: Принять непустые байты заданной длины без управляющих символов и внутренних нулей. */
bool path_text(const FVM_Value &value)
{
    if (value.type != FVM_VALUE_STRING || !value.string)
    {
        return false;
    }
    const size_t size = fvm_string_size(value);
    if (!size)
    {
        return false;
    }
    for (size_t i = 0; i < size; ++i)
    {
        const unsigned char byte = (unsigned char)value.string[i];
        if (byte < ' ' || byte == 127)
        {
            return false;
        }
    }
    return true;
}


/* EN: Admit legal local-object names while rejecting URL and path separators used by storage.
 * RU: Принять допустимое имя локального объекта без разделителей URL и хранилища. */
bool object_name(const FVM_Value &value)
{
    if (!path_text(value) || fvm_string_size(value) > max_name)
    {
        return false;
    }
    const char forbidden[] = " ~%&\\;:\"',<>?#";
    for (size_t i = 0; i < fvm_string_size(value); ++i)
    {
        if (std::strchr(forbidden, value.string[i]))
        {
            return false;
        }
    }
    return true;
}


/* EN: Strip query/fragment and read the authoritative location supplied by the movie host.
 * RU: Удалить запрос и фрагмент из адреса, установленного хостом фильма. */
void source(FVM_Context *context, FVM_Value &out)
{
    fvm_value_undefined(&out);
    FVM_Object *clip = context->avm1_base_clip ? context->avm1_base_clip : context->swf_root;
    if (clip && fvm_movieclip_get_source(context, clip, &out) != FVM_OK)
    {
        fvm_value_undefined(&out);
    }
}


/* EN: Split a supported URL into an origin, its complete path and secure-transport status.
 * For native files, only the local file namespace is used as the origin.
 * RU: Разделить URL на источник, полный путь и признак защищённого транспорта.
 * Для нативных файлов использовать область локальных файлов. */
bool source_scope(const FVM_Value &source_value, fvm_detail::string &origin, fvm_detail::string &path, bool &secure)
{
    const bool present = path_text(source_value);
    const char *first = present ? source_value.string : "/";
    const size_t size = present ? fvm_string_size(source_value) : 1;
    const char *end = first + size;
    for (const char *i = first; i != end; ++i)
    {
        if (*i == '#' || *i == '?')
        {
            end = i;
            break;
        }
    }
    secure = end - first >= 8 && !std::memcmp(first, "https://", 8);
    const bool web = secure || (end - first >= 7 && !std::memcmp(first, "http://", 7));
    const bool file_url = end - first >= 7 && !std::memcmp(first, "file://", 7);
    const char *scheme = std::strstr(first, "://");
    if (scheme && scheme < end && !file_url)
    {
        const char *domain = scheme + 3;
        if (domain > end)
        {
            return false;
        }
        const char *slash = static_cast<const char *>(std::memchr(domain, '/', (size_t)(end - domain)));
        const char *last = slash ? slash : end;
        if (domain == last || std::memchr(domain, '@', (size_t)(last - domain)))
        {
            return false;
        }
        fvm_detail::vector<char> lowered;
        if (web)
        {
            append(lowered, "web:", 4);
        }
        else
        {
            append(lowered, "resource:", 9);
            append(lowered, first, (size_t)(domain - first));
        }
        for (const char *i = domain; i != last; ++i)
        {
            const char byte = *i >= 'A' && *i <= 'Z' ? (char)(*i - 'A' + 'a') : *i;
            lowered.push_back(byte);
        }
        origin = fvm_detail::string(lowered.begin(), lowered.size());
        first = last;
    }
    else
    {
        origin = fvm_detail::string("file:");
        if (file_url)
        {
            first += 7;
        }
    }
    fvm_detail::vector<char> slashes;
    if (first == end || (*first != '/' && *first != '\\'))
    {
        slashes.push_back('/');
    }
    for (const char *i = first; i != end; ++i)
    {
        slashes.push_back(*i == '\\' ? '/' : *i);
    }
    path = fvm_detail::string(slashes.begin(), slashes.size());
    return true;
}


/* EN: Accept an explicit location scope only when it is a component prefix of the caller path.
 * RU: Разрешить явную область только при совпадении компонентов начала пути вызывающего. */
bool contains_path(const fvm_detail::string &full, const FVM_Value &candidate, fvm_detail::string &scope)
{
    size_t length = fvm_string_size(candidate);
    if (!length)
    {
        scope = full;
        return true;
    }
    if (!path_text(candidate) || candidate.string[0] != '/')
    {
        return false;
    }
    while (length > 1 && candidate.string[length - 1] == '/')
    {
        --length;
    }
    if (length > full.size() || std::memcmp(full.data(), candidate.string, length) ||
        (length != 1 && length < full.size() && full[length] != '/'))
    {
        return false;
    }
    scope = fvm_detail::string(candidate.string, length);
    return true;
}
}


/* [GC:] EN/RU: See shared_object.hpp. / См. shared_object.hpp. */
FVM_Result fvm_shared_object_key(FVM_Context *context, unsigned int argc, const FVM_Value *argv,
    fvm_detail::string &name, fvm_detail::string &key, fvm_detail::string &older_key)
{
    FVM_Value text, location;
    if (!argc)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Result result = fvm_exec_to_string(context, argv, &text);
    if (result != FVM_OK || !object_name(text))
    {
        return result == FVM_OK ? FVM_NOT_FOUND : result;
    }
    name = fvm_detail::string(text.string, fvm_string_size(text));
    source(context, location);
    fvm_detail::string origin, path, scope;
    bool secure = false;
    const bool secure_only = argc >= 3 && argv[2].type == FVM_VALUE_BOOLEAN && argv[2].boolean;
    if (!source_scope(location, origin, path, secure) || (secure_only && !secure))
    {
        return FVM_NOT_FOUND;
    }
    scope = path;
    if (argc >= 2 && argv[1].type != FVM_VALUE_UNDEFINED && argv[1].type != FVM_VALUE_NULL)
    {
        result = fvm_exec_to_string(context, argv + 1, &text);
        if (result != FVM_OK || !contains_path(path, text, scope))
        {
            return result == FVM_OK ? FVM_NOT_FOUND : result;
        }
    }
    fvm_detail::vector<char> parts;
    append(parts, origin.data(), origin.size());
    parts.push_back(secure_only ? 'S' : 'N');
    parts.push_back(separator);
    append(parts, scope.data(), scope.size());
    parts.push_back(separator);
    append(parts, name.data(), name.size());
    key = fvm_detail::string(parts.begin(), parts.size());
    const fvm_connections::Origin caller = fvm_connections::origin(location, 0);
    if (!caller.remote || origin.size() < 4 || std::memcmp(origin.data(), "web:", 4))
    {
        return FVM_OK;
    }
    unsigned int version = 0;
    fvm_movieclip_movie_version(context, context->avm1_base_clip, &version);
    const bool legacy = context->avm2_calling_movie ? !fvm_avm2::exact_movie_settings(context) :
        version == FVM_SWF_VERSION_6;
    if (legacy)
    {
        const char *authority = origin.c_str() + 4;
        const char *port = std::strchr(authority, ':');
        if (*authority == '[')
        {
            const char *end = std::strchr(authority, ']');
            port = end && end[1] == ':' ? end + 1 : 0;
        }
        fvm_detail::vector<char> legacy_parts;
        append(legacy_parts, legacy_web, sizeof(legacy_web) - 1);
        const char *const host = fvm_local::domain_name(caller.domain.c_str(), true);
        append(legacy_parts, host, std::strlen(host));
        if (port)
        {
            append(legacy_parts, port, std::strlen(port));
        }
        append(legacy_parts, parts.begin() + origin.size(), parts.size() - origin.size());
        older_key = key;
        key = fvm_detail::string(legacy_parts.begin(), legacy_parts.size());
    }
    fvm_avm2::lock_movie_settings(context);
    return FVM_OK;
}
