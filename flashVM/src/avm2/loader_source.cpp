/* Copyright (c) 2026 bhgv
 * [GC:] EN: Lease a rooted movie-relative source from the host VFS.
 * RU: Получить у хоста VFS источник относительно удерживаемого фильма.
 */
#include "loader_source.hpp"
#include "domain_resource.hpp"
#include "initializer.hpp"
#include "../core/runtime.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../core/native_call_guard.hpp"
#include "flashvm/movieclip.h"
#include "../swf/import_assets.hpp"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;


/* [GC:] EN/RU: See loader_source.hpp. / См. loader_source.hpp. */
FVM_Result read_movie_origin(FVM_Context *context, FVM_Object *root, FVM_Value &out)
{
    const FVM_Result result = fvm_movieclip_get_source(context, root, &out);
    if (result != FVM_NOT_FOUND)
    {
        return result;
    }
    if (context->swf_library_base.empty())
    {
        out = object(0);
        return FVM_OK;
    }
    const fvm_detail::string &base = context->swf_library_base;
    return fvm_native_result(context, fvm_value_string_bytes(&out, base.data(), base.size()), &out);
}


/* [GC:] EN/RU: See loader_source.hpp. / См. loader_source.hpp. */
FVM_Result read_load_origin(FVM_Object *domain, FVM_Value &out)
{
    FVM_AVM2Movie *movie = fvm_avm2_domain_plan(domain);
    FVM_Object *root = 0;
    if (!movie || private_object(movie->library, "root", root) != FVM_OK)
    {
        return FVM_NOT_FOUND;
    }
    return read_movie_origin(domain->owner, root, out);
}


/* EN: Use the originating movie's base for nested relative imports.
 * RU: Использовать базовый адрес исходного фильма для вложенных относительных импортов. */
static FVM_Result load_base(FVM_Object *domain, fvm_detail::string &location)
{
    FVM_Context *context = domain->owner;
    FVM_Object *root = 0;
    if (private_object(fvm_avm2_domain_plan(domain)->library, "root", root) != FVM_OK)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Value base;
    const FVM_Result found = fvm_movieclip_get_source(context, root, &base);
    if (found != FVM_OK && found != FVM_NOT_FOUND)
    {
        return found;
    }
    location = found == FVM_OK ? fvm_detail::string(base.string, fvm_value_string_size(&base)) :
        context->swf_library_base;
    return FVM_OK;
}


/* EN/RU: See loader_source.hpp. / См. loader_source.hpp. */
FVM_Result load_reference(FVM_Object *domain, const FVM_Value &url, fvm_detail::string &base,
                          fvm_detail::string &reference)
{
    const size_t size = fvm_value_string_size(&url);
    if (url.type != FVM_VALUE_STRING || !size || size > FVM_SWF_IMPORT_LOCATION_MAX || std::memchr(url.string, 0, size))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < size; ++i)
    {
        if (std::strchr(":\\?#", url.string[i]))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    const FVM_Result result = load_base(domain, base);
    if (result == FVM_OK)
    {
        reference = fvm_detail::string(url.string, size);
    }
    return result;
}


/* EN: Obtain bytes from the rooted snapshot or resolve a counted VFS reference.
 * RU: Взять байты из удерживаемого снимка или разрешить адрес VFS с известной длиной. */
FVM_Result read_source(FVM_Object *domain, const FVM_Value &url, const ByteArray *memory, LoadSource &source,
                       bool allow_empty)
{
    FVM_Context *context = domain->owner;
    if (memory)
    {
        const FVM_Result result = load_base(domain, source.location);
        if (result != FVM_OK)
        {
            return result;
        }
        source.value.bytes = memory->data.begin();
        source.value.size = memory->data.size();
        source.value.location = source.location.empty() ? "/" : source.location.c_str();
        return FVM_OK;
    }
    if (!context->swf_library_reader)
    {
        return FVM_NOT_FOUND;
    }
    fvm_detail::string reference;
    FVM_Result result = load_reference(domain, url, source.location, reference);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_NativeCallGuard guard(context);
    result = context->swf_library_reader(source.location.c_str(), reference.c_str(), &source.value,
                                         context->swf_library_userdata);
    if (result != FVM_OK)
    {
        return result;
    }
    return ((source.value.bytes && source.value.size) || (allow_empty && !source.value.size)) && source.value.location && *source.value.location &&
        std::strlen(source.value.location) <= FVM_SWF_IMPORT_LOCATION_MAX ? FVM_OK : FVM_INVALID_ARGUMENT;
}


}
