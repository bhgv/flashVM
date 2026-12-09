/* Copyright (c) 2026 bhgv
 * EN: Rooted AVM2 script state and method activations for a verified ABC.
 * RU: Укоренённое состояние скрипта AVM2 и активации методов проверенного ABC.
 */
#ifndef FVM_AVM2_ACTIVATION_HPP
#define FVM_AVM2_ACTIVATION_HPP
#include "initializer.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/value_vector_root_scope.hpp"

namespace fvm_avm2
{


/* [GC:] EN: Keep the script global and its slots visible through all method calls.
 * RU: Удерживать глобальный объект скрипта и слоты во всех вызовах. */
class Script
{
    const Entry &entry_;                       /* Borrowed frame entry and slot descriptions. */
    fvm_detail::vector<FVM_Value> values_;      /* One global receiver followed by the slot values. */
    FVM_ValueVectorRootScope roots_;             /* [GC:] Root all script values until the entry returns. */
    fvm_detail::vector<unsigned char> initialized_; /* Whether each const has received its initializer. */

  public:

    FVM_Context *context;                 /* Owning interpreter and native services. */
    const FVM_AVM2Movie &movie;            /* Borrowed immutable code and metadata. */
    FVM_ExecutionWorkScope &work;         /* Budget shared with playback and nested calls. */


    /* [GC:] EN: Prepare roots for an entry in code; allocation may throw bad_alloc.
     * RU: Подготовить корни для entry из code; выделение может завершиться bad_alloc. */
    Script(FVM_Context *owner, const FVM_AVM2Movie &code, const Entry &entry, FVM_ExecutionWorkScope &budget);


    /* EN: Prepare default slot values and execute the entry under the configured limits.
     * RU: Подготовить значения слотов и исполнить точку входа с заданными лимитами. */
    FVM_Result run();


    /* [GC:] EN: Return the global receiver retained by the script root vector.
     * RU: Вернуть глобальный объект, удерживаемый в векторе корней скрипта. */
    const FVM_Value &global() const;


    /* EN: Test whether receiver addresses this script's global object.
     * RU: Проверить, указывает ли receiver на глобальный объект этого скрипта. */
    bool owns(const FVM_Value &receiver) const;


    /* EN: Read a verified script-relative slot number.
     * RU: Прочитать проверенный слот по номеру в скрипте. */
    const FVM_Value &get(size_t slot) const;


    /* [GC:] EN: Convert and publish value to a verified slot. init permits a const's first write.
     * RU: Преобразовать и записать value в слот. init разрешает первую запись const. */
    FVM_Result set(size_t slot, const FVM_Value &value, bool init);
};


/* [GC:] EN: A method's locals and stacks root all live values between calls.
 * RU: Локальные ячейки и стеки метода удерживают значения между вызовами. */
class Activation
{
    Script &script_;                             /* Shared lexical global and budget. */
    const Method &method_;                       /* Verified signature and code range. */
    size_t available_;                           /* Remaining allocation allowance for callees. */
    unsigned int depth_;                         /* Current bounded native call depth. */
    fvm_detail::vector<FVM_Value> locals_;        /* [GC:] Indexed registers. */
    fvm_detail::vector<FVM_Value> stack_;         /* [GC:] Operand stack. */
    fvm_detail::vector<FVM_Value> scopes_;        /* [GC:] Local scope entries. */
    FVM_ValueVectorRootScope local_roots_;         /* [GC:] Roots for locals_. */
    FVM_ValueVectorRootScope operand_roots_;       /* [GC:] Roots for stack_. */
    FVM_ValueVectorRootScope scope_roots_;         /* [GC:] Roots for scopes_. */


    /* EN: Allocate one verified frame. Parameters are populated by invoke.
     * RU: Выделить проверенный кадр. Параметры заполняет invoke. */
    Activation(Script &script, const Method &method, size_t available, unsigned int depth);


    /* EN: Dispatch a verified scalar or stack instruction, updating the next PC.
     * RU: Исполнить скалярную или стековую инструкцию, обновив следующий PC. */
    FVM_Result execute(const Instruction &ins, size_t &pc);


    /* EN: Apply an arithmetic or comparison opcode on the top two operands.
     * RU: Выполнить арифметику или сравнение над двумя верхними операндами. */
    FVM_Result numeric(Opcode opcode);


    /* EN: Read or write a fixed slot on the current script global.
     * RU: Прочитать или записать слот глобального объекта текущего скрипта. */
    FVM_Result fixed_slot(const Instruction &ins);


    /* EN: Resolve a verified lexical or member access.
     * RU: Выполнить проверенный лексический поиск или доступ к члену. */
    FVM_Result property(const Instruction &ins);


    /* EN: Call or construct using the already verified call operands.
     * RU: Вызвать метод или конструктор по проверенным операндам. */
    FVM_Result call(const Instruction &ins);


    /* EN: Run the method; write out on successful return with signature coercion.
     * RU: Исполнить метод и при успехе записать в out результат с приведением типа. */
    FVM_Result run(FVM_Value &out);

  public:


    /* [GC:] EN: Invoke a verified method with a rooted receiver and supplied args.
     * Charge the frame to available and share the script's execution budget.
     * RU: Вызвать проверенный метод с укоренённым получателем и аргументами.
     * Списать размер кадра из available и использовать общий бюджет скрипта. */
    static FVM_Result invoke(Script &script, size_t index, const FVM_Value &receiver, size_t count,
                             const FVM_Value *args, size_t available, unsigned int depth, FVM_Value &out);
};
}
#endif
