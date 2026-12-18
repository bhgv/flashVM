/* Copyright (c) 2026 bhgv
 * [GC:] EN: Decode SWF and standalone image sources into Loader children.
 * RU: Декодировать SWF и отдельные изображения в потомков Loader.
 */
#include "loader_content.hpp"
#include "loader_security.hpp"
#include "bitmap.hpp"
#include "display_events.hpp"
#include "domain_resource.hpp"
#include "initializer.hpp"
#include "graphics.hpp"
#include "input_target.hpp"
#include "input_events.hpp"
#include "library_values.hpp"
#include "loader_scope.hpp"
#include "loader_state.hpp"
#include "loader_stream.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/bitmap_stream.hpp"
#include "../standard/bitmap_state.hpp"
#include "../standard/movieclip_order.hpp"
#include "../standard/movieclip_provenance_constants.h"
#include "../standard/movieclip_scene.hpp"
#include "flashvm/movieclip.h"
#include "../swf/format_constants.h"
#include "../swf/import_assets.hpp"
#include <cstdio>
#include <new>

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;
namespace
{


/* [GC:] EN: Guard removal callbacks on a rooted LoaderInfo, allowing them to
 * enqueue a replacement without recursively detaching the same child.
 * RU: Защитить события удаления в удерживаемом LoaderInfo. Обработчик может
 * поставить новый запрос без повторного удаления того же потомка. */
class ContentRemoval
{
    FVM_Object *info_; /* Borrowed LoaderInfo owned by the active call. */

  public:


    /* EN: Mark info while dispatching removal. RU: Отметить info на время удаления. */
    explicit ContentRemoval(FVM_Object *info) : info_(info)
    {
        fvm_value_boolean(&info_->indexed[InfoRemoving], true);
    }


    /* EN: Restore the flag on any exit. RU: Снять флаг при любом выходе. */
    ~ContentRemoval()
    {
        fvm_value_boolean(&info_->indexed[InfoRemoving], false);
    }
};


/* [GC:] EN: Link a private SWF against the job's application scope before attaching it to Loader.
 * RU: Связать частный SWF с доменом приложения задачи до подсоединения к Loader. */
FVM_Result install_movie(FVM_Object &job, const FVM_SWFLibrarySource &source, FVM_ExecutionWorkScope &work,
                         FVM_Object *loader, FVM_Object *&content)
{
    FVM_Context *context = job.owner;
    FVM_Object *origin = load_object(&job, JobDomain);
    if (!origin || !source.bytes || !source.location || !*source.location)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *scope = load_object(&job, JobTarget);
    if (!scope)
    {
        FVM_Value parent_scope;
        const FVM_Result result = application_domain(*origin, parent_scope);
        if (result != FVM_OK)
        {
            return result;
        }
        scope = parent_scope.object;
    }
    FVM_ObjectRootScope retained_scope(context, scope);
    FVM_Object *children = 0;
    FVM_Result result = fvm_movieclip_scene_children(loader, &children);
    if (result != FVM_OK)
    {
        return result;
    }
    unsigned long slot = FVM_MOVIECLIP_CHILD_SLOT_BIAS;
    for (Slots::const_iterator i = children->indexed.begin(); i != children->indexed.end(); ++i)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        if (i->first >= slot)
        {
            slot = i->first + 1;
        }
    }
    const unsigned long depth = slot - FVM_MOVIECLIP_CHILD_SLOT_BIAS;
    if (depth > FVM_MOVIECLIP_MAX_PUBLIC_DEPTH)
    {
        return FVM_UNSUPPORTED;
    }
    char name[32];
    std::snprintf(name, sizeof(name), "loaded%lu", depth);
    result = fvm_swf::import_from(context, source.bytes, source.size, name, 0,
        source.location, &content, true, scope);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, content);
    if (avm1_loading_disabled(context))
    {
        FVM_SWFDocumentInfo document;
        document.struct_size = sizeof(document);
        result = fvm_movieclip_swf_document_info(context, content, &document);
        if (result != FVM_OK || !(document.file_attributes & FVM_SWF_FILE_ATTRIBUTES_AS3))
        {
            return result == FVM_OK ? FVM_UNSUPPORTED : result;
        }
    }
    result = fvm_movieclip_scene_children(loader, &children);
    fvm_scene_order::Order order;
    if (result == FVM_OK)
    {
        result = fvm_scene_order::read(*children, order, work);
    }
    return result == FVM_OK ? fvm_scene_order::attach(*loader, *children, *content, order, order.size(), work, true, &slot) : result;
}


/* [GC:] EN: Decode the borrowed VFS buffer into a newly attached Bitmap.
 * If image is provided, copy the pixels already decoded by the stream.
 * RU: Декодировать заимствованные байты VFS в новый прикреплённый Bitmap.
 * Если задан image, скопировать пиксели, уже декодированные потоком. */
FVM_Result install_image(FVM_Object &job, const FVM_SWFLibrarySource &source, FVM_BitmapImageFormat format,
                         FVM_ExecutionWorkScope &work, FVM_Object *&content, const FVM_BitmapStream *image)
{
    FVM_Context *context = job.owner;
    FVM_AVM2Movie *domain = fvm_avm2_domain_plan(load_object(&job, JobDomain));
    if (!domain)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_NativeCallGuard guard(context);
    FVM_Value args[3], bitmap;
    FVM_Result result;
    if (image)
    {
        unsigned width, height;
        const unsigned char *pixels = image->pixels(width, height);
        if (!pixels)
        {
            return FVM_INVALID_ARGUMENT;
        }
        fvm_detail::vector<unsigned char> rgba;
        rgba.assign(pixels, pixels + static_cast<size_t>(width) * height * 4);
        result = fvm_bitmap_create_pixels(context, width, height, image->transparent(), rgba, &args[0]);
    }
    else
    {
        result = fvm_bitmap_decode_bytes(context, format, static_cast<const unsigned char *>(source.bytes),
                                         source.size, args[0]);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope data_root(context, args[0].object);
    const FVM_BitmapState *pixels = fvm_bitmap_pixels(args[0].object);
    if (!pixels)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_string(&args[1], "auto");
    fvm_value_boolean(&args[2], 0);
    result = new_bitmap_display(context, domain->library, args, bitmap);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope display_root(context, bitmap.object);
    FVM_Object *info = load_object(&job, JobInfo);
    FVM_Object *loader = load_object(info, InfoLoader);
    FVM_Object *children = 0;
    result = fvm_movieclip_scene_children(loader, &children);
    fvm_scene_order::Order order;
    if (result == FVM_OK)
    {
        result = fvm_scene_order::read(*children, order, work);
    }
    if (result == FVM_OK)
    {
        result = fvm_scene_order::attach(*loader, *children, *bitmap.object, order, order.size(), work);
    }
    if (result == FVM_OK)
    {
        content = bitmap.object;
        info->indexed[InfoWidth] = number(pixels->width);
        info->indexed[InfoHeight] = number(pixels->height);
    }
    return result;
}


/* EN: Map a successful load to its public LoaderInfo media type.
 * RU: Сопоставить тип успешно загруженного содержимого со свойством LoaderInfo. */
const char *content_type(FVM_BitmapImageFormat format)
{
    switch (format)
    {
    case FVM_BITMAP_IMAGE_PNG:
        return "image/png";
    case FVM_BITMAP_IMAGE_GIF:
        return "image/gif";
    case FVM_BITMAP_IMAGE_JPEG:
        return "image/jpeg";
    default:
        return "application/x-shockwave-flash";
    }
}
}


/* [GC:] EN: Reset content metadata without touching listeners or a newer request.
 * RU: Сбросить метаданные содержимого, сохранив слушателей и более новый запрос. */
void clear_load_content(FVM_Object *info)
{
    fvm_release_object_resource(info->owner, info);
    info->indexed[InfoContent] = object(0);
    info->indexed[InfoOwnerMovie] = object(0);
    info->indexed[InfoURL] = object(0);
    info->indexed[InfoBytes] = number(0);
    info->indexed[InfoBytesTotal] = number(0);
    info->indexed[InfoType] = object(0);
    info->indexed[InfoWidth] = number(0);
    info->indexed[InfoHeight] = number(0);
    info->indexed[InfoRate] = number(0);
    info->indexed[InfoVersion] = number(0);
    info->indexed[InfoVMVersion] = number(0);
}


/* [GC:] EN: Detach content and cancel its own work. An active work scope also
 * notifies listeners before removing a previously published child.
 * RU: Отсоединить содержимое и отменить его работу. Активный work также
 * доставляет события прежде, чем удалить опубликованного потомка. */
FVM_Result detach_load_content(FVM_Object *info, FVM_ExecutionWorkScope *work, size_t available, unsigned int depth)
{
    FVM_Object *content = load_object(info, InfoContent);
    if (content)
    {
        FVM_ObjectRootScope retained(info->owner, content);
        ContentRemoval removing(info);
        const fvm_detail::string loader_link(ContentInfoKey), former_parent("avm1_parent");
        FVM_Object *loader = load_object(info, InfoLoader);
        FVM_Result result = FVM_OK;
        if (work && parent(content) == loader)
        {
            result = DisplayEvents(*work, available, depth).before_remove(*content, 0);
        }
        if (result == FVM_OK && parent(content) == loader)
        {
            result = fvm_movieclip_scene_remove(info->owner, content);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        retire_load_scope(content);
        FVM_Object *data = content->resource_result.object;
        data->properties.erase(loader_link);
        data->properties.erase(former_parent);
        discard_detached_pointer(info->owner);
    }
    clear_load_content(info);
    return FVM_OK;
}


/* [GC:] EN/RU: See loader_content.hpp. / См. loader_content.hpp. */
FVM_Result install_load_content(FVM_Object &job, const FVM_SWFLibrarySource &source, FVM_ExecutionWorkScope &work,
                                const FVM_BitmapStream *image)
{
    FVM_Object *info = load_object(&job, JobInfo);
    FVM_Context *context = info->owner;
    FVM_Object *loader = load_object(info, InfoLoader);
    FVM_Object *content = 0;
    const FVM_BitmapImageFormat format = fvm_bitmap_image_format(
        static_cast<const unsigned char *>(source.bytes), source.size);
    const bool movie = format == FVM_BITMAP_IMAGE_UNKNOWN;
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope roots(context, values);
    FVM_Value &type = values[0];
    FVM_Result result = fvm_native_result(context, fvm_value_string(&type, content_type(format)), &type);
    if (result != FVM_OK)
    {
        return result;
    }
    result = movie ? install_movie(job, source, work, loader, content) :
        install_image(job, source, format, work, content, image);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, content);
    try
    {
        info->indexed[InfoContent] = object(content);
        info->indexed[InfoType] = type;
        if (movie)
        {
            FVM_Object *data = content->resource_result.object;
            FVM_Object *library = 0;
            if (private_object(data, "library", library) == FVM_OK)
            {
                field(library, FVM_MOVIECLIP_LIBRARY_WIDTH_NAME, info->indexed[InfoWidth]);
                field(library, FVM_MOVIECLIP_LIBRARY_HEIGHT_NAME, info->indexed[InfoHeight]);
                field(library, FVM_MOVIECLIP_LIBRARY_RATE_NAME, info->indexed[InfoRate]);
                field(library, FVM_MOVIECLIP_LIBRARY_VERSION_NAME, info->indexed[InfoVersion]);
            }
            FVM_SWFDocumentInfo document;
            document.struct_size = sizeof(document);
            const bool avm1 = fvm_movieclip_swf_document_info(context, content, &document) == FVM_OK &&
                !(document.file_attributes & FVM_SWF_FILE_ATTRIBUTES_AS3);
            info->indexed[InfoVMVersion] = number(avm1 ? FVM_AVM2_LOADER_AVM1_VERSION : FVM_AVM2_LOADER_AVM2_VERSION);
            if (avm1)
            {
                mark_display(content, NativeAVM1Movie);
            }
        }
        result = movie ? link_load_scope(content, load_object(&job, JobDomain), load_object(&job, JobTarget)) : FVM_OK;
        if (result == FVM_OK)
        {
            result = keep_loader_bytes(job, source, work);
        }
        if (result == FVM_OK)
        {
            content->resource_result.object->properties[ContentInfoKey] = object(info);
            if (movie)
            {
                result = fvm_movieclip_scene_enter_loaded(context, content, work);
            }
        }
    }
    catch (const std::bad_alloc &)
    {
        result = FVM_OUT_OF_MEMORY;
    }
    if (result != FVM_OK)
    {
        const FVM_Result removed = detach_load_content(info, 0);
        return removed == FVM_OK ? result : removed;
    }
    return parent(content) == loader ? DisplayEvents(work).after_add(*content, attached_to_stage(content), false) : FVM_OK;
}
}
