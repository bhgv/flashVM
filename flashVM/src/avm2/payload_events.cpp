/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind Player 9 event payloads to the managed native event slots.
 * RU: Связать данные событий Player 9 с управляемыми полями нативных событий.
 */
#include "payload_events.hpp"
#include "abc_ids.h"
#include "activation.hpp"
#include "events.hpp"
#include "host_bindings.hpp"
#include "input_event_fields.hpp"
#include "input_events.hpp"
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
    StatusLevel,      /* StatusEvent.level. */
    AsyncError,       /* Retained Error passed to AsyncErrorEvent. */
    MenuTarget,       /* Retained pointer target for ContextMenuEvent. */
    MenuOwner,        /* Retained object owning the context menu. */
    NetHeader,        /* Retained NetFilterEvent header. */
    NetData,          /* Retained NetFilterEvent data. */
    NetInfo,          /* Retained NetStatusEvent info value. */
    SyncChanges       /* Retained SyncEvent change list. */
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
const Field Error = {"error", AsyncError, ErrorType, true};
const Field MouseTarget = {"mouseTarget", MenuTarget, InteractiveObjectType, true};
const Field ContextMenuOwner = {"contextMenuOwner", MenuOwner, InteractiveObjectType, true};
const Field Header = {"header", NetHeader, ByteArrayType, true};
const Field NetPayload = {"data", NetData, ByteArrayType, true};
const Field Info = {"info", NetInfo, ObjectType, true};
const Field ChangeList = {"changeList", SyncChanges, ArrayType, true};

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
    {NativeAsyncErrorEvent, NativeErrorEvent, AsyncErrorEventType, "flash.events::AsyncErrorEvent", &Text, &Error},
    {NativeContextMenuEvent, NativeEvent, ContextMenuEventType, "flash.events::ContextMenuEvent", &MouseTarget, &ContextMenuOwner},
    {NativeIMEEvent, NativeTextEvent, IMEEventType, "flash.events::IMEEvent", &Text, 0},
    {NativeNetFilterEvent, NativeEvent, NetFilterEventType, "flash.events::NetFilterEvent", &Header, &NetPayload},
    {NativeNetStatusEvent, NativeEvent, NetStatusEventType, "flash.events::NetStatusEvent", &Info, 0},
    {NativeSyncEvent, NativeEvent, SyncEventType, "flash.events::SyncEvent", &ChangeList, 0},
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
    {NativeAsyncErrorEvent, "ASYNC_ERROR", "asyncError"},
    {NativeContextMenuEvent, "MENU_ITEM_SELECT", "menuItemSelect"},
    {NativeContextMenuEvent, "MENU_SELECT", "menuSelect"},
    {NativeIMEEvent, "IME_COMPOSITION", "imeComposition"},
    {NativeNetStatusEvent, "NET_STATUS", "netStatus"},
    {NativeSyncEvent, "SYNC", "sync"},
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
    return id >= NativeTextEvent && id <= NativeSyncEvent ? &Classes[id - NativeTextEvent] : 0;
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


/* EN: Append an already converted field with Player 9 string quoting.
 * RU: Дописать преобразованное поле с кавычками строк по правилам Player 9. */
void append_field(fvm_detail::vector<char> &buffer, const char *name, const FVM_Value &value, bool quoted)
{
    append(buffer, " ", 1);
    append(buffer, name, std::strlen(name));
    append(buffer, quoted ? "=\"" : "=", quoted ? 2 : 1);
    append(buffer, value.string, fvm_value_string_size(&value));
    if (quoted)
    {
        append(buffer, "\"", 1);
    }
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


/* [GC:] EN/RU: See events.hpp. / См. events.hpp. */
FVM_Result EventOperation::format(FVM_Object &event, FVM_Value &out)
{
    const PayloadClass *entry = payload_class(payload_event_id(event));
    const bool timer = load_slot(&event, EventClass).number == NativeTimerEvent;
    FVM_Context *context = event.owner;
    /* EN: The original Player 9 implementation uses this historical display name.
     * RU: Реализация Player 9 использует это историческое имя при форматировании. */
    const char *local = timer ? "TimerEvent" : !entry ? "FocusEvent" :
        entry->id == NativeNetFilterEvent ? "NetTransformEvent" :
        std::strchr(entry->qualified, ':') + 2;
    fvm_detail::vector<char> buffer;
    append(buffer, "[", 1);
    append(buffer, local, std::strlen(local));
    const unsigned int flags = event_flags(event);
    fvm_detail::vector<FVM_Value> values(timer ? 4 : !entry ? 7 : entry->second ? 6 : 5);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = load_slot(&event, EventName);
    fvm_value_boolean(&values[1], flags & FVM_AVM2_EVENT_BUBBLES);
    fvm_value_boolean(&values[2], flags & FVM_AVM2_EVENT_CANCELABLE);
    values[3] = load_slot(&event, EventPhase);
    const char *const names[] = {"type", "bubbles", "cancelable", "eventPhase", entry ? entry->first->name : "relatedObject",
        entry && entry->second ? entry->second->name : "shiftKey", "keyCode"};
    if (entry)
    {
        values[4] = field_value(event, *entry->first);
        if (entry->second)
        {
            values[5] = field_value(event, *entry->second);
        }
    }
    else
    {
        for (size_t i = 4; i < values.size(); ++i)
        {
            FVM_Value name;
            fvm_value_string(&name, names[i]);
            const FVM_Result result = read_input_event(event, name, values[i]);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    for (size_t i = 0; i < values.size(); ++i)
    {
        const bool quoted = values[i].type == FVM_VALUE_STRING;
        const FVM_Result result = frame_.coerce_operand(values[i], StringType, FVM_AVM2_NO_CLASS, true);
        if (result != FVM_OK)
        {
            return result;
        }
        append_field(buffer, names[i], values[i], quoted);
    }
    append(buffer, "]", 1);
    const FVM_Result result = fvm_value_string_bytes(&out, buffer.begin(), buffer.size());
    return fvm_native_result(context, result, &out);
}
}
