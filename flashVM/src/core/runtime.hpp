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
    fvm_detail::map<fvm_detail::string, FVM_Value> properties; /* [GC:] Named own property values. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, unsigned int> attributes; /* [GC:] Named property attribute flags. */
    fvm_detail::map<fvm_detail::string, FVM_AccessorEntry> accessors; /* [GC:] Named native getter/setter pairs. */
    fvm_detail::map<unsigned long, FVM_Value> indexed;                /* [GC:] Numeric own property values. */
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
    size_t gc_slot; /* [GC:] Index in the owner's object table, stable during snapshot work. */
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


/* [GC:] Define FVM_GCRootFrame struct and its representation. */
/* [GC:] Объявляем представление состояния сборщика или корней. */
struct FVM_GCRootFrame
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{ /* [GC:] Описываем или используем состояние сборщика и его активные корни. */
    FVM_GCRootFrame *previous;            /* [GC:] Previous frame in the root chain. */
    fvm_detail::vector<FVM_Value> *stack; /* [GC:] Execution stack or stack API handle. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, FVM_Value> *locals; /* [GC:] Local variables traced as collector roots. */
    FVM_Object *receiver;                                   /* [GC:] Receiver retained during the call. */
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
};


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
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{ /* [GC:] Работаем с очередью объектов для итеративного обхода графа. */
    FVM_SamplerState *avm2_sampler; /* Optional owner-local bounded diagnostics session. */
    FVM_SamplerFrame *avm2_sample_frame; /* Borrowed frame chain during AVM2 execution. */
    uint64_t avm2_sample_identity; /* Never reused while this context exists. */
    FVM_Player9Callback player9_callback; /* Explicit native Player 9 capability. */
    void *player9_userdata; /* Borrowed host data until capability replacement or teardown. */
    unsigned long player9_revision; /* Invalidate pending print jobs after capability changes. */
    bool player9_callback_active; /* Suppress nested host calls while a callback is active. */
    bool player9_input_gesture; /* Dynamic authorization from a physical keyboard or pointer action. */
    bool player9_system_paused; /* Owner admits socket events while script scheduling is paused. */
    int player9_text_adf; /* TextRenderer ADF level, zero selects the default. */
    unsigned int player9_text_mode; /* TextRenderer context-wide display mode index. */
    unsigned int player9_text_antialias; /* TextRenderer context-wide antialias mode index. */
    FVM_XmlSettings xml_settings; /* Static XML options owned by this AVM2 context. */
    bool avm2_use_code_page; /* Player 9 System string-encoding preference. */
    bool avm2_trace_active; /* Prevent recursive calls from the owner Trace listener. */
    unsigned int avm2_trace_level; /* Selected listener method tracing level. */
    FVM_CrashState crash;                  /* Copied postmortem reports and stack-owned diagnostic links. */
    struct FVM_FsMount *filesystems;       /* Owner-local mounts with no managed GC edges. */
    FVM_ExecutionModeState execution_mode; /* Context-owned native cache, policy and diagnostic counters. */
    FVM_Object *calling_constructor;       /* [GC:] Constructor identity of the current call mode. */
    FVM_Object *calling_function;          /* [GC:] Function whose selected method owner is recorded. */
    FVM_Object *calling_owner;             /* [GC:] Prototype or object that supplied the current method. */
    bool calling_this_undefined;           /* Actual this is Undefined for the current anonymous invocation. */
    unsigned int calling_super_depth;      /* Explicit superclass depth, or the call-scope inference sentinel. */
    FVM_Object *calling_setter_owner;      /* [GC:] Accessor lookup owner retained by the active setter scope. */
    const fvm_detail::string *calling_setter_name; /* Borrowed immutable key owned by the active setter scope. */
    bool exception_pending /* Whether an ActionScript exception is awaiting handling. */,
        /* [GC:] Работаем с очередью объектов для итеративного обхода графа. */
        fault_pending;         /* Whether structured resource fault information is pending. */
    FVM_Value exception_value; /* [GC:] Pending ActionScript thrown value. */
    FVM_ExceptionInfo fault;   /* [GC:] Structured pending resource fault information. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::string resource_recv_path; /* [GC:] File origin retained while restoring received resources. */
    FVM_ResourceBroker *broker;               /* [GC:] Broker serving distributed shared resources. */
    unsigned long identity;                   /* [GC:] Stable identity of this shared resource. */
    unsigned long debug_line /* [GC:] Current debugger source line. */,
        debug_offset;                         /* [GC:] Current debugger bytecode offset. */
    fvm_detail::string debug_source /* [GC:] Current debugger source name. */,
        debug_function;                       /* [GC:] Current debugger function name. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::vector<FVM_SourceLocation>
        debug_locations;                 /* [GC:] Bytecode-to-source mappings registered by the host. */
    void *transfer_resources;            /* [GC:] Resource identity registry used by graph transfer. */
    FVM_StyxRpcMovies *styxrpc_movies;    /* Borrowed paired state through context teardown. */
    FVM_StyxLocalChannels *local_channels; /* Shared private Styx service of this movie and workers. */
    void (*release_local_channels)(FVM_StyxLocalChannels *); /* Root-owned teardown, after workers join. */
    FVM_NativeFunction channel_constructor; /* Constructor for the admitted UniBus service. */
    FVM_AsyncWorkerSetup async_setup;    /* Borrowed native capabilities for future script tasks. */
    FVM_AsyncShaderJob *shader_jobs;      /* EN: Queue head; RU: начало очереди. */
    FVM_AsyncShaderJob *shader_jobs_tail; /* EN: Queue tail; RU: конец очереди. */
    bool shader_jobs_polling;            /* EN: Active owner poll; RU: активный опрос. */
    FVM_AsyncTask *async_tasks;           /* Script tasks and released workers awaiting reaping. */
    FVM_AsyncCapture *async_capture;      /* Publication state of this context's worker call. */
    FVM_Object *async_capture_scope;      /* Pinned private scope of that worker call. */
    struct FVM_AsyncObserver *async_observers; /* Owner-local subscriptions. */
    bool async_exchanging;               /* Suppress exchange from reentrant callbacks. */
    bool async_event_pending;            /* At least one accepted publication was queued. */
    unsigned long async_publications;    /* Accepted changes on this owner, including unwatched bindings. */
    unsigned long async_task_id;          /* Last assigned owner-local writer identity. */
    FVM_Worker *worker;                  /* [GC:] Worker executing this context, when present. */
    FVM_Object *array_builtin_prototype; /* [GC:] Original Array prototype retained for native result builders. */
    FVM_Object
        *object_builtin_prototype; /* [GC:] Original Object prototype retained for script constructor prototypes. */
    bool standard_library;         /* [GC:] Whether core standard objects have been installed. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    unsigned int avm1_execution_depth; /* [GC:] avm  execution depth: stored state of the enclosing type. */
    FVM_Value avm1_global_registers[FVM_EXEC_GLOBAL_REGISTER_COUNT]; /* [GC:] Persistent context-local value roots. */
    unsigned long avm1_steps; /* [GC:] avm  steps: stored state of the enclosing type. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, FVM_Object *>
        function_objects;                            /* [GC:] Registered script Function instances. */
    fvm_detail::vector<FVM_Object *> lexical_scopes; /* [GC:] Captured lexical scope chain. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::vector<FVM_Object *> watch_running; /* [GC:] Watch callbacks currently executing; prevents recursion. */
    bool standard_text_library;                     /* [GC:] Whether standard text objects have been installed. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, FVM_FontSource *> fonts; /* [GC:] Font sources registered by name. */
    fvm_detail::string default_font;                             /* [GC:] Default registered font name. */
    double timer_origin_ms;      /* Monotonic sample establishing this context's timer origin. */
    double timer_elapsed_ms;     /* Last unwrapped elapsed sample, retaining monotonicity on rollback. */
    fvm_detail::map<unsigned long, FVM_ScheduledCall *>
        scheduled_calls;         /* [GC:] Strong pending timer records, ordered by registration. */
    unsigned long last_timer_id; /* Last published ID; zero precedes the first registration. */
    bool timers_dispatching;     /* Prevent recursive polling and destruction during callbacks. */
    FVM_NetStreamState *net_streams; /* [GC:] Weak list of owner-local FLV decoder states. */
    struct FVM_RemotingBatch *remoting_head; /* [GC:] First queued AMF0 batch, independently pinned. */
    FVM_RemotingBatch *remoting_tail; /* [GC:] Last queued AMF0 batch, or null with an empty queue. */
    unsigned int remoting_count;      /* Count of owner-queued AMF0 batches. */
    FVM_XmlSocketConnection *xml_sockets; /* [GC:] Owned TCP attempts with independent instance pins. */
    FVM_XmlSocketPolicyRegistration *xml_socket_registrations; /* Native registrations owned by this context. */
    FVM_LocalConnectionState *local_connections; /* [GC:] Owner routes and sender pins. */
    bool local_connection_ipc; /* Opt in to same-user process routes on this owner. */
    FVM_AVM1XMLSocketPolicy xml_socket_policy; /* Borrowed host authorization for future connects. */
    void *xml_socket_policy_data;             /* Borrowed through replacement or teardown. */
    bool avm1_connections_dispatching;        /* Suppress nested connection event delivery. */
    bool timer_clock_valid;      /* Whether a valid timer origin has been captured. */
    unsigned long random_state;  /* [GC:] State of the context-local pseudo-random generator. */
    FVM_Runtime *runtime;        /* [GC:] Runtime owning this context. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, FVM_StackEntry> stack_functions; /* [GC:] Registered stack API functions. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::vector<fvm_detail::vector<FVM_Value> *>
        /* [GC:] Регистрируем временный стек значений среди корней контекста. */
        gc_stacks;                                      /* Temporary value stacks exposed to the collector. */
    FVM_Object *global;                                 /* [GC:] Global ActionScript object of this context. */
    fvm_detail::vector<FVM_Object *> objects;           /* [GC:] Managed objects owned by the context. */
    fvm_detail::map<size_t, size_t> string_allocations; /* [GC:] Buffer address to descriptor index. */
    fvm_detail::vector<FVM_ContextString> strings;      /* [GC:] Owned strings with exact payload lengths. */
    FVM_LiteralStrings literal_strings;                 /* [GC:] Weak cache of AVM1 operands. */
    FVM_StringReadCache string_reads;                    /* [GC:] Weak identities of decoded string views. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, FVM_NativeEntry> functions; /* [GC:] Registered native global functions. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, FVM_NativeEntry> constructors; /* [GC:] Registered native constructors. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, FVM_NativeFunction>
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        serialization_callbacks;                 /* serialization callbacks: stored callback used by the enclosing
                                   API. */
    fvm_detail::vector<unsigned char> swf_bytes; /* [GC:] Stored bytes of the loaded SWF. */
    FVM_Object *avm2_pending;                    /* [GC:] Canonical AVM2 domain until the root is imported. */
    FVM_Object *avm2_font_registry;              /* [GC:] Explicitly registered outlines for this owner. */
    size_t avm2_domains;                         /* Live native domains in this heap. */
    FVM_AVM2ApiProfile avm2_api_profile;          /* EN: Requested selection. RU: Запрошенный профиль. */
    fvm_avm2::FramePhases *avm2_frame_phases;      /* Borrowed owner-thread tick coordinator, or null. */
    fvm_avm2::FrameSubscription *avm2_frame_subscriptions; /* Owner-thread list of frame subscriptions. */
    const fvm_avm2::ServiceEventFrame *avm2_service_frame;  /* Active legacy service call, or null. */
    unsigned long avm2_display_sequence;         /* Owner-local anonymous AS3 display names. */
    FVM_Object *avm2_calling_movie;              /* [GC:] Domain rooted by the current ABC activation. */
    bool avm2_running;                           /* One of this context's AVM2 movies is executing. */
    bool avm2_loading;                           /* Owner is applying a deferred Loader batch. */
    fvm_detail::vector<FVM_Object *> avm2_loads;    /* [GC:] Pending managed Loader operations in call order. */
    bool swf_is_avm2;                            /* Language of the canonical SWF bytes. */
    FVM_SWFInfo swf_info;                        /* Parsed movie metadata, or the copied language version on a worker. */
    bool swf_loaded;                             /* SWF language profile is active. Only swf_bytes stores a movie. */
    size_t swf_source_size;                      /* Original byte count, including compressed input. */
    FVM_Object *swf_root;                        /* [GC:] Cached root of the current context movie. */
    unsigned long debug_watch_sequence;          /* Non-recycled Watch identities in this context. */
    unsigned long debug_clip_sequence;           /* Non-recycled MovieClip identities on this context. */
    FVM_Object *swf_levels;                      /* [GC:] Retains the additional numbered stage roots. */
    double swf_rate_override;                    /* Stage's frames per second, or zero to use the file rate. */
    double swf_frame_fraction;                   /* Fractional frame credit after the last clock advance. */
    bool swf_advancing;                          /* Prevents nested clock advances and reloads from frame callbacks. */
    FVM_SWFLibraryReader swf_library_reader;       /* Borrowed host policy for resolving ImportAssets. */
    void *swf_library_userdata;                  /* Borrowed until reader replacement or destruction. */
    FVM_SWFLibraryOpenStream swf_stream_reader;    /* Optional owner-thread Loader.load opener. */
    void *swf_stream_userdata;                    /* Borrowed for subsequent streamed opens. */
    size_t swf_stream_bytes;                      /* Encoded byte buffers held by queued Loader jobs. */
    fvm_detail::string swf_library_base;          /* Owned default importer location. */
    bool swf_importing;                           /* Guards canonical movie storage against reader reentry. */
    const struct FVM_SWFSoundSource *swf_sound_source; /* Borrowed only during owner sound operations. */
    FVM_MovieClipSoundCallback movieclip_sound_callback; /* Borrowed host callback; never a serialized graph edge. */
    void *movieclip_sound_userdata;   /* Borrowed until callback replacement or context destruction. */
    bool movieclip_sound_busy;        /* Reject recursive delivery/source replacement during a
                                      notification. */
    FVM_SoundAnalysisCallback sound_analysis; /* Owner-only provider for audio samples and access. */
    void *sound_analysis_userdata; /* Borrowed until the output provider is detached. */
    FVM_ScriptSoundCallback script_sound_callback; /* Borrowed owner-thread linked-audio provider. */
    bool script_sound_progressive; /* The provider can append PCM without retiring the current voice. */
    double script_sound_master[5]; /* Overall volume followed by LL, LR, RL and RR coefficients. */
    void *script_sound_userdata;                  /* Borrowed until provider replacement or teardown. */
    unsigned long script_sound_sequence;          /* Monotonic Sound instance and playback identities. */
    size_t external_sound_bytes;      /* Owner-local retained decoded Sound.loadSound source budget. */
    struct FVM_ScriptSoundPending *script_sound_pending; /* [GC:] Owner-local pinned pending receivers. */
    bool script_sound_dispatching;                 /* Exclude nested completion delivery. */
    fvm_detail::vector<FVM_AudioStopBinding *>
        audio_stop_bindings;          /* Context-owned, always-called native stop controls. */
    fvm_detail::vector<FVM_AudioChannel *>
        audio_channels;               /* Context-owned registrations; callbacks borrow host userdata. */
    bool audio_busy;                  /* Reject nested channel mutation while a host output callback runs. */
    unsigned long redraw_outline_rgb; /* RGB of the diagnostic presentation border. */
    bool redraw_outline;             /* Whether to outline the whole presented viewport. */
    FVM_StageVideoHost stage_video;   /* [GC:] Native planes and stream roots / Видеоплоскости. */
    bool stage_update_pending;        /* Coalesced host presentation request; never a GC edge. */
    bool stage_update_allowed;        /* Dynamic eligibility of supported input/interval callback chains. */
    FVM_StageQuality stage_quality;   /* Context-wide vector rendering policy, default HIGH. */
    FVM_StageScaleMode stage_scale_mode; /* AVM1 Stage scale preference, default showAll. */
    unsigned int stage_align;            /* Index of the canonical AVM1 alignment, zero centers. */
    unsigned int stage_view_width;       /* Last published host viewport width, zero until set. */
    unsigned int stage_view_height;      /* Last published host viewport height, zero until set. */
    bool stage_show_menu;                /* Preference for classic context menu items. */
    bool stage_dispatching_resize;       /* Guard against recursive viewport publication. */
    bool stage_quality_best;          /* Remember BEST across LOW transitions from ToggleQuality. */
    bool avm1_stage_focus_rect;       /* Script-visible context focus outline policy, default true. */
    long avm1_sound_buffer_seconds;   /* Script-visible signed legacy buffer setting in seconds. */
    bool stage_background_set;        /* Whether a host or encountered SWF control selected a color. */
    FVM_RasterColor stage_background; /* Straight-alpha RGBA stage color, containing no managed edges. */
    bool avm1_target_active;          /* Whether an AVM1 activation has published display target state. */
    FVM_Object *avm1_base_clip;       /* [GC:] Base clip of the active AVM1 activation. */
    FVM_Object *avm1_target_clip;     /* [GC:] Selected display target; null represents invalid target. */
    FVM_NativeEntry avm1_url;         /* [GC:] Host URL request sink retaining its optional capture. */
    FVM_NativeEntry avm1_trace;       /* [GC:] Host ActionTrace sink retaining its optional capture. */
    FVM_AVM1DataHost avm1_data;      /* Data queue binding without owned or managed host state. */
    FVM_AVM1ExternalBinding avm1_external; /* ExternalInterface authorization and callback roots. */
    FVM_AVM1FileBinding avm1_file;   /* Native FileReference chooser and transport binding. */
    FVM_AVM1SharedHost avm1_shared;  /* Owned local SharedObject cache and borrowed storage callback. */
    FVM_AVM1MovieHost avm1_movies;  /* MovieClipLoader queue binding owned by the host. */
    fvm_detail::vector<FVM_InputRule> input_rules; /* [GC:] Rules mapping input events to callbacks. */
    fvm_detail::vector<FVM_QueuedInput>
        queued_input;                    /* Copied native input payloads; no managed edges or callback userdata. */
    FVM_Object *drag_clip;               /* [GC:] Context-owned root of the currently dragged native instance. */
    bool drag_lock_center;               /* Whether dragging centers the clip on the pointer. */
    bool drag_constrained;               /* Whether normalized parent-space bounds apply. */
    FVM_ExecutionDragBounds drag_bounds; /* Parent-space constraint rectangle; no managed edges. */
    double drag_last_world_x;            /* Last effective pointer X after clamping, for delta dragging. */
    double drag_last_world_y;            /* Last effective pointer Y after clamping, for delta dragging. */
    unsigned long drag_revision;         /* Changes when a drag is replaced/ended to reject stale work. */
    bool drag_updating;                  /* Reentry guard during matrix getters and transform publication. */
    double pointer_world_x;              /* Last accepted host pointer X; no managed edges. */
    double pointer_world_y;              /* Last accepted host pointer Y; no managed edges. */
    fvm_detail::vector<FVM_Object *> selection_listeners; /* [GC:] Strong, context-local focus observers. */
    fvm_detail::vector<FVM_Object *> keyboard_listeners;  /* [GC:] Strong owning-context listener registrations. */
    FVM_Object *keyboard_focus; /* [GC:] Current focus selection, including an offstage Stage.focus target. */
    bool keyboard_focus_offstage; /* Stage.focus selected before attachment; skip host key delivery. */
    unsigned long keyboard_focus_revision; /* Detect reentrant changes during AVM2 focus delivery. */
    fvm_detail::vector<FVM_Object *> mouse_listeners; /* [GC:] Context-owned primary-pointer observers. */
    FVM_CursorKind cursor_kind; /* EN: Requested shape or custom image. RU: Запрос формы или растра. */
    FVM_CursorRegistry *cursor_registry; /* No GC edges / Без ссылок GC. */
    bool cursor_native; /* Host declaration / Декларация хоста. */
    bool cursor_persistent; /* EN: Host declaration only. RU: Только декларация хоста. */
    bool cursor_visible; /* Native requested cursor visibility; host applies it to its own window, no GC edges. */
    bool clip_input_dispatching;     /* Reject recursive scene-input delivery; no managed or exported state. */
    bool mouse_dispatching;          /* Reject recursive Mouse delivery and teardown during a callback. */
    bool keyboard_dispatching;       /* Reject recursive keyboard notification and context destruction. */
    FVM_KeyboardState keyboard;      /* Context-local native snapshot; no managed roots or serialized state. */
    unsigned long gesture_event_mask; /* EN: Host-declared gestures. RU: Жесты от хоста. */
    unsigned long max_touch_points; /* EN: Host-declared count. RU: Число от хоста. */
    FVM_MultitouchMode multitouch_mode; /* EN: Context request. RU: Запрос контекста. */
    unsigned long input_queue_epoch; /* Incremented when cancellation invalidates an entry batch. */
    bool pumping_input;              /* [GC:] Whether input delivery is already in progress. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_InputCallback input_callback; /* [GC:] input callback: stored callback used by the enclosing API. */
    void *input_userdata;             /* [GC:] Host data passed to input callbacks. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::map<fvm_detail::string, FVM_ScriptFunction>
        script_functions;         /* [GC:] Named script function bytecode records. */
    unsigned int script_depth;    /* [GC:] Current nested script invocation depth. */
    FVM_Object *script_callee;    /* [GC:] Active script function identity for arguments.caller. */
    bool script_this_undefined;   /* The active script this cell holds Undefined rather than an object. */
    FVM_Object *script_this;      /* [GC:] Current object-valued implicit this, separate from call receiver. */
    unsigned int string_depth;    /* [GC:] Recursion guard for string coercion. */
    unsigned int primitive_depth; /* [GC:] Recursion guard for primitive coercion. */
    unsigned int resolve_depth;   /* Nested legacy resolver callbacks, including native functions. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_detail::vector<FVM_Object *> joining_arrays; /* [GC:] Arrays currently being joined; prevents cycles. */
    /* [GC:] Работаем с выбранным режимом планирования сборки. */
    int gc_mode; /* Collector scheduling mode. */
    /* [GC:] Учитываем выделения для планирования следующего прохода сборки. */
    unsigned long gc_allocations; /* Allocations charged since the last collection. */
    FVM_GCBackground gc_background; /* [GC:] Owner's draft/result and native GC wake. */
    /* [GC:] Учитываем флаг активной сборки и предотвращаем повторный вход. */
    bool gc_collecting;     /* Whether collection is currently running. */
    bool gc_strings_traced; /* [GC:] Opt-in reclamation of unreachable context string buffers. */
    bool destroying;        /* [GC:] Whether context destruction is in progress. */
    /* [GC:] Учитываем фазу освобождения ресурсов сборщиком. */
    bool gc_releasing; /* Whether collector resource release is in progress. */
    /* [GC:] Описываем или используем состояние сборщика и его активные корни. */
    FVM_GCRootFrame *gc_frames;        /* [GC:] Linked active collector root frames. */
    FVM_WeakObjectRef *gc_weak_objects; /* [GC:] Native weak edges cleared during the owner sweep. */
    /* [GC:] Описываем или используем состояние сборщика и его активные корни. */
    unsigned int gc_native_depth;   /* Current native-call collector barrier depth. */
    FVM_ThisCell *script_this_cell; /* [GC:] Active and suspended typed this cells. */
    FVM_Object *pending_finalizer;  /* [GC:] Resolved finalizer whose user-code entry is not yet
                                      committed. */
    FVM_RasterCache *raster_cache;  /* Lazy bitmap cache with no managed heap references. */
    FVM_RasterCache *text_row_cache; /* Optional retained native text rasters across recordings. */
    FVM_RasterCache *text_halo_cache; /* Independent cache for lookahead coverage, if enabled. */
    struct FVM_RenderQueue *text_halo_queue; /* Context-owned worker for detached lookahead. */
    FVM_PreviewLayers *preview_layers; /* Borrowed only during an interactive preview render. */
    FVM_Object *avm1_camera;        /* [GC:] Explicitly pinned active host camera, null when unbound. */
    FVM_Object *avm1_microphone;    /* [GC:] Explicitly pinned host Microphone, null when unbound. */
    unsigned long microphone_enhanced_sequence; /* Owner request tickets / Номера запросов. */
    class FVM_VideoReadScope *video_read_scope; /* Borrowed while script extraction runs on the owner. */
    FVM_Stage3DHostState stage3d_host; /* EN: Owner plane policy, no GC edges / RU: Политика слоёв без GC-ссылок. */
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


/* [GC:] Remove a buffer ownership index before explicit rollback frees its allocation. */
void fvm_context_forget_string(FVM_Context *, const char *, bool read_cache_cleared = false);


/* [GC:] Preserve successful native string results in context storage before receiver roots unwind.
 */
FVM_Result fvm_native_result(FVM_Context *, FVM_Result, FVM_Value *);
#endif
