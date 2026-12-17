/* Copyright (c) 2026 bhgv
 * EN: Recognize resolved local and network paths before exposing media data.
 * RU: Проверить вид локального или сетевого пути перед выдачей данных.
 */
#ifndef FVM_AVM2_MEDIA_ORIGIN_HPP
#define FVM_AVM2_MEDIA_ORIGIN_HPP
#include "../standard/connection/connections.hpp"
#include <cstring>

namespace fvm_avm2
{


/* EN: Accept resolved local paths and HTTP(S) origins supplied by the host.
 * RU: Принимать разрешённые локальные пути и источники HTTP(S) от хоста. */
inline bool verified_location(const FVM_Value &value, const fvm_connections::Origin &origin)
{
    if (origin.remote)
    {
        return true;
    }
    if (value.type != FVM_VALUE_STRING)
    {
        return false;
    }
    const size_t size = fvm_value_string_size(&value);
    const char *path = value.string;
    if (!size || (size > 1 && (path[0] == '/' || path[0] == '\\') && (path[1] == '/' || path[1] == '\\')))
    {
        return false;
    }
    if (!std::memchr(path, ':', size))
    {
        return true;
    }
    return size > 2 && ((path[0] >= 'a' && path[0] <= 'z') || (path[0] >= 'A' && path[0] <= 'Z')) &&
        path[1] == ':' && (path[2] == '/' || path[2] == '\\');
}
}
#endif
