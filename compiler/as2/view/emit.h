/* Copyright (c) 2026 bhgv
 * EN: Parser actions and assignment target kinds for AS2 FIR lowering.
 * RU: Действия парсера и виды целей присваивания при понижении AS2 в FIR.
 */
#ifndef AS2_VIEW_EMIT_H
#define AS2_VIEW_EMIT_H
#include <stddef.h>

#define AS2_TARGET_GLOBAL 0  /* No member suffix on the assignment target. */
#define AS2_TARGET_NAMED 1   /* A literal name following a dot. */
#define AS2_TARGET_KEY 2     /* A captured key from the expression stack. */


/* EN: Save one assignment or update target across computed keys and nested expressions.
 * RU: Сохранить цель присваивания или изменения при вычислении ключей и вложенных выражений. */
typedef struct As2Target
{
    char name[256];     /* Identifier of the binding or of the last named member. */
    int kind;           /* Binding, named member or computed member. */
    int local;          /* Define a local in the current activation. */
    int receiver;       /* Evaluated receiver identity, if this is a member. */
    int key;            /* Evaluated key identity, if this is a computed member. */
} As2Target;


/* EN: Select AS binary coercions and the corresponding FIR operations.
 * RU: Выбрать преобразования AS и соответствующие команды FIR. */
enum As2Operator
{
    AS2_SET = -1, /* Plain assignment, with no read of its prior value. */
    AS2_ADD,      /* Dynamic Add2, including string concatenation. */
    AS2_SUB,      /* Numeric subtraction. */
    AS2_MUL,      /* Numeric multiplication. */
    AS2_DIV,      /* Numeric division. */
    AS2_MOD,      /* Numeric remainder. */
    AS2_AND,      /* Signed 32-bit bitwise AND. */
    AS2_OR,       /* Signed 32-bit bitwise OR. */
    AS2_XOR,      /* Signed 32-bit bitwise XOR. */
    AS2_SHL,      /* Left shift, using five low count bits. */
    AS2_SHR,      /* Sign-extending right shift. */
    AS2_USHR      /* Zero-filling right shift. */
};

/* EN/RU: Mark a regular initializer / Начать обычный инициализатор. */
void emit_initializer(void);

/* EN/RU: Mark a source statement / пометить оператор исходника. */
void emit_debug_line(int consumed);

/* EN: Peek whether the unit contains just one named root method.
 * RU: Проверить, содержит ли модуль только один именованный метод корня. */
int emit_root_method_ahead(void);
/* EN/RU: Validate the callback name and mark a frame handler / Начать обработчик кадра. */
void emit_frame_handler(void);
#define AS2_INLINE_ASINC 0    /* Wrap a detached function without starting it. */
#define AS2_INLINE_BLOCK 1    /* Start a worker block and return its task. */
#define AS2_INLINE_FUNCTION 2 /* Preserve an ordinary lexical callback. */
#define AS2_CALL_TRACE 2      /* Lower the built-in trace call to an AVM1 Trace effect. */

/* EN/RU: Return 1 for a block, 2/3 for named/anonymous definitions, 4 for a call. */
int emit_asinc_ahead(void);
void emit_asinc_call_begin(const char *key);
void emit_inline_begin(int mode);
void emit_inline_end(void);
void emit_inline_assign(const char *key);
void emit_discard(void);
int emit_observer_ahead(void);
void emit_observer_begin(void);
int emit_call_begin(const char *key);
void emit_call_end(const char *key, unsigned count, int callable);
/* EN/RU: Capture one formal name. / Захватить имя формального параметра. */
void emit_parameter(void);
/* EN/RU: Emit method entry with its formal names. / Выдать вход метода с именами параметров. */
void emit_frame_body(void);
/* EN/RU: Consume the explicit return expression. / Снять итоговое выражение return. */
void emit_value_return(void);
/* EN/RU: Finish a path without a value. / Завершить путь без значения. */
void emit_void_return(void);
/* EN/RU: Emit a branch and return its label index / Выдать ветвление и вернуть номер метки. */
int emit_if(void);
/* EN/RU: Close the true arm and enter the false arm / Перейти с истинной ветви на ложную. */
void emit_else(int label);
/* EN/RU: Close the false arm and enter the merge / Завершить ложную ветвь и выдать слияние. */
void emit_merge(int label);
/* EN/RU: Open a condition block and return its label / Открыть блок условия и вернуть метку. */
int emit_while(void);
/* EN/RU: Enter the loop body on a truthy condition / Войти в тело при истинном условии. */
void emit_while_test(int label);
/* EN/RU: Return to the condition and open the exit / Вернуться к условию и открыть выход. */
void emit_while_end(int label);
/* EN/RU: Capture the source binding / Захватить исходную привязку. */
void emit_target(As2Target *target, int local);
/* EN/RU: Resolve the current target as a receiver / Разрешить текущую цель как владельца. */
void emit_target_receiver(As2Target *target);
/* EN/RU: Set a literal or evaluated member key / Сохранить буквальный или вычисленный ключ. */
void emit_target_key(As2Target *target, int computed);
/* EN/RU: Read a captured target once / Прочитать захваченную цель один раз. */
int emit_target_read(const As2Target *target);
/* EN/RU: Admit an assignment or suffix update without consuming tokens / Найти присваивание или суффикс. */
int emit_target_ahead(int postfix);
/* EN/RU: Detect a prefix update / Найти префиксное изменение. */
int emit_update_prefix_ahead(void);

/* EN: Push the namespace before compiling an anonymous slot's initial value.
 * RU: Поместить пространство имён перед компиляцией значения приватного слота. */
void emit_ref_literal_begin(void);

/* EN: Push the namespace and the named owner for a reference capture.
 * RU: Поместить пространство каналов и именованного владельца для захвата ссылки. */
void emit_ref_owner(const char *binding);

/* EN/RU: Stage delete and its receiver. / Подготовить удаление и владельца. */
void emit_delete_owner(const char *binding);

/* EN: Push namespace, owner and literal key. member selects dot or root syntax.
 * RU: Поместить пространство, владельца и ключ-литерал. member выбирает точку или корень. */
void emit_ref_named(const char *binding);

/* EN/RU: Emit a literal ref key. / Выдать буквальный ключ ref. */
void emit_ref_key(void);

/* EN: Test whether the next token begins contextual ref syntax without consuming it.
 * RU: Проверить начало контекстного ref без чтения токена. */
int emit_ref_ahead(void);

/* EN: Consume the owner and evaluated key, then push the result of reading the member.
 * RU: Снять владельца и вычисленный ключ, затем поместить результат чтения поля. */
void emit_member_read(void);

/* EN: Read a literal key on the owner already on the expression stack.
 * RU: Прочитать ключ-литерал у владельца на стеке выражений. */
void emit_named_read(const char *key);
/* Emit a checked int32 constant from the current token, then push its SSA identity. */
void emit_number(void);
/* Emit the current bounded string token as a FIR literal. */
void emit_string(void);
/* Capture the current method name in the parser's caller-owned buffer. */
void emit_method_name(char key[256]);
/* Replace the receiver and its optional argument with the observable call result. */
void emit_method_call(const char *key, int argc);
/* EN: Construct the captured value using count staged arguments.
 * RU: Вызвать захваченный конструктор с count подготовленными аргументами. */
void emit_construct(unsigned count);
/* Emit a literal boolean constant, then push its SSA identity. */
void emit_boolean(int value);
/* EN/RU: Negate AS truthiness / Инвертировать логическое значение AS. */
void emit_not(void);

/* EN: Emit short-circuit operand selection and dynamic AVM1 comparisons.
 * RU: Сформировать выбор операнда с сокращённым вычислением и сравнения AVM1. */
int emit_logic_begin(int disjunction, int *cell);
void emit_logic_end(int label, int cell);
int emit_relation_kind(void);
void emit_relation(int operation);
/* Combine the two expression operands: 0 AS addition; 1/2/3 numeric sub/mul/div. */
void emit_binary(int operation);
/* EN/RU: Store the RHS or a compound result, retaining its expression value / Записать значение присваивания. */
void emit_assign(const As2Target *target, int operation, int before);
/* EN/RU: Store a numeric increment/decrement and return old or new value / Записать ++/-- и вернуть значение. */
void emit_update(const As2Target *target, int increment, int postfix);

#define AS2_LIMBO_SHAPE_BYTES 46U /* One type before a channel's outer parentheses. */


/* EN: One compiler-owned encoded type without a surrounding argument list.
 * RU: Один закодированный тип без внешнего списка аргументов. */
typedef struct As2LimboType
{
    char bytes[AS2_LIMBO_SHAPE_BYTES + 1]; /* Counted and NUL-terminated shape. */
    size_t size;                         /* Initialized bytes excluding the NUL. */
} As2LimboType;

/* EN/RU: Look at the next word or punctuation / Посмотреть следующее слово или знак. */
int emit_word_ahead(const char *word);
int emit_type_ahead(void);
int emit_adt_ahead(void);

/* EN/RU: Emit nil, grouping, tuple and cons chain / Записать nil, группу, кортеж или цепочку ::. */
void emit_nil(void);
void emit_tuple(unsigned count);
/* EN/RU: Build a dense Array, including empty. / Создать плотный Array, в том числе пустой. */
void emit_array(unsigned count);
void emit_cons(unsigned count);
void emit_read_binding(const char *key);
/* EN/RU: Table literal parsing and emission. / Разбор и генерация литерала Table. */
int emit_table_ahead(void);
int emit_const_key_ahead(void);
void emit_table_start(int readonly);
void emit_table_name(void);
void emit_table_end(unsigned count);

/* EN/RU: Construct and emit one checked wire type / Построить и записать проверенный тип. */
void emit_type_char(As2LimboType *type, char token);
void emit_type_name(As2LimboType *type, const char *key, const char *variant, int reference);
void emit_type_prefix(As2LimboType *type);
void emit_type_of(void);
void emit_type_literal(const As2LimboType *type);

/* EN/RU: Record and apply ADT fields / Записать и применить поля ADT. */
void emit_adt_begin(void);
void emit_adt_field(void);
void emit_adt_field_type(const As2LimboType *type);
void emit_adt_pick(void);
void emit_adt_case_begin(void);
void emit_adt_case_end(void);
void emit_adt_end(void);
void emit_adt_construct(const char *key, unsigned count);
int emit_adt_conversion_ahead(const char *key);
void emit_adt_member(const char *key, const char *member, const char *operation, unsigned count);
#endif
