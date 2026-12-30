/* Copyright (c) 2026 bhgv
 * [GC:] EN: Managed slots and bounds shared by AS3 Loader, events and deferred VFS work.
 * RU: Управляемые слоты и ограничения Loader, событий и отложенных запросов к VFS.
 */
#ifndef FVM_AVM2_LOADER_STATE_HPP
#define FVM_AVM2_LOADER_STATE_HPP
#include "../core/runtime.hpp"
#include "../standard/movieclip_storage.hpp"
#include <cstring>

class FVM_ExecutionWorkScope; /* Shared budget of the current timeline tick. */

namespace fvm_avm2
{
enum InfoSlot
{
    InfoLoader,    /* Native Loader container. */
    InfoContent,   /* Current attached content, or null. */
    InfoJob,       /* Identity of the latest pending operation, or null. */
    InfoListeners, /* Listener registrations ordered by their sequence. */
    InfoSequence,  /* Last assigned registration number. */
    InfoURL,       /* Counted URL of the current content, or null. */
    InfoBytes,     /* Encoded byte prefix received so far. */
    InfoBytesTotal,/* Known encoded length, or zero before opening. */
    InfoType,      /* Media type of the published content, or null. */
    InfoWidth,     /* Intrinsic content width in pixels. */
    InfoHeight,    /* Intrinsic content height in pixels. */
    InfoRate,      /* Intrinsic SWF frames per second. */
    InfoVersion,   /* SWF header version, or zero for an image. */
    InfoVMVersion, /* ActionScript generation of the SWF. */
    InfoLoaderURL, /* Source of the SWF that started the current load, or null. */
    InfoSharedEvents, /* Event channel shared through the loaded content's LoaderInfo. */
    InfoOwnerMovie,  /* Domain that started this load, even if the Loader is moved. */
    InfoRemoving     /* A removal event can queue a load before detachment finishes. */
};

enum LoadKind
{
    DisplayLoad, /* Install a movie or image in a Loader. */
    URLDataLoad, /* Publish a complete URLLoader value. */
    URLStreamLoad /* Expose the confirmed prefix as URLStream bytes. */
};

enum JobSlot
{
    JobInfo,   /* LoaderInfo, URLLoader or URLStream that owns the request. */
    JobDomain, /* Originating movie domain and path base. */
    JobInput,  /* VFS URL, privately copied ByteArray, or null for unload. */
    JobTarget, /* Explicit application domain for display, private ByteArray for data. */
    JobActive, /* Current tick owns this job and any stream used by its handlers. */
    JobKind,   /* LoadKind selects the receiver slots and publication path. */
    JobOpened  /* A data source has dispatched Event.OPEN. */
};

enum EventSlot
{
    EventId,     /* LoaderEvent value. */
    EventTarget, /* Retained recipient of a target-phase event. */
    EventBytes,  /* Byte-count snapshot for progress. */
    EventText,   /* Error message for ioError. */
    EventName,   /* Counted type string, including custom events. */
    EventCurrent, /* Current receiver, set when invoking a phase. */
    EventPhase,  /* Current event phase. */
    EventFlags,  /* Flags for bubbles, cancellation and propagation. */
    EventBytesTotal, /* Encoded length captured by a native Loader progress event. */
    EventClass,  /* Concrete class of an input event independent of its public type string. */
    EventInput   /* First slot of the subclass-specific event data. */
};

enum LoaderEvent
{
    LoadOpen,     /* A request starts before asking the VFS reader. */
    LoadProgress, /* Another encoded byte prefix has become available. */
    LoadInit,     /* The imported SWF executed its first frame. */
    LoadComplete, /* A successful load has finished. */
    LoadError,    /* Source or SWF could not be opened and initialized. */
    LoadUnload,   /* Former content has been removed. */
    EnterFrame,   /* The active display object receives its frame tick. */
    Resize,       /* Stage viewport size changed in noScale mode. */
    Added,        /* A direct child was inserted. */
    Removed,      /* A direct child was removed. */
    AddedToStage, /* A display object joined the presented hierarchy. */
    RemovedFromStage, /* A display object left the presented hierarchy. */
    MouseDown,    /* The primary button was pressed. */
    MouseUp,      /* The primary button was released. */
    MouseMove,    /* The pointer moved. */
    MouseClick,   /* A complete press and release on a target. */
    MouseOver,    /* The pointer entered a target. */
    MouseOut,     /* The pointer left a target. */
    MouseWheel,   /* The host supplied a wheel delta. */
    KeyDown,      /* A repeat or new press of a key. */
    KeyUp,        /* A key release. */
    TimerTick,    /* The owner poll delivered one elapsed Timer period. */
    TimerComplete,/* A finite Timer delivered its final tick. */
    FocusIn,      /* A display object received keyboard focus. */
    FocusOut,     /* A display object lost keyboard focus. */
    KeyFocusChange,   /* Public FocusEvent type for keyboard navigation. */
    MouseFocusChange, /* Public FocusEvent type for pointer navigation. */
    MouseRollOut, /* The pointer left a distinct display branch. */
    MouseRollOver, /* The pointer entered a distinct display branch. */
    MouseDoubleClick, /* The second complete click in an enabled pair. */
    FrameConstructed, /* The display list for the tick is ready for frame scripts. */
    ExitFrame,        /* The tick's frame scripts have finished. */
    SoundComplete, /* A sound channel finished naturally. */
    SocketConnect, /* A binary TCP connection was established. */
    SocketClose, /* The peer closed an established socket. */
    SocketData, /* Counted bytes are available to read. */
    SocketSecurityError, /* A binary socket attempt was denied. */
    TextScroll,   /* A TextField's effective viewport offset changed. */
    StageRender,  /* Last script phase before a host's fresh scene presentation. */
    PointerCancel, /* The host cancelled a provisional primary pointer. */
    MouseRightClick, /* An opted-in host delivered a secondary click. */
    TouchBegin, TouchEnd, TouchMove, TouchTap,  /* EN: Explicit contact transitions. RU: Переходы контакта. */
    TouchOver, TouchOut, TouchRollOver, TouchRollOut, /* EN: Hover names. RU: Имена входа/выхода. */
    GestureTwoFingerTap, GesturePan, GestureRotate, GestureSwipe, GestureZoom, GesturePressAndTap,
    MouseMiddleDown, MouseMiddleUp, /* Independent middle-button transitions / Средняя кнопка. */
    LoadUnknown   /* No supported event matches. */
};


/* EN: Track this rooted stage and target after mouseUp. now is the sampled
 * release time in milliseconds or a negative value when the clock is unavailable.
 * RU: Учесть удерживаемые сцену и цель после mouseUp. now задаёт время отпускания
 * в миллисекундах или отрицательное значение при недоступных часах. */
LoaderEvent next_pointer_click(FVM_Object &stage, FVM_Object &target, double now);


/* EN: Clear the prior click on stage. In detached_only mode keep attached targets.
 * RU: Сбросить прежний щелчок на stage. В режиме detached_only сохранить прикреплённую цель. */
void discard_pointer_click(FVM_Object &stage, bool detached_only);

#define FVM_AVM2_EVENT_BUBBLES 1U          /* Include bubbling after the target callback. */
#define FVM_AVM2_EVENT_CANCELABLE 2U       /* Allow preventDefault. */
#define FVM_AVM2_EVENT_CANCELLED 4U        /* Default action was prevented. */
#define FVM_AVM2_EVENT_STOPPED 8U          /* Skip further targets in the propagation path. */
#define FVM_AVM2_EVENT_STOPPED_NOW 16U     /* Also skip later callbacks at this target. */
#define FVM_AVM2_LOADER_QUEUE_LIMIT 32U     /* Pending operations per owner and drain batch. */
#define FVM_AVM2_LOADER_LISTENER_LIMIT 64U  /* Registrations per LoaderInfo. */
#define FVM_AVM2_LISTENER_SEQUENCE_MAX 4294967295.0 /* Exact and portable registration order. */
#define FVM_AVM2_LOADER_NEST_LIMIT 64U      /* Maximum chain of Loader-owned movie domains. */
#define FVM_AVM2_LOADER_INFO_IMAGE_ERROR 2098 /* SWF-only property on an image. */
#define FVM_AVM2_LOADER_INFO_PENDING_ERROR 2099 /* Metadata is still unavailable. */
#define FVM_AVM2_LOADER_AVM1_VERSION 2U   /* ActionScript version reported for AVM1. */
#define FVM_AVM2_LOADER_AVM2_VERSION 3U   /* ActionScript version reported for AVM2. */

extern const char LoaderInfoKey[];  /* Private native shell to LoaderInfo edge. */
extern const char ContentInfoKey[]; /* Private loaded root to LoaderInfo edge. */


/* EN: Return a managed slot value, with null for an absent slot.
 * RU: Вернуть значение управляемого слота или null, если слот отсутствует. */
inline FVM_Value load_slot(const FVM_Object *object, unsigned long slot)
{
    const fvm_movieclip_storage::Slots::const_iterator value = object->indexed.find(slot);
    return value == object->indexed.end() ? fvm_movieclip_storage::object(0) : value->second;
}


/* [GC:] EN: Borrow the object in a managed slot while its holder remains rooted.
 * RU: Заимствовать объект слота, пока его владелец удерживается как корень. */
inline FVM_Object *load_object(const FVM_Object *holder, unsigned long slot)
{
    const FVM_Value value = load_slot(holder, slot);
    return value.type == FVM_VALUE_OBJECT ? value.object : 0;
}


/* EN: Match an exact counted public name, rejecting nonstrings and wrong lengths.
 * RU: Сопоставить публичное имя с учётом длины и типа значения. */
inline bool load_name(const FVM_Value &name, const char *text)
{
    const size_t size = std::strlen(text);
    return name.type == FVM_VALUE_STRING && fvm_value_string_size(&name) == size &&
        !std::memcmp(name.string, text, size);
}


/* EN: Match an event name or static constant to its managed identifier.
 * RU: Сопоставить имя события или статическую константу с идентификатором. */
LoaderEvent loader_event_id(const FVM_Value &name, bool constant);


/* EN: Return the stable script spelling for a supported event.
 * RU: Вернуть постоянное скриптовое имя поддерживаемого события. */
const char *loader_event_name(LoaderEvent event);


/* [GC:] EN: Update the listener table info of rooted receiver using name and args.
 * RU: Обновить таблицу info удерживаемого receiver по имени name и аргументам args. */
FVM_Result loader_listeners(FVM_Object &receiver, FVM_Object *info, const FVM_Value &name, size_t count,
                             const FVM_Value *args, FVM_Value &out);


/* [GC:] EN: Return a rooted receiver's listener state, optionally creating a table.
 * RU: Вернуть состояние слушателей удерживаемого получателя, при необходимости создать таблицу. */
FVM_Result event_table(FVM_Object &receiver, bool create, FVM_Object *&out);


/* EN: Query a live listener of name in info, optionally limited to the target phase.
 * RU: Проверить живую подписку на name в info, при необходимости только в фазе цели. */
bool has_listener(const FVM_Object *info, const FVM_Value &name, bool direct = false);


/* [GC:] EN: Create an Event with a copied name. The caller retains out before calling script.
 * RU: Создать Event с копией имени. Вызывающая сторона удерживает out до вызова скрипта. */
FVM_Result new_event(FVM_Context *context, const FVM_Value &name, LoaderEvent id, unsigned int flags, FVM_Object *&out);


/* [GC:] EN: Set the counted name, internal id and initial flags of a rooted
 * event. Preserve any authored field table already attached to the receiver.
 * RU: Установить имя с длиной, id и начальные флаги удерживаемого события.
 * Сохранить уже подключённую таблицу авторских полей. */
FVM_Result initialize_event(FVM_Object &event, const FVM_Value &name, LoaderEvent id, unsigned int flags);


/* [GC:] EN: Dispatch one phase on a rooted target using its current listener snapshot.
 * RU: Доставить одну фазу удерживаемой цели по текущему снимку слушателей. */
FVM_Result event_phase(FVM_Object &target, FVM_Object &event, unsigned int phase, FVM_ExecutionWorkScope &work,
                       size_t available = 0, unsigned int depth = 0);


/* [GC:] EN: Append parents of target in nearest-first order to the rooted path.
 * RU: Дописать родителей target от ближайшего в удерживаемый путь. */
FVM_Result capture_event_path(FVM_Object &target, fvm_detail::vector<FVM_Value> &path, FVM_ExecutionWorkScope &work);


/* EN: Check target and its retained ancestors starting at first_parent for listeners of name.
 * RU: Проверить слушателей name у цели и удерживаемых предков начиная с first_parent. */
bool event_path_listens(FVM_Object &target, const FVM_Value &name, const fvm_detail::vector<FVM_Value> &path,
                        size_t first_parent = 0);


/* [GC:] EN: Deliver a new rooted event along the retained ancestor suffix starting at first_parent.
 * Nested AS3 calls pass their available stack and depth.
 * RU: Доставить новое удерживаемое событие по сохранённому пути предков начиная с first_parent.
 * Вложенный вызов передаёт остаток стека и глубину. */
FVM_Result deliver_event_path(FVM_Object &target, FVM_Object &event, const fvm_detail::vector<FVM_Value> &path,
                              FVM_ExecutionWorkScope &work, size_t available = 0, unsigned int depth = 0,
                              size_t first_parent = 0);


/* EN: Read the current dispatch flags of a checked event.
 * RU: Прочитать текущие флаги диспетчеризации проверенного события. */
inline unsigned int event_flags(const FVM_Object &event)
{
    return static_cast<unsigned int>(load_slot(&event, EventFlags).number);
}


/* [GC:] EN: Deliver an event snapshot to this LoaderInfo within the current work budget.
 * RU: Доставить снимок события слушателям LoaderInfo с текущим бюджетом работы. */
FVM_Result loader_dispatch(FVM_Object *info, LoaderEvent event, size_t bytes, const char *text,
                            FVM_ExecutionWorkScope &work, size_t available = 0, unsigned int depth = 0);


/* [GC:] EN: Deliver a native progress event with independent loaded and total counts.
 * RU: Доставить событие прогресса с отдельными счётчиками загруженных и ожидаемых байтов. */
FVM_Result loader_progress(FVM_Object &info, size_t loaded, size_t total, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Deliver a target-phase frame event using the shared listener table.
 * RU: Доставить событие кадра в фазе цели через общую таблицу слушателей. */
FVM_Result dispatch_native_event(FVM_Object &target, LoaderEvent id, FVM_ExecutionWorkScope &work);
}
#endif
