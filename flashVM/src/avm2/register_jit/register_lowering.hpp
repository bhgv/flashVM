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
struct ClassMember;

/* EN: An operand refers to an SSA value or a receiver retained by rooted locals.
 * RU: Операнд указывает на значение SSA или получателя из удерживаемых слотов. */
struct RegisterOperand
{
    size_t word;     /* Index in the virtual scalar values, or NoRegisterValue. */
    size_t receiver; /* Invariant root local, selector key, or NoRegisterValue. */
    size_t selector; /* SSA ordinal for a copied receiver, or NoRegisterValue for an invariant root. */
    bool text;      /* The reference denotes a String, subject to entry checks. */

    /* EN: Make a scalar stack operand. / RU: Создать скалярный операнд стека. */
    RegisterOperand(size_t value = NoRegisterValue)
        : word(value), receiver(NoRegisterValue), selector(NoRegisterValue), text(false) {}
};

/* EN: Track an inlined method's symbolic locals and cumulative frame costs.
 * RU: Хранить символьные слоты встроенного метода и затраты всей цепочки кадров. */
struct RegisterInlineFrame
{
    const Method &method; /* Callee and its lexical owner. */
    RegisterInlineFrame *parent; /* Borrowed parent during lowering. */
    fvm_detail::vector<RegisterOperand> locals; /* Values owned by this compile-time frame. */
    fvm_detail::vector<size_t> homes; /* Scratch homes for locals written in a branching callee. */
    bool routed; /* Charge this frame with internal work instructions. */
    size_t bytes; /* Logical frame memory through this call. */
    size_t depth; /* Call depth relative to the real activation. */
    const fvm_detail::vector<RegisterOperand> *caller_operands; /* Saved prefix of the caller's stack. */
    size_t call_pc;     /* Current call inside a resumable wrapper. */
    size_t call_end;    /* Exclusive end of this frame's already charged block. */
    size_t work_cell;   /* One-based own-work cell for a branched frame, or zero. */
    bool discard_result; /* This frame's caller discards the result. */


    /* EN: Prepare isolated locals and account for the original frame and its callers.
     * RU: Подготовить отдельные слоты и учесть оригинальный кадр вместе с вызывающими. */
    RegisterInlineFrame(const Method &callee, RegisterInlineFrame *caller, bool branching)
        : method(callee), parent(caller), locals(callee.locals),
          routed(branching || (caller && caller->routed)),
          bytes((caller ? caller->bytes : 0) + sizeof(Activation) +
                (callee.locals + callee.stack + callee.scopes) * sizeof(FVM_Value)),
          depth(caller ? caller->depth + 1 : 1), caller_operands(0), call_pc(NoRegisterValue),
          call_end(0), work_cell(0), discard_result(false)
    {
    }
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


/* EN: Hash the verified access signature for a field guard.
 * RU: Хешировать параметры доступа для проверки поля. */
unsigned long hash_key(const RegisterFieldUse &use);


/* EN: Hash the guarded dispatch signature. / RU: Хешировать параметры проверки вызова. */
unsigned long hash_key(const RegisterCall &call);

/* [GC:] EN: A typed receiver copied from a parameter that is never reassigned.
 * RU: Типизированный получатель из неизменяемого параметра. */
struct RegisterIndexAlias
{
    size_t root;  /* Parameter ordinal in the rooted activation. */
    size_t block; /* The copy must dominate each indexed use. */
};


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
    fvm_detail::map<RegisterFieldUse, bool> used_fields; /* Deduplicated entry checks by operand. */
    fvm_detail::map<RegisterCall, bool> used_calls; /* Deduplicated dispatch checks. */
    fvm_detail::map<RegisterFieldKey, size_t> by_field; /* Canonical home by receiver and slot. */
    fvm_detail::map<size_t, size_t> by_length; /* UTF-16 length home for each invariant string local. */
    fvm_detail::map<size_t, size_t> by_text; /* ASCII argument record for each rooted string local. */
    fvm_detail::map<size_t, bool> changed; /* Assigned locals. True means several definitions. */
    fvm_detail::map<size_t, RegisterIndexAlias> aliases; /* Single-assignment copies of container parameters. */
    fvm_detail::map<size_t, fvm_detail::vector<size_t> > receiver_choices; /* Possible roots by copied local or inline result. */
    fvm_detail::map<size_t, size_t> computed; /* Receiver PC to getproperty for pure computed keys. */
    size_t store_receiver; /* First instruction of a computed store loop, if any. */
    RegisterInlineFrame *frame; /* Innermost inlined frame, or null in the real method. */
    const unsigned char *forward_receivers; /* Receiver loads in a pure forward caller region, or null. */
    size_t forward_first; /* ABC index corresponding to forward_receivers[0]. */
    const RegisterClassVersion *specialization; /* Optional exact entry classes of invariant roots. */
    size_t suspend_call; /* Caller ABC position of a call eligible for an inline exit. */

    /* EN: Start a candidate with reusable local lookup and analysis budget.
     * RU: Начать разбор участка с общим поиском локальных мест и бюджетом анализа. */
    RegisterLowering(const FVM_AVM2Movie &owner, const Method &caller, RegisterLoop &result,
                     fvm_detail::vector<size_t> &locals, size_t &budget)
        : movie(owner), method(caller), loop(result), by_local(locals), scan_left(budget),
          store_receiver(NoRegisterValue), frame(0), forward_receivers(0), forward_first(0), specialization(0),
          suspend_call(NoRegisterValue) {}
};

/* EN: Select the declared class of this or a typed formal receiver.
 * RU: Определить объявленный класс this либо типизированного формального параметра. */
size_t register_receiver_class(const FVM_AVM2Movie &movie, const Method &method, size_t receiver);


/* EN: Resolve a member using the class checked by this leaf.
 * RU: Разрешить член по классу, проверяемому текущим машинным участком. */
size_t register_member_class(const RegisterLowering &state, size_t root);


/* [GC:] EN: Record candidate copies from class-compatible entry roots in a sliced graph.
 * RU: Записать возможные копии из совместимых входных корней в графе с порциями. */
void register_receiver_inputs(RegisterLowering &state, const Instruction *code, size_t first, size_t limit);


/* [GC:] EN: Lower a read or a write of a known receiver home to an ordinal transfer.
 * RU: Перевести чтение или запись известного слота получателя в перенос номера корня. */
bool lower_receiver_local(RegisterLowering &state, const Instruction &ins);

/* [GC:] EN: Borrow ordinary instance storage or verified display slot storage in this movie.
 * RU: Заимствовать обычное хранилище экземпляра или проверенные ячейки объекта сцены этого фильма. */
Instance register_instance(const FVM_AVM2Movie &movie, const FVM_Value &value, size_t klass);

/* EN: Check whether this static binding can use same-domain ordinary member dispatch.
 * RU: Проверить возможность обычного доступа к члену текущего домена по статическому имени. */
bool register_public_binding(const FVM_AVM2Movie &movie, const Property &binding);

/* EN: Resolve an exact ordinary public declaration, with the original lexical context.
 * RU: Найти точное открытое объявление с исходной лексической областью. */
const ClassMember *register_public_member(const FVM_AVM2Movie &movie, size_t klass, size_t lexical,
                                          size_t property, bool write);


/* EN: Give possibly aliased field homes direct access to their common storage.
 * RU: Дать полям с возможными совпадающими ссылками прямой доступ к общему хранилищу. */
void prepare_register_fields(RegisterLoop &loop);


/* EN: Define the current scalar word at a local or field home.
 * RU: Определить текущее скалярное значение локальной ячейки или поля. */
size_t register_read(RegisterLowering &state, size_t home);

/* EN: Store a scalar at a local or field home.
 * RU: Записать скаляр в локальную ячейку или поле. */
void register_write(RegisterLowering &state, size_t home, size_t value);

/* EN: Lower a String operation on an operand borrowed from a real local.
 * RU: Перевести операцию String над значением из реального локального слота. */
bool lower_borrowed_text(RegisterLowering &state, const Instruction &ins);


/* EN: Apply a source-preserving reference coercion or a numeric coercion.
 * RU: Выполнить сохраняющее ссылку либо числовое приведение. */
bool coerce_register_operand(RegisterLowering &state, RegisterOperand &operand, Type type, size_t klass);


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


/* EN: Classify a pure operand opcode for checked indexed expressions.
 * RU: Определить чистую команду операнда проверяемого индексного выражения. */
bool register_index_operand(Opcode opcode);


/* EN: Consume a checked access in [pc,limit). replay starts a pure expression
 * with an empty stack. Return zero on no match or NoRegisterValue to reject.
 * RU: Обработать индекс в [pc,limit). replay начинает чистое выражение
 * с пустым стеком. Вернуть ноль без совпадения или NoRegisterValue при отказе. */
size_t lower_register_index(RegisterLowering &state, const Instruction *code, size_t pc, size_t limit, size_t replay);


/* EN: Allow failure of a moving-key guard only before any writes in a linear body.
 * RU: Разрешать отказ проверки переменного ключа лишь до записей в линейном теле. */
bool register_index_exits(const RegisterLoop &loop);


/* EN: Resolve and lower a verified positional or named field access.
 * RU: Разрешить и перевести проверенный позиционный или именованный доступ к полю. */
bool lower_register_field(RegisterLowering &state, const Instruction &ins);

/* EN: Inline an effect-free virtual callee in the register graph.
 * RU: Встроить виртуальный метод без эффектов в регистровый граф. */
bool lower_register_call(RegisterLowering &state, const Instruction &ins);

/* EN: Prepare a predicate, removing a compare folded into the branch from the body range.
 * RU: Подготовить условие, исключив из тела сравнение, объединённое с переходом. */
bool prepare_register_branch(const Instruction *code, size_t first, size_t end,
                             size_t &body_end, RegisterCondition &condition);


/* EN: Normalize a branch and its optional preceding comparison.
 * RU: Свести переход и необязательное предшествующее сравнение к одному условию. */
bool prepare_register_predicate(Opcode opcode, Opcode previous, RegisterCondition &condition, bool &fused);


/* EN: Fill the predicate from the complete numeric operand suffix.
 * RU: Заполнить условие из полного набора числовых операндов. */
bool take_register_branch(RegisterLowering &state, RegisterCondition &condition, bool preserve_stack = false);


/* EN: Create scratch storage for a conditional callee's scalar current value.
 * RU: Создать временную ячейку текущего числового значения условного метода. */
size_t register_inline_home(RegisterLoop &loop);


/* [GC:] EN: Join one scalar or rooted result at a shared inline exit.
 * RU: Объединить скалярный или удерживаемый результат на общем встроенном выходе. */
bool join_register_result(RegisterLowering &state, const RegisterOperand &value, size_t &home, RegisterOperand &output);


/* EN: Read the joined result after all incoming machine edges have been emitted.
 * RU: Прочитать общий результат после выпуска всех входящих машинных рёбер. */
void read_register_result(RegisterLowering &state, size_t home, RegisterOperand &output);


/* EN: Emit an inline control instruction, with a work count, label or condition index.
 * RU: Добавить команду управления с объёмом работы, меткой либо номером условия. */
void register_inline_control(RegisterLoop &loop, RegisterOpcode opcode, size_t operand,
                             size_t left = NoRegisterValue, size_t right = NoRegisterValue);


/* EN: Emit an inline branch and keep its condition operands live through that edge.
 * RU: Выпустить встроенный переход и сохранить операнды условия до его исполнения. */
void register_inline_branch(RegisterLoop &loop, const RegisterCondition &condition, size_t target);


/* EN: Skip one inline alternative when the selector names a different root.
 * RU: Пропустить встроенную ветвь, если селектор указывает другой корень. */
void register_inline_receiver_guard(RegisterLoop &loop, size_t selector, size_t root, size_t skip);


/* EN: Translate an inlined method with bounded control flow and merge its returns.
 * RU: Перевести встроенный метод с ограниченным потоком и объединить его возвраты. */
bool lower_inline_graph(RegisterLowering &state, const Instruction *code, size_t start,
                        const fvm_detail::vector<RegisterOperand> &operands, bool discard, size_t wrapper_calls,
                        RegisterOperand &result);


/* EN: Identify operations that can enter another guest method inside a wrapper.
 * RU: Выделить операции обёртки, способные войти в другой гостевой метод. */
inline bool register_wrapper_call(Opcode opcode)
{
    return opcode == CallPropVoid || opcode == CallProperty || opcode == GetProperty;
}


/* EN: Lower one ordinary statement or arithmetic instruction inside a loop.
 * RU: Перевести оператор или арифметическую команду внутри цикла. */
bool lower_register_operation(RegisterLowering &state, const Instruction &ins);

/* EN: Lower [first,end), using an Int32 form at the proved induction step, if
 * present. Consume the branch or terminal return operands when requested.
 * RU: Перевести [first,end), используя Int32 для доказанного шага, если он
 * задан. Снять операнды перехода или заключительного возврата по запросу. */
bool lower_register_block(RegisterLowering &state, const Instruction *operations, size_t first, size_t end,
                          bool branch, RegisterCondition &condition, Opcode terminal = Nop,
                          size_t step = NoRegisterValue, bool preserve_stack = false);


/* [GC:] EN: Compile a loop at first over depth existing operands. A set bit
 * in aliases borrows rooted local zero and a clear bit consumes a Number.
 * Emit a child owned by parent, within code_left, or leave parent unchanged.
 * RU: Собрать цикл first с depth готовыми операндами. Бит aliases обозначает
 * ссылку из корня 0, сброшенный бит обозначает число. Выпустить дочерний код
 * в parent в пределах code_left либо оставить parent без изменений. */
void compile_register_stack(const FVM_AVM2Movie &movie, const Method &method, const Instruction *operations,
                            FVM_JitCode &parent, size_t first, size_t depth, unsigned int aliases, size_t code_left);


/* EN: Lower a numeric or bare return into the current method's result cell.
 * RU: Перевести числовой или пустой возврат в ячейку результата текущего метода. */
bool lower_register_return(RegisterLowering &state, Opcode terminal);

/* EN: Check that the bound receivers and text inputs remain stable over the entire region.
 * RU: Проверить неизменность получателей и строковых входов на всём участке. */
bool stable_register_inputs(const RegisterLowering &state);


/* EN: Clear only the local lookup entries used by loop before the next candidate.
 * RU: Очистить использованные участком loop ячейки поиска перед следующим участком. */
void reset_register_locals(const RegisterLoop &loop, fvm_detail::vector<size_t> &by_local);


/* EN: Emit and own one checked native region, using the parent's remaining budgets.
 * RU: Выпустить проверенный машинный участок в пределах оставшихся бюджетов родителя. */
void emit_register_region(RegisterLowering &state, FVM_JitCode &parent, RegisterLoopGate &gate,
                          size_t first, size_t exit, size_t &available_actions, size_t &code_left);


/* EN: Lower the scalar inputs of the verified stored predicate at code.
 * The supplied opcode selects which Boolean value takes the machine branch.
 * RU: Перевести операнды проверенного условия в code. opcode задаёт булево
 * значение, при котором выполняется машинный переход. */
bool lower_stored_predicate(RegisterLowering &state, const Instruction *code, Opcode opcode, RegisterBlock &block);


/* EN: Build a graph over [first, limit). Back edges return to first. If
 * stored_predicate is set, the first block ends with the verified six-command
 * comparison, store, reload and branch. Its local cannot be reused in the graph.
 * explicit_arms admits a stored predicate, a bypass and two numeric arms
 * with independently guarded writes.
 * RU: Построить граф на [first, limit) с обратными переходами к first.
 * При stored_predicate первый блок завершает проверенное условие из шести
 * команд. Локальную переменную условия нельзя повторно использовать в графе.
 * explicit_arms допускает условие, обход и две числовые ветви с отдельной
 * проверкой записей. */
bool lower_register_flow(RegisterLowering &state, const Instruction *operations, size_t first, size_t limit,
                         bool stored_predicate = false, bool explicit_arms = false);
}
#endif
#endif
