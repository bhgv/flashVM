/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve public dynamic keys without exposing fixed slot storage.
 * RU: Разрешать публичные динамические ключи без доступа к фиксированному хранилищу.
 */
#include "proxy.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "native_library.hpp"
#include "library_dictionary.hpp"
#include "url_variables.hpp"
#include "slot_records.hpp"
#include "payload_events.hpp"
#include "display_options.hpp"
#include "activation.hpp"
#include "bitmap.hpp"
#include "byte_array.hpp"
#include "date.hpp"
#include "display_list.hpp"
#include "events.hpp"
#include "font.hpp"
#include "graphics.hpp"
#include "graphics_gradient.hpp"
#include "matrix.hpp"
#include "display_transform.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "loader.hpp"
#include "regexp.hpp"
#include "stage.hpp"
#include "text_field.hpp"
#include "timer.hpp"
#include "xml_value.hpp"
#include "../avm1/member_key.hpp"
#include "flashvm/property.h"
#include "../capi/variable_refs.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Restrict the ordinary property API to data objects and live cell views.
 * RU: Разрешить обычный API свойств для объектов данных и представлений ячеек. */
bool public_data(const FVM_Object &object)
{
    return object.resource_kind == FVM_RESOURCE_OBJECT || object.resource_kind == FVM_RESOURCE_ARRAY ||
        object.resource_kind == FVM_RESOURCE_STYXRPC_CELL_VIEW;
}


/* EN: Inspect native Table indices and their metatables without reading a live slot.
 * RU: Проверить индексы Table и метатаблиц без чтения значения живой ячейки. */
bool indexed_table_member(const FVM_Object *table, unsigned long index)
{
    for (unsigned int depth = 0; table && depth < FVM_PROTOTYPE_MAX_DEPTH; ++depth)
    {
        if (table->indexed.find(index) != table->indexed.end())
        {
            return true;
        }
        table = table->metatable;
    }
    return false;
}
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::access_late(const FVM_Value &receiver, const FVM_Value &key, const FVM_Value *assigned,
                                   FVM_Value &out)
{
    const FVM_AVM2Movie &movie = script_.movie;
    FVM_Context *context = script_.context;
    if (dictionary_value(context, receiver))
    {
        bool present = false;
        return assigned ? dictionary_write(*receiver.object, key, *assigned) :
            dictionary_read(*receiver.object, key, out, present);
    }
    if (xml_value(context, receiver))
    {
        XmlName name;
        const FVM_Result converted = XmlOperation(*this).selection_name(key, false, name, true);
        if (converted != FVM_OK)
        {
            return converted;
        }
        if (assigned)
        {
            return name.attribute || core_name(name.local, "*") || xml_local_name(name.local) ?
                XmlOperation(*this).update_selection(*receiver.object, name, assigned, out) :
                append_xml_selection(*receiver.object, name.local, *assigned, script_.work);
        }
        return xml_select(*receiver.object, name, false, script_.work, out);
    }
    if (!assigned && url_variables(context, receiver))
    {
        FVM_Value name = key;
        const FVM_Result result = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        if (result != FVM_OK)
        {
            return result;
        }
        const FVM_Result member = read_core_property(receiver, name, out);
        return member == FVM_NOT_FOUND ? get_native(context, receiver, name, out) : member;
    }
    if (proxy_receiver(movie, receiver) && library_value_id(context, key) == NativeQName)
    {
        const FVM_Value uri = load_slot(key.object, LibraryFirst);
        if (fvm_value_string_size(&uri))
        {
            return ProxyOperation(*this).call(receiver, assigned ? ProxySet : ProxyGet, key, assigned ? 1 : 0, assigned, out);
        }
    }
    if (library_value_id(context, receiver) == NativeProxy)
    {
        return ProxyOperation(*this).call(receiver, assigned ? ProxySet : ProxyGet, key, assigned ? 1 : 0, assigned, out);
    }
    const GlobalNative native_class = builtin_class_id(context, receiver);
    if (library_value_id(context, receiver) != NoNative || library_class(native_class) || native_class == NativeXml)
    {
        FVM_Value name = key;
        const FVM_Result result = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        return result != FVM_OK ? result : assigned ?
            write_library_member(context, receiver, name, *assigned) : read_core_property(receiver, name, out);
    }
    if (record_value_id(context, receiver) != NoNative)
    {
        FVM_Value name = key;
        const FVM_Result result = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        return result != FVM_OK ? result : assigned ?
            write_record(context, receiver, name, *assigned) : read_core_property(receiver, name, out);
    }
    const GlobalNative builtin = builtin_class_id(context, receiver);
    FVM_Object *date = fvm_date_calendar::native(context, receiver);
    FVM_Object *matrix = matrix_value(context, receiver);
    FVM_Object *transform = transform_target(context, receiver);
    FVM_Object *timer = timer_value(context, receiver);
    const Type bitmap = bitmap_value_type(context, receiver);
    if (date || matrix || transform || timer || bitmap != AnyType || graphics_owner(context, receiver) ||
        regex_pattern(context, receiver) || byte_array(context, receiver))
    {
        FVM_Value name = key;
        const FVM_Result status = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        if (status != FVM_OK)
        {
            return status;
        }
        if (!assigned)
        {
            const FVM_Result read = read_core_property(receiver, name, out);
            return read == FVM_NOT_FOUND && timer ? read_display_member(script_, receiver, name, true, out) : read;
        }
        if (date)
        {
            return DateOperation(*this).write(*date, name, *assigned);
        }
        if (matrix)
        {
            return MatrixOperation(*this).write(*matrix, name, *assigned);
        }
        if (transform)
        {
            return write_transform(*receiver.object, *transform, name, *assigned);
        }
        if (timer)
        {
            return TimerOperation(*this).write(*timer, name, *assigned);
        }
        if (bitmap != AnyType)
        {
            return BitmapOperation(*this).write(*receiver.object, name, *assigned);
        }
        if (graphics_owner(context, receiver))
        {
            return raise_error(context, NativeReferenceError, "Cannot assign Graphics property", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        ByteArray *bytes = byte_array(context, receiver);
        return bytes ? ByteArrayOperation(*this).write(*bytes, name, *assigned) :
            RegexOperation(*this).write(receiver, name, *assigned);
    }
    if (builtin == NativeFont || loader_instance(context, FontType, receiver))
    {
        FVM_Value name = key;
        const FVM_Result status = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        if (status != FVM_OK)
        {
            return status;
        }
        const FVM_Result member = assigned ? protect_core_constant(context, receiver, name) :
            read_core_property(receiver, name, out);
        if (member != FVM_NOT_FOUND)
        {
            return member;
        }
    }
    if (assigned && builtin == NativeByteArray)
    {
        FVM_Value name = key;
        const FVM_Result status = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        if (status != FVM_OK)
        {
            return status;
        }
        if (core_name(name, "defaultObjectEncoding"))
        {
            return ByteArrayOperation(*this).write_default_encoding(*receiver.object, *assigned);
        }
    }
    if (!assigned && array_receiver(context, receiver))
    {
        FVM_Value name = key;
        const FVM_Result converted = coerce(context, name, StringType, true);
        if (converted != FVM_OK)
        {
            return converted;
        }
        const FVM_Result core = read_core_property(receiver, name, out);
        return core == FVM_NOT_FOUND ? get_native(context, receiver, name, out) : core;
    }
    if (!assigned && (receiver.type == FVM_VALUE_STRING || builtin == NativeMath || builtin == NativeString ||
        builtin == NativeInt || builtin == NativeUInt || builtin == NativeNumber || builtin == NativeArray || builtin == NativeEndian ||
        builtin == NativeByteArray || builtin == NativeObjectEncoding || builtin == NativeDate ||
        builtin == NativePixelSnapping || builtin == NativeEventPhase ||
        option_class_name(builtin) || payload_event_class(builtin) || gradient_option_class(builtin) || text_option_class(builtin)))
    {
        FVM_Value name = key;
        const FVM_Result converted = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        return converted == FVM_OK ? read_core_property(receiver, name, out) : converted;
    }
    const size_t klass = class_index(movie, receiver);
    const Instance target = klass == FVM_AVM2_NO_CLASS ? instance(movie, receiver) : Instance();
    if (klass == FVM_AVM2_NO_CLASS && !target.storage)
    {
        if (loader_instance(context, EventDispatcherType, receiver) || loader_instance(context, EventType, receiver))
        {
            FVM_Value name = key;
            const FVM_Result converted = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
            if (converted != FVM_OK)
            {
                return converted;
            }
            const bool timeline = display_matches(receiver.object, MovieClipType);
            if (!assigned)
            {
                const FVM_Result read = read_display_member(script_, receiver, name, true, out);
                if (read != FVM_NOT_FOUND)
                {
                    return read;
                }
            }
            else if (receiver.object && payload_event_id(*receiver.object) != NoNative)
            {
                return write_loader(context, receiver, name, *assigned);
            }
            else if (is_stage(context, receiver))
            {
                return write_stage(*receiver.object, name, *assigned, script_.work, available_, depth_ + 1);
            }
            else if (has_display_property(receiver.object, name, timeline))
            {
                return bitmap_display_property(name) && display_matches(receiver.object, BitmapType) ?
                    BitmapOperation(*this).write(*receiver.object, name, *assigned) :
                    set_display_property(context, receiver.object, name, timeline, *assigned);
            }
        }
        return late_native(script_, receiver, key, assigned, out);
    }
    FVM_Value name = key;
    FVM_Result status = coerce(context, name, StringType, true);
    if (status != FVM_OK)
    {
        return status;
    }
    const TraitKey public_key = {movie.public_namespace, name.string, fvm_value_string_size(&name)};
    const MemberAccess access = assigned ? WriteMember : ReadMember;
    const ClassMember *member = target.storage ?
        named_member(movie, target.index, method_.lexical_class, public_key, access) :
        static_member(movie, klass, method_.lexical_class, public_key, access);
    if (member)
    {
        FVM_Object *storage = target.storage ? target.storage : receiver.object;
        return assigned ? write_member(*member, receiver, storage, *assigned, false) :
            read_member(*member, receiver, storage, out);
    }
    if (!target.storage)
    {
        return FVM_NOT_FOUND;
    }
    const bool display = loader_instance(context, DisplayObjectType, receiver);
    const bool clip = display_matches(receiver.object, MovieClipType);
    if (display && !assigned)
    {
        status = read_display_member(script_, receiver, name, true, out);
        if (status != FVM_NOT_FOUND)
        {
            return status;
        }
    }
    else if (display && has_display_property(receiver.object, name, clip))
    {
        return set_display_property(context, receiver.object, name, clip, *assigned);
    }
    if (named_member(movie, target.index, method_.lexical_class, public_key, AnyMember))
    {
        return raise_error(context, NativeReferenceError, "Property access is prohibited", assigned ? FVM_AVM2_READ_ONLY_ERROR : FVM_AVM2_WRITE_ONLY_ERROR);
    }
    if (movie.classes[target.index].base == NativeProxy)
    {
        return ProxyOperation(*this).call(receiver, assigned ? ProxySet : ProxyGet, key, assigned ? 1 : 0, assigned, out);
    }
    if (movie.classes[target.index].sealed)
    {
        return assigned ? raise_error(context, NativeReferenceError, "Cannot create property on sealed instance", FVM_AVM2_SEALED_WRITE_ERROR) :
            raise_error(context, NativeReferenceError, "Property not found", FVM_AVM2_SEALED_READ_ERROR);
    }
    if (assigned)
    {
        return write_dynamic(context, target.storage, name, *assigned);
    }
    status = read_dynamic(target.storage, name, out);
    return status == FVM_NOT_FOUND ? FVM_OK : status;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::remove_property(const FVM_Value &receiver, const FVM_Value &name,
                                       const ClassMember *fixed, FVM_Value &out)
{
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object || receiver.object->owner != script_.context)
    {
        return raise_error(script_.context, NativeTypeError, "Cannot delete property on this value", FVM_AVM2_NULL_PROPERTY_ERROR);
    }
    if (dictionary_value(script_.context, receiver))
    {
        dictionary_erase(*receiver.object, name);
        fvm_value_boolean(&out, 1);
        return FVM_OK;
    }
    int deleted = 0;
    FVM_Result result = FVM_OK;
    if (loader_instance(script_.context, FontType, receiver) && font_property(name))
    {
        fvm_value_boolean(&out, false);
        return FVM_OK;
    }
    if (!fixed && proxy_receiver(script_.movie, receiver))
    {
        return ProxyOperation(*this).call(receiver, ProxyDelete, name, 0, 0, out);
    }
    if (!fixed && name.type == FVM_VALUE_STRING)
    {
        const Instance target = instance(script_.movie, receiver);
        if (target.storage && !script_.movie.classes[target.index].sealed)
        {
            const bool clip = display_matches(receiver.object, MovieClipType);
            if (loader_instance(script_.context, DisplayObjectType, receiver) &&
                (has_display_property(receiver.object, name, clip) || has_display_method(receiver.object, name)))
            {
                fvm_value_boolean(&out, false);
                return FVM_OK;
            }
            result = delete_dynamic(target.storage, name);
            deleted = result == FVM_OK;
        }
        else if (native_data_object(script_.context, receiver.object))
        {
            result = fvm_object_delete_bytes(script_.context, receiver.object, name.string,
                                              fvm_value_string_size(&name), &deleted);
        }
    }
    if (result == FVM_OK)
    {
        fvm_value_boolean(&out, deleted != 0);
    }
    return result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::contains_property()
{
    const size_t first = stack_.size() - 2;
    const FVM_Value &receiver = stack_.back();
    FVM_Context *context = script_.context;
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object || receiver.object->owner != context)
    {
        return raise_error(context, NativeTypeError, "Invalid right operand of in", FVM_AVM2_NULL_PROPERTY_ERROR);
    }
    FVM_Value name = stack_[first];
    int present = 0;
    FVM_Result result = FVM_OK;
    if (dictionary_value(context, receiver))
    {
        FVM_Value ignored;
        bool found = false;
        result = dictionary_read(*receiver.object, name, ignored, found);
        present = found ? 1 : 0;
    }
    else if (proxy_receiver(script_.movie, receiver))
    {
        result = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        if (result == FVM_OK)
        {
            result = has_public_member(receiver, name, present);
        }
        if (result == FVM_OK && !present)
        {
            FVM_Value found;
            result = ProxyOperation(*this).call(receiver, ProxyHas, name, 0, 0, found);
            present = result == FVM_OK && found.boolean;
        }
    }
    else if (extension_table_instance(context, receiver.object) && fvm_avm1_raw_table_key(context, receiver, name))
    {
        present = indexed_table_member(receiver.object, static_cast<unsigned long>(name.number));
    }
    else
    {
        result = coerce(context, name, StringType, true);
        if (result == FVM_OK)
        {
            result = has_public_member(receiver, name, present);
        }
    }
    if (result == FVM_OK)
    {
        stack_.pop_back();
        fvm_value_boolean(&stack_.back(), present != 0);
    }
    return result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::has_public_member(const FVM_Value &receiver, const FVM_Value &name, int &present)
{
    FVM_Context *context = script_.context;
    const FVM_AVM2Movie &movie = script_.movie;
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object)
    {
        present = receiver.type == FVM_VALUE_STRING &&
            (core_name(name, "length") || string_member_arity(name) != FVM_AVM2_NO_METHOD);
        return FVM_OK;
    }
    const GlobalNative native = builtin_class_id(context, receiver);
    if ((native == NativeFont && font_arity(name, true) != FVM_AVM2_NO_METHOD) ||
        (loader_instance(context, FontType, receiver) && (font_property(name) || font_arity(name, false) != FVM_AVM2_NO_METHOD)))
    {
        present = 1;
        return FVM_OK;
    }
    const size_t klass = class_index(movie, receiver);
    const Instance target = instance(movie, receiver);
    const TraitKey public_key = {movie.public_namespace, name.string, fvm_value_string_size(&name)};
    present = 0;
    FVM_Result result = FVM_OK;
    if (target.storage)
    {
        const bool clip = display_matches(receiver.object, MovieClipType);
        const bool display = loader_instance(context, DisplayObjectType, receiver);
        present = named_member(movie, target.index, method_.lexical_class, public_key, AnyMember) ||
            (display && (has_display_property(receiver.object, name, clip) || display_arity(receiver.object, name) != FVM_AVM2_NO_METHOD));
        if (!present)
        {
            FVM_Value ignored;
            result = read_dynamic(target.storage, name, ignored);
            present = result == FVM_OK;
            result = result == FVM_NOT_FOUND ? FVM_OK : result;
        }
    }
    else if (klass != FVM_AVM2_NO_CLASS)
    {
        present = static_member(movie, klass, method_.lexical_class, public_key, AnyMember) != 0;
    }
    else if (has_extension_field(context, receiver, name) || has_extension_method(context, receiver.object, name))
    {
        present = 1;
    }
    else if (native != NoNative)
    {
        FVM_Value constant;
        present = read_core_member(context, receiver, name, constant) == FVM_OK ||
            (native == NativeDate && date_arity(name, true) != FVM_AVM2_NO_METHOD) ||
            (native == NativeMath && math_member_arity(name) != FVM_AVM2_NO_METHOD) ||
            (native == NativeString && core_name(name, "fromCharCode"));
    }
    else if (regex_pattern(context, receiver))
    {
        FVM_Value ignored;
        present = read_regexp(context, receiver, name, ignored) == FVM_OK || regexp_arity(name) != FVM_AVM2_NO_METHOD;
    }
    else if (const ByteArray *bytes = byte_array(context, receiver))
    {
        present = has_byte_array_member(*bytes, name);
    }
    else if (fvm_date_calendar::native(context, receiver))
    {
        present = has_date_member(name);
    }
    else if (transform_target(context, receiver))
    {
        present = transform_property(name) != 0;
    }
    else if (const FVM_Object *matrix = matrix_value(context, receiver))
    {
        FVM_Value ignored;
        present = read_matrix(*matrix, name, ignored) == FVM_OK || matrix_arity(name) != FVM_AVM2_NO_METHOD;
    }
    else if (array_receiver(context, receiver) && array_member_arity(name) != FVM_AVM2_NO_METHOD)
    {
        present = 1;
    }
    else if (event_arity(context, receiver, name) != FVM_AVM2_NO_METHOD)
    {
        present = 1;
    }
    else if (loader_instance(context, DisplayObjectType, receiver))
    {
        present = has_display_property(receiver.object, name, display_matches(receiver.object, MovieClipType)) ||
            display_arity(receiver.object, name) != FVM_AVM2_NO_METHOD;
    }
    else if (public_data(*receiver.object) || extension_table_instance(context, receiver.object))
    {
        for (FVM_Object *item = receiver.object; item && !present; item = item->prototype)
        {
            result = script_.work.step();
            if (result == FVM_OK)
            {
                result = fvm_object_has_own_bytes(context, item, name.string, fvm_value_string_size(&name), &present);
            }
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    return result;
}
}
