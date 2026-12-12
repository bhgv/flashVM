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
    InfoBytes      /* Length of the complete VFS buffer, or zero. */
};

enum JobSlot
{
    JobInfo,   /* LoaderInfo that owns the request. */
    JobDomain, /* Originating movie domain and path base. */
    JobURL     /* Managed reference, or null for unload. */
};

enum EventSlot
{
    EventId,     /* LoaderEvent value. */
    EventTarget, /* Retained recipient of a target-phase event. */
    EventBytes,  /* Byte-count snapshot for progress. */
    EventText    /* Error message for ioError. */
};

enum LoaderEvent
{
    LoadOpen,     /* A request starts before asking the VFS reader. */
    LoadProgress, /* The complete buffer has become available. */
    LoadInit,     /* The imported SWF executed its first frame. */
    LoadComplete, /* A successful load has finished. */
    LoadError,    /* Source or SWF could not be opened and initialized. */
    LoadUnload,   /* Former content has been removed. */
    EnterFrame,   /* The active display object receives its frame tick. */
    LoadUnknown   /* No supported event matches. */
};

#define FVM_AVM2_LOADER_QUEUE_LIMIT 32U     /* Pending operations per owner and drain batch. */
#define FVM_AVM2_LOADER_LISTENER_LIMIT 64U  /* Registrations per LoaderInfo. */
#define FVM_AVM2_LISTENER_SEQUENCE_MAX 4294967295.0 /* Exact and portable registration order. */
#define FVM_AVM2_LOADER_NEST_LIMIT 64U      /* Maximum chain of Loader-owned movie domains. */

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


/* [GC:] EN: Register, remove or query a listener on rooted LoaderInfo.
 * RU: Зарегистрировать, удалить или проверить слушателя удерживаемого LoaderInfo. */
FVM_Result loader_listeners(FVM_Object *info, const FVM_Value &name, size_t count,
                             const FVM_Value *args, FVM_Value &out);


/* [GC:] EN: Deliver an event snapshot to this LoaderInfo within the current work budget.
 * RU: Доставить снимок события слушателям LoaderInfo с текущим бюджетом работы. */
FVM_Result loader_dispatch(FVM_Object *info, LoaderEvent event, size_t bytes, const char *text,
                            FVM_ExecutionWorkScope &work);


/* [GC:] EN: Deliver a target-phase frame event using the shared listener table.
 * RU: Доставить событие кадра в фазе цели через общую таблицу слушателей. */
FVM_Result dispatch_enter_frame(FVM_Object *listeners, FVM_Object *target, FVM_ExecutionWorkScope &work);
}
#endif
