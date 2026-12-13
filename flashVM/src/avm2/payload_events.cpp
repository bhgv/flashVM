/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind Player 9 event payloads to the managed native event slots.
 * RU: Связать данные событий Player 9 с управляемыми полями нативных событий.
 */
#include "payload_events.hpp"
#include "abc_ids.h"
#include "host_bindings.hpp"
#include "input_event_fields.hpp"
#include "../core/value_vector_root_scope.hpp"
#include <new>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;

enum PayloadSlot
{
    ActivityState = InputLocation + 1, /* Inherited ActivityEvent field. */
    FullScreenState,  /* Independent FullScreenEvent field in Player 9. */
    HttpStatus,       /* Signed HTTP status code. */
    StatusCode,       /* StatusEvent.code. */
    StatusLevel       /* StatusEvent.level. */
};

struct Field
{
    const char *name;    /* Exact public property spelling. */
    unsigned long slot; /* Managed payload key. */
    Type type;          /* Assignment and constructor type. */
    bool writable;      /* Whether the class exposes a setter. */
};

const Field Text = {"text", EventText, StringType, true};
const Field Data = {"data", EventText, StringType, true};
const Field Activating = {"activating", ActivityState, BooleanType, true};
const Field FullScreen = {"fullScreen", FullScreenState, BooleanType, false};
const Field Status = {"status", HttpStatus, IntType, false};
const Field Code = {"code", StatusCode, StringType, true};
const Field Level = {"level", StatusLevel, StringType, true};

struct PayloadClass
{
    GlobalNative id;          /* Exact class token. */
    GlobalNative parent;      /* Direct native base. */
    Type type;                /* Native reference type. */
    const char *qualified;    /* Reflection spelling. */
    const Field *first;       /* Constructor argument 4 and its toString field. */
    const Field *second;      /* Optional argument 5 and its toString field. */
};

const PayloadClass Classes[] = {
    {NativeTextEvent, NativeEvent, TextEventType, "flash.events::TextEvent", &Text, 0},
    {NativeErrorEvent, NativeTextEvent, ErrorEventType, "flash.events::ErrorEvent", &Text, 0},
    {NativeSecurityErrorEvent, NativeErrorEvent, SecurityErrorEventType, "flash.events::SecurityErrorEvent", &Text, 0},
    {NativeDataEvent, NativeTextEvent, DataEventType, "flash.events::DataEvent", &Data, 0},
    {NativeActivityEvent, NativeEvent, ActivityEventType, "flash.events::ActivityEvent", &Activating, 0},
    {NativeFullScreenEvent, NativeActivityEvent, FullScreenEventType, "flash.events::FullScreenEvent", &FullScreen, 0},
    {NativeHTTPStatusEvent, NativeEvent, HTTPStatusEventType, "flash.events::HTTPStatusEvent", &Status, 0},
    {NativeStatusEvent, NativeEvent, StatusEventType, "flash.events::StatusEvent", &Code, &Level},
    {NativeIOErrorEvent, NativeErrorEvent, IOErrorEventType, "flash.events::IOErrorEvent", &Text, 0}
};

struct EventConstant
{
    GlobalNative owner; /* Declaring class. */
    const char *name;   /* Property name. */
    const char *value;  /* Exact AS3 event type. */
};

const EventConstant Constants[] = {
    {NativeTextEvent, "LINK", "link"},
    {NativeTextEvent, "TEXT_INPUT", "textInput"},
    {NativeErrorEvent, "ERROR", "error"},
    {NativeSecurityErrorEvent, "SECURITY_ERROR", "securityError"},
    {NativeDataEvent, "DATA", "data"},
    {NativeDataEvent, "UPLOAD_COMPLETE_DATA", "uploadCompleteData"},
    {NativeActivityEvent, "ACTIVITY", "activity"},
    {NativeFullScreenEvent, "FULL_SCREEN", "fullScreen"},
    {NativeHTTPStatusEvent, "HTTP_STATUS", "httpStatus"},
    {NativeStatusEvent, "STATUS", "status"},
    {NativeIOErrorEvent, "IO_ERROR", "ioError"},
    {NativeIOErrorEvent, "NETWORK_ERROR", "networkError"},
    {NativeIOErrorEvent, "DISK_ERROR", "diskError"},
    {NativeIOErrorEvent, "VERIFY_ERROR", "verifyError"}
};


/* EN: Read the class descriptor for a supported payload event.
 * RU: Прочитать описание поддерживаемого класса события с данными. */
const PayloadClass *payload_class(GlobalNative id)
{
    if (id == NativeIOErrorEvent)
    {
        return &Classes[sizeof(Classes) / sizeof(*Classes) - 1];
    }
    return id >= NativeTextEvent && id <= NativeStatusEvent ? &Classes[id - NativeTextEvent] : 0;
}


/* EN: Find a property through the payload class and its native ancestors.
 * RU: Найти свойство класса с данными или его нативного предка. */
const Field *payload_field(GlobalNative id, const FVM_Value &name)
{
    for (const PayloadClass *entry = payload_class(id); entry; entry = payload_class(entry->parent))
    {
        if (load_name(name, entry->first->name))
        {
            return entry->first;
        }
        if (entry->second && load_name(name, entry->second->name))
        {
            return entry->second;
        }
    }
    return 0;
}


/* EN: Supply the constructor default for a missing slot.
 * RU: Подставить значение конструктора по умолчанию для отсутствующего поля. */
FVM_Value field_value(const FVM_Object &event, const Field &field)
{
    const Slots::const_iterator stored = event.indexed.find(field.slot);
    if (stored != event.indexed.end())
    {
        return stored->second;
    }
    FVM_Value value;
    if (field.type == StringType)
    {
        fvm_value_string(&value, "");
    }
    else
    {
        default_value(field.type, value);
    }
    return value;
}


/* [GC:] EN: Coerce one payload field and publish it while the event is rooted.
 * RU: Преобразовать и сохранить поле удерживаемого события. */
FVM_Result store_field(FVM_Object &event, const Field &field, const FVM_Value &input)
{
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope root(event.owner, values);
    values[0] = input;
    const FVM_Result result = coerce(event.owner, values[0], field.type);
    if (result == FVM_OK)
    {
        event.indexed[field.slot] = values[0];
    }
    return result;
}


/* EN: Copy counted bytes into the event's temporary string buffer.
 * RU: Скопировать заданное число байтов во временный буфер строки события. */
void append(fvm_detail::vector<char> &buffer, const char *bytes, size_t count)
{
    if (count)
    {
        const size_t start = buffer.size();
        if (count > static_cast<size_t>(-1) - start)
        {
            throw std::bad_alloc();
        }
        buffer.resize(start + count);
        std::memcpy(buffer.begin() + start, bytes, count);
    }
}


/* [GC:] EN: Append one field with the same string quoting as Event.formatToString.
 * RU: Добавить поле с теми же кавычками для строк, что и у Event.formatToString. */
FVM_Result append_field(FVM_Context *context, fvm_detail::vector<char> &buffer, const char *name, FVM_Value value)
{
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope root(context, values);
    values[0] = value;
    const bool quoted = value.type == FVM_VALUE_STRING;
    const FVM_Result result = coerce(context, values[0], StringType, true);
    if (result == FVM_OK)
    {
        append(buffer, " ", 1);
        append(buffer, name, std::strlen(name));
        append(buffer, quoted ? "=\"" : "=", quoted ? 2 : 1);
        append(buffer, values[0].string, fvm_value_string_size(&values[0]));
        if (quoted)
        {
            append(buffer, "\"", 1);
        }
    }
    return result;
}
}


/* EN/RU: See payload_events.hpp. / См. payload_events.hpp. */
bool payload_event_class(GlobalNative id)
{
    return payload_class(id) != 0;
}


/* EN/RU: See payload_events.hpp. / См. payload_events.hpp. */
Type payload_event_type(GlobalNative id)
{
    const PayloadClass *entry = payload_class(id);
    return entry ? entry->type : AnyType;
}


/* EN/RU: See payload_events.hpp. / См. payload_events.hpp. */
const char *payload_event_name(GlobalNative id)
{
    const PayloadClass *entry = payload_class(id);
    return entry ? entry->qualified : 0;
}


/* EN/RU: See payload_events.hpp. / См. payload_events.hpp. */
GlobalNative payload_event_parent(GlobalNative id)
{
    const PayloadClass *entry = payload_class(id);
    return entry ? entry->parent : NoNative;
}


/* EN/RU: See payload_events.hpp. / См. payload_events.hpp. */
GlobalNative payload_event_id(const FVM_Object &event)
{
    if (event.resource_kind != FVM_RESOURCE_AVM2_LOAD_EVENT)
    {
        return NoNative;
    }
    const FVM_Value tag = load_slot(&event, EventClass);
    const GlobalNative id = tag.type == FVM_VALUE_NUMBER ? static_cast<GlobalNative>(tag.number) : NoNative;
    if (payload_event_class(id))
    {
        return id;
    }
    return load_slot(&event, EventId).number == LoadError ? NativeIOErrorEvent : NoNative;
}


/* EN/RU: See payload_events.hpp. / См. payload_events.hpp. */
bool payload_event_matches(const FVM_Object &event, Type type)
{
    for (const PayloadClass *entry = payload_class(payload_event_id(event)); entry; entry = payload_class(entry->parent))
    {
        if (entry->type == type)
        {
            return true;
        }
    }
    return false;
}


/* EN/RU: See payload_events.hpp. / См. payload_events.hpp. */
size_t payload_event_arity(GlobalNative id)
{
    const PayloadClass *entry = payload_class(id);
    return entry && entry->second ? 5 : 4;
}


/* EN/RU: See payload_events.hpp. / См. payload_events.hpp. */
FVM_Result init_payload_event(FVM_Object &event, GlobalNative id, size_t count, const FVM_Value *args)
{
    const PayloadClass *entry = payload_class(id);
    event.indexed[EventClass] = number(id);
    FVM_Result result = count > 3 ? store_field(event, *entry->first, args[3]) : FVM_OK;
    if (result == FVM_OK && count > 4)
    {
        result = store_field(event, *entry->second, args[4]);
    }
    return result;
}


/* EN/RU: See payload_events.hpp. / См. payload_events.hpp. */
void reset_payload_clone(FVM_Object &event)
{
    if (payload_event_id(event) == NativeFullScreenEvent)
    {
        event.indexed.erase(ActivityState);
    }
}


/* EN/RU: See payload_events.hpp. / См. payload_events.hpp. */
FVM_Result read_payload_constant(GlobalNative id, const FVM_Value &name, FVM_Value &out)
{
    for (size_t i = 0; i < sizeof(Constants) / sizeof(*Constants); ++i)
    {
        if (Constants[i].owner == id && load_name(name, Constants[i].name))
        {
            return fvm_value_string(&out, Constants[i].value);
        }
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: See payload_events.hpp. / См. payload_events.hpp. */
FVM_Result read_payload_event(FVM_Object &event, const FVM_Value &name, FVM_Value &out)
{
    const Field *field = payload_field(payload_event_id(event), name);
    if (!field)
    {
        return FVM_NOT_FOUND;
    }
    out = field_value(event, *field);
    return FVM_OK;
}


/* EN/RU: See payload_events.hpp. / См. payload_events.hpp. */
FVM_Result write_payload_event(FVM_Object &event, const FVM_Value &name, const FVM_Value &value)
{
    const Field *field = payload_field(payload_event_id(event), name);
    if (!field)
    {
        return FVM_NOT_FOUND;
    }
    return field->writable ? store_field(event, *field, value) :
        raise_error(event.owner, NativeReferenceError, "Cannot write read-only property", FVM_AVM2_READ_ONLY_ERROR);
}


/* EN/RU: See payload_events.hpp. / См. payload_events.hpp. */
FVM_Result format_payload_event(FVM_Object &event, FVM_Value &out)
{
    const PayloadClass *entry = payload_class(payload_event_id(event));
    FVM_Context *context = event.owner;
    const char *local = std::strchr(entry->qualified, ':') + 2;
    fvm_detail::vector<char> buffer;
    append(buffer, "[", 1);
    append(buffer, local, std::strlen(local));
    FVM_Value bubbles, cancelable;
    const unsigned int flags = event_flags(event);
    fvm_value_boolean(&bubbles, flags & FVM_AVM2_EVENT_BUBBLES);
    fvm_value_boolean(&cancelable, flags & FVM_AVM2_EVENT_CANCELABLE);
    const FVM_Value base[] = {load_slot(&event, EventName), bubbles, cancelable, load_slot(&event, EventPhase)};
    const char *const names[] = {"type", "bubbles", "cancelable", "eventPhase"};
    FVM_Result result = FVM_OK;
    for (size_t i = 0; result == FVM_OK && i < sizeof(base) / sizeof(*base); ++i)
    {
        result = append_field(context, buffer, names[i], base[i]);
    }
    if (result == FVM_OK)
    {
        result = append_field(context, buffer, entry->first->name, field_value(event, *entry->first));
    }
    if (result == FVM_OK && entry->second)
    {
        result = append_field(context, buffer, entry->second->name, field_value(event, *entry->second));
    }
    if (result != FVM_OK)
    {
        return result;
    }
    append(buffer, "]", 1);
    result = fvm_value_string_bytes(&out, buffer.begin(), buffer.size());
    return fvm_native_result(context, result, &out);
}
}
