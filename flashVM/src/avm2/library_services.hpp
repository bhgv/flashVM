/* Copyright (c) 2026 bhgv
 * [GC:] EN: Player 9 services backed by owner-local VM values and host adapters.
 * RU: Службы Player 9 на значениях VM и адаптерах потока-владельца.
 */
#ifndef FVM_AVM2_LIBRARY_SERVICES_HPP
#define FVM_AVM2_LIBRARY_SERVICES_HPP
#include "native_library.hpp"

namespace fvm_avm2
{


/* EN: Identify service definitions and instances from the owning context.
 * RU: Определить классы и экземпляры служб в контексте владельца. */
bool service_class(GlobalNative id);
GlobalNative service_value_id(FVM_Context *context, FVM_Object *object);


/* [GC:] EN: Read, write or bind one supported service member on a rooted value.
 * RU: Прочитать, изменить или связать поддерживаемый член укоренённой службы. */
FVM_Result read_service_member(FVM_Context *, const FVM_Value &, GlobalNative, GlobalNative, const FVM_Value &, FVM_Value &);
FVM_Result write_service_member(FVM_Context *, const FVM_Value &, GlobalNative, const FVM_Value &, const FVM_Value &);
size_t service_method_arity(FVM_Context *, const FVM_Value &, GlobalNative, GlobalNative, const FVM_Value &);


/* EN: Select the local SharedObject writing mode on its class or live instance.
 * RU: Прочитать или записать режим локального SharedObject класса или открытого экземпляра. */
FVM_Result read_shared_encoding(FVM_Object &, bool class_default, FVM_Value &);
FVM_Result write_shared_encoding(FVM_Object &, bool class_default, const FVM_Value &);
FVM_Result write_shared_fps(FVM_Object &, const FVM_Value &);
FVM_Result read_shared_size(FVM_Object &, FVM_Value &);


/* [GC:] EN: Construct and call service objects with the active frame's roots and budget.
 * RU: Создать и вызвать объекты служб с корнями и бюджетом активного кадра. */
class ServiceOperation
{
    Activation &frame_; /* Borrowed frame for the synchronous operation. */

    /* EN: Share the existing owner-side host bridge and XML tree.
     * RU: Использовать существующие адаптеры и дерево XML владельца. */
    FVM_Result security_settings(size_t, const FVM_Value *, FVM_Value &);
    FVM_Result security_domains(bool insecure, size_t count, const FVM_Value *args, FVM_Value &out);
    FVM_Result legacy_construct(GlobalNative, size_t, const FVM_Value *, FVM_Value &);
    FVM_Result legacy_call(const FVM_Value &, GlobalNative, bool, const FVM_Value &, size_t, const FVM_Value *, FVM_Value &);

    /* [GC:] EN: Adapt typed operations before or after calling the native method on rooted target.
     * RU: Согласовать типизированную операцию с вызовом нативного метода удерживаемой цели. */
    FVM_Result invoke_legacy(FVM_Object &target, const FVM_Value &receiver, GlobalNative id, bool is_static,
                             const FVM_Value &name, const char *method, size_t count, const FVM_Value *args, FVM_Value &out);

    /* EN: Coerce the URL for the unavailable profile-wide SharedObject operations.
     * RU: Привести URL для недоступных операций со всем профилем SharedObject. */
    FVM_Result call_shared_admin(const FVM_Value &url);

    /* [GC:] EN: Open or update a local record with typed operands from the active frame.
     * RU: Открыть или изменить локальную запись типизированными аргументами активного кадра. */
    FVM_Result call_shared_local(FVM_Object &target, const FVM_Value &receiver, bool open, size_t count,
                                const FVM_Value *args, FVM_Value &out);
    FVM_Result call_shared_remote(FVM_Object &target, const FVM_Value &receiver, const FVM_Value &name,
                                 size_t count, const FVM_Value *args, FVM_Value &out);

    /* EN: Initialize or call a managed data service. / RU: Инициализировать или вызвать службу данных. */
    FVM_Result data_construct(GlobalNative, size_t, const FVM_Value *, FVM_Value &);
    FVM_Result data_call(const FVM_Value &, GlobalNative, const FVM_Value &, size_t, const FVM_Value *, FVM_Value &);

    /* [GC:] EN: Read raw URL data with the active frame. / RU: Прочитать URL данных в текущем кадре. */
    FVM_Result load_data(FVM_Object &, GlobalNative, const FVM_Value &, FVM_Value &);

    /* [GC:] EN: Execute diagnostic or sound operations in this frame.
     * RU: Выполнить операцию диагностики или медиа в этом кадре. */
    FVM_Result construct_diagnostic(GlobalNative, size_t, const FVM_Value *, FVM_Value &);
    FVM_Result call_diagnostic(GlobalNative, const FVM_Value &, size_t, const FVM_Value *, FVM_Value &);
    FVM_Result construct_sound(GlobalNative, size_t, const FVM_Value *, FVM_Value &);

    /* EN: Query the current mix or write its waveform or frequency bins.
     * RU: Проверить доступ к миксу или записать осциллограмму либо спектр. */
    FVM_Result call_spectrum(bool measure, size_t count, const FVM_Value *args, FVM_Value &out);

    /* [GC:] EN: Extract admitted PCM into a rooted ByteArray from args; return frame count.
     * RU: Извлечь разрешённый PCM в удерживаемый ByteArray из args; вернуть число кадров. */
    FVM_Result call_sound_extract(const FVM_Value &receiver, size_t count, const FVM_Value *args, FVM_Value &out);

    FVM_Result call_sound(const FVM_Value &, GlobalNative, const FVM_Value &, size_t, const FVM_Value *, FVM_Value &);

  public:

    /* EN: Borrow frame. / RU: Заимствовать кадр frame. */
    explicit ServiceOperation(Activation &frame) : frame_(frame) {}

    /* [GC:] EN: Execute a validated library operation. / RU: Выполнить операцию библиотеки. */
    FVM_Result construct(GlobalNative, size_t, const FVM_Value *, FVM_Value &);
    FVM_Result call(const FVM_Value &, GlobalNative, GlobalNative, const FVM_Value &, size_t, const FVM_Value *, FVM_Value &);
    FVM_Result global(GlobalNative, size_t, const FVM_Value *, FVM_Value &);
};


/* EN: Borrow the owner-local registerClassAlias table.
 * RU: Получить таблицу registerClassAlias контекста. */
FVM_Object *class_aliases(FVM_Context *);


/* EN: Read or bind managed data service members without executing guest code.
 * RU: Прочитать или связать члены служб данных без выполнения кода гостя. */
FVM_Result read_service_data(FVM_Context *, const FVM_Value &, GlobalNative, const FVM_Value &, FVM_Value &);
FVM_Result write_service_data(FVM_Context *, const FVM_Value &, GlobalNative, const FVM_Value &, const FVM_Value &);
size_t service_data_arity(FVM_Context *, const FVM_Value &, GlobalNative, const FVM_Value &);
/* [GC:] EN: Parse CSS or legacy XML in the owning context.
 * RU: Разобрать CSS или старый XML в контексте владельца. */
FVM_Result read_styles(FVM_Context *, FVM_Object &, const FVM_Value &, FVM_Value &);
size_t styles_arity(const FVM_Value &);
FVM_Result call_styles(Activation &, Script &, FVM_Object &, const FVM_Value &, size_t, const FVM_Value *, FVM_Value &);
FVM_Result parse_tokens(FVM_Object &, const FVM_Value &, size_t, const FVM_Value *, FVM_Value &);


/* [GC:] EN: Read diagnostic or media state and bind the admitted operations.
 * RU: Получить состояние диагностики или медиа и связать допустимые операции. */
FVM_Result read_diagnostic(FVM_Context *, const FVM_Value &, GlobalNative, const FVM_Value &, FVM_Value &);
FVM_Result write_diagnostic(FVM_Context *, const FVM_Value &, GlobalNative, const FVM_Value &, const FVM_Value &);
size_t diagnostic_arity(GlobalNative, const FVM_Value &);
FVM_Result trace_service_entry(Script &, const struct Method &, size_t available, unsigned int depth);
FVM_Result read_sound_service(FVM_Context *, const FVM_Value &, GlobalNative, const FVM_Value &, FVM_Value &);
FVM_Result write_sound_service(FVM_Context *, const FVM_Value &, GlobalNative, const FVM_Value &, const FVM_Value &);
size_t sound_service_arity(FVM_Context *, GlobalNative, const FVM_Value &);
}
#endif
