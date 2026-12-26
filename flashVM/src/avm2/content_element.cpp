/* Copyright (c) 2026 bhgv
 * [GC:] EN: Managed text and graphic leaves. All object edges are native
 * indexed slots visited by the GC; constructors validate before locking styles.
 * RU: Управляемые текстовые и графические листья. Ссылки хранятся в индексных
 * полях, видимых GC; конструкторы проверяют аргументы до блокировки стиля.
 */
#include "fte_line_display.hpp"
#include "content_element.hpp"
#include "content_text.h"
#include "content_group.hpp"
#include "fte_block.h"
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "display_options.hpp"
#include "element_format.hpp"
#include "font_lookup.h"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"


namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Construct a null reference, without allocating anything.
 * RU: Создать пустую ссылку без выделения памяти. */
FVM_Value null_value()
{
    FVM_Value value;
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_NULL;
    return value;
}


/* EN: Map declared property names to common indexed slots.
 * RU: Сопоставить имена объявленных свойств общим индексным полям. */
bool member_slot(GlobalNative id, const FVM_Value &name, ContentSlot &slot, Type &type)
{
    struct Member
    {
        const char *name; /* Public name / Открытое имя. */
        ContentSlot slot; /* Private slot / Закрытое поле. */
        Type type; /* Assignment coercion / Приведение при записи. */
    };
    const Member common[] = {
        {"elementFormat", Format, ElementFormatType},
        {"eventMirror", Mirror, EventDispatcherType},
        {"textRotation", Rotation, StringType},
        {"userData", UserData, AnyType}
    };
    const Member graphic[] = {
        {"graphic", Graphic, DisplayObjectType},
        {"elementWidth", Width, NumberType},
        {"elementHeight", Height, NumberType}
    };
    for (size_t i = 0; i < sizeof(common) / sizeof(*common); ++i)
    {
        if (core_name(name, common[i].name))
        {
            slot = common[i].slot;
            type = common[i].type;
            return true;
        }
    }
    if (id == NativeGraphicElement)
    {
        for (size_t i = 0; i < sizeof(graphic) / sizeof(*graphic); ++i)
        {
            if (core_name(name, graphic[i].name))
            {
                slot = graphic[i].slot;
                type = graphic[i].type;
                return true;
            }
        }
    }
    if (id == NativeTextElement && core_name(name, "text"))
    {
        slot = Raw;
        type = StringType;
        return true;
    }
    return false;
}


/* EN: A content element rotates as a unit; AUTO is a glyph-only option.
 * RU: Элемент поворачивается целиком; AUTO относится только к глифам. */
FVM_Result validate(FVM_Context *context, ContentSlot slot, const FVM_Value &value)
{
    if (slot == Rotation && (value.type != FVM_VALUE_STRING ||
        !text_engine_option_value(NativeTextRotation, value) || core_name(value, "auto")))
    {
        return raise_error(context, NativeArgumentError, "Invalid content rotation", FVM_FTE_INVALID_OPTION);
    }
    return FVM_OK;
}


/* [GC:] EN: Store a checked field and lock its style only on success.
 * RU: Сохранить проверенное поле и блокировать стиль лишь при успехе. */
void publish_field(FVM_Object &record, ContentSlot slot, const FVM_Value &value)
{
    record.indexed[LibraryFirst + slot] = value;
    if (slot == Format && value.type == FVM_VALUE_OBJECT)
    {
        lock_element_format(*value.object);
    }
    if (slot != UserData)
    {
        invalidate_fte_element(&record);
    }
}
}


/* EN/RU: See content_element.hpp. / См. content_element.hpp. */
bool content_element_class(GlobalNative id)
{
    return id == NativeGroupElement || (id >= NativeContentElement && id <= NativeGraphicElement);
}


/* EN/RU: See content_element.hpp. / См. content_element.hpp. */
bool content_element_constant(GlobalNative id, const FVM_Value &name)
{
    return content_element_class(id) && core_name(name, "GRAPHIC_ELEMENT");
}


/* EN/RU: See content_element.hpp. / См. content_element.hpp. */
bool content_element_property(GlobalNative id, const FVM_Value &name)
{
    ContentSlot slot = Raw;
    Type type = AnyType;
    return content_element_class(id) && (member_slot(id, name, slot, type) ||
        core_name(name, "rawText") || core_name(name, "text") ||
        core_name(name, "groupElement") || core_name(name, "textBlock") ||
        core_name(name, "textBlockBeginIndex") ||
        (id == NativeGroupElement && core_name(name, "elementCount")));
}


/* [GC:] EN/RU: See content_element.hpp. / См. content_element.hpp. */
FVM_Result read_content_element(FVM_Object &record, GlobalNative id, const FVM_Value &name, FVM_Value &out)
{
    if (id == NativeGroupElement)
    {
        if (core_name(name, "elementCount"))
        {
            fvm_value_number(&out, static_cast<double>(group_count(record)));
            return FVM_OK;
        }
        if (core_name(name, "rawText") || core_name(name, "text"))
        {
            return fvm_fte_group_text(record.owner, &record, core_name(name, "text"), &out);
        }
    }
    if (core_name(name, "text"))
    {
        const FVM_Value raw = load_slot(&record, LibraryFirst + Raw);
        return fvm_fte_visible_text(record.owner, &raw, &out);
    }
    if (core_name(name, "textBlockBeginIndex") || core_name(name, "textBlock"))
    {
        long index = -1;
        FVM_Value block;
        const FVM_Result result = fvm_fte_content_location(record.owner, &record, &block, &index);
        if (result == FVM_OK)
        {
            if (core_name(name, "textBlock"))
            {
                out = block;
            }
            else
            {
                fvm_value_number(&out, static_cast<double>(index));
            }
        }
        return result;
    }
    ContentSlot slot = Raw;
    Type type = AnyType;
    if (core_name(name, "rawText"))
    {
        slot = Raw;
    }
    else if (core_name(name, "constructor"))
    {
        slot = Constructor;
    }
    else if (core_name(name, "groupElement"))
    {
        slot = Parent;
    }
    else if (!member_slot(id, name, slot, type))
    {
        return FVM_NOT_FOUND;
    }
    out = load_slot(&record, LibraryFirst + slot);
    return FVM_OK;
}


/* [GC:] EN/RU: See content_element.hpp. / См. content_element.hpp. */
FVM_Result write_content_element(FVM_Object &record, GlobalNative id, const FVM_Value &name, const FVM_Value &value)
{
    ContentSlot slot = Raw;
    Type type = AnyType;
    FVM_Context *context = record.owner;
    if (!member_slot(id, name, slot, type))
    {
        const bool fixed = content_element_property(id, name) || core_name(name, "constructor") ||
            content_element_arity(id, name) != FVM_AVM2_NO_METHOD;
        return raise_error(context, NativeReferenceError, "Cannot write content member",
            fixed ? FVM_AVM2_READ_ONLY_ERROR : FVM_AVM2_SEALED_WRITE_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = value;
    FVM_Result result = coerce(context, values[0], type);
    if (result == FVM_ERROR)
    {
        return raise_error(context, NativeTypeError, "Incompatible content field", FVM_AVM2_COERCION_ERROR);
    }
    if (result == FVM_OK)
    {
        result = validate(context, slot, values[0]);
    }
    if (result == FVM_OK && slot == Rotation)
    {
        result = validate_content_rotation(record, values[0]);
    }
    if (result == FVM_OK)
    {
        publish_field(record, slot, values[0]);
    }
    return result;
}


/* EN/RU: See content_element.hpp. / См. content_element.hpp. */
size_t content_element_arity(GlobalNative id, const FVM_Value &name)
{
    return id == NativeGroupElement ? group_arity(name) :
        (id == NativeTextElement && core_name(name, "replaceText") ? 3U : FVM_AVM2_NO_METHOD);
}


/* [GC:] EN: Match the published constructor layouts and retain all checked
 * parameters until the managed leaf is ready. Class parameters are rooted by
 * the activation; a failed check leaves the caller's format unlocked.
 * RU: Соблюсти опубликованный порядок аргументов и удерживать проверенные
 * параметры до готовности листа. Класс удерживается активацией; ошибка
 * проверки не блокирует формат вызывающего. */
FVM_Result LibraryOperation::construct_content_element(const FVM_Value &klass, GlobalNative id,
    size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (id == NativeContentElement)
    {
        return raise_error(context, NativeArgumentError, "ContentElement is abstract", FVM_AVM2_NONCONSTRUCTIBLE_CLASS_ERROR);
    }
    const bool graphic = id == NativeGraphicElement;
    const bool group = id == NativeGroupElement;
    const ContentSlot text_order[] = {Raw, Format, Mirror, Rotation};
    const Type text_types[] = {group ? VectorContentElementType : StringType, ElementFormatType, EventDispatcherType, StringType};
    const ContentSlot graphic_order[] = {Graphic, Width, Height, Format, Mirror, Rotation};
    const Type graphic_types[] = {DisplayObjectType, NumberType, NumberType, ElementFormatType, EventDispatcherType, StringType};
    const size_t maximum = graphic ? sizeof(graphic_order) / sizeof(*graphic_order) :
        sizeof(text_order) / sizeof(*text_order);
    if (count > maximum)
    {
        return raise_error(context, NativeArgumentError, "Too many content element arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> fields(Constructor);
    FVM_ValueVectorRootScope roots(context, fields);
    for (size_t i = 0; i < Constructor; ++i)
    {
        fields[i] = null_value();
    }
    fvm_value_string(&fields[Rotation], "rotate0");
    fvm_value_number(&fields[Width], FVM_FTE_GRAPHIC_SIZE);
    fvm_value_number(&fields[Height], FVM_FTE_GRAPHIC_SIZE);
    if (graphic)
    {
        const unsigned short marker = FVM_FTE_GRAPHIC_ELEMENT;
        const FVM_Result result = fvm_value_string_utf16(context, &marker, 1, &fields[Raw]);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const ContentSlot *order = graphic ? graphic_order : text_order;
    const Type *types = graphic ? graphic_types : text_types;
    for (size_t i = 0; i < count; ++i)
    {
        fields[order[i]] = args[i];
        FVM_Result result = frame_.coerce_operand(fields[order[i]], types[i], FVM_AVM2_NO_CLASS);
        if (result == FVM_ERROR && (types[i] == VectorContentElementType ||
            types[i] == ElementFormatType || types[i] == EventDispatcherType ||
            types[i] == DisplayObjectType))
        {
            return raise_error(context, NativeTypeError, "Incompatible content constructor field",
                FVM_AVM2_COERCION_ERROR);
        }
        if (result == FVM_OK)
        {
            result = validate(context, order[i], fields[order[i]]);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_Value created;
    const FVM_Result result = new_library_value(context, id, created);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, created.object);
    for (size_t i = 0; i < Constructor; ++i)
    {
        created.object->indexed[LibraryFirst + i] = fields[i];
    }
    created.object->indexed[LibraryFirst + Constructor] = klass;
    if (group)
    {
        created.object->indexed[LibraryFirst + Raw] = null_value();
        created.object->indexed[LibraryFirst + Children] = null_value();
        FVM_Value removed;
        const FVM_Result status = fvm_fte_group_replace(context, created.object, 0, 0, &fields[Raw], &removed);
        if (status != FVM_OK)
        {
            return group_error(context, status);
        }
    }
    if (fields[Format].type == FVM_VALUE_OBJECT)
    {
        lock_element_format(*fields[Format].object);
    }
    out = created;
    return FVM_OK;
}


/* [GC:] EN: Convert indices and replacement before taking the current source
 * snapshot. The C helper edits UTF-16, then publish the new value once.
 * RU: Привести индексы и замену до снятия снимка текущей строки. Общий C
 * помощник редактирует UTF-16, затем новое значение публикуется один раз. */
FVM_Result LibraryOperation::replace_content_text(FVM_Object &record, size_t count,
    const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = record.owner;
    if (count != 3U)
    {
        return raise_error(context, NativeArgumentError, "replaceText expects three arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(count + 1U);
    FVM_ValueVectorRootScope roots(context, values);
    for (size_t i = 0; i < count; ++i)
    {
        values[i] = args[i];
        const FVM_Result result = frame_.coerce_operand(values[i], i < 2U ? IntType : StringType, FVM_AVM2_NO_CLASS);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const FVM_Value raw = load_slot(&record, LibraryFirst + Raw);
    FVM_Result result = fvm_fte_visible_text(context, &raw, &values[count]);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value edited;
    result = fvm_fte_replace_text(context, &values[count], static_cast<long>(values[0].number),
        static_cast<long>(values[1].number), &values[2], &edited);
    if (result == FVM_INVALID_ARGUMENT)
    {
        return raise_error(context, NativeRangeError, "TextElement character range", FVM_FTE_TEXT_RANGE_ERROR);
    }
    if (result == FVM_OK)
    {
        record.indexed[LibraryFirst + Raw] = edited;
        invalidate_fte_element(&record);
        fvm_value_undefined(&out);
    }
    return result;
}
}
