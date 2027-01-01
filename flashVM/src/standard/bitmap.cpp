/* FlashVM: BitmapData pixel storage, exported resource loading, cloning and clipped pixel
 * operations. */
#include "bitmap_state.hpp"
#include "bitmap_region.hpp"
#include "bitmap_pixel_constants.h"
#include "bitmap_decode.hpp"
#include "bitmap_draw.hpp"
#include "bitmap_ops.hpp"
#include "bitmap_perlin.hpp"
#include "bitmap_dissolve.hpp"
#include "filter_state.hpp"
#include "color_transform_state.hpp"
#include "../core/native_call_guard.hpp"
#include "flashvm/standard.h"
#include <cmath>
#include <cstring>
#include <memory>

namespace
{
using namespace fvm_geometry_detail;
const unsigned int bitmap_kind = 52;
const unsigned int bitmap_class_kind = 53;


/* [GC:] Delete pixel storage regardless of whether a script finalizer is installed. */
void release(void *pointer)
{
    delete (FVM_BitmapState *)pointer;
}


/* [GC:] EN: Borrow the canonical bitmap resource, ignoring its presentation snapshot.
 * RU: Заимствовать канонический ресурс изображения без учёта снимка для вывода. */
FVM_BitmapState *storage(FVM_Object *object)
{
    return object && object->resource_kind == bitmap_kind && object->release_resource == release ?
        static_cast<FVM_BitmapState *>(object->resource) : 0;
}


/* [GC:] Resolve writable pixel storage. Private snapshots only participate in drawing. */
FVM_BitmapState *state(FVM_Object *o)
{
    FVM_BitmapState *bitmap = storage(o);
    return bitmap && !bitmap->deferred ? bitmap : 0;
}


/* Convert finite numeric input to a wrapping 32-bit pixel value. */
unsigned long word(double n)
{
    if (n != n || n > 1.7976931348623157e308 || n < -1.7976931348623157e308)
    {
        return 0;
    }
    n = std::fmod(n < 0 ? std::ceil(n) : std::floor(n), 4294967296.0);
    return (unsigned long)(n < 0 ? n + 4294967296.0 : n);
}


/* Convert script truthiness for the transparent constructor flag. */
bool truth(const FVM_Value &v)
{
    if (v.type == FVM_VALUE_BOOLEAN)
    {
        return v.boolean != 0;
    }
    if (v.type == FVM_VALUE_NUMBER)
    {
        return v.number != 0 && v.number == v.number;
    }
    if (v.type == FVM_VALUE_STRING)
    {
        return fvm_value_string_size(&v) != 0;
    }
    return v.type == FVM_VALUE_OBJECT && v.object;
}


/* Store ARGB as native RGBA, enforcing opaque alpha when transparency is disabled. */
void pixel(FVM_BitmapState *s, size_t index, unsigned long argb)
{
    unsigned char *p = s->pixels.begin() + index * 4;
    p[0] = (unsigned char)(argb >> 16);
    p[1] = (unsigned char)(argb >> 8);
    p[2] = (unsigned char)argb;
    p[3] = s->transparent ? (unsigned char)(argb >> 24) : 255;
}


/* EN: Allocate and initialize a bounded solid bitmap with the common
 * straight RGBA channel layout; convert the fill word only once.
 * RU: Выделить и заполнить ограниченный растр RGBA; цвет преобразовать один раз. */
void fill_storage(FVM_BitmapState &s, unsigned int width, unsigned int height, bool alpha,
    unsigned long argb)
{
    s.width = width;
    s.height = height;
    s.transparent = alpha;
    s.disposed = false;
    const size_t count = static_cast<size_t>(width)*height;
    s.pixels.resize(count*FVM_BITMAP_RGBA_BYTES);
    for (size_t i = 0; i < count; ++i)
    {
        pixel(&s, i, argb);
    }
}


/* [GC:] EN: Publish native pixel ownership with the caller-provided, already
 * retained prototype. No property dispatch, even if a script replaced globals.
 * RU: Передать владение пикселями с уже удерживаемым прототипом вызывающего.
 * Без вызова свойств даже при подмене глобальных переменных. */
FVM_Result publish_native_pixels(FVM_Context *c, FVM_BitmapState *s, FVM_Object *prototype, FVM_Value *out)
{
    std::auto_ptr<FVM_BitmapState> storage(s);
    FVM_Object *instance = 0;
    const FVM_Result result = fvm_object_create(c, &instance);
    if (result != FVM_OK)
    {
        return result;
    }
    instance->resource_kind = bitmap_kind;
    instance->prototype = prototype;
    instance->resource = storage.release();
    instance->release_resource = release;
    *out = managed(instance);
    return FVM_OK;
}


/* [GC:] Publish an independently owned pixel buffer only after the typed instance exists. */
FVM_Result attach(FVM_Context *c, FVM_Object *klass, FVM_BitmapState *s, FVM_Value *out)
{
    FVM_Result r = create(c, klass, bitmap_kind, 0, 0, 0, 0, out);
    if (r != FVM_OK)
    {
        delete s;
        return r;
    }
    /* [GC:] Transfer native allocation ownership to the managed instance. */
    out->object->resource = s;
    /* [GC:] The collector/context destructor releases pixels even after user-finalizer replacement.
     */
    out->object->release_resource = release;
    return FVM_OK;
}


/* [GC:] EN: Copy writable pixels and immutable model bytes, never the
 * owned frozen picture or recording. Both clone and loadBitmap start unlocked.
 * RU: Копировать рабочие пиксели и модель, не владеющий снимок или запись.
 * Клон и loadBitmap начинают без блокировки. */
FVM_BitmapState *copy_storage(const FVM_BitmapState &source)
{
    FVM_BitmapState *copy = new FVM_BitmapState;
    try
    {
        copy->width = source.width;
        copy->height = source.height;
        copy->transparent = source.transparent;
        copy->disposed = source.disposed;
        copy->pixels = source.pixels;
        copy->preview_vertices = source.preview_vertices;
        copy->preview_corner_points = source.preview_corner_points;
        copy->preview_first_corners = source.preview_first_corners;
        copy->preview_projection.resize(source.preview_projection.size());
        copy->preview_revision = source.preview_revision;
        copy->skin = source.skin;
    }
    catch (...)
    {
        delete copy;
        throw;
    }
    return copy;
}


/* Construct a bounded bitmap using the documented transparent/fill defaults. */
FVM_Result constructor(FVM_Context *c, FVM_Object *, unsigned n, const FVM_Value *args, FVM_Value *out, void *u)
{
    double width = 0, height = 0, fill = FVM_BITMAP_DEFAULT_ARGB;
    FVM_Result r = numeric_argument(c, n, args, 0, width);
    if (r == FVM_OK)
    {
        r = numeric_argument(c, n, args, 1, height);
    }
    if (r == FVM_OK && n > 3)
    {
        r = numeric_argument(c, n, args, 3, fill);
    }
    if (r != FVM_OK)
    {
        return r;
    }


    /* [GC:] Keep unpublished instance/pixel allocations protected during construction. */
    FVM_NativeCallGuard guard(c);
    FVM_BitmapState *s = new FVM_BitmapState;
    try
    {
        if (width >= 1 && width < FVM_BITMAP_MAX_EXTENT+1.0 && height >= 1 && height < FVM_BITMAP_MAX_EXTENT+1.0)
        {
            fill_storage(*s, static_cast<unsigned int>(width), static_cast<unsigned int>(height),
                n > 2 ? truth(args[2]) : true, word(fill));
        }
    }
    catch (...)
    {
        delete s;
        throw;
    }
    return attach(c, (FVM_Object *)u, s, out);
}


/* [GC:] Borrow a private owned graph edge without invoking script getters or retaining pointers. */
FVM_Object *owned_edge(FVM_Context *c, FVM_Object *owner, const char *name)
{
    if (!owner || owner->owner != c)
    {
        return 0;
    }
    Properties::iterator found = owner->properties.find(name);
    return found != owner->properties.end() && found->second.type == FVM_VALUE_OBJECT && found->second.object &&
                   found->second.object->owner == c
               ? found->second.object
               : 0;
}


/* [GC:] Find the nearest retained AVM1 MovieClip receiver, falling back to host-bound _root. */
FVM_Result resource_clip(FVM_Context *c, FVM_Object *&clip)
{
    clip = 0;
    /* [GC:] Active AVM1 frames retain receivers while this native callback borrows their identity.
     */
    for (FVM_GCRootFrame *frame = c->gc_frames; frame; frame = frame->previous)
    { /* [GC:] The selected receiver already belongs to the active traced call chain. */
        if (frame->receiver && frame->receiver->owner == c && frame->receiver->resource_kind == FVM_RESOURCE_MOVIECLIP)
        {
            /* [GC:] Borrow the current clip only while the enclosing native barrier remains active.
             */
            clip = frame->receiver;
            return FVM_OK;
        }
    }
    /* [GC:] Hold the global root value under the active native collector barrier. */
    FVM_Value root;
    /* [GC:] Global bindings retain a host-selected fallback movie resource scope. */
    FVM_Result r = fvm_get_global(c, "_root", &root);
    if (r != FVM_OK)
    {
        return r;
    }
    /* [GC:] Select only a context-owned MovieClip retained through the global root edge. */
    if (root.type == FVM_VALUE_OBJECT && root.object && root.object->owner == c &&
        /* [GC:] Reject non-clip objects as resource scopes. */
        root.object->resource_kind == FVM_RESOURCE_MOVIECLIP)
    { /* [GC:] Borrow its identity until native callback completion. */
        clip = root.object;
    }
    return FVM_OK;
}


/* [GC:] Copy one exported dictionary bitmap through the calling class's retained prototype. */
FVM_Result load_bitmap(FVM_Context *c, FVM_Object *, unsigned n, const FVM_Value *args, FVM_Value *out, void *u)
{


    /* [GC:] Keep the caller's resource graph and imported factory class alive during coercion/copy.
     */
    FVM_NativeCallGuard guard(c);
    fvm_value_undefined(out);
    out->type = FVM_VALUE_NULL;
    FVM_Value name, input = argument(n, args, 0);
    FVM_Result r = fvm_value_to_string(c, &input, &name);
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Object *clip = 0;
    r = resource_clip(c, clip);
    if (r != FVM_OK || !clip)
    {
        return r;
    }
    if (!clip->resource_result_valid || clip->resource_result.type != FVM_VALUE_OBJECT)
    {
        return FVM_OK;
    }
    /* [GC:] Traverse only dictionary edges retained by the selected live clip. */
    FVM_Object *library = owned_edge(c, clip->resource_result.object, "library");
    /* [GC:] Linkage exports retain their resource definitions. */
    FVM_Object *exports = owned_edge(c, library, "exports");
    if (!exports)
    {
        return FVM_OK;
    }


    fvm_detail::string key(name.string, fvm_value_string_size(&name));
    Properties::iterator exported = exports->properties.find(key);
    if (exported == exports->properties.end() || exported->second.type != FVM_VALUE_OBJECT)
    {
        return FVM_OK;
    }
    /* [GC:] The resource definition retains its original native bitmap pixels. */
    FVM_Object *bitmap = owned_edge(c, exported->second.object, "bitmap_data");
    FVM_BitmapState *source = state(bitmap);
    if (!source || source->disposed)
    {
        return FVM_OK;
    }
    return attach(c, (FVM_Object *)u, copy_storage(*source), out);
}


/* Return immutable size/transparency properties or a typed independent Rectangle. */
template <unsigned Property>


/* Read one BitmapData property, returning -1 for disposed/native-invalid receivers. */
FVM_Result get(FVM_Context *c, FVM_Object *self, unsigned, const FVM_Value *, FVM_Value *out, void *u)
{
    FVM_BitmapState *s = state(self);
    if (!s || s->disposed)
    {
        fvm_value_number(out, -1);
        return FVM_OK;
    }
    if (Property < 2)
    {
        fvm_value_number(out, Property ? s->height : s->width);
        return FVM_OK;
    }
    if (Property == 2)
    {
        fvm_value_boolean(out, s->transparent);
        return FVM_OK;
    }
    FVM_Object *klass = 0;
    FVM_Result r = captured_class(c, u, "Rectangle", klass);
    const char *names[] = {"x", "y", "width", "height"};
    FVM_Value values[] = {scalar(0), scalar(0), scalar(s->width), scalar(s->height)};
    return r == FVM_OK ? create(c, klass, FVM_GEOMETRY_RECTANGLE, names, 4, values, 0, out) : r;
}


#include "bitmap_dispatch.inc"
} // namespace


#include "bitmap_class.inc"
