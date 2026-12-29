/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve AVM2 capture consent from native source provenance only.
 * RU: Проверять разрешения захвата AVM2 по нативному происхождению фильма.
 */
#include "capture_origin.hpp"
#include "connection/connections.hpp"
#include "movieclip_storage.hpp"
#include "../avm2/domain_resource.hpp"
#include "../avm2/movie_security.hpp"
#include "flashvm/movieclip.h"
#include <cstring>

namespace fvm_capture
{
namespace
{
const size_t max_url = 4096; /* Bound the retained grant / Предел размера разрешения. */


/* [GC:] EN: Return the registered script root of a live domain, never a VFS
 * fallback path or a script property. Null means missing or unloaded.
 * RU: Получить зарегистрированный корень domain без подстановки пути VFS
 * или свойства скрипта. Ноль означает отсутствие или выгрузку. */
FVM_Object *root(FVM_Object *domain)
{
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(domain);
    FVM_Object *clip = 0;
    return plan && plan->library && fvm_movieclip_storage::private_object(plan->library, "root", clip) == FVM_OK ? clip : 0;
}
}


/* [GC:] EN/RU: See capture_origin.hpp. / См. capture_origin.hpp. */
FVM_Result permission(FVM_Context *context, FVM_Object *movie, fvm_detail::string &url)
{
    if (!movie)
    {
        fvm_detail::string().swap(url);
        return FVM_OK;
    }
    if (movie->owner != context || movie->resource_kind != FVM_RESOURCE_MOVIECLIP ||
        root(fvm_avm2::display_security_movie(movie)) != movie)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value source;
    const FVM_Result read = fvm_movieclip_get_source(context, movie, &source);
    if (read != FVM_OK)
    {
        return read;
    }
    if (source.type != FVM_VALUE_STRING || !source.string)
    {
        return FVM_UNSUPPORTED;
    }
    const size_t size = fvm_value_string_size(&source);
    if (!size || size > max_url)
    {
        return FVM_UNSUPPORTED;
    }
    for (size_t i = 0; i < size; ++i)
    {
        const unsigned char c = static_cast<unsigned char>(source.string[i]);
        if (c <= 32 || c == 127 || c == '\\' || c == '@')
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    fvm_connections::Origin origin = fvm_connections::origin(source, 0);
    if (!origin.remote)
    {
        return FVM_UNSUPPORTED;
    }
    url.swap(origin.source);
    return FVM_OK;
}


/* [GC:] EN/RU: See capture_origin.hpp. / См. capture_origin.hpp. */
bool allowed(FVM_Context *context, const fvm_detail::string &url)
{
    if (url.empty())
    {
        return true;
    }
    FVM_Object *movie = root(context->avm2_calling_movie);
    FVM_Value source;
    return movie && fvm_movieclip_get_source(context, movie, &source) == FVM_OK &&
        source.type == FVM_VALUE_STRING && source.string && fvm_value_string_size(&source) == url.size() &&
        !std::memcmp(source.string, url.data(), url.size());
}
}
