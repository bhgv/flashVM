/* Copyright (c) 2026 bhgv
 * EN: Bind optional Player 9 host services to verified AS3 members.
 * RU: Подключить необязательные службы хоста Player 9 к проверенным членам AS3.
 */
#ifndef FVM_AVM2_PLAYER9_SERVICES_HPP
#define FVM_AVM2_PLAYER9_SERVICES_HPP
#include "native_library.hpp"
#include "flashvm/player9.h"

namespace fvm_avm2
{
/* EN: Test whether id selects an optional Player 9 class.
 * RU: Проверить, относится ли id к необязательным классам Player 9. */
bool player9_class(GlobalNative id);

/* EN: Read a property or return NOT_FOUND for an unknown member.
 * RU: Прочитать свойство или вернуть NOT_FOUND для неизвестного члена. */
FVM_Result read_player9(FVM_Context *, const FVM_Value &, GlobalNative, const FVM_Value &, FVM_Value &);

/* EN: Assign a TextRenderer configuration property with normal AS3 coercion.
 * RU: Записать параметр TextRenderer с обычным приведением типов AS3. */
FVM_Result write_player9(FVM_Context *, const FVM_Value &, const FVM_Value &, const FVM_Value &);

/* EN: Return known arity for an instance or class-token operation.
 * RU: Вернуть известное число аргументов метода экземпляра или объекта класса. */
size_t player9_arity(GlobalNative, bool, const FVM_Value &);

/* [GC:] EN: Invoke the explicitly enabled native hook with rooted arguments.
 * RU: Вызвать явно подключённый нативный обработчик с удерживаемыми аргументами. */
FVM_Result player9_host(FVM_Context *, FVM_Player9Operation, size_t, const FVM_Value *, FVM_Value &);

/* [GC:] EN: Initialize, inspect or submit a job using context-owned managed slots.
 * RU: Создать, проверить или отправить задание через управляемые поля контекста. */
FVM_Result read_print_job(FVM_Object &, const FVM_Value &, FVM_Value &);
FVM_Result call_print_job(FVM_Object &, const FVM_Value &, size_t, const FVM_Value *, FVM_Value &);

/* [GC:] EN: Deliver a bounded object inventory to the installed diagnostic host.
 * RU: Передать ограниченный перечень объектов установленному диагностическому хосту. */
FVM_Result dump_player9_heap(Script &, const FVM_Value &);


/* [GC:] EN: Check and dispatch Player 9 operations using the caller's rooted frame.
 * RU: Проверить и вызвать операции Player 9 через удерживаемый кадр вызывающей стороны. */
class Player9Operation
{
    Activation &frame_; /* Borrowed frame for AS3 coercion and work accounting. */

  public:

    /* EN: Borrow frame for one native entry. / RU: Заимствовать кадр для одного вызова. */
    explicit Player9Operation(Activation &frame) : frame_(frame) {}

    /* EN: Construct a PrintJob or ProductManager with verified arguments.
     * RU: Создать PrintJob или ProductManager с проверенными аргументами. */
    FVM_Result construct(GlobalNative, size_t, const FVM_Value *, FVM_Value &);

    /* EN: Invoke a registered class or instance method by name.
     * RU: Вызвать зарегистрированный метод класса или экземпляра по имени. */
    FVM_Result call(const FVM_Value &, GlobalNative, bool, const FVM_Value &, size_t, const FVM_Value *, FVM_Value &);

    /* EN: Invoke a package-level authoring or diagnostic function.
     * RU: Вызвать функцию авторской среды или диагностики из пакета. */
    FVM_Result global(GlobalNative, size_t, const FVM_Value *, FVM_Value &);
};
}
#endif
