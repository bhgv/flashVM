/* Copyright (c) 2026 bhgv
 * EN: Share the symbolic AVM2 operand stack between scalar, field and leaf-call lowering.
 * RU: Общий символьный стек AVM2 для перевода скаляров, полей и простых вызовов.
 */
#ifndef FVM_AVM2_REGISTER_LOWERING_HPP
#define FVM_AVM2_REGISTER_LOWERING_HPP
#include "register_loop.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "../../details/hash_table.hpp"
namespace fvm_avm2
{

struct Instance;

/* EN: An operand refers to an SSA value or an invariant receiver local.
 * RU: Операнд указывает на значение SSA или неизменяемого локального получателя. */
struct RegisterOperand
{
    size_t word;     /* Index in the virtual scalar values, or NoRegisterValue. */
    size_t receiver; /* Receiver local, or NoRegisterValue. */

    /* EN: Make a scalar stack operand. / RU: Создать скалярный операнд стека. */
    RegisterOperand(size_t value = NoRegisterValue) : word(value), receiver(NoRegisterValue) {}
};

/* EN: Identity of a field in one rooted receiver, independent of its access syntax.
 * RU: Идентичность поля получателя независимо от синтаксиса доступа. */
struct RegisterFieldKey
{
    size_t receiver; /* Rooted local. */
    size_t slot;     /* Resolved field ordinal. */

    /* EN: Compare both components. / RU: Сравнить обе составляющие ключа. */
    bool operator==(const RegisterFieldKey &other) const
    {
        return receiver == other.receiver && slot == other.slot;
    }
};

/* EN: Hash the fixed field identity. / RU: Хешировать идентичность фиксированного поля. */
unsigned long hash_key(const RegisterFieldKey &key);

/* EN: One candidate's symbolic operand stack and mutable compilation state.
 * RU: Символьный стек и рабочее состояние компиляции одного участка. */
struct RegisterLowering
{
    const FVM_AVM2Movie &movie;               /* Owner of linked traits and instructions. */
    const Method &method;                     /* The loop's original activation. */
    RegisterLoop &loop;                       /* Resulting register graph. */
    fvm_detail::vector<size_t> &by_local;      /* Shared scratch lookup for scalar local homes. */
    size_t &scan_left;                        /* Existing method-wide speculative action budget. */
    fvm_detail::vector<RegisterOperand> stack; /* Symbolic operand suffix. */
    fvm_detail::map<RegisterFieldKey, size_t> by_field; /* Canonical home by receiver and slot. */
    fvm_detail::map<size_t, size_t> by_length; /* UTF-16 length home for each invariant string local. */
    fvm_detail::map<size_t, size_t> by_text; /* ASCII argument record for each rooted string local. */
    fvm_detail::map<size_t, bool> changed; /* Locals assigned in an indexed loop. */
    size_t store_receiver; /* First instruction of a computed store loop, if any. */
    fvm_detail::vector<size_t> *inline_locals; /* Optional private SSA frame for an inlined callee. */

    /* EN: Start a candidate with reusable local lookup and analysis budget.
     * RU: Начать разбор участка с общим поиском локальных мест и бюджетом анализа. */
    RegisterLowering(const FVM_AVM2Movie &owner, const Method &caller, RegisterLoop &result,
                     fvm_detail::vector<size_t> &locals, size_t &budget)
        : movie(owner), method(caller), loop(result), by_local(locals), scan_left(budget),
          store_receiver(NoRegisterValue), inline_locals(0) {}
};

/* EN: Select the declared class of this or a typed formal receiver.
 * RU: Определить объявленный класс this либо типизированного формального параметра. */
size_t register_receiver_class(const FVM_AVM2Movie &movie, const Method &method, size_t receiver);

/* EN: Borrow an ordinary receiver only if it has exactly the predicted class.
 * RU: Заимствовать обычный экземпляр только при точном совпадении класса. */
Instance register_instance(const FVM_AVM2Movie &movie, const FVM_Value &value, size_t klass);

/* EN: Check whether this static binding can use same-domain ordinary member dispatch.
 * RU: Проверить возможность обычного доступа к члену текущего домена по статическому имени. */
bool register_public_binding(const FVM_AVM2Movie &movie, const Property &binding);

/* EN: Define the current scalar word at a local or field home.
 * RU: Определить текущее скалярное значение локальной ячейки или поля. */
size_t register_read(RegisterLowering &state, size_t home);

/* EN: Store a scalar at a local or field home.
 * RU: Записать скаляр в локальную ячейку или поле. */
void register_write(RegisterLowering &state, size_t home, size_t value);

/* EN: Apply a declared scalar conversion within the graph.
 * RU: Выполнить объявленное скалярное преобразование внутри графа. */
size_t register_coerce(RegisterLoop &loop, size_t value, Type type);

/* EN: Test whether the last count operands are scalar values.
 * RU: Проверить, скалярны ли последние count операндов. */
bool register_scalar_operands(const RegisterLowering &state, size_t count);

/* EN: Lower one scalar instruction without accessing fields or invoking another method.
 * RU: Перевести одну скалярную команду без доступа к полям и вызова другого метода. */
bool lower_register_scalar(RegisterLowering &state, const Instruction &ins);

/* EN: Lower a counted call on one borrowed Math receiver and already numeric operands.
 * RU: Перевести вызов Math с заимствованным получателем и готовыми числовыми аргументами. */
bool lower_register_math(RegisterLowering &state, const Instruction &ins);

/* EN: Test whether this is an ordinary public String.charCodeAt call.
 * RU: Проверить, является ли команда обычным открытым вызовом String.charCodeAt. */
bool register_char_call(const FVM_AVM2Movie &movie, const Instruction &ins);

/* EN: Lower one adjacent string read within a single control-flow block.
 * RU: Перевести последовательные команды чтения строки внутри одного базового блока. */
size_t lower_register_text(RegisterLowering &state, const Instruction *operations, size_t available);

/* EN: Record candidate writes for loops with computed keys in [first,last).
 * RU: Запомнить изменяемые слоты циклов с вычисляемыми ключами в [first,last). */
void register_index_inputs(RegisterLowering &state, const Instruction *code, size_t first, size_t last);


/* EN: Consume an indexed read, a pending receiver or a complete store in [pc,limit).
 * RU: Обработать чтение, получателя или готовую запись по индексу в [pc,limit). */
size_t lower_register_index(RegisterLowering &state, const Instruction *code, size_t pc, size_t limit);


/* EN: Allow failure of a moving-key guard only before any writes in a linear body.
 * RU: Разрешать отказ проверки переменного ключа лишь до записей в линейном теле. */
bool register_index_exits(const RegisterLoop &loop);


/* EN: Resolve and lower a verified positional or named field access.
 * RU: Разрешить и перевести проверенный позиционный или именованный доступ к полю. */
bool lower_register_field(RegisterLowering &state, const Instruction &ins);

/* EN: Inline an effect-free virtual callee in the register graph.
 * RU: Встроить виртуальный метод без эффектов в регистровый граф. */
bool lower_register_call(RegisterLowering &state, const Instruction &ins);

/* EN: Lower one ordinary statement or arithmetic instruction inside a loop.
 * RU: Перевести оператор или арифметическую команду внутри цикла. */
bool lower_register_operation(RegisterLowering &state, const Instruction &ins);

/* EN: Consume the numeric inputs of a verified branch, including a fused comparison when possible.
 * RU: Снять числовые операнды проверенного перехода с объединением сравнения, когда это возможно. */
bool lower_register_block(RegisterLowering &state, const Instruction *operations, size_t first, size_t end,
                          bool branch, RegisterCondition &condition);

/* EN: Build a graph of forward blocks. All back edges return to the same loop header.
 * RU: Собрать граф прямых переходов с возвратами к общему заголовку цикла. */
bool lower_register_flow(RegisterLowering &state, const Instruction *operations, size_t first, size_t limit);
}
#endif
#endif
