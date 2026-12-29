/* Copyright (c) 2026 bhgv
 * [GC:] EN: Native-only storage shared by isolated standard Worker contexts.
 * RU: Нативное хранилище, общее для изолированных контекстов стандартных Worker.
 */
#ifndef FVM_AVM2_STANDARD_WORKER_STATE_HPP
#define FVM_AVM2_STANDARD_WORKER_STATE_HPP
#include "standard_workers.hpp"
#include "byte_array.hpp"
#include "../details/string.hpp"
#include "flashvm/worker.h"
#include "flashvm/execution_mode.h"
#include "channel_sync.h"

namespace fvm_avm2
{
const size_t StandardSyncLimit = 64U; /* Stable synchronization IDs / Стабильные ID синхронизации. */
const size_t StandardChannelLimit = 64U; /* Stable channel IDs / Стабильные ID каналов. */
const size_t StandardChannelQueueLimit = 64U; /* Packets per channel / Пакетов на канал. */
const size_t StandardWorkerLimit = 16U; /* Includes primordial and retired IDs / Включая первичный и завершённые ID. */
const size_t StandardWorkerPropertyLimit = 64U; /* Entries per worker / Записей на worker. */
const size_t StandardWorkerStringLimit = 65536U; /* Per key or value bytes / Байт ключа/значения. */
const unsigned long StandardWorkerIdleUs = 5000UL; /* Native wait between polls / Ожидание между опросами. */


/* EN: Guest-visible lifecycle, monotonic for one worker identity.
 * RU: Видимый гостю жизненный цикл, монотонный для одного ID. */
enum StandardWorkerPhase
{
    StandardNew,        /* Not yet initialized / Ещё не инициализирован. */
    StandardRunning,    /* Startup completed / Запуск завершён. */
    StandardTerminated  /* Successfully stopped or failed / Остановлен либо ошибка. */
};


/* EN: Detached primitives, AMF3 bytes or stable channel IDs, no heap references.
 * RU: Отделённые примитивы, AMF3 или стабильные ID каналов, без ссылок на кучу. */
struct StandardWorkerPacket
{
    FVM_ValueType type; /* Tag, never a guest heap pointer / Тип, без указателя гостя. */
    double number;     /* Number payload / Число. */
    int boolean;       /* Boolean payload / Логическое значение. */
    fvm_detail::string text; /* Counted owned bytes / Собственные байты с длиной. */

    Bytes wire; /* Owned AMF3 stream / Собственный поток AMF3. */
    size_t channel; /* Channel ID or sentinel / ID канала либо признак отсутствия. */
    size_t sync_id; /* Synchronization ID or sentinel / ID синхронизации либо признак отсутствия. */
    size_t shared_id; /* Shared byte slot or sentinel / ID общей памяти либо признак отсутствия. */

    StandardWorkerPacket() : type(FVM_VALUE_UNDEFINED), number(0), boolean(0), channel(StandardChannelLimit), sync_id(StandardSyncLimit), shared_id(static_cast<size_t>(-1)) {}
    /* EN/RU: Retained logical bytes / Удерживаемые логические байты. */
    size_t bytes() const { return text.size() + wire.size(); }
    /* EN/RU: Swap without allocating / Обмен без выделения. */
    void swap(StandardWorkerPacket &other);
};


/* EN: A counted name and detached primitive payload.
 * RU: Имя с длиной и отделённое примитивное значение. */
struct StandardWorkerProperty
{
    fvm_detail::string key;      /* Counted key / Ключ с длиной. */
    StandardWorkerPacket value;  /* Owned payload / Собственное значение. */
};

struct StandardWorkerGroup; /* Shared registry with fixed lifetime. */
struct StandardSyncRecord; /* Native-only mutex or condition / Нативный mutex или condition. */
struct StandardChannelRecord; /* Native-only queue / Нативная очередь. */
enum StandardChannelPhase { StandardChannelOpen, StandardChannelClosing, StandardChannelClosed };


/* EN: Stable group entry, no pointers to another VM heap. Locked except immutable launch settings.
 * RU: Стабильная запись группы без указателей на чужую кучу. Под lock, кроме неизменяемых настроек. */
struct StandardWorkerRecord
{
    StandardWorkerGroup *group;     /* Borrowed through joined worker lifetime / До join. */
    size_t index;                   /* Never reused in this group / Не переиспользуется. */
    StandardWorkerPhase phase;      /* Guest phase under group lock / Фаза под lock. */
    bool stop_requested;            /* Prevent duplicate stop requests / Один запрос остановки. */
    FVM_Worker *handle;             /* Owned by primordial context / Владеет первичный контекст. */
    Bytes image;                    /* Canonical copied FWS before load / Копия FWS до загрузки. */
    FVM_Config config;              /* Copied launch limits, no userdata / Копия лимитов, без userdata. */
    FVM_AVM2LocalSandbox sandbox;  /* Inherited restriction / Ограничение запускающего. */
    FVM_AVM2ApiProfile profile;      /* Launcher's admitted ceiling / Верхний профиль запускающего. */
    FVM_ExecutionMode execution;    /* Requested engine / Выбранный движок. */
    FVM_ExecutionStats stats;       /* Child final counters, published under lock / Итоговые счётчики под lock. */
    fvm_detail::vector<StandardWorkerProperty> properties; /* Detached shared property table / Таблица значений. */

    StandardWorkerRecord(StandardWorkerGroup *owner, size_t id);
};


/* EN: One primordial context owns the registry and all native worker handles.
 * RU: Один первичный контекст владеет реестром и всеми дескрипторами потоков. */
struct StandardWorkerGroup
{
    FVM_PortSync *sync;                     /* Cross-thread guard / Межпоточный lock. */
    SharedByteArena *shared_bytes;          /* Native arena retained by group / Арена группы. */
    StandardWorkerRecord *records[StandardWorkerLimit]; /* Non-recycled stable slots / Не переиспользуются. */
    StandardChannelRecord *channels[StandardChannelLimit]; /* Stable IDs / Стабильные ID. */
    StandardSyncRecord *sync_records[StandardSyncLimit]; /* Stable records / Стабильные записи. */
    size_t sync_count; /* Published synchronization records / Опубликованные записи синхронизации. */
    size_t channel_count; /* Published channels / Опубликованные каналы. */
    size_t count;                           /* Published records / Опубликованные записи. */
    size_t retained;                        /* Copied image/key/text bytes / Байты образов, ключей, строк. */
    size_t limit;                           /* Group retention bound / Лимит удержания. */

    explicit StandardWorkerGroup(size_t bound);
    ~StandardWorkerGroup();
};


/* [GC:] EN: Each context pins its own facades; no object is shared with another heap.
 * RU: Каждый контекст удерживает свои представления, не разделяя объекты куч. */
class StandardWorkers
{
  public:
    StandardWorkerGroup *group;             /* Shared native group / Общая нативная группа. */
    size_t current;                         /* Local worker ID / ID текущего worker. */
    FVM_Object *domain;                     /* Pinned owner-only WorkerDomain / Удерживаемый домен. */
    FVM_Object *facades[StandardWorkerLimit]; /* Pinned local Worker identities / Локальные представления. */
    StandardWorkerPhase reported[StandardWorkerLimit]; /* Last delivered snapshot / Последнее событие. */

    FVM_Object *sync_facades[StandardSyncLimit]; /* Owner-local pins / Локальные корни. */
    FVM_Object *channel_facades[StandardChannelLimit]; /* Owner-local pins / Локальные корни. */
    StandardChannelPhase channel_reported[StandardChannelLimit]; /* Event snapshots / Снимки событий. */
    StandardWorkers(StandardWorkerGroup *owner, size_t id);
};


/* EN: RAII lock, never hold while joining or invoking guest code.
 * RU: RAII lock; не удерживать при join или исполнении гостевого кода. */
class StandardWorkerLock
{
    FVM_PortSync *sync_;                 /* Borrowed group mutex / Мьютекс группы. */
    StandardWorkerLock(const StandardWorkerLock &);
    StandardWorkerLock &operator=(const StandardWorkerLock &);
  public:
    explicit StandardWorkerLock(StandardWorkerGroup &group) : sync_(group.sync) { fvm_port_sync_lock(sync_); }
    ~StandardWorkerLock() { fvm_port_sync_unlock(sync_); }
};


/* [GC:] EN: Obtain/create group binding or local facade, publishing only pinned objects.
 * RU: Получить/создать привязку группы или локальное представление, публикуя только удерживаемые объекты. */
FVM_Result standard_worker_local_facade(FVM_Context *context, GlobalNative id, FVM_Object *&slot, FVM_Value &out);
FVM_Result standard_worker_session(FVM_Context *context, StandardWorkers *&out);
FVM_Result standard_worker_facade(FVM_Context *context, StandardWorkers &session, size_t index, FVM_Value &out);
FVM_Result standard_worker_domain(FVM_Context *context, StandardWorkers &session, FVM_Value &out);


/* EN: Validate a local facade against its exact session; stale facades are refused.
 * RU: Проверить локальный объект по точной сессии; устаревшие представления отклонять. */
StandardWorkerRecord *standard_worker_record(StandardWorkers &session, FVM_Object *object);


/* EN: Read/refresh phase while holding the group lock (native handle may have failed before callback).
 * RU: Прочитать/обновить фазу под lock группы (поток мог завершиться до callback). */
StandardWorkerPhase standard_worker_phase(StandardWorkerRecord &record);


/* EN: Copy/validate SWF and create a NEW record; return null at the bounded group limit.
 * RU: Скопировать/проверить SWF и создать NEW; вернуть null при лимите группы. */
FVM_Result standard_worker_create(Script &script, StandardWorkers &session, const FVM_Value &image, FVM_Value &out);


/* EN: Launch asynchronously or request cooperative stop. No heap is shared.
 * RU: Асинхронно запустить или запросить кооперативную остановку. Кучи раздельные. */
FVM_Result standard_worker_start(StandardWorkerRecord &record);
FVM_Result standard_worker_stop(StandardWorkerRecord &record, bool &stopped);


/* EN: Copy a named primitive property across owners, bounded and transactional.
 * RU: Копировать именованное примитивное свойство между владельцами с лимитом и откатом. */
FVM_Result standard_worker_property(FVM_Context *context, StandardWorkerRecord &record,
    const FVM_Value &key, const FVM_Value *set, FVM_Value &out);
}
#endif
