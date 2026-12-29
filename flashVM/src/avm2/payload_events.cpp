/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind Player 9/10 event payloads to the managed native event slots.
 * RU: Связать данные событий Player 9/10 с управляемыми полями нативных событий.
 */
#include "payload_events.hpp"
#include "air_permissions.hpp"
#include "abc_ids.h"
#include "activation.hpp"
#include "events.hpp"
#include "game_input.hpp"
#include "audio_output.hpp"
#include "host_bindings.hpp"
#include "input_event_fields.hpp"
#include "input_events.hpp"
#include "reflection.hpp"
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
    SyncChanges,      /* Retained SyncEvent change list. */
    SamplePosition,   /* EN: Audio sample position. / RU: Позиция аудиоотсчёта. */
    SampleBytes,      /* [GC:] EN: Retained ByteArray. / RU: Удерживаемый ByteArray. */
    ShaderBitmap,     /* [GC:] EN: Retained shader bitmap. / RU: Удерживаемый растр шейдера. */
    ShaderBytes,      /* [GC:] EN: Retained shader bytes. / RU: Удерживаемый буфер шейдера. */
    ShaderVector,     /* [GC:] EN: Retained numeric Vector. / RU: Удерживаемый числовой Vector. */
    VideoAvailability, /* EN: Nullable availability string. RU: Строка доступности или null. */
    VideoStatus,       /* EN: Nullable render status. RU: Статус вывода или null. */
    VideoColorSpace,   /* EN: Nullable color space. RU: Цветовое пространство или null. */
    OutputBytesPending, /* EN: Number, not uint. RU: Number, не uint. */
    OutputBytesTotal,   /* EN: Total output. RU: Общий объём вывода. */
    InputDevicePayload, /* [GC:] Retained gamepad / Удерживаемый контроллер. */
    AudioReasonPayload, /* Nullable change reason / Причина изменения или null. */
    PermissionStatusPayload /* Immutable permission status / Неизменяемое состояние разрешения. */

};

/* EN: Keep the old payload numbering disjoint from the appended touch range.
 * RU: Сохранить старые номера полей отдельно от нового диапазона касаний. */
typedef char PayloadSlotsBeforeTouch[(PermissionStatusPayload < static_cast<int>(InputTouchId)) ? 1 : -1];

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
const Field SampleOffset = {"position", SamplePosition, NumberType, true};
const Field SampleData = {"data", SampleBytes, ByteArrayType, true};
const Field ShaderBitmapData = {"bitmapData", ShaderBitmap, BitmapDataType, true}; /* EN: Raster result. / RU: Растровый результат. */
const Field ShaderByteArray = {"byteArray", ShaderBytes, ByteArrayType, true}; /* EN: Raw result. / RU: Сырой результат. */
const Field ShaderNumbers = {"vector", ShaderVector, VectorNumberType, true}; /* EN: Numeric result. / RU: Числовой результат. */
const Field Availability = {"availability", VideoAvailability, StringType, false}; /* EN: Read-only. RU: Только чтение. */
const Field VideoRenderStatus = {"status", VideoStatus, StringType, false}; /* EN: Render status. RU: Статус вывода. */
const Field ColorSpace = {"colorSpace", VideoColorSpace, StringType, false}; /* EN: Color space. RU: Цветовое пространство. */
const Field Code = {"code", StatusCode, StringType, true};
const Field Level = {"level", StatusLevel, StringType, true};
const Field Error = {"error", AsyncError, ErrorType, true};
const Field MouseTarget = {"mouseTarget", MenuTarget, InteractiveObjectType, true};
const Field ContextMenuOwner = {"contextMenuOwner", MenuOwner, InteractiveObjectType, true};
const Field Header = {"header", NetHeader, ByteArrayType, true};
const Field NetPayload = {"data", NetData, ByteArrayType, true};
const Field Info = {"info", NetInfo, ObjectType, true};
const Field ChangeList = {"changeList", SyncChanges, ArrayType, true};
const Field BytesLoaded = {"bytesLoaded", EventBytes, UIntType, true}; /* Player 9 loaded or received count. */
const Field BytesTotal = {"bytesTotal", EventBytesTotal, UIntType, true}; /* Player 9 expected byte count. */

const Field PermissionStatus = {"status", PermissionStatusPayload, StringType, false};
const Field AudioReason = {"reason", AudioReasonPayload, StringType, false};
const Field InputDevice = {"device", InputDevicePayload, GameInputDeviceType, false};
const Field PendingOutput = {"bytesPending", OutputBytesPending, NumberType, true};
const Field TotalOutput = {"bytesTotal", OutputBytesTotal, NumberType, true};

struct PayloadClass
{
    GlobalNative id;          /* Exact class token. */
    GlobalNative parent;      /* Direct native base. */
    Type type;                /* Native reference type. */
    const char *qualified;    /* Reflection spelling. */
    const Field *first;       /* Constructor argument 4 and its toString field. */
    const Field *second;      /* Optional argument 5 and its toString field. */
    const Field *third;       /* EN: Optional argument 6. / RU: Необязательный аргумент 6. */
};

const PayloadClass Classes[] = {
    {NativeTextEvent, NativeEvent, TextEventType, "flash.events::TextEvent", &Text, 0, 0},
    {NativeErrorEvent, NativeTextEvent, ErrorEventType, "flash.events::ErrorEvent", &Text, 0, 0},
    {NativeSecurityErrorEvent, NativeErrorEvent, SecurityErrorEventType, "flash.events::SecurityErrorEvent", &Text, 0, 0},
    {NativeDataEvent, NativeTextEvent, DataEventType, "flash.events::DataEvent", &Data, 0, 0},
    {NativeActivityEvent, NativeEvent, ActivityEventType, "flash.events::ActivityEvent", &Activating, 0, 0},
    {NativeFullScreenEvent, NativeActivityEvent, FullScreenEventType, "flash.events::FullScreenEvent", &FullScreen, 0, 0},
    {NativeHTTPStatusEvent, NativeEvent, HTTPStatusEventType, "flash.events::HTTPStatusEvent", &Status, 0, 0},
    {NativeStatusEvent, NativeEvent, StatusEventType, "flash.events::StatusEvent", &Code, &Level, 0},
    {NativeAsyncErrorEvent, NativeErrorEvent, AsyncErrorEventType, "flash.events::AsyncErrorEvent", &Text, &Error, 0},
    {NativeContextMenuEvent, NativeEvent, ContextMenuEventType, "flash.events::ContextMenuEvent", &MouseTarget, &ContextMenuOwner, 0},
    {NativeIMEEvent, NativeTextEvent, IMEEventType, "flash.events::IMEEvent", &Text, 0, 0},
    {NativeNetFilterEvent, NativeEvent, NetFilterEventType, "flash.events::NetFilterEvent", &Header, &NetPayload, 0},
    {NativeNetStatusEvent, NativeEvent, NetStatusEventType, "flash.events::NetStatusEvent", &Info, 0, 0},
    {NativeSyncEvent, NativeEvent, SyncEventType, "flash.events::SyncEvent", &ChangeList, 0, 0},
    {NativeIOErrorEvent, NativeErrorEvent, IOErrorEventType, "flash.events::IOErrorEvent", &Text, 0, 0}
};
const PayloadClass ProgressPayload = {NativeProgressEvent, NativeEvent, ProgressEventType,
    "flash.events::ProgressEvent", &BytesLoaded, &BytesTotal, 0}; /* Explicit and loader-delivered progress. */

const PayloadClass SamplePayload = {NativeSampleDataEvent, NativeEvent, SampleDataEventType,
    "flash.events::SampleDataEvent", &SampleOffset, &SampleData, 0}; /* EN: SWF 10 audio event. / RU: Аудиособытие SWF 10. */

const PayloadClass ShaderPayload = {NativeShaderEvent, NativeEvent, ShaderEventType,
    "flash.events::ShaderEvent", &ShaderBitmapData, &ShaderByteArray, &ShaderNumbers}; /* EN: SWF 10 completion payload. / RU: Данные завершения SWF 10. */

const PayloadClass VideoAvailabilityPayload = {NativeStageVideoAvailabilityEvent, NativeEvent,
    StageVideoAvailabilityEventType, "flash.events::StageVideoAvailabilityEvent", &Availability, 0, 0}; /* EN: Availability. RU: Доступность. */

const PayloadClass VideoRenderPayload = {NativeStageVideoEvent, NativeEvent,
    StageVideoEventType, "flash.events::StageVideoEvent", &VideoRenderStatus, &ColorSpace, 0}; /* EN: Render state. RU: Состояние вывода. */


const PayloadClass OutputPayload = {NativeOutputProgressEvent, NativeEvent,
    OutputProgressEventType, "flash.events::OutputProgressEvent", &PendingOutput, &TotalOutput, 0};

const PayloadClass AudioPayload = {NativeAudioOutputChangeEvent, NativeEvent,
    AudioOutputChangeEventType, "flash.events::AudioOutputChangeEvent", &AudioReason, 0, 0};

const PayloadClass GameInputPayload = {NativeGameInputEvent, NativeEvent,
    GameInputEventType, "flash.events::GameInputEvent", &InputDevice, 0, 0};

const PayloadClass PermissionPayload = {NativePermissionEvent, NativeEvent,
    PermissionEventType, "flash.events::PermissionEvent", &PermissionStatus, 0, 0};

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
    {NativeIOErrorEvent, "VERIFY_ERROR", "verifyError"},
    {NativeSampleDataEvent, "SAMPLE_DATA", "sampleData"},
    {NativeShaderEvent, "COMPLETE", "complete"},
    {NativeStageVideoAvailabilityEvent, "STAGE_VIDEO_AVAILABILITY", "stageVideoAvailability"},
    {NativeStageVideoEvent, "RENDER_STATE", "renderState"},
    {NativeStageVideoEvent, "RENDER_STATUS_ACCELERATED", "accelerated"},
    {NativeStageVideoEvent, "RENDER_STATUS_SOFTWARE", "software"},
    {NativeStageVideoEvent, "RENDER_STATUS_UNAVAILABLE", "unavailable"},
    {NativeOutputProgressEvent, "OUTPUT_PROGRESS", "outputProgress"},
    {NativeAudioOutputChangeEvent, "AUDIO_OUTPUT_CHANGE", "audioOutputChange"},
    {NativePermissionEvent, "PERMISSION_STATUS", "permissionStatus"},
    {NativeGameInputEvent, "DEVICE_ADDED", "deviceAdded"},
    {NativeGameInputEvent, "DEVICE_REMOVED", "deviceRemoved"},
    {NativeGameInputEvent, "DEVICE_UNUSABLE", "deviceUnusable"}
};


/* EN: Read the class descriptor for a supported payload event.
 * RU: Прочитать описание поддерживаемого класса события с данными. */
const PayloadClass *payload_class(GlobalNative id)
{
    if (id == NativeIOErrorEvent)
    {
        return &Classes[sizeof(Classes) / sizeof(*Classes) - 1];
    }
    if (id == NativePermissionEvent)
    {
        return &PermissionPayload;
    }
    if (id == NativeAudioOutputChangeEvent)
    {
        return &AudioPayload;
    }
    if (id == NativeGameInputEvent)
    {
        return &GameInputPayload;
    }
    if (id == NativeOutputProgressEvent)
    {
        return &OutputPayload;
    }
    if (id == NativeProgressEvent)
    {
        return &ProgressPayload;
    }
    if (id == NativeSampleDataEvent)
    {
        return &SamplePayload;
    }
    if (id == NativeStageVideoAvailabilityEvent)
    {
        return &VideoAvailabilityPayload;
    }
    if (id == NativeStageVideoEvent)
    {
        return &VideoRenderPayload;
    }
    if (id == NativeShaderEvent)
    {
        return &ShaderPayload;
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
        if (entry->third && load_name(name, entry->third->name))
        {
            return entry->third;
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
    if (field.slot == PermissionStatusPayload)
    {
        fvm_value_string(&value, "denied");
    }
    else if (field.type == StringType && field.slot != AudioReasonPayload && field.slot != VideoAvailability &&
        field.slot != VideoStatus && field.slot != VideoColorSpace)
    {
        fvm_value_string(&value, "");
    }
    else if (field.slot == EventBytes || field.slot == EventBytesTotal || field.slot == SamplePosition ||
        field.slot == OutputBytesPending || field.slot == OutputBytesTotal)
    {
        value = number(0);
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
    if (result == FVM_ERROR)
    {
        return raise_error(event.owner, NativeTypeError, "Invalid event payload type", FVM_AVM2_COERCION_ERROR);
    }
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
void append_field(fvm_detail::vector<char> &buffer, const char *name, size_t length,
                  const FVM_Value &value, bool quoted)
{
    append(buffer, " ", 1);
    append(buffer, name, length);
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
    const unsigned int kind = static_cast<unsigned int>(load_slot(&event, EventId).number);
    if (kind == LoadProgress || kind == SocketData)
    {
        return NativeProgressEvent;
    }
    return kind == LoadError ? NativeIOErrorEvent : NoNative;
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
    return entry && entry->third ? 6 : entry && entry->second ? 5 : 4;
}


/* EN/RU: See payload_events.hpp. / См. payload_events.hpp. */
FVM_Result init_payload_event(FVM_Object &event, GlobalNative id, size_t count, const FVM_Value *args)
{
    const PayloadClass *entry = payload_class(id);
    event.indexed[EventClass] = number(id);
    FVM_Result result = count > 3 ? store_field(event, *entry->first, args[3]) : FVM_OK;
    if (result == FVM_OK && count > 4 && entry->second)
    {
        result = store_field(event, *entry->second, args[4]);
    }
    if (result == FVM_OK && count > 5 && entry->third)
    {
        result = store_field(event, *entry->third, args[5]);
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
Type payload_event_field_type(GlobalNative id, const FVM_Value &name, bool &writable)
{
    const Field *field = payload_field(id, name);
    writable = field && field->writable;
    return field ? field->type : AnyType;
}


/* EN/RU: See payload_events.hpp. / См. payload_events.hpp. */
FVM_Result read_payload_event(FVM_Object &event, const FVM_Value &name, FVM_Value &out)
{
    const Field *field = payload_field(payload_event_id(event), name);
    if (field == &PermissionStatus && !air_permissions_admitted(event.owner))
    {
        return raise_error(event.owner, NativeReferenceError, "PermissionEvent.status requires AIR",
            FVM_AVM2_SEALED_READ_ERROR);
    }
    if (!field || (field == &AudioReason && !audio_output_admitted(event.owner)) || (field == &InputDevice && !game_input_admitted(event.owner)))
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
    if (field == &PermissionStatus && !air_permissions_admitted(event.owner))
    {
        return raise_error(event.owner, NativeReferenceError, "PermissionEvent.status requires AIR",
            FVM_AVM2_SEALED_WRITE_ERROR);
    }
    if (!field || (field == &AudioReason && !audio_output_admitted(event.owner)) || (field == &InputDevice && !game_input_admitted(event.owner)))
    {
        return FVM_NOT_FOUND;
    }
    return field->writable ? store_field(event, *field, value) :
        raise_error(event.owner, NativeReferenceError, "Cannot write read-only property", FVM_AVM2_READ_ONLY_ERROR);
}


#include "event_string.inc"
}
