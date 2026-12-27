/* Copyright (c) 2026 bhgv
 * [GC:] EN: Stage-owned plane identity, typed snapshots and viewport/source
 * operations over the shared presentation API. Retired handles never rebind.
 * RU: Идентичность плоскостей Stage, типизированные снимки и операции
 * viewport/источника через общий API. Удалённые объекты не связываются повторно.
 */
#include "stage_video_objects.hpp"
#include "stage.hpp"
#include "abc_ids.h"
#include "builtin_version.hpp"
#include "core_members.hpp"
#include "domain_resource.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "service_events.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "vector_value.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/connection/connections.hpp"
#include "../standard/geometry_support.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const unsigned long ReportedRenderState = LibraryThird; /* EN: Last notified software flag. RU: Последний переданный флаг. */
const unsigned long StageVideoFirst = 3; /* EN: Stage private managed cache. RU: Закрытый кэш Stage. */
const unsigned int RetiredHandle = 2014; /* EN: Unavailable operation. RU: Недоступная операция. */
const unsigned int DifferentSandbox = 2121; /* EN: Parent window sandbox. RU: Область безопасности окна. */


/* EN: Validate a rooted handle by its exact edge in the current Stage.
 * The index is meaningful only while the host plane and same handle exist.
 * RU: Проверить удерживаемый объект по точной связи с текущей Stage.
 * Индекс действителен только пока плоскость и этот объект существуют. */
bool live(FVM_Object &handle, unsigned int &index)
{
    FVM_Object *stage = load_object(&handle, LibraryFirst);
    const FVM_Value slot = load_slot(&handle, LibrarySecond);
    if (!stage || !stage_document(*stage) || slot.type != FVM_VALUE_NUMBER ||
        slot.number < 0 || slot.number >= handle.owner->stage_video.count)
    {
        return false;
    }
    index = static_cast<unsigned int>(slot.number);
    return load_object(stage, StageVideoFirst + index) == &handle;
}


/* [GC:] EN: Resolve a live plane or raise the unavailable-operation error.
 * RU: Найти живую плоскость или создать ошибку недоступности операции. */
FVM_Result require_live(FVM_Object &handle, unsigned int &index)
{
    return live(handle, index) ? FVM_OK :
        raise_error(handle.owner, NativeIllegalOperationError, "StageVideo plane is retired", RetiredHandle);
}


/* EN: Choose supported native data members, without calling property code.
 * RU: Выбрать поддержанное нативное поле без вызова кода свойств. */
enum VideoProperty
{
    NoProperty, /* EN: Unrecognized. RU: Неизвестное поле. */
    ViewPort, /* EN: Copied destination rectangle. RU: Копия области вывода. */
    Depth, /* EN: Compositor ordering. RU: Порядок композиции. */
    VideoWidth, /* EN: Current source width. RU: Ширина источника. */
    VideoHeight, /* EN: Current source height. RU: Высота источника. */
    Pan, /* EN: Source crop offset. RU: Смещение области источника. */
    Zoom, /* EN: Source crop scale. RU: Масштаб области источника. */
    ColorSpaces /* EN: Reported presentation color spaces. RU: Заявленные цветовые пространства. */
};


/* EN: Return the exact admitted member for name. / RU: Вернуть точное допустимое поле name. */
VideoProperty property(const FVM_Value &name)
{
    const char *const names[] = {"viewPort", "depth", "videoWidth", "videoHeight", "pan", "zoom", "colorSpaces"};
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        if (core_name(name, names[i]))
        {
            return static_cast<VideoProperty>(ViewPort + i);
        }
    }
    return NoProperty;
}


/* [GC:] EN: Get a cached handle, or create one and publish its reciprocal edge.
 * RU: Получить объект из кэша либо создать и опубликовать обратную связь. */
FVM_Result plane_handle(FVM_Object &stage, unsigned int index, FVM_Value &out)
{
    FVM_Object *handle = load_object(&stage, StageVideoFirst + index);
    if (handle)
    {
        out = object(handle);
        return FVM_OK;
    }
    FVM_Result result = new_library_value(stage.owner, NativeStageVideo, out);
    if (result == FVM_OK)
    {
        FVM_ObjectRootScope root(stage.owner, out.object);
        out.object->indexed[LibraryFirst] = object(&stage);
        out.object->indexed[LibrarySecond] = number(index);
        stage.indexed[StageVideoFirst + index] = out;
        /* EN: A newly observed handle needs its initial owner notification.
         * RU: Новому наблюдаемому объекту нужно начальное уведомление владельца. */
        result = fvm_stage_request_update(stage.owner);
    }
    return result;
}


/* [GC:] EN: Allocate a typed Rectangle snapshot of placement, independent of host.
 * RU: Выделить типизированный снимок Rectangle размещения, независимый от хоста. */
FVM_Result copy_viewport(FVM_Context *context, const FVM_StageVideoPlacement &placement, FVM_Value &out)
{
    FVM_Value args[] = {number(placement.x), number(placement.y),
        number(placement.width), number(placement.height)};
    FVM_Object *rectangle = 0;
    const FVM_Result result = fvm_construct(context, "flash.geom.Rectangle", 4, args, &rectangle);
    if (result == FVM_OK)
    {
        out = object(rectangle);
    }
    return result;
}

/* [GC:] EN: Return an independent managed Point with the copied components.
 * RU: Вернуть независимый управляемый Point с копией компонентов. */
FVM_Result copy_point(FVM_Context *context, double x, double y, FVM_Value &out)
{
    FVM_Value args[] = {number(x), number(y)};
    FVM_Object *point = 0;
    const FVM_Result result = fvm_construct(context, "flash.geom.Point", 2, args, &point);
    if (result == FVM_OK)
    {
        out = object(point);
    }
    return result;
}


/* EN: Read the logical CPU presentation state of an active native plane.
 * No frame copy, codec negotiation or GPU capability detection.
 * RU: Прочитать состояние логической CPU-плоскости без копий, переговоров
 * о кодеке и определения GPU. */
bool software_ready(const FVM_Context &context, unsigned int index)
{
    const FVM_StageVideoHost &host = context.stage_video;
    const int source = host.planes[index].source;
    return source >= 0 && host.sources[source].status == FVM_OK;
}

}


/* EN/RU: See stage_video_objects.hpp. / См. stage_video_objects.hpp. */
bool stage_video_visible(FVM_Object &stage, FVM_Object *caller)
{
    FVM_Context *context = stage.owner;
    if (!caller)
    {
        return native_version_allowed(NativeStageVideo, context->swf_info.version, context->avm2_api_profile);
    }
    const FVM_AVM2Movie *movie = fvm_avm2_domain_plan(context->avm2_calling_movie);
    if (!movie)
    {
        movie = fvm_avm2_domain_plan(fvm_avm2_timeline_domain(caller));
    }
    return movie && native_version_allowed(NativeStageVideo, movie->swf_version, movie->api_profile);
}


/* [GC:] EN/RU: See stage_video_objects.hpp. / См. stage_video_objects.hpp. */
FVM_Result read_stage_videos(FVM_Object &stage, FVM_Object *caller, FVM_Value &out)
{
    FVM_Context *context = stage.owner;
    FVM_Object *document = stage_document(stage);
    if (!document)
    {
        return FVM_NOT_FOUND;
    }
    if (caller && caller != document &&
        !fvm_connections::same_origin(fvm_connections::origin(context, caller),
                                     fvm_connections::origin(context, document)))
    {
        return raise_error(context, NativeSecurityError, "Stage belongs to a different sandbox", DifferentSandbox);
    }
    FVM_ObjectRootScope scene(context, &stage);
    FVM_Value list;
    const unsigned int count = context->stage_video.count;
    FVM_Result result = new_vector(context, VectorStageVideoType, count, true, list);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, list.object);
    VectorValue *vector = vector_value(context, list);
    for (unsigned int i = 0; i < count; ++i)
    {
        result = plane_handle(stage, i, vector->elements[i]);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    out = list;
    return FVM_OK;
}


/* [GC:] EN/RU: See stage_video_objects.hpp. / См. stage_video_objects.hpp. */
void retire_stage_video_handles(FVM_Context *context, unsigned int first)
{
    FVM_Object *stage = 0;
    if (context->swf_is_avm2 && main_stage(context, false, stage) == FVM_OK && stage)
    {
        for (unsigned int i = first; i < FVM_STAGE_VIDEO_MAX_PLANES; ++i)
        {
            stage->indexed.erase(StageVideoFirst + i);
        }
    }
}


/* [GC:] EN/RU: See stage_video_objects.hpp. / См. stage_video_objects.hpp. */
FVM_Result stage_video_render_state_events(FVM_Object &stage)
{
    FVM_Context *context = stage.owner;
    if (!stage_document(stage) ||
        !native_version_allowed(NativeStageVideoEvent, context->swf_info.version, context->avm2_api_profile))
    {
        return FVM_OK;
    }

    /* [GC:] EN: Snapshot only observed handles, together with the ready flags.
     * Hold every receiver across earlier handlers; they may remove later planes.
     * RU: Снимок только наблюдаемых объектов и флагов готовности. Удерживать их
     * на протяжении предыдущих обработчиков, которые могут удалить плоскость. */
    fvm_detail::vector<FVM_Value> receivers;
    FVM_ValueVectorRootScope roots(context, receivers);
    bool ready[FVM_STAGE_VIDEO_MAX_PLANES] = {};
    const unsigned int count = context->stage_video.count;
    for (unsigned int i = 0; i < count; ++i)
    {
        receivers.push_back(object(load_object(&stage, StageVideoFirst + i)));
        ready[i] = software_ready(*context, i);
    }
    for (unsigned int i = 0; i < count; ++i)
    {
        if (receivers[i].type != FVM_VALUE_OBJECT)
        {
            continue;
        }
        FVM_Object &handle = *receivers[i].object;
        unsigned int index = 0;
        if (!live(handle, index) || index != i || software_ready(*context, i) != ready[i])
        {
            /* EN: Changed during an earlier handler. A mutation requests redraw.
             * RU: Состояние изменено обработчиком; изменение запрашивает вывод. */
            continue;
        }
        const FVM_Value prior = load_slot(&handle, ReportedRenderState);
        if (prior.type == FVM_VALUE_BOOLEAN && prior.boolean == ready[i])
        {
            continue;
        }
        FVM_Value status;
        const FVM_Result converted = fvm_value_string(&status, ready[i] ? "software" : "unavailable");
        if (converted != FVM_OK)
        {
            return converted;
        }
        /* EN: Record before entering script. Unknown source color space is null.
         * RU: Записать до вызова скрипта. Неизвестное цветовое пространство — null. */
        fvm_value_boolean(&handle.indexed[ReportedRenderState], ready[i]);
        const FVM_Result result = service_event(handle, NativeStageVideoEvent,
                                                "renderState", &status);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See stage_video_objects.hpp. / См. stage_video_objects.hpp. */
FVM_Result read_stage_video(FVM_Object &handle, const FVM_Value &name, FVM_Value &out)
{
    const VideoProperty field = property(name);
    if (field == NoProperty)
    {
        return FVM_NOT_FOUND;
    }
    unsigned int index = 0;
    FVM_Result result = require_live(handle, index);
    if (result != FVM_OK)
    {
        return result;
    }
    if (field == Pan || field == Zoom)
    {
        FVM_StageVideoSampling sampling;
        result = fvm_stage_video_get_sampling(handle.owner, index, &sampling);
        if (result != FVM_OK)
        {
            return result;
        }
        return field == Pan ? copy_point(handle.owner, sampling.pan_x, sampling.pan_y, out) :
                              copy_point(handle.owner, sampling.zoom_x, sampling.zoom_y, out);
    }
    if (field == ColorSpaces)
    {
        /* EN: This CPU RGBA path has no negotiated color space capabilities.
         * RU: CPU-тракт RGBA не располагает согласованными цветовыми возможностями. */
        return new_vector(handle.owner, VectorStringType, 0, true, out);
    }
    FVM_StageVideoInfo info;
    info.struct_size = sizeof(info);
    result = fvm_stage_video_info(handle.owner, index, &info);
    if (result != FVM_OK)
    {
        return result;
    }
    switch (field)
    {
    case ViewPort:
        return copy_viewport(handle.owner, info.placement, out);
    case Depth:
        out = number(info.placement.depth);
        break;
    case VideoWidth:
        out = number(info.video_width);
        break;
    case VideoHeight:
        out = number(info.video_height);
        break;
    default:
        return FVM_NOT_FOUND;
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See stage_video_objects.hpp. / См. stage_video_objects.hpp. */
FVM_Result write_stage_video(FVM_Object &handle, const FVM_Value &name, const FVM_Value &value)
{
    const VideoProperty field = property(name);
    if (field == NoProperty)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Context *context = handle.owner;
    if (field == VideoWidth || field == VideoHeight || field == ColorSpaces)
    {
        return raise_error(context, NativeReferenceError, "StageVideo property is read-only", FVM_AVM2_READ_ONLY_ERROR);
    }
    unsigned int index = 0;
    FVM_Result result = require_live(handle, index);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value typed = value;
    FVM_ObjectRootScope operand(context, value.type == FVM_VALUE_OBJECT && value.object &&
        value.object->owner == context ? value.object : 0);
    double coordinates_value[4];
    const bool point = field == Pan || field == Zoom;
    if (field == ViewPort || point)
    {
        result = coerce(context, typed, point ? PointType : RectangleType);
        if (result != FVM_OK && result != FVM_ERROR)
        {
            return result;
        }
        if (result != FVM_OK || typed.type != FVM_VALUE_OBJECT)
        {
            return raise_error(context, NativeTypeError, point ?
                "StageVideo sampling requires Point" : "StageVideo.viewPort requires Rectangle",
                FVM_AVM2_COERCION_ERROR);
        }
        const char *const coordinates[] = {"x", "y", "width", "height"};
        result = fvm_geometry_detail::numbers(context, typed.object, coordinates, point ? 2 : 4, coordinates_value);
    }
    else
    {
        result = coerce(context, typed, IntType);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    /* EN: Accessors or callbacks might have changed the host since conversion.
     * RU: Accessor или обработчик мог изменить хост при преобразовании. */
    result = require_live(handle, index);
    if (result != FVM_OK)
    {
        return result;
    }
    if (point)
    {
        FVM_StageVideoSampling sampling = context->stage_video.planes[index].sampling;
        if (field == Pan)
        {
            sampling.pan_x = coordinates_value[0];
            sampling.pan_y = coordinates_value[1];
        }
        else
        {
            sampling.zoom_x = coordinates_value[0];
            sampling.zoom_y = coordinates_value[1];
        }
        result = fvm_stage_video_set_sampling(context, index, &sampling);
        return result == FVM_INVALID_ARGUMENT ?
            raise_error(context, NativeRangeError, "Invalid StageVideo pan or zoom", 2006) : result;
    }
    FVM_StageVideoPlacement placement = context->stage_video.planes[index].placement;
    if (field == ViewPort)
    {
        placement.x = coordinates_value[0];
        placement.y = coordinates_value[1];
        placement.width = coordinates_value[2];
        placement.height = coordinates_value[3];
    }
    else
    {
        placement.depth = static_cast<int>(typed.number);
    }
    result = fvm_stage_video_place(context, index, &placement);
    return result == FVM_INVALID_ARGUMENT ?
        raise_error(context, NativeArgumentError, "Invalid StageVideo placement", 2004) : result;
}


/* EN/RU: See stage_video_objects.hpp. / См. stage_video_objects.hpp. */
bool stage_video_method(const FVM_Value &name)
{
    /* EN: Guest attachCamera begins with FP11.4/AIR 3.4 (R23), not FP10.2.
     * The owner C API remains available for autonomous application hosts.
     * RU: Гостевой attachCamera появляется в FP11.4/AIR 3.4 (R23), не FP10.2.
     * C API владельца доступен автономному хосту. */
    return core_name(name, "attachNetStream");
}



/* EN/RU: See stage_video_objects.hpp. / См. stage_video_objects.hpp. */
bool stage_video_member(const FVM_Value &name)
{
    return property(name) != NoProperty || stage_video_method(name);
}

/* [GC:] EN/RU: See stage_video_objects.hpp. / См. stage_video_objects.hpp. */
FVM_Result call_stage_video(FVM_Object &handle, const FVM_Value &name, size_t count,
                            const FVM_Value *args, FVM_Value &out)
{
    if (!stage_video_method(name))
    {
        return FVM_NOT_FOUND;
    }
    FVM_Context *context = handle.owner;
    if (count != 1)
    {
        return raise_error(context, NativeArgumentError, "StageVideo attachment expects one argument", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Value source = args[0];
    const FVM_Result converted = coerce(context, source, NetStreamType);
    if (converted != FVM_OK)
    {
        return converted == FVM_ERROR ?
            raise_error(context, NativeTypeError, "StageVideo attachment requires the declared source type or null", FVM_AVM2_COERCION_ERROR) :
            converted;
    }
    unsigned int index = 0;
    const FVM_Result alive = require_live(handle, index);
    if (alive != FVM_OK)
    {
        return alive;
    }
    fvm_value_undefined(&out);
    FVM_Object *object = source.type == FVM_VALUE_OBJECT ? source.object : 0;
    return fvm_stage_video_attach(context, index, object);
}
}
