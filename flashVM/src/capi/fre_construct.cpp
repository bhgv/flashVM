/* Copyright (c) 2026 bhgv
 * [GC:] EN: Construct builtins and delegate public ABC classes to the AIR caller.
 * RU: Создать встроенный объект или передать публичный класс ABC в кадр AIR.
 */
#include "fre_air_caller.hpp"
#include "fre_collections.hpp"
#include "fre_matrix.hpp"
#include "fre_byte_properties.hpp"
#include "../avm2/amf3.hpp"
#include "../avm2/amf3_ids.h"
#include "../avm2/byte_array.hpp"
#include "../avm2/domain_resource.hpp"
#include "../avm2/loader.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/numeric_constants.h"
#include "../standard/base_state.hpp"
#include "../standard/geometry_state.hpp"
#include "../standard/bitmap_state.hpp"
#include "../standard/bitmap_pixel_constants.h"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/fre.h"
#include <cmath>

#include "fre_error_construct.inc"
#include "fre_date.inc"
#include "fre_spatial.inc"

namespace fvm_fre
{


/* [GC:] EN/RU: See fre_byte_properties.hpp. / См. fre_byte_properties.hpp. */
FVM_Result new_private_bytes(Frame &frame, FVM_ExecutionWorkScope &work, FVM_Value &value)
{
    FVM_Result status = work.step();
    unsigned int encoding = FVM_AMF_ENCODING_3;
    FVM_AVM2Movie *movie = fvm_avm2_domain_plan(frame.owner->avm2_calling_movie);
    if (status == FVM_OK && movie)
    {
        FVM_Value klass;
        status = fvm_avm2::builtin_class(*movie, fvm_avm2::NativeByteArray, klass);
        if (status == FVM_OK)
        {
            encoding = fvm_avm2::byte_array_default_encoding(*klass.object);
        }
    }
    if (status == FVM_OK)
    {
        status = fvm_avm2::new_byte_array(frame.owner, encoding, value);
    }
    return status;
}


/* [GC:] EN: Check both directions of the installed class link and the
 * native callback ID before allocation. No authored field lookup.
 * RU: До выделения памяти проверить обе связи класса и номер встроенной
 * функции. Не обращаться к пользовательским свойствам. */
FVM_Object *geometry_class(Frame &frame, const char *name, int kind, unsigned long callback)
{
    const fvm_detail::map<fvm_detail::string,FVM_NativeEntry>::const_iterator found = frame.owner->constructors.find(name);
    const FVM_NativeEntry *entry = found == frame.owner->constructors.end() ? 0 : &found->second;
    FVM_Object *klass = entry ? entry->root : 0;
    if (!klass || klass->owner != frame.owner || klass->metatable || entry->userdata != klass ||
        klass->resource_kind != kind ||
        fvm_geometry_callback_id(entry->callback) != callback ||
        klass->constructable.callback != entry->callback || klass->accessors.get_entry("prototype") ||
        klass->watchers.get_entry("prototype"))
    {
        return 0;
    }
    const FVM_Value *link = klass->properties.get("prototype");
    FVM_Object *base = link && link->type == FVM_VALUE_OBJECT ? link->object : 0;
    const FVM_Value *back = base ? base->properties.get("constructor") : 0;
    if (!base || base->owner != frame.owner || base->metatable || !back ||
        back->type != FVM_VALUE_OBJECT || back->object != klass || base->accessors.get_entry("constructor") ||
        base->watchers.get_entry("constructor"))
    {
        return 0;
    }
    return klass;
}


/* [GC:] EN/RU: Contract in fre_geometry.hpp. / Договор в fre_geometry.hpp. */
FREResult store_geometry(Frame &frame, FVM_ExecutionWorkScope &work, bool rectangle,
    const FVM_Value *numbers, FREObject *out)
{
    const unsigned count = rectangle ? 4U : 2U;
    FVM_Object *klass = geometry_class(frame, rectangle ? "flash.geom.Rectangle" : "flash.geom.Point",
        rectangle ? FVM_RESOURCE_RECTANGLE_CLASS : FVM_RESOURCE_POINT_CLASS, rectangle ? 1200U : 1100U);
    if (!klass)
    {
        return FRE_ILLEGAL_STATE;
    }
    FVM_Object *base = klass->properties.get("prototype")->object;
    if (frame.available < (count+2U)*sizeof(FVM_Value))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    FVM_Object *instance = 0;
    FVM_Result status = work.step(count);
    if (status == FVM_OK)
    {
        status = fvm_object_create(frame.owner,&instance);
    }
    if (status != FVM_OK)
    {
        return fvm_fre_collections::result(status);
    }
    FVM_ObjectRootScope root(frame.owner,instance);
    instance->resource_kind = rectangle ? FVM_RESOURCE_RECTANGLE : FVM_RESOURCE_POINT;
    instance->prototype = base;
    for (unsigned i = 0; i < count; ++i)
    {
        instance->properties.set(fvm_fre::coordinate_name(i),numbers[i]);
    }
    const FREResult stored = frame.store(fvm_movieclip_storage::object(instance),out,true);
    if (stored == FRE_OK)
    {
        frame.available -= count*sizeof(FVM_Value);
    }
    return stored;
}
}


namespace
{
using fvm_fre::Frame;
#include "fre_vector_construct.inc"
#include "fre_class_names.inc"
#include "fre_color_construct.inc"


/* [GC:] EN: Check both directions of the installed class/prototype link.
 * Initialize own numeric fields directly. No guest setter, setEmpty or
 * replacement constructor may run while an FRE extension holds tokens.
 * RU: Проверить обе ссылки между встроенным классом и прототипом.
 * Записать числовые поля напрямую. Пока расширение удерживает токены,
 * не вызывать сеттер, setEmpty или заменённый конструктор. */
FREResult construct_geometry(Frame &frame, FVM_ExecutionWorkScope &work, bool rectangle,
    uint32_t argc, FREObject argv[], FREObject *out)
{
    const unsigned count = rectangle ? 4U : 2U;
    if (argc > count)
    {
        return FRE_INVALID_ARGUMENT;
    }
    FVM_Value numbers[4];
    for (unsigned i = 0; i < count; ++i)
    {
        fvm_value_number(numbers+i,0);
        if (i < argc)
        {
            const FVM_Value *argument = frame.find(argv[i]);
            if (!argument || !fvm_fre::coordinate_value(*argument))
            {
                return argument ? FRE_TYPE_MISMATCH : FRE_INVALID_OBJECT;
            }
            numbers[i] = *argument;
        }
    }
    return fvm_fre::store_geometry(frame,work,rectangle,numbers,out);
}


/* [GC:] EN: Validate all tokens and reserve logical stored cells before any
 * allocation or publication. Sparse length does not allocate missing cells.
 * RU: Проверить все токены и бюджет ячеек до выделения и публикации.
 * Разреженная длина не выделяет отсутствующих ячеек. */
FREResult prepare(Frame &frame, FVM_ExecutionWorkScope &work, bool array, uint32_t argc,
    FREObject argv[], unsigned long &length, bool &sparse, size_t &payload)
{
    const size_t root_cost = 2U*sizeof(FVM_Value);
    if (frame.available < root_cost)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    const FVM_Value *first = argc ? frame.find(argv[0]) : 0;
    if (argc && !first)
    {
        return FRE_INVALID_OBJECT;
    }
    if (!array)
    {
        if (argc > 1 || (first && first->type != FVM_VALUE_NULL))
        {
            return FRE_INVALID_ARGUMENT;
        }
        return fvm_fre_collections::result(work.step());
    }
    if (argc == 1 && first->type == FVM_VALUE_NUMBER)
    {
        const double n = first->number;
        if (!(n >= 0 && n <= 4294967295.0 && std::floor(n) == n))
        {
            return FRE_INVALID_ARGUMENT;
        }
        length = static_cast<unsigned long>(n);
        sparse = true;
        return fvm_fre_collections::result(work.step());
    }
    const size_t available = frame.available-root_cost;
    if (argc > available/sizeof(FVM_Value))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    payload = static_cast<size_t>(argc)*sizeof(FVM_Value);
    for (uint32_t i = 0; i < argc; ++i)
    {
        const FVM_Value *value = frame.find(argv[i]);
        if (!value)
        {
            return FRE_INVALID_OBJECT;
        }
        if (work.step() != FVM_OK)
        {
            return FRE_ILLEGAL_STATE;
        }
        if (value->type == FVM_VALUE_STRING)
        {
            const size_t remaining = available-payload;
            if (value->string_size >= remaining)
            {
                return FRE_INSUFFICIENT_MEMORY;
            }
            payload += value->string_size+1U;
        }
    }
    length = argc;
    return FRE_OK;
}


/* [GC:] EN: Allocate an empty, owner-local ByteArray using the active
 * movie's trusted defaultObjectEncoding (AMF3 for direct host callbacks).
 * RU: Создать пустой локальный ByteArray с defaultObjectEncoding текущего
 * фильма (AMF3 при прямых вызовах хоста). */
FREResult construct_bytes(Frame &frame, FVM_ExecutionWorkScope &work, uint32_t argc, FREObject *out)
{
    if (argc)
    {
        return FRE_INVALID_ARGUMENT;
    }
    if (frame.available < 2U*sizeof(FVM_Value))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    FVM_Value value;
    const FVM_Result status = fvm_fre::new_private_bytes(frame,work,value);
    if (status != FVM_OK)
    {
        return fvm_fre_collections::result(status);
    }
    FVM_ObjectRootScope root(frame.owner, value.object);
    return frame.store(value, out, true);
}


/* [GC:] EN: Construct a live native BitmapData from exact primitive tokens.
 * Charge its one RGBA allocation before publication; views later have their
 * own temporary budget. RU: Создать живой BitmapData из точных примитивов.
 * Учесть единственное выделение RGBA до публикации; захват имеет свой бюджет. */
FREResult construct_bitmap(Frame &frame, FVM_ExecutionWorkScope &work, uint32_t argc,
    FREObject argv[], FREObject *out)
{
    if (argc < 2 || argc > 4)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FVM_Value *args[4] = {0,0,0,0};
    for (uint32_t i = 0; i < argc; ++i)
    {
        args[i] = frame.find(argv[i]);
        if (!args[i])
        {
            return FRE_INVALID_OBJECT;
        }
    }
    if (args[0]->type != FVM_VALUE_NUMBER || args[1]->type != FVM_VALUE_NUMBER ||
        (argc > 2 && args[2]->type != FVM_VALUE_BOOLEAN) || (argc > 3 && args[3]->type != FVM_VALUE_NUMBER))
    {
        return FRE_TYPE_MISMATCH;
    }
    const double width = args[0]->number, height = args[1]->number;
    const double color = argc > 3 ? args[3]->number : FVM_BITMAP_DEFAULT_ARGB;
    if (!(width >= 1 && width <= FVM_BITMAP_MAX_EXTENT && std::floor(width) == width &&
          height >= 1 && height <= FVM_BITMAP_MAX_EXTENT && std::floor(height) == height &&
          color >= 0 && color <= FVM_UINT32_MAX_NUMBER && std::floor(color) == color))
    {
        return FRE_INVALID_ARGUMENT;
    }
    const size_t bytes = static_cast<size_t>(width)*static_cast<size_t>(height)*FVM_BITMAP_RGBA_BYTES;
    const size_t roots = 2U*sizeof(FVM_Value);
    if (frame.available < roots || bytes > frame.available-roots)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    FVM_Result status = work.step();
    if (status == FVM_OK)
    {
        status = fvm_avm2::charge_byte_array(work, bytes);
    }
    FVM_Value bitmap;
    if (status == FVM_OK)
    {
        status = fvm_bitmap_create_solid(frame.owner, static_cast<unsigned int>(width),
            static_cast<unsigned int>(height), argc < 3 || args[2]->boolean != 0,
            static_cast<unsigned long>(color), &bitmap);
    }
    if (status != FVM_OK)
    {
        return fvm_fre_collections::result(status);
    }
    FVM_ObjectRootScope root(frame.owner, bitmap.object);
    const FREResult stored = frame.store(bitmap, out, true);
    if (stored == FRE_OK)
    {
        frame.available -= bytes;
    }
    return stored;
}


/* [GC:] EN: Allocate trusted storage, root it while copying own Array cells,
 * and publish one retained handle. No caller output changes on error.
 * RU: Выделить доверенное хранилище, удержать при копировании ячеек Array
 * и опубликовать один токен с корнем. При отказе выходы не меняются. */
FREResult construct(Frame &frame, FVM_ExecutionWorkScope &work, bool array, uint32_t argc,
    FREObject argv[], FREObject *out)
{
    unsigned long length = 0;
    bool sparse = false;
    size_t payload = 0;
    const FREResult checked = prepare(frame, work, array, argc, argv, length, sparse, payload);
    if (checked != FRE_OK)
    {
        return checked;
    }
    FVM_Object *object = 0;
    FVM_Result status = work.step();
    if (status == FVM_OK)
    {
        status = array ? fvm_array_create_like(frame.owner, 0, length, &object, true) :
            fvm_object_create(frame.owner, &object);
    }
    if (status != FVM_OK)
    {
        return fvm_fre_collections::result(status);
    }
    FVM_ObjectRootScope root(frame.owner, object);
    if (!array)
    {
        object->resource_kind = FVM_RESOURCE_OBJECT;
        object->prototype = frame.owner->object_builtin_prototype;
    }
    else if (!sparse)
    {
        for (uint32_t i = 0; i < argc; ++i)
        {
            status = work.step();
            if (status == FVM_OK)
            {
                status = fvm_array_store_own(frame.owner, object, i, *frame.find(argv[i]));
            }
            if (status != FVM_OK)
            {
                return fvm_fre_collections::result(status);
            }
        }
    }
    /* [GC:] EN: Record the identity before publishing the token. On failure
     * discard the entry while the local object root is still in scope.
     * RU: Записать идентификатор до выдачи токена. При ошибке снять запись
     * до освобождения локального корня. */
    const uintptr_t identity = reinterpret_cast<uintptr_t>(object);
    if (!array)
    {
        frame.fresh_objects[identity] = true;
    }
    const FREResult stored = frame.store(fvm_movieclip_storage::object(object), out, true);
    if (stored == FRE_OK)
    {
        frame.available -= payload;
    }
    else if (!array)
    {
        frame.fresh_objects.erase(identity);
    }
    return stored;
}
}


/* [GC:] EN/RU: Contract/Договор — fre_values.h. */
extern "C" FREResult FRENewObject(const uint8_t *className, uint32_t argc, FREObject argv[],
    FREObject *object, FREObject *thrownException)
{
    Frame *frame = fvm_fre::current;
    if (!frame)
    {
        return FRE_WRONG_THREAD;
    }
    if (frame->acquired || !frame->owner)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (!className || !object || (argc && !argv))
    {
        return FRE_INVALID_ARGUMENT;
    }
    ClassKind kind = PlainObject;
    fvm_avm2::Type elementVector = fvm_avm2::AnyType;
    fvm_avm2::GlobalNative errorClass = fvm_avm2::NoNative;
    const FREResult selected = select_class(className,kind,elementVector,errorClass);
    if (selected != FRE_OK && selected != FRE_NO_SUCH_NAME)
    {
        return selected;
    }
    if (selected == FRE_OK && ((kind == Array && !frame->owner->array_builtin_prototype) ||
        (kind == PlainObject && !frame->owner->object_builtin_prototype)))
    {
        return FRE_ILLEGAL_STATE;
    }
    try
    {
        if (selected == FRE_NO_SUCH_NAME)
        {
            return fvm_fre::construct_guest(reinterpret_cast<const char *>(className),argc,argv,object,thrownException);
        }
        FVM_ExecutionWorkScope work(frame->owner);
        if (kind == ErrorObject)
        {
            return fvm_fre::new_error(*frame,work,errorClass,argc,argv,object);
        }
        if (kind == TypedVector)
        {
            return construct_vector(*frame,work,elementVector,argc,argv,object);
        }
        if (kind == Matrix3D)
        {
            return fvm_fre::construct_matrix3d(*frame, work, argc, argv, object);
        }
        if (kind == Vector3D)
        {
            return fvm_fre::construct_spatial(*frame, work, argc, argv, object);
        }
        if (kind == Date)
        {
            return fvm_fre::construct_date(*frame, work, argc, argv, object);
        }
        if (kind == Matrix)
        {
            double values[] = {1,0,0,1,0,0};
            if (argc > fvm_fre::MatrixSlots)
            {
                return FRE_INVALID_ARGUMENT;
            }
            const FREResult status = fvm_fre::matrix_numbers(*frame,argc,argv,values);
            if (status != FRE_OK)
            {
                return status;
            }
            const FVM_Affine affine = {values[0],values[1],values[2],values[3],values[4],values[5]};
            return fvm_fre::store_matrix(*frame,work,affine,object);
        }
        if (kind == ColorTransform)
        {
            return construct_color(*frame, work, argc, argv, object);
        }
        if (kind == Point || kind == Rectangle)
        {
            return construct_geometry(*frame, work, kind == Rectangle, argc, argv, object);
        }
        if (kind == ByteArray)
        {
            return construct_bytes(*frame, work, argc, object);
        }
        if (kind == BitmapData)
        {
            return construct_bitmap(*frame, work, argc, argv, object);
        }
        return construct(*frame, work, kind == Array, argc, argv, object);
    }
    catch (const std::bad_alloc &)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    catch (...)
    {
        return FRE_ILLEGAL_STATE;
    }
}
