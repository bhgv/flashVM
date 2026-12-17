/* Copyright (c) 2026 bhgv
 * [GC:] EN: Implement sealed Player 9 record slots with constructor defaults and managed references.
 * RU: Реализовать поля закрытых записей Player 9 со значениями конструкторов и управляемыми ссылками.
 */
#include "slot_records.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include <cmath>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: A typed slot default is zero for numbers or null for reference fields.
 * RU: Значение поля по умолчанию равно нулю для чисел и null для ссылок. */
struct Field
{
    const char *name; /* Exact public field name. */
    Type type;       /* Field coercion. */
    double initial;  /* Numeric or Boolean default. */
    const char *text; /* Non-null alternative String default. */
};

const Field AccessibilityFields[] = {
    {"name", StringType, 0, 0}, {"description", StringType, 0, 0}, {"shortcut", StringType, 0, 0},
    {"silent", BooleanType, 0, 0}, {"forceSimple", BooleanType, 0, 0}, {"noAutoLabeling", BooleanType, 0, 0}
};
const Field ID3Fields[] = {
    {"songName", StringType, 0, 0}, {"genre", StringType, 0, 0}, {"artist", StringType, 0, 0},
    {"track", StringType, 0, 0}, {"album", StringType, 0, 0}, {"year", StringType, 0, 0},
    {"comment", StringType, 0, 0}
};
const char *const ID3FrameNames[] = {"TIT2", "TCON", "TPE1", "TRCK", "TALB", "TYER", "COMM"};
    /* ID3v2 aliases in the same order as ID3Fields. */
const size_t ID3YearField = 5; /* Year field, named TYER or TDRC. */
const Field SoundLoaderFields[] = {
    {"bufferTime", NumberType, 1000, 0}, {"checkPolicyFile", BooleanType, 0, 0}
};
const Field SoundFields[] = {
    {"volume", NumberType, 1, 0}, {"pan", NumberType, 0, 0}, {"leftToLeft", NumberType, 1, 0},
    {"leftToRight", NumberType, 0, 0}, {"rightToRight", NumberType, 1, 0}, {"rightToLeft", NumberType, 0, 0}
};
const Field HeaderFields[] = {
    {"name", StringType, 0, ""}, {"value", StringType, 0, ""}
};
const Field FilterFields[] = {
    {"description", StringType, 0, 0}, {"extension", StringType, 0, 0}, {"macType", StringType, 0, 0}
};
const Field PrintFields[] = {
    {"printAsBitmap", BooleanType, 0, 0}
};
const Field LineFields[] = {
    {"x", NumberType, 0, 0}, {"width", NumberType, 0, 0}, {"height", NumberType, 0, 0},
    {"ascent", NumberType, 0, 0}, {"descent", NumberType, 0, 0}, {"leading", NumberType, 0, 0}
};
const Field CSMFields[] = {
    {"fontSize", NumberType, 0, 0}, {"insideCutoff", NumberType, 0, 0}, {"outsideCutoff", NumberType, 0, 0}
};
const Field ExtentFields[] = {
    {"width", NumberType, 0, 0}, {"height", NumberType, 0, 0}, {"textFieldWidth", NumberType, 0, 0},
    {"textFieldHeight", NumberType, 0, 0}, {"ascent", NumberType, 0, 0}, {"descent", NumberType, 0, 0}
};
const Field RunFields[] = {
    {"beginIndex", IntType, 0, 0}, {"endIndex", IntType, 0, 0}, {"textFormat", TextFormatType, 0, 0}
};
const Field MenuItemFields[] = {
    {"caption", StringType, 0, 0}, {"separatorBefore", BooleanType, 0, 0},
    {"enabled", BooleanType, 1, 0}, {"visible", BooleanType, 1, 0}
};
const Field MenuFields[] = {
    {"forwardAndBack", BooleanType, 1, 0}, {"loop", BooleanType, 1, 0}, {"play", BooleanType, 1, 0},
    {"print", BooleanType, 1, 0}, {"quality", BooleanType, 1, 0}, {"rewind", BooleanType, 1, 0},
    {"save", BooleanType, 1, 0}, {"zoom", BooleanType, 1, 0}
};
const Field TagFields[] = {
    {"type", IntType, 0, 0}, {"value", StringType, 0, 0}, {"attrs", ObjectType, 0, 0},
    {"empty", BooleanType, 0, 0}
};


/* EN: Constructor arguments initialize the corresponding leading slots.
 * RU: Аргументы конструктора задают значения соответствующих первых полей. */
struct Record
{
    const char *qualified; /* Exact reflection name. */
    const Field *fields;   /* Field descriptors in slot order. */
    size_t size;           /* Number of fields. */
    size_t minimum;        /* Required constructor arguments. */
    size_t maximum;        /* Accepted constructor arguments. */
};

#define FVM_AVM2_RECORD(name, fields, min, max) {name, fields, sizeof(fields) / sizeof(*fields), min, max}
const Record Records[] = {
    FVM_AVM2_RECORD("flash.accessibility::AccessibilityProperties", AccessibilityFields, 0, 0),
    FVM_AVM2_RECORD("flash.media::ID3Info", ID3Fields, 0, 0),
    FVM_AVM2_RECORD("flash.media::SoundLoaderContext", SoundLoaderFields, 0, 2),
    FVM_AVM2_RECORD("flash.media::SoundTransform", SoundFields, 0, 2),
    FVM_AVM2_RECORD("flash.net::URLRequestHeader", HeaderFields, 0, 2),
    FVM_AVM2_RECORD("flash.net::FileFilter", FilterFields, 2, 3),
    FVM_AVM2_RECORD("flash.printing::PrintJobOptions", PrintFields, 0, 1),
    FVM_AVM2_RECORD("flash.text::TextLineMetrics", LineFields, 6, 6),
    FVM_AVM2_RECORD("flash.text::CSMSettings", CSMFields, 3, 3),
    FVM_AVM2_RECORD("flash.text::TextExtent", ExtentFields, 6, 6),
    FVM_AVM2_RECORD("flash.text::TextRun", RunFields, 3, 3),
    FVM_AVM2_RECORD("flash.ui::ContextMenuBuiltInItems", MenuFields, 0, 0),
    FVM_AVM2_RECORD("flash.xml::XMLTag", TagFields, 0, 0),
    FVM_AVM2_RECORD("flash.ui::ContextMenuItem", MenuItemFields, 1, 4)
}; /* Class and type order matches NativeAccessibilityProperties and AccessibilityPropertiesType. */
#undef FVM_AVM2_RECORD

const unsigned long RecordClass = 0; /* Exact native class token. */
const unsigned long FirstField = 1;  /* Start of the managed slots. */

enum SoundSlot
{
    SoundPan = FirstField + 1, /* Pseudo-field computed from the four coefficients. */
    SoundLL,                   /* Left input to left output. */
    SoundLR,                   /* Left input to right output. */
    SoundRR,                   /* Right input to right output. */
    SoundRL                    /* Right input to left output. */
};


/* EN: Derive the same constant-power coefficients as Player 9.
 * RU: Вычислить коэффициенты панорамы по правилам Player 9. */
void set_pan(FVM_Object &record, double pan)
{
    record.indexed[SoundLL] = number(std::sqrt(1.0 - pan));
    record.indexed[SoundLR] = number(0);
    record.indexed[SoundRR] = number(std::sqrt(1.0 + pan));
    record.indexed[SoundRL] = number(0);
}


/* EN: Derive pan from the matrix when cross-feed is absent.
 * RU: Вычислить панораму по матрице при отсутствии перекрёстного сигнала. */
double get_pan(FVM_Object &record)
{
    const double left = load_slot(&record, SoundLL).number;
    return load_slot(&record, SoundLR).number == 0 && load_slot(&record, SoundRL).number == 0 ? 1 - left * left : 0;
}


/* EN: Look up a declared field index. The size serves as a missing sentinel.
 * RU: Найти индекс объявленного поля. Размер означает неизвестное имя. */
size_t field_index(const Record &def, const FVM_Value &name)
{
    for (size_t i = 0; i < def.size; ++i)
    {
        if (core_name(name, def.fields[i].name))
        {
            return i;
        }
    }
    if (def.fields == ID3Fields)
    {
        for (size_t i = 0; i < sizeof(ID3FrameNames) / sizeof(*ID3FrameNames); ++i)
        {
            if (core_name(name, ID3FrameNames[i]))
            {
                return i;
            }
        }
        if (core_name(name, "TDRC"))
        {
            return ID3YearField;
        }
    }
    return def.size;
}


/* EN: Populate one field with its native class default.
 * RU: Заполнить поле нативным значением класса по умолчанию. */
void initial_value(const Field &field, FVM_Value &value)
{
    switch (field.type)
    {
    case IntType:
    case NumberType:
        fvm_value_number(&value, field.initial);
        break;
    case BooleanType:
        fvm_value_boolean(&value, field.initial != 0);
        break;
    default:
        if (field.text)
        {
            fvm_value_string(&value, field.text);
        }
        else
        {
            default_value(field.type, value);
        }
        break;
    }
}


/* [GC:] EN: Coerce and install a rooted slot or update the sound matrix.
 * RU: Преобразовать и сохранить удерживаемое поле либо обновить матрицу звука. */
FVM_Result set_field(FVM_Object &record, GlobalNative id, size_t index, const FVM_Value &input)
{
    const Record &def = Records[id - NativeAccessibilityProperties];
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope roots(record.owner, values);
    values[0] = input;
    const FVM_Result result = coerce(record.owner, values[0], def.fields[index].type);
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t slot = FirstField + index;
    if (id == NativeSoundTransform && slot == SoundPan)
    {
        set_pan(record, values[0].number);
    }
    else
    {
        record.indexed[slot] = values[0];
    }
    return FVM_OK;
}
}


/* EN/RU: See slot_records.hpp. / См. slot_records.hpp. */
bool record_class(GlobalNative id)
{
    return id >= NativeAccessibilityProperties && id <= NativeContextMenuItem;
}


/* EN/RU: See slot_records.hpp. / См. slot_records.hpp. */
Type record_type(GlobalNative id)
{
    return record_class(id) ? static_cast<Type>(AccessibilityPropertiesType + id - NativeAccessibilityProperties) : AnyType;
}


/* EN/RU: See slot_records.hpp. / См. slot_records.hpp. */
const char *record_class_name(GlobalNative id)
{
    return record_class(id) ? Records[id - NativeAccessibilityProperties].qualified : 0;
}


/* EN/RU: See slot_records.hpp. / См. slot_records.hpp. */
GlobalNative record_value_id(FVM_Context *context, const FVM_Value &value)
{
    return value.type == FVM_VALUE_OBJECT && value.object && value.object->owner == context &&
        value.object->resource_kind == FVM_RESOURCE_AVM2_SLOT_RECORD ?
        static_cast<GlobalNative>(load_slot(value.object, RecordClass).number) : NoNative;
}


/* [GC:] EN/RU: See slot_records.hpp. / См. slot_records.hpp. */
FVM_Result construct_record(FVM_Context *context, GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    const Record &def = Records[id - NativeAccessibilityProperties];
    if (count < def.minimum || count > def.maximum)
    {
        return raise_error(context, NativeArgumentError, "Wrong number of record arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Object *record = 0;
    FVM_Result result = fvm_object_create(context, &record);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, record);
    record->resource_kind = FVM_RESOURCE_AVM2_SLOT_RECORD;
    record->indexed[RecordClass] = number(id);
    for (size_t i = 0; i < def.size; ++i)
    {
        initial_value(def.fields[i], record->indexed[FirstField + i]);
    }
    for (size_t i = 0; result == FVM_OK && i < count; ++i)
    {
        result = set_field(*record, id, i, args[i]);
    }
    if (result == FVM_OK)
    {
        out = object(record);
    }
    return result;
}


/* EN/RU: See slot_records.hpp. / См. slot_records.hpp. */
FVM_Result read_record(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name, FVM_Value &out)
{
    const GlobalNative id = record_value_id(context, receiver);
    if (id == NoNative)
    {
        return FVM_NOT_FOUND;
    }
    const Record &def = Records[id - NativeAccessibilityProperties];
    const size_t index = field_index(def, name);
    if (index == def.size)
    {
        return FVM_NOT_FOUND;
    }
    const size_t slot = FirstField + index;
    out = id == NativeSoundTransform && slot == SoundPan ?
        number(get_pan(*receiver.object)) : load_slot(receiver.object, slot);
    return FVM_OK;
}


/* [GC:] EN/RU: See slot_records.hpp. / См. slot_records.hpp. */
FVM_Result write_record(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name, const FVM_Value &value)
{
    const GlobalNative id = record_value_id(context, receiver);
    if (id == NoNative)
    {
        return FVM_NOT_FOUND;
    }
    const Record &def = Records[id - NativeAccessibilityProperties];
    const size_t index = field_index(def, name);
    return index == def.size ? FVM_NOT_FOUND : set_field(*receiver.object, id, index, value);
}


/* EN/RU: See slot_records.hpp. / См. slot_records.hpp. */
bool record_clone(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name)
{
    const GlobalNative id = record_value_id(context, receiver);
    return (id == NativeContextMenuBuiltInItems || id == NativeContextMenuItem) && core_name(name, "clone");
}


/* [GC:] EN/RU: See slot_records.hpp. / См. slot_records.hpp. */
FVM_Result clone_record(FVM_Object &record, size_t count, FVM_Value &out)
{
    if (count)
    {
        return raise_error(record.owner, NativeArgumentError, "clone expects no arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Object *copy = 0;
    const FVM_Result result = fvm_object_create(record.owner, &copy);
    if (result == FVM_OK)
    {
        copy->resource_kind = FVM_RESOURCE_AVM2_SLOT_RECORD;
        copy->indexed = record.indexed;
        out = object(copy);
    }
    return result;
}
}
