/* Copyright (c) 2026 bhgv
 * [GC:] EN: Stable host records for an explicitly bound FRE extension.
 * RU: Стабильные записи хоста для явно подключённого расширения FRE.
 */
#ifndef FVM_FRE_CONTEXT_PRIVATE_HPP
#define FVM_FRE_CONTEXT_PRIVATE_HPP /* Internal layout / Внутренние структуры. */
#include "flashvm/fre.h"
#include "flashvm/gc.h"
#include "flashvm/native_lease.h"
#include "../details/hash_table.hpp"
#include "../details/vector.hpp"


/* [GC:] EN: One host handle, valid until explicit close even if the VM goes away.
 * RU: Handle хоста до явного закрытия, в том числе после удаления VM. */
struct FVM_FREExtension
{
    FVM_Context *owner;            /* Cleared by sentinel / Обнуляется маркером. */
    FVM_Object *sentinel;          /* Pinned owner notification / Уведомление владельца. */
    void *data;                    /* Borrowed extension data / Данные расширения. */
    FREContextInitializer init;    /* Mandatory context setup / Создание контекста. */
    FREContextFinalizer finish;    /* Optional per-context cleanup / Очистка контекста. */
    FREFinalizer close;            /* Optional extension cleanup / Очистка расширения. */
    FREInitializer pending;         /* One delayed activation / Одна отложенная активация. */
    size_t contexts;               /* Undisposed children / Живые контексты. */
    size_t status_pending;         /* Total under status registry lock / Общая очередь под мьютексом. */
    void (*status_wake)(void *);    /* Registry-guarded native signal / Сигнал под мьютексом. */
    void *status_state;            /* Borrowed until unregister / Заимствован до снятия сигнала. */
    FVM_FREExtension *published_next; /* Same owner only / Только тот же владелец. */
    FVM_FREContext *guests;           /* Children owned by AS3 / Экземпляры AS3. */
    size_t guest_limit;               /* Simultaneous guest instances / Лимит экземпляров AS3. */
    size_t guest_count;               /* Live guest instances / Живые экземпляры AS3. */
    char identity[FVM_FRE_NAME_LIMIT + 1]; /* Host-approved ID / Допущенное хостом имя. */
    fvm_detail::string version;   /* Owned verified versionNumber / Копия версии ANE. */
    fvm_detail::string name;      /* Descriptor name / Имя из XML. */
    fvm_detail::string about;     /* Descriptor description / Описание из XML. */
    fvm_detail::string copyright; /* Descriptor attribution / Авторские права. */
    bool delayed;                 /* Original load mode / Исходный режим загрузки. */
    bool busy;                     /* Lifecycle or call in progress / Идёт операция. */
};


/* [GC:] EN: Copied function record. The enclosing map keeps its address stable.
 * RU: Скопированная запись функции. Адрес стабилен в содержащей таблице. */
struct FREBinding
{
    FVM_FREContext *context; /* Owning session / Контекст. */
    FREFunction call;        /* Trusted native code / Нативный код. */
    void *data;              /* Host-owned per-function pointer / Данные хоста. */
    FVM_Object *function;    /* Pinned after first lookup / Закрепляется при поиске. */
};

typedef fvm_detail::map<fvm_detail::string, FREBinding> FRETable; /* Exact UTF-8 / Точные имена. */


struct FREStatusNode; /* Private queued copy / Копия в очереди. */


/* [GC:] EN: A native instance owns its names and one lease per issued Function.
 * RU: Экземпляр владеет именами и регистрациями выданных функций. */
struct FVM_FREContext
{
    FVM_FREExtension *extension;                   /* Required parent / Расширение. */
    FREContext token;                              /* Opaque identity / Идентичность. */
    void *data;                                    /* Host-defined context data / Данные хоста. */
    FVM_Value script;                             /* Primitive copy or pinned object / Копия или закреплённый объект. */
    size_t budget;                                /* Bytes saved before detach / Лимит в байтах. */
    FVM_FREContext *guest_next;                   /* Owner-only list / Список владельца. */
    FVM_FREContext *registered_next;              /* Status registry / Реестр событий. */
    FREStatusNode *head;                          /* Oldest pending status / Первое событие. */
    FREStatusNode *tail;                          /* Newest pending status / Последнее событие. */
    size_t pending;                               /* Guarded queue length / Длина очереди. */
    FVM_Object *proxy;                             /* Event target / Получатель событий. */
    FREBinding dispatcher;                         /* Name-first Function / Вызов по имени. */
    FRETable functions;                            /* Immutable keys / Неизменные имена. */
    fvm_detail::vector<FVM_NativeLease> leases;    /* Atomic revoke set / Группа отзыва. */


    /* EN: Prepare the empty script slot before any operation can fail.
     * RU: Подготовить пустой слот скрипта до возможных ошибок. */
    FVM_FREContext() : guest_next(0), registered_next(0), head(0), tail(0), pending(0), proxy(0)
    {
        dispatcher.context = this;
        dispatcher.call = 0;
        dispatcher.data = 0;
        dispatcher.function = 0;
        fvm_value_undefined(&script);
        script.type = FVM_VALUE_NULL;
    }


    /* EN: Free a copied string or release the saved object's pin while owner lives.
     * Detach clears object slots before invalidating the owner pointer.
     * RU: Освободить копию строки или закрепление объекта живого владельца.
     * При отсоединении слоты объектов очищаются до обнуления владельца. */
    ~FVM_FREContext()
    {
        if (script.type == FVM_VALUE_STRING)
        {
            delete[] script.string;
        }
        else if (script.type == FVM_VALUE_OBJECT && extension->owner)
        {
            fvm_gc_unpin(extension->owner, script.object);
        }
    }

  private:

    /* EN: Do not duplicate owned buffers. RU: Не дублировать владение буфером. */
    FVM_FREContext(const FVM_FREContext &);


    /* EN: Prevent shallow copies. RU: Запретить поверхностное копирование. */
    FVM_FREContext &operator=(const FVM_FREContext &);
};


/* EN: Borrow the active context on this thread, or NULL outside a callback.
 * RU: Заимствовать текущий контекст потока или NULL вне обработчика. */
FVM_FREContext *fvm_fre_active_context();


/* [GC:] EN: Withdraw events and run one finalizer with its own value scope,
 * retaining live owner objects until that scope exits. Detached slots are primitive.
 * RU: Отозвать события и выполнить финализатор в отдельном кадре значений;
 * удерживать объекты живого владельца. Отсоединённый слот содержит примитив. */
FVM_Result fvm_fre_finalize_context(FVM_FREContext *context);


/* EN: Register context before entering its initializer on the owner thread.
 * RU: Зарегистрировать context перед инициализатором в потоке владельца. */
void fvm_fre_status_register(FVM_FREContext *context);


/* EN: Store a wake/state pair under the registry lock and signal pending work.
 * RU: Установить пару wake/state под мьютексом и оповестить о наличии событий. */
void fvm_fre_status_notify(FVM_FREExtension *extension, void (*wake)(void *), void *state);


/* EN: Snapshot the aggregate count while holding the registry lock.
 * RU: Снять общее число событий под мьютексом реестра. */
size_t fvm_fre_status_pending(FVM_FREExtension *extension);


/* EN: Withdraw one context or every child of extension if context is null.
 * Drop pending messages, without invoking scripts or using the owner heap.
 * RU: Отозвать context, а для нуля все экземпляры extension. Освободить
 * события без исполнения скрипта и обращений к куче VM. */
void fvm_fre_status_withdraw(FVM_FREExtension *extension, FVM_FREContext *context);


/* EN: Require a live, idle context on the calling owner thread.
 * RU: Проверить готовность живого context в вызывающем потоке владельца. */
bool fvm_fre_status_ready(FVM_FREContext *context);

#endif
