/* Copyright (c) 2026 bhgv
 * [GC:] EN: Stable host records for an explicitly bound FRE extension.
 * RU: Стабильные записи хоста для явно подключённого расширения FRE.
 */
#ifndef FVM_FRE_CONTEXT_PRIVATE_HPP
#define FVM_FRE_CONTEXT_PRIVATE_HPP /* Internal layout / Внутренние структуры. */
#include "flashvm/fre.h"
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
    size_t contexts;               /* Undisposed children / Живые контексты. */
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


/* [GC:] EN: A native instance owns its names and one lease per issued Function.
 * RU: Экземпляр владеет именами и регистрациями выданных функций. */
struct FVM_FREContext
{
    FVM_FREExtension *extension;                   /* Required parent / Расширение. */
    FREContext token;                              /* Opaque identity / Идентичность. */
    void *data;                                    /* Host-defined context data / Данные хоста. */
    FVM_Value script;                             /* Private primitive copy / Копия примитива. */
    size_t budget;                                /* Bytes saved before detach / Лимит в байтах. */
    FRETable functions;                            /* Immutable keys / Неизменные имена. */
    fvm_detail::vector<FVM_NativeLease> leases;    /* Atomic revoke set / Группа отзыва. */


    /* EN: Prepare the empty script slot before any operation can fail.
     * RU: Подготовить пустой слот скрипта до возможных ошибок. */
    FVM_FREContext()
    {
        fvm_value_undefined(&script);
        script.type = FVM_VALUE_NULL;
    }


    /* EN: Only strings have backing allocations, independent of the owner.
     * RU: Только у строк есть буфер, не зависящий от владельца VM. */
    ~FVM_FREContext()
    {
        if (script.type == FVM_VALUE_STRING)
        {
            delete[] script.string;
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

#endif
