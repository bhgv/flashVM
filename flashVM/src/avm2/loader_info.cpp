/* Copyright (c) 2026 bhgv
 * [GC:] EN: Share LoaderInfo along the display tree, with native roots for loaded media.
 * RU: Переиспользовать LoaderInfo в дереве сцены с нативными корнями загруженных ресурсов.
 */
#include "loader_info.hpp"
#include "abc_ids.h"
#include "domain_resource.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "loader_source.hpp"
#include "loader_state.hpp"
#include "movie_security.hpp"
#include "stage.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/connection/connections.hpp"
#include "../standard/data/data_internal.hpp"
#include "../standard/movieclip_provenance_constants.h"
#include "flashvm/swf.h"
#include <cstring>

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;


/* EN/RU: See loader_info.hpp. / См. loader_info.hpp. */
FVM_Result new_loader_info(FVM_Context *context, FVM_Object *loader, FVM_Object *&out)
{
    FVM_Object *info = 0;
    FVM_Result result = fvm_object_create(context, &info);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, info);
    FVM_Object *listeners = 0;
    result = fvm_object_create(context, &listeners);
    if (result != FVM_OK)
    {
        return result;
    }
    info->resource_kind = FVM_RESOURCE_AVM2_LOADER_INFO;
    info->indexed[InfoLoader] = object(loader);
    info->indexed[InfoContent] = object(0);
    info->indexed[InfoJob] = object(0);
    info->indexed[InfoListeners] = object(listeners);
    info->indexed[InfoSequence] = number(0);
    info->indexed[InfoURL] = object(0);
    info->indexed[InfoBytes] = number(0);
    info->indexed[InfoBytesTotal] = number(0);
    info->indexed[InfoType] = object(0);
    info->indexed[InfoLoaderURL] = object(0);
    out = info;
    return FVM_OK;
}

namespace
{


/* [GC:] EN: Publish a single managed LoaderInfo on the rooted main SWF, using its
 * authored library metadata and original encoded byte count. data owns the result.
 * RU: Опубликовать один управляемый LoaderInfo для удерживаемого главного SWF.
 * Используются исходные метаданные словаря и размер входного файла. data удерживает результат. */
FVM_Result main_info(FVM_Object &root, FVM_Object &data, FVM_Value &out)
{
    FVM_Context *context = root.owner;
    FVM_Object *library = 0;
    FVM_Result result = private_object(&data, "library", library);
    FVM_Object *info = 0;
    if (result == FVM_OK)
    {
        result = new_loader_info(context, 0, info);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, info);
    info->indexed[InfoContent] = object(&root);
    info->indexed[InfoBytes] = number(static_cast<double>(context->swf_source_size));
    info->indexed[InfoBytesTotal] = load_slot(info, InfoBytes);
    field(library, FVM_MOVIECLIP_LIBRARY_WIDTH_NAME, info->indexed[InfoWidth]);
    field(library, FVM_MOVIECLIP_LIBRARY_HEIGHT_NAME, info->indexed[InfoHeight]);
    field(library, FVM_MOVIECLIP_LIBRARY_RATE_NAME, info->indexed[InfoRate]);
    info->indexed[InfoVersion] = number(context->swf_info.version);
    info->indexed[InfoVMVersion] = number(context->swf_is_avm2 ? FVM_AVM2_LOADER_AVM2_VERSION :
                                        FVM_AVM2_LOADER_AVM1_VERSION);
    FVM_Value url, type;
    result = read_movie_origin(context, &root, url);
    if (result != FVM_OK)
    {
        return result;
    }
    info->indexed[InfoURL] = url;
    info->indexed[InfoLoaderURL] = url;
    result = fvm_native_result(context, fvm_value_string(&type, "application/x-shockwave-flash"), &type);
    if (result == FVM_OK)
    {
        info->indexed[InfoType] = type;
        out = object(info);
        data.properties[ContentInfoKey] = out;
    }
    return result;
}
}


/* EN/RU: See loader_info.hpp. / См. loader_info.hpp. */
FVM_Result read_display_loader_info(FVM_Object &display, FVM_Value &out)
{
    FVM_Context *context = display.owner;
    out = object(0);
    FVM_Object *node = &display;
    for (unsigned int depth = 0; node && depth <= FVM_MOVIECLIP_ADVANCE_MAX_DEPTH; ++depth)
    {
        if (is_stage(context, object(node)))
        {
            return FVM_OK;
        }
        FVM_Object *data = 0;
        if (state(node, data) != FVM_OK)
        {
            return FVM_NOT_FOUND;
        }
        FVM_Object *info = 0;
        if (private_object(data, ContentInfoKey, info) == FVM_OK &&
            info->resource_kind == FVM_RESOURCE_AVM2_LOADER_INFO && load_object(info, InfoContent) == node)
        {
            out = object(info);
            return FVM_OK;
        }
        if (node == context->swf_root)
        {
            return main_info(*node, *data, out);
        }
        node = observable_display_parent(node);
    }
    return node ? FVM_INVALID_ARGUMENT : FVM_OK;
}


/* [GC:] EN/RU: See loader_info.hpp. / См. loader_info.hpp. */
FVM_Result read_loader_parameters(FVM_Object &info, FVM_Value &out)
{
    FVM_Context *context = info.owner;
    if (!load_object(&info, InfoContent))
    {
        return raise_error(context, NativeError, "LoaderInfo parameters are unavailable",
                           FVM_AVM2_LOADER_INFO_PENDING_ERROR);
    }
    FVM_Object *parameters = 0;
    FVM_Result result = fvm_object_create(context, &parameters);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, parameters);
    parameters->prototype = context->object_builtin_prototype;
    parameters->resource_kind = FVM_RESOURCE_OBJECT;
    const FVM_Value url = load_slot(&info, InfoURL);
    if (url.type == FVM_VALUE_STRING)
    {
        const size_t size = fvm_value_string_size(&url);
        const char *fragment = static_cast<const char *>(std::memchr(url.string, '#', size));
        const char *end = fragment ? fragment : url.string + size;
        const char *query = static_cast<const char *>(std::memchr(url.string, '?', end - url.string));
        if (query && ++query != end)
        {
            result = fvm_data::decode_form(context, parameters, query, end - query);
        }
    }
    if (result == FVM_OK)
    {
        out = object(parameters);
    }
    return result;
}


/* [GC:] EN/RU: See loader_info.hpp. / См. loader_info.hpp. */
FVM_Result read_loader_shared_events(FVM_Object &info, FVM_Value &out)
{
    FVM_Object *channel = load_object(&info, InfoSharedEvents);
    if (!channel)
    {
        const FVM_Result result = fvm_object_create(info.owner, &channel);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope retained(info.owner, channel);
        channel->resource_kind = FVM_RESOURCE_AVM2_EVENT_DISPATCHER;
        info.indexed[InfoSharedEvents] = object(channel);
    }
    out = object(channel);
    return FVM_OK;
}


/* [GC:] EN/RU: See loader_info.hpp. / См. loader_info.hpp. */
FVM_Result read_loader_relationship(FVM_Object &info, const FVM_Value &name, FVM_Value &out)
{
    if (!(load_name(name, "sameDomain") || load_name(name, "childAllowsParent") ||
          load_name(name, "parentAllowsChild")))
    {
        return FVM_NOT_FOUND;
    }
    if (!load_object(&info, InfoContent))
    {
        return raise_error(info.owner, NativeError, "LoaderInfo relationship is unavailable",
                           FVM_AVM2_LOADER_INFO_PENDING_ERROR);
    }
    const fvm_connections::Origin child = fvm_connections::origin(load_slot(&info, InfoURL), 0);
    const fvm_connections::Origin parent = fvm_connections::origin(load_slot(&info, InfoLoaderURL), 0);
    bool allowed = fvm_connections::same_origin(child, parent);
    if (!allowed && load_name(name, "childAllowsParent"))
    {
        allowed = movie_allows_script(display_security_movie(load_object(&info, InfoContent)), parent, child);
    }
    if (!allowed && load_name(name, "parentAllowsChild"))
    {
        allowed = movie_allows_script(load_object(&info, InfoOwnerMovie), child, parent);
    }
    fvm_value_boolean(&out, allowed);
    return FVM_OK;
}


/* [GC:] EN/RU: See loader_info.hpp. / См. loader_info.hpp. */
FVM_Result loader_info_for_definition(FVM_Context *context, const FVM_Value &value, FVM_Value &out)
{
    FVM_AVM2Movie *domain = fvm_avm2_class_domain(context, value);
    if (!domain)
    {
        domain = instance_domain(context, value);
    }
    FVM_Object *root = 0;
    if (!domain || private_object(domain->library, "root", root) != FVM_OK)
    {
        out = object(0);
        return FVM_OK;
    }
    return read_display_loader_info(*root, out);
}
}
