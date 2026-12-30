/* FlashVM: Interpreter state, object lifetimes and shared runtime helpers: runtime.
 * File: src/core/runtime.hpp.
 */

#ifndef FLASHVM_INTERNAL_RUNTIME_HPP
/* Define FLASHVM INTERNAL RUNTIME HPP constant or compilation switch. */
#define FLASHVM_INTERNAL_RUNTIME_HPP
#include "flashvm/value.h"
#include "flashvm/execution.h"
#include "../jit/mode_state.hpp"
#include "crash_state.hpp"
#include "timer_state.hpp"
#include "literal_strings.hpp"
#include "string_storage.hpp"
#include "../gc/background/state.hpp"
#include "resource_kinds.h"
#include "flashvm/player9.h"
#include "flashvm/audio_output.h"
#include "numeric_constants.h"
#include "../avm2/amf3_ids.h"
#include "../swf/format_constants.h"
#include "flashvm/function.h"
#include "flashvm/exception.h"
#include "flashvm/swf.h"
#include "../standard/async_worker.h"
#include "flashvm/input.h"
#include "flashvm/keyboard.h"
#include "flashvm/movieclip.h"
#include "../swf/script_sound.h"
#include "flashvm/stage.h"
#include "flashvm/input_queue.h"
#include "flashvm/avm1_data.h"
#include "flashvm/avm1_rtmp.h"
#include "flashvm/avm1_external.h"
#include "flashvm/avm1_file_reference.h"
#include "flashvm/avm1_shared_object.h"
#include "flashvm/avm1_connections.h"
#include "flashvm/avm1_movie_loader.h"
#include "../details/hash_table.hpp"
#include "../gc/common/property_values.hpp"
#include "../gc/common/native_registry.hpp"
#include "../details/string.hpp"
#include "../details/vector.hpp"
#include "xml_settings.hpp"
#include "stage_planes.hpp"

struct FVM_AudioStopBinding; /* Native stop-control registrations have no managed values. */
struct FVM_FontSource;
struct FVM_CursorRegistry; /* EN: Native copied cursor frames. RU: Нативные копии кадров курсора. */
struct FVM_Stack;
struct FVM_Worker;
struct FVM_Channel;
struct FVM_ResourceBroker;
struct FVM_LocalSharedObject;
class FVM_WeakObjectRef; /* Owner-thread weak edge in a native resource. */
namespace fvm_net { struct Connection; } /* Forward declaration of weak transport entries. */
namespace fvm_avm2
{
class FramePhases;        /* Owner-side frame phase coordination. */
class FrameSubscription;  /* Non-owning broadcast receiver registration. */
class ServiceEventFrame;  /* Borrowed frame for synchronous native AS3 notifications. */
class StandardWorkers;    /* Owner-local standard Worker binding. */
}

/* [GC:] EN: Keep the external container binding and its pinned callback table.
 * RU: Хранить обработчик контейнера и закреплённый реестр вызовов. */
struct FVM_AVM1ExternalBinding
{
    FVM_AVM1ExternalHost callback; /* Owner-thread container callback, borrowed until replacement. */
    void *userdata;                /* Borrowed opaque container data. */
    FVM_Object *registry;          /* Pinned table of authorized callback records. */
    unsigned long generation;      /* Reject registrations overtaken by rebinding. */


    /* EN: Start without an external container. / RU: Начать без контейнера. */
    FVM_AVM1ExternalBinding() : callback(0), userdata(0), registry(0), generation(0)
    {
    }
};


/* EN: Track the native file chooser/transfer binding and outstanding serials.
 * RU: Учитывать обработчик выбора файлов и активные номера передач. */
struct FVM_AVM1FileBinding
{
    FVM_AVM1FileHost callback; /* Borrowed owner-thread handler. */
    void *userdata;            /* Borrowed native host state. */
    unsigned long generation;  /* Invalidates replaced host selections and requests. */
    unsigned long serial;      /* Last request identity used by this context. */
    unsigned int capabilities; /* Explicit optional operations supported by the host. */
    bool dispatching;          /* Disable same-context reentry from the host request sink. */


    /* EN: Start without a file host or requests. / RU: Начать без хоста и запросов. */
    FVM_AVM1FileBinding() : callback(0), userdata(0), generation(0), serial(0), capabilities(0), dispatching(false)
    {
    }
};


/* EN: Keep owner-local storage policy and record identities. / RU: Хранилище и идентичность записей владельца. */
struct FVM_AVM1SharedHost
{
    FVM_AVM1SharedObjectStorage storage; /* Borrowed owner-thread callback for persistence. */
    void *userdata;                     /* Borrowed until the context is destroyed. */
    unsigned int sol_format;            /* Explicit reference numbering for hosted SOL files. */
    fvm_detail::map<fvm_detail::string, FVM_LocalSharedObject *> records; /* Native records with explicit VM pins. */


    /* EN: Start with session-only SharedObject data. / RU: Начать с объектов только на время сеанса. */
    FVM_AVM1SharedHost() : storage(0), userdata(0), sol_format(FVM_AVM1_SHARED_SOL_FLASHVM)
    {
    }
};


/* EN: Context-local host callback and request serial, independent of the managed graph.
 * RU: Обработчик транспорта и номер запроса контекста вне управляемого графа. */
struct FVM_AVM1DataHost
{
    FVM_AVM1DataRequest request;      /* Borrowed owner-thread callback for GET. */
    FVM_AVM1DataRequestEx request_ex; /* Alternative GET/POST callback. */
    void *userdata;                  /* Borrowed native host state. */
    unsigned long serial;            /* Last issued nonzero serial. */
    FVM_Object *local_rtmp_root;       /* [GC:] Explicitly pinned root admitted to local RTMP. */
    fvm_detail::string rtmp_endpoint; /* Exact application grant, empty for numeric loopback. */
    fvm_net::Connection *connections; /* [GC:] Weak list of owner-local NetConnection states. */
    FVM_AVM1RTMPTransport rtmp_transport; /* Optional persistent RTMP request queue. */
    void *rtmp_userdata;              /* Borrowed state for the RTMP queue. */
    unsigned long rtmp_ticket;        /* Most recent persistent connection or play ticket. */
    unsigned int net_encoding;       /* Default for subsequently constructed AS3 NetConnection objects. */


    /* EN: Start without a host or pending serial. / RU: Начать без транспорта и номера запроса. */
    FVM_AVM1DataHost() : request(0), request_ex(0), userdata(0), serial(0), local_rtmp_root(0),
        connections(0), rtmp_transport(0), rtmp_userdata(0), rtmp_ticket(0), net_encoding(FVM_AMF_ENCODING_3)
    {
    }
};


/* EN: Borrow the owner-thread movie queue callback and host state.
 * RU: Заимствовать обработчик очереди фильмов и состояние хоста. */
struct FVM_AVM1MovieHost
{
    FVM_AVM1MovieRequest request; /* Borrowed queue sink, null when disabled. */
    void *userdata;              /* Borrowed owner-thread state. */


    /* EN: Start without a bound host. / RU: Начать без привязки к хосту. */
    FVM_AVM1MovieHost() : request(0), userdata(0)
    {
    }
};


typedef FVM_Result (*FVM_StackCallbackInternal)(FVM_Context *, FVM_Stack *, void *);


/* Define FVM_StackEntry struct and its representation. */
/* [GC:] Объявляем представление состояния сборщика или корней. */
struct FVM_StackEntry
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{
    FVM_StackCallbackInternal callback; /* [GC:] callback: stored callback used by the enclosing API. */
    int (*cfunction)(FVM_Stack *);      /* [GC:] Lua-style C function callback. */
    void *userdata;                     /* [GC:] Opaque caller data passed to native callbacks. */
    FVM_Object *root;                   /* [GC:] Managed object kept alive by this entry. */
    /* Initialize Stack Entry and its owned state. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_StackEntry() : callback(0), cfunction(0), userdata(0), root(0)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
};


/* Define FVM_NativeEntry struct and its representation. */
/* [GC:] Объявляем представление состояния сборщика или корней. */
struct FVM_NativeEntry
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{
    bool collector_entry; /* [GC:] Whether this native entry is a collector entry point. */
    FVM_Object *root;     /* [GC:] Managed object kept alive by this entry. */
    /* Initialize Native Entry and its owned state. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_NativeEntry() : collector_entry(false), root(0), callback(0), userdata(0)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    FVM_NativeFunction callback; /* [GC:] callback: stored callback used by the enclosing API. */
    void *userdata;              /* [GC:] Opaque caller data passed to native callbacks. */
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
};


/* Define FVM_AccessorEntry struct and its representation. */
/* [GC:] Объявляем представление состояния сборщика или корней. */
struct FVM_AccessorEntry
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{
    FVM_NativeFunction getter /* [GC:] Callback invoked when the property is read. */,
        setter;       /* [GC:] Callback invoked when the property is assigned. */
    void *userdata;   /* [GC:] Opaque caller data passed to native callbacks. */
    FVM_Object *root; /* [GC:] Managed object kept alive by this entry. */
    /* Initialize Accessor Entry and its owned state. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_AccessorEntry() : getter(0), setter(0), userdata(0), root(0)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
};


/* [GC:] Context-local generated body attachment; never included in graph serialization. */
struct FVM_ScriptBodyEntry
{
    FVM_ScriptBody callback; /* Host-owned code entry, null selects the interpreter. */
    void *userdata;          /* Host-owned opaque state. */
    FVM_DebugOrigin origin;   /* Native debug hint, excluded from portable graph records. */
    FVM_Object *capture;     /* [GC:] Same-context object traced with the function. */


    /* Initialize fresh/deserialized objects without process-local code attachments. */
    FVM_ScriptBodyEntry() : callback(0), userdata(0), origin(), capture(0)
    {
    }
};


/* Define FVM_Object struct and its representation. */
/* [GC:] Объявляем представление состояния сборщика или корней. */
struct FVM_Object
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{
    FVM_GCPropertyValues<fvm_detail::string> properties; /* [GC:] Named own property values. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, unsigned int> attributes; /* [GC:] Named property attribute flags. */
    fvm_detail::map<fvm_detail::string, FVM_AccessorEntry> accessors; /* [GC:] Named native getter/setter pairs. */
    FVM_GCPropertyValues<unsigned long> indexed;                      /* [GC:] Numeric own property values. */
    uint64_t array_insertion_order; /* EN: Array data insertion counter. RU: Счётчик вставок данных в Array. */
    FVM_Object *metatable;          /* [GC:] Metadata object used for metamethod dispatch. */
    FVM_Context *owner;             /* [GC:] Owner responsible for the lifetime of this resource. */
    FVM_Object *prototype;          /* [GC:] Prototype used for inherited property lookup. */
    fvm_detail::vector<FVM_Object *>
        implemented_interfaces;     /* [GC:] Legacy class references or captured interface prototype edges. */
    bool interfaces_are_prototypes; /* Snapshot edge mode; true also records first-write installation. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, FVM_NativeEntry>
        metamethods;                    /* [GC:] Native metamethod callbacks keyed by name. */
    unsigned long sound_scope;         /* Native audio identity, independent of copied clip state. */
    unsigned long debug_watch_id;      /* Lazily assigned identity across Watch stops. */
    unsigned long debug_clip_id;       /* Owner-local MovieClip identity allocated for a debugger snapshot. */
    bool movieclip_duplicate;          /* This instance was constructed by duplicateMovieClip. */
    unsigned long swf_initializer_next; /* Context-local next init block; new graph copies start at zero. */
    bool swf_initializer_running;       /* Prevent recursive initialization of the same source library. */
    bool finalized;                     /* [GC:] Whether finalization has already run. */
    /* [GC:] Описываем или используем состояние сборщика и его активные корни. */
    bool gc_marked; /* Reachability mark for the current collection. */
    size_t gc_slot; /* [GC:] Ordered identity, stable across exact heap publication. */
    /* [GC:] Проверяем или инициализируем количество явных корней объекта. */
    unsigned long gc_pins;           /* Explicit host roots retaining this object. */
    FVM_ScriptBodyEntry script_body; /* [GC:] Optional native body and retained capture. */
    FVM_StackEntry callable;         /* [GC:] Stack API callable entry. */
    FVM_NativeEntry invocable /* [GC:] Native function invocation entry. */,
        constructable;               /* [GC:] Native constructor invocation entry. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, FVM_Object *>
        method_values; /* [GC:] Cached Function objects representing native methods. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, FVM_Object *> watchers; /* [GC:] Script functions observing property changes. */
    bool resource_result_valid;       /* [GC:] Whether a cached resource operation result is available. */
    FVM_Value resource_result;        /* [GC:] Cached result of a resource operation. */
    unsigned long resource_origin;    /* [GC:] Identity of the originating resource owner. */
    fvm_detail::string resource_path; /* [GC:] File path associated with a transferred resource. */
    int resource_kind;                /* [GC:] Kind of backing resource. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, FVM_NativeEntry> methods; /* [GC:] Named native methods of this object. */
    void *resource;                                               /* [GC:] Opaque shared or platform resource handle. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    void (*release_resource)(void *); /* [GC:] Callback releasing the attached resource. */
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
};


/* Define FVM_Runtime struct and its representation. */
struct FVM_Runtime
{
    FVM_Config config; /* Configuration used by this runtime. */
#include "runtime_host_state.inc"
};


/* Define FVM_ScriptFunction struct and its representation. */
struct FVM_ScriptFunction
{
    fvm_detail::string name;                              /* Name used to identify or look up this entry. */
    fvm_detail::vector<fvm_detail::string> constants;     /* Constant pool captured by the script function. */
    fvm_detail::vector<unsigned char> body;               /* Bytecode storage or view for this record. */
    fvm_detail::vector<fvm_detail::string> parameters;    /* Formal parameter names in declaration order. */
    fvm_detail::vector<unsigned int> parameter_registers; /* Register per parameter; zero selects a named binding. */
    FVM_DebugOrigin origin;                              /* Proven SWF declaration span, or empty. */
    bool defined_by_action; /* EN: Loaded DefineFunction origin. RU: Создана действием DefineFunction. */
    bool function2;                                       /* Whether this function has private Function2 registers. */
    unsigned int register_count;                          /* Number of allocated Function2 registers. */
    unsigned int flags; /* Preload/suppression flags retained for calls and graph transfer. */


    /* Initialize legacy function metadata without Function2 flags or registers. */
    FVM_ScriptFunction() : origin(), defined_by_action(false), function2(false), register_count(0), flags(0)
    {
    }
};


/* Define FVM_QueuedInput struct and its representation. */
struct FVM_QueuedInput
{
    unsigned int kind;             /* Private discriminant: gesture, pointer, keyboard, wheel or contact. */
    FVM_InputEvent event;          /* Gesture payload; x/y carry event-time world pixels for all variants. */
    FVM_KeyboardState keyboard;    /* Copied native state, with no managed pointers. */
    FVM_MouseEventType mouse_type; /* Down/move/up for the primary-pointer variant. */
    int pressed;                   /* Keyboard transition polarity, normalized to zero or one. */
    double wheel_delta;            /* Native copied scroll lines for the wheel variant; no managed edges. */
    FVM_InputPhase phase;          /* Input event delivery phase. */
    FVM_TouchPhase touch_phase;     /* Explicit contact phase / Явная фаза контакта. */
    FVM_TouchSample touch;          /* Copied sensor values / Копия значений датчиков. */
    FVM_GestureEventSample gesture_sample; /* EN: Recognized AVM2 gesture. RU: Распознанный жест AVM2. */
};


/* [GC:] EN: The live collector borrows the current owner frame chain.
 * The owner links each scope before calling code that can collect and
 * unlinks it before destroying its storage, including during unwinding.
 * The background collector can keep a published reference version beyond
 * the frame's lifetime. It never keeps the frame or its ordinary vectors.
 * RU: Синхронный сборщик заимствует цепочку кадров текущего владельца.
 * Область связывается до вызова кода, который может начать сборку,
 * и отвязывается до удаления её данных, в том числе при исключении.
 * Фоновый сборщик может удерживать опубликованную версию после выхода
 * из кадра. Сам кадр и его обычные векторы остаются у владельца. */

#include "../gc/common/root_frame.hpp"


/* Define FVM_SourceLocation struct and its representation. */
struct FVM_SourceLocation
{
    fvm_detail::string function /* Function name associated with this source location. */,
        source; /* Source name associated with this entry. */
    unsigned long offset /* Byte offset identifying the instruction or data. */,
        line;   /* Source line number associated with this entry. */
};


/* [GC:] Allocation-free activation this cell, linked across suspended script scopes. */
struct FVM_ThisCell
{
    FVM_ThisCell *previous; /* [GC:] Suspended activation cells retained until scope exit. */
    FVM_Value value;        /* [GC:] Mutable typed this, including strings and primitive metatables. */
};


struct FVM_AsyncShaderJob; /* EN: Owner shader queue entry; RU: запись очереди шейдеров. */
/* [GC:] Объявляем представление состояния сборщика или корней. */
struct FVM_AudioChannel; /* Host-owned callback state has no managed GC edges. */
struct FVM_AsyncTask; /* Private owner-side record for a detached ActionScript task. */
struct FVM_NetStreamState; /* Owner-local native FLV state. */
struct FVM_XmlSocketConnection; /* Owner-side XMLSocket attempt with a pinned script object. */
struct FVM_XmlSocketPolicyRegistration; /* Owner-side explicit socket policy endpoint. */
struct FVM_LocalConnectionState; /* Runtime-scoped LocalConnection mailbox for this owner. */
struct FVM_StyxRpcMovies; /* Optional paired byte-channel codec state. */
struct FVM_StyxLocalChannels; /* Optional standalone channel service. */
struct FVM_RasterCache; /* Native raster data retained by an owner and its recordings. */
struct FVM_PreviewLayers; /* Scoped native layer cache of the interactive movie preview. */

struct FVM_SamplerState;
struct FVM_SamplerFrame;

struct FVM_Context
/* [GC:] Owner-local state; the field list is split out for source readability. */
{
#include "context_fields.inc"
};


/* Allocate a process-local shared resource identity under the registry lock. */
extern "C" unsigned long fvm_sync_next_identity();


/* Update debug location. */
void fvm_debug_update_location(FVM_Context *, unsigned long);


/* Register a channel wait and retain its debugger source location. */
void *fvm_debug_channel_wait_begin(FVM_Context *, FVM_Channel *, int);


/* Wait for debug channel end. */
void fvm_debug_channel_wait_end(void *);


/* Drop mutex registry entries belonging to the destroyed context. */
void fvm_mutex_context_cleanup(FVM_Context *);


/* Release standard text state owned by the destroyed context. */
void fvm_standard_text_cleanup(FVM_Context *);
/* Shared bounded method lookup for C API and AVM1. Noncallable own properties
 * shadow inherited callbacks; NOT_FOUND permits legacy named-function fallback. */


/* Look up native method. */
FVM_Result fvm_lookup_native_method(FVM_Object *, const fvm_detail::string &, FVM_NativeEntry *);


/* Map a native numeric callback to its stable serialization identifier. */
unsigned long fvm_numeric_callback_id(FVM_NativeFunction);


/* Restore a native numeric callback from its stable serialization identifier. */
FVM_NativeFunction fvm_numeric_callback_from_id(unsigned long);


/* Map a native text callback to its stable serialization identifier. */
unsigned long fvm_text_callback_id(FVM_NativeFunction);


/* Restore a native text callback from its stable serialization identifier. */
FVM_NativeFunction fvm_text_callback_from_id(unsigned long);

/* Release object resource. */


/* [GC:] Освобождаем ресурс объекта до удаления его записи из кучи. */
FVM_Result fvm_release_object_resource(FVM_Context *, FVM_Object *);


/* Validate value. */
FVM_Result fvm_validate_value(FVM_Context *, const FVM_Value *);
/* Named lookup without the canonical-index bridge prevents recursive aliasing
 * when indexed access encounters a named getter/setter or metatable hook. */


/* Read object no index. */
FVM_Result fvm_object_get_no_index(FVM_Context *, FVM_Object *, const fvm_detail::string &, FVM_Value *);


/* Update object no index. */
FVM_Result fvm_object_set_no_index(FVM_Context *, FVM_Object *, const fvm_detail::string &, const FVM_Value *);


/* [GC:] Adopt a freshly allocated terminated buffer and exact byte count; caller frees on failure.
 */
void fvm_context_adopt_string(FVM_Context *, char *, size_t);


/* [GC:] EN: Detach data from the owner index and weak metadata. The caller
 * owns the returned index entry and the buffer. Pass read_cache_cleared only
 * after all decoded views have been invalidated.
 * RU: Отсоединить data от индекса и слабых ссылок. Вызывающий получает
 * запись и буфер. Указывать read_cache_cleared после сброса всех видов. */
FVM_StringIndexEntry *fvm_context_detach_string(FVM_Context *context, const char *data, bool read_cache_cleared);


/* [GC:] EN: Drop an index entry before rollback frees data.
 * RU: Исключить запись из индекса до освобождения data при откате. */
void fvm_context_forget_string(FVM_Context *context, const char *data);


/* [GC:] Preserve successful native string results in context storage before receiver roots unwind.
 */
FVM_Result fvm_native_result(FVM_Context *, FVM_Result, FVM_Value *);
#endif
