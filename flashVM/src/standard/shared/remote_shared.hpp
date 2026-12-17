/* Copyright (c) 2026 bhgv
 * [GC:] EN: Maintain remote SharedObject subscriptions on admitted application sessions.
 * RU: Хранить подписки удалённых SharedObject в разрешённых сессиях приложений.
 */
#ifndef FVM_REMOTE_SHARED_HPP
#define FVM_REMOTE_SHARED_HPP /* Owner-only SharedObject state. */
#include "remote_shared_wire.hpp"

namespace fvm_net { struct Connection; }

namespace fvm_remote_shared
{


/* [GC:] EN: Keep the identity, batching and server version private on the managed instance.
 * RU: Хранить идентичность, очередь изменений и версию сервера в закрытом состоянии объекта. */
struct State
{
    FVM_Object *object;       /* [GC:] Borrowed owning script instance. */
    fvm_detail::string name; /* Wire object name scoped by the connection. */
    fvm_detail::string path; /* Explicit application endpoint, or empty for the supplied session. */
    fvm_detail::map<fvm_detail::string, bool> dirty; /* Named values to sample on the next flush. */
    unsigned long session;   /* Bound application ticket, zero when closed. */
    unsigned long generation; /* Changes when the instance closes or rebinds. */
    unsigned long version;   /* Latest accepted revision on this application. */
    unsigned int encoding;   /* Object serialization format selected by the script. */
    double period;           /* Minimum time between automatic flushes in milliseconds. */
    double due;              /* Monotonic time of the next flush. */
    bool persistent;         /* Ask the server for persistence. */
    bool secure;             /* Require an explicitly admitted RTMPS endpoint. */
    bool manual;             /* Suppress automatic delivery when fps is zero. */
    bool ready;              /* Server completed Use before dirty state or callbacks may flow. */
};


/* [GC:] EN: Get a typed instance with independent local data and no wire subscription.
 * RU: Создать типизированный объект со своими данными без подписки на сервере. */
FVM_Result create(FVM_Object &klass, const FVM_Value *args, unsigned int encoding, FVM_Value &out);


/* [GC:] EN: Borrow the remote state of a valid instance. / RU: Заимствовать состояние объекта. */
State *state(FVM_Object &object);


/* [GC:] EN: Queue Use on the supplied NetConnection after checking the exact endpoint.
 * RU: Поставить Use в NetConnection после проверки точного адреса. */
FVM_Result connect(State &shared, FVM_Object *connection);


/* [GC:] EN: Release a live subscription and keep the last local data.
 * RU: Закрыть живую подписку, сохранив последние локальные данные. */
FVM_Result close(State &shared);


/* [GC:] EN: Send the given client method and borrowed arguments on the current session.
 * RU: Передать метод клиента и заимствованные аргументы в текущей сессии. */
FVM_Result broadcast(State &shared, const FVM_Value &name, const FVM_Value *args, size_t count);


/* EN: Check a one-level wire callback name. / RU: Проверить одноуровневое имя callback. */
bool valid_callback(const FVM_Value &name);


/* [GC:] EN: Mark one own data property for synchronized sending on the owner clock.
 * RU: Отметить собственное поле данных для отправки по часам владельца. */
FVM_Result mark(State &shared, const FVM_Value &key);


/* [GC:] EN: Sample and queue the dirty values on the live session.
 * RU: Считать изменённые значения и поставить их в очередь текущей сессии. */
FVM_Result flush(State &shared);


/* [GC:] EN: Flush due records before the next owner wait.
 * RU: Отправить готовые изменения до следующего ожидания владельца. */
FVM_Result poll(FVM_Context *context, int &pending);


/* [GC:] EN: Drop all subscriptions to the retiring connection without invoking guest callbacks.
 * RU: Завершить все подписки соединения без вызовов гостевого кода. */
void retire(fvm_net::Connection &connection);


/* [GC:] EN: Route a counted server packet into the current session and deliver typed events.
 * RU: Направить пакет сервера в текущую сессию и доставить типизированные события. */
FVM_Result recv(fvm_net::Connection &connection, bool flex, const void *bytes, size_t size);


/* [GC:] EN: Borrow the object registered under name in that application.
 * RU: Заимствовать объект с именем name в этом приложении. */
State *find(fvm_net::Connection &connection, const fvm_detail::string &name);


/* [GC:] EN: Return the SharedObject's traced data object. / RU: Вернуть удерживаемый объект данных. */
FVM_Object *data(State &shared);
}
#endif
