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

struct Invocation; /* Shared interpreter and native instruction state. */


/* [GC:] EN: Keep the script global and its slots visible through all method calls.
 * RU: Удерживать глобальный объект скрипта и слоты во всех вызовах. */
class Script
{
    const Entry &entry_;                       /* Borrowed frame entry and slot descriptions. */
    fvm_detail::vector<FVM_Value> values_;      /* One global receiver followed by the slot values. */
    FVM_ValueVectorRootScope roots_;             /* [GC:] Root all script values until the entry returns. */
    fvm_detail::vector<unsigned char> initialized_; /* Whether each const has received its initializer. */
    fvm_detail::vector<FVM_Value> display_;      /* Lazily created native base class identities. */
    FVM_ValueVectorRootScope display_roots_;     /* [GC:] Roots for display_. */
    fvm_detail::vector<FVM_Value> class_scope_;  /* Frozen captured class scope, with class as last entry. */
    FVM_ValueVectorRootScope class_roots_;       /* [GC:] Roots for class_scope_. */
    bool base_constructed_;                      /* Whether the document constructor called super(). */

  public:

    FVM_Context *context;                 /* Owning interpreter and native services. */
    FVM_AVM2Movie &movie;                  /* Borrowed verified code and writable native cache. */
    FVM_ExecutionWorkScope &work;         /* Budget shared with playback and nested calls. */


    /* [GC:] EN: Prepare roots for an entry in code; allocation may throw bad_alloc.
     * RU: Подготовить корни для entry из code; выделение может завершиться bad_alloc. */
    Script(FVM_Context *owner, FVM_AVM2Movie &code, const Entry &entry, FVM_ExecutionWorkScope &budget);


    /* EN: Prepare default slot values and execute the entry under the configured limits.
     * RU: Подготовить значения слотов и исполнить точку входа с заданными лимитами. */
    FVM_Result run();


    /* [GC:] EN: Return the global receiver retained by the script root vector.
     * RU: Вернуть глобальный объект, удерживаемый в векторе корней скрипта. */
    const FVM_Value &global() const;


    /* EN: Test whether receiver addresses this script's global object.
     * RU: Проверить, указывает ли receiver на глобальный объект этого скрипта. */
    bool owns(const FVM_Value &receiver) const;


    /* EN: Recognize the native timeline object in the document class's script.
     * RU: Распознать нативный объект таймлайна в скрипте класса документа. */
    bool is_root(const FVM_Value &receiver) const;


    /* EN: Check whether this profile can use receiver as a lexical scope.
     * RU: Проверить, поддерживается ли receiver как лексическая область. */
    bool scope_receiver(const FVM_Value &receiver) const;


    /* [GC:] EN: Read or allocate the scoped native class identity for id.
     * RU: Прочитать или создать удерживаемый в скрипте объект класса id. */
    FVM_Result read_class(GlobalNative id, FVM_Value &out);


    /* [GC:] EN: Validate base, copy the rooted outer and local scopes, and run
     * the static initializer under available bytes at depth. Publish the class in out on success.
     * RU: Проверить base, скопировать внешние и локальные области и выполнить
     * статический инициализатор с бюджетом available на глубине depth. При успехе записать класс в out. */
    FVM_Result new_class(const FVM_Value &base, const FVM_Value *outer, size_t outer_count,
                         const fvm_detail::vector<FVM_Value> &local, size_t available, unsigned int depth,
                         FVM_Value &out);


    /* EN: Complete the zero-argument native base constructor on receiver once.
     * RU: Один раз завершить базовый конструктор без аргументов для receiver. */
    FVM_Result construct_super(const FVM_Value &receiver);


    /* EN: Read a verified script-relative slot number.
     * RU: Прочитать проверенный слот по номеру в скрипте. */
    const FVM_Value &get(size_t slot) const;


    /* [GC:] EN: Convert and publish value to a verified slot. init permits a const's first write.
     * RU: Преобразовать и записать value в слот. init разрешает первую запись const. */
    FVM_Result set(size_t slot, const FVM_Value &value, bool init);

  private:

    /* EN: Return the descriptor when this entry declares the document class.
     * RU: Вернуть описание, если текущая точка входа объявляет класс документа. */
    const DocumentClass *document() const;


    /* EN: Initialize the existing root clip using the published class and budget after the script.
     * RU: После скрипта инициализировать существующий корень опубликованным классом с заданным бюджетом. */
    FVM_Result run_document(const DocumentClass &document, size_t available);
};


/* [GC:] EN: A method's locals and stacks root all live values between calls.
 * RU: Локальные ячейки и стеки метода удерживают значения между вызовами. */
class Activation
{
    Script &script_;                             /* Shared lexical global and budget. */
    Method &method_;                             /* Verified signature and optional native mapping. */
    const FVM_Value *outer_;                      /* Borrowed rooted enclosing scopes. */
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
    Activation(Script &script, Method &method, const FVM_Value *outer, size_t available, unsigned int depth);


    /* EN: Run the method through the current execution policy.
     * RU: Исполнить метод согласно текущему режиму исполнения. */
    FVM_Result run(FVM_Value &out);


    /* EN: Find the closest known scope for binding, with the script global as fallback.
     * RU: Найти ближайшую область для binding с запасным поиском в глобальном объекте скрипта. */
    const FVM_Value &lexical_receiver(const Property &binding) const;


    /* EN: Read binding on a known global, native root or extension receiver.
     * RU: Прочитать binding у глобального объекта, нативного корня или расширения. */
    FVM_Result read_property(const FVM_Value &receiver, const Property &binding, FVM_Value &out);


  public:

    /* [GC:] EN: Charge one instruction. poll services the shared background collector
     * with this activation's locals, operand stack and scopes already rooted.
     * RU: Учесть одну инструкцию. poll обслуживает общий фоновый сборщик после
     * регистрации корней локальных переменных, стека и областей активации. */
    FVM_Result checkpoint(bool poll);


    /* EN: Apply a verified stack, scope or register operation in ins.
     * RU: Выполнить проверенную операцию ins со стеком, областью или регистром. */
    FVM_Result stack(const Instruction &ins);


    /* EN: Set the next instruction, return a value or propagate an exception in state.
     * RU: Задать следующую инструкцию, вернуть значение или передать исключение через state. */
    FVM_Result control(const Instruction &ins, Invocation &state);


    /* EN: Convert the top operand using ins's resolved type.
     * RU: Преобразовать верхний операнд к типу, разрешённому для ins. */
    FVM_Result convert(const Instruction &ins);


    /* EN: Apply an arithmetic or comparison opcode on the top two operands.
     * RU: Выполнить арифметику или сравнение над двумя верхними операндами. */
    FVM_Result numeric(const Instruction &ins);


    /* EN: Read or write a fixed slot on the current script global.
     * RU: Прочитать или записать слот глобального объекта текущего скрипта. */
    FVM_Result fixed_slot(const Instruction &ins);


    /* EN: Resolve a verified lexical or member access.
     * RU: Выполнить проверенный лексический поиск или доступ к члену. */
    FVM_Result property(const Instruction &ins);


    /* EN: Call or construct using the already verified call operands.
     * RU: Вызвать метод или конструктор по проверенным операндам. */
    FVM_Result call(const Instruction &ins);


    /* EN: Create the declared class or initialize the native base on the receiver.
     * RU: Создать объявленный класс или инициализировать нативную базу получателя. */
    FVM_Result class_operation(const Instruction &ins);


    /* [GC:] EN: Invoke a verified method with a rooted receiver and supplied args.
     * Charge the frame to available and share the script's execution budget.
     * outer borrows the exact enclosing scope array for a class initializer.
     * RU: Вызвать проверенный метод с укоренённым получателем и аргументами.
     * Списать размер кадра из available и использовать общий бюджет скрипта.
     * outer заимствует массив внешних областей инициализатора класса. */
    static FVM_Result invoke(Script &script, size_t index, const FVM_Value &receiver, size_t count,
                             const FVM_Value *args, size_t available, unsigned int depth, FVM_Value &out,
                             const FVM_Value *outer = 0);
};
}
#endif
