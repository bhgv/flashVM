/* Copyright (c) 2026 bhgv
 * EN: Lower the bounded AVM1 display profile to textual FIR in a private buffer.
 * RU: Понижать ограниченный профиль AVM1 в текст FIR в закрытом буфере.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "viewp.h"
#include "views.h"
#include "emit.h"
#include "backend.h"

static unsigned char fir_text[AVM1_VIEW_FIR_CAPACITY]; /* Private FIR staging buffer. */
static int source_as1;                            /* True when emitting provenance for AS1. */
static size_t used;                               /* Number of staged FIR bytes. */
static int failed;                                /* Sticky host, parser or emission failure. */
static int values;                                /* Next unique SSA value identity. */
static int labels;                                /* Next distinct control-flow label identity. */
static int stack[4096];                           /* Expression values, never VM heap pointers. */
static int depth;                                 /* Number of initialized expression-stack entries. */
static Avm1ViewDiagnostic *active;                /* Borrowed first-error sink for one serialized call. */
extern int view_parser_run(unsigned char *, int); /* Recover generated scanner failures. */
extern void view_parser_reset(void);              /* Reset generated parser diagnostics between calls. */
extern Error_Func Custom_Error;                   /* Executable/library-local generated diagnostic callback. */

/* Append formatted FIR only within the private buffer; exhaustion fails the complete unit. */
static void append(const char *format, ...)
{
    va_list args;
    int count;
    if (failed)
    {
        return;
    }
    va_start(args, format);
    count = vsnprintf((char *)fir_text + used, sizeof(fir_text) - used, format, args);
    va_end(args);
    if (count < 0 || (size_t)count >= sizeof(fir_text) - used)
    {
        failed = 1;
        return;
    }
    used += (size_t)count;
}

/* Copy one already recognized identifier; never truncate a property/global key. */
static int name(char *output)
{
    int index;
    if (S_Len > 253)
    {
        failed = 1;
        return 0;
    }
    for (index = 0; index < S_Len; index++)
    {
        output[index] = (char)S_CurrentCh(S_Pos + index);
    }
    output[index] = 0;
    return 1;
}

/* Push one SSA identity; malformed/error paths never access uninitialized stack entries. */
static void push(int value)
{
    if (depth == 4096)
    {
        failed = 1;
        return;
    }
    stack[depth++] = value;
}

/* Pop one staged SSA identity; generated error recovery is not trusted to preserve arity. */
static int pop(void)
{
    if (!depth)
    {
        failed = 1;
        return 0;
    }
    return stack[--depth];
}


#include "emit_entry.inc"


/* EN: Consume an expression and return its boolean SSA identity.
 * RU: Снять значение выражения и вернуть идентификатор логического SSA. */
static int truth(void)
{
    int value = pop();
    int converted = values++;
    append("    %%v%d: bool = as.to_boolean %%v%d\n", converted, value);
    return converted;
}


/* EN: Consume an expression and branch on the converted AS boolean.
 * RU: Снять значение выражения и выполнить ветвление по логическому значению AS. */
int emit_if(void)
{
    int converted = truth();
    int label = labels++;
    append("    if %%v%d, ^then%d, ^else%d\n^then%d:\n", converted, label, label, label);
    return label;
}


/* EN: Push the negated AS truth value without reevaluating the expression.
 * RU: Поместить на стек отрицание логического значения без повторного вычисления. */
void emit_not(void)
{
    int operand = truth();
    int value = values++;
    append("    %%v%d: bool = bool.not %%v%d\n", value, operand);
    push(value);
}


/* EN: Finish the true arm and open the matching false arm.
 * RU: Завершить истинную ветвь и открыть соответствующую ложную. */
void emit_else(int label)
{
    append("    jump ^merge%d\n^else%d:\n", label, label);
}


/* EN: Finish the false arm and enter the shared continuation.
 * RU: Завершить ложную ветвь и перейти к общему продолжению. */
void emit_merge(int label)
{
    append("    jump ^merge%d\n^merge%d:\n", label, label);
}


/* EN: Open a condition block and return the loop's unique label.
 * RU: Открыть блок условия и вернуть уникальную метку цикла. */
int emit_while(void)
{
    int label = labels++;
    append("    jump ^while%d\n^while%d:\n", label, label);
    return label;
}


/* EN: Consume the condition and enter the body of loop label when truthy.
 * RU: Снять условие и войти в тело цикла label при истинном значении. */
void emit_while_test(int label)
{
    int converted = truth();
    append("    if %%v%d, ^body%d, ^exit%d\n^body%d:\n", converted, label, label, label);
}


/* EN: Close the body at label's back edge and open the false continuation.
 * RU: Замкнуть тело по обратному ребру label и открыть выход по ложному условию. */
void emit_while_end(int label)
{
    append("    jump ^while%d\n^exit%d:\n", label, label);
}

/* EN: Add one captured operand at the head of the FIR argument list, or start it.
 * RU: Добавить захваченный операнд в начало списка аргументов FIR или начать список. */
static int emit_arg(int previous, int operand)
{
    int argument = values++;
    append("    %%v%d: as.args = as.arg %%v%d", argument, operand);
    if (previous >= 0)
    {
        append(", %%v%d", previous);
    }
    append("\n");
    return argument;
}


#include "emit_binding.inc"
#include "emit_lim_types.inc"
#include "emit_target_scan.inc"
#include "emit_asinc.inc"


/* EN: A lone ordinary function installs a root method. If statements follow
 * its body, use the initializer path, which also binds the function. Look
 * through the validated source without consuming scanner tokens.
 * RU: Единственная обычная функция устанавливает метод корня. Если после
 * тела есть операторы, выбрать инициализатор с определением этой функции.
 * Проверенный текст просматривается без чтения токенов. */
int emit_root_method_ahead(void)
{
    if (!emit_word_ahead("function"))
    {
        return 0;
    }
    unsigned braces = 0;
    int quoted = 0;
    long at = next_word_offset(S_NextPos + S_NextLen);
    for (int ch; (ch = S_CurrentCh(at)) != EOF_CHAR; ++at)
    {
        if (quoted && ch == '\\' && S_CurrentCh(at + 1) != EOF_CHAR)
        {
            ++at;
        }
        else if (ch == '"')
        {
            quoted = !quoted;
        }
        else if (!quoted)
        {
            if (ch == '/' && S_CurrentCh(at + 1) == '/')
            {
                at = next_word_offset(at) - 1;
            }
            else if (ch == '{')
            {
                ++braces;
            }
            else if (ch == '}' && braces)
            {
                --braces;
                if (!braces)
                {
                    return S_CurrentCh(next_word_offset(at + 1)) == EOF_CHAR;
                }
            }
        }
    }
    return 0;
}


/* Lower a decimal literal after exact int32 range admission, independent of host long. */
void emit_number(void)
{
    unsigned long number = 0;
    int index;
    int value;
    for (index = 0; index < S_Len; index++)
    {
        unsigned digit = (unsigned)(S_CurrentCh(S_Pos + index) - '0');
        if (number > (2147483647UL - digit) / 10)
        {
            failed = 1;
            return;
        }
        number = number * 10 + digit;
    }
    value = values++;
    append("    %%v%d: i32 = const.i32 %lu\n", value, number);
    push(value);
}

/* EN: Copy validated token quoting into FIR within its literal capacity.
 * RU: Скопировать проверенный строковый токен в пределах размера литерала FIR. */
void emit_string(void)
{
    char literal[258];
    int index;
    int value;
    if (S_Len > 257)
    {
        failed = 1;
        return;
    }
    for (index = 0; index < S_Len; index++)
    {
        literal[index] = (char)S_CurrentCh(S_Pos + index);
    }
    literal[index] = 0;
    value = values++;
    append("    %%v%d: string = const.string %s\n", value, literal);
    push(value);
}

/* EN: Capture the method key in the caller's buffer before parsing its argument.
 * RU: Сохранить имя метода в буфере вызывающего кода до разбора аргумента. */
void emit_method_name(char key[256])
{
    name(key);
}

/* EN: Capture zero to eight operands and one receiver in source evaluation order.
 * RU: Захватить от нуля до восьми аргументов и получателя в порядке исходника. */
void emit_method_call(const char *key, int argc)
{
    int arguments[8];
    int list = -1;
    int receiver, value, i;
    if (argc > (int)(sizeof(arguments) / sizeof(arguments[0])))
    {
        failed = 1;
        return;
    }
    for (i = argc; i > 0; --i)
    {
        arguments[i - 1] = pop();
    }
    receiver = pop();
    if (argc > 1)
    {
        for (i = 0; i < argc; ++i)
        {
            list = emit_arg(list, arguments[i]);
        }
    }
    value = values++;
    if (list >= 0)
    {
        append("    %%v%d: any = as.member_call_args %%v%d, \"%s\", %%v%d\n", value, receiver, key, list);
    }
    else
    {
        append("    %%v%d: any = as.member_call %%v%d, \"%s\"", value, receiver, key);
        if (argc == 1)
        {
            append(", %%v%d", arguments[0]);
        }
        append("\n");
    }
    push(value);
}


/* EN: Emit construction with a captured constructor and up to eight ordered arguments.
 * RU: Выдать создание экземпляра с захваченным конструктором и максимум восемью аргументами. */
void emit_construct(unsigned count)
{
    int arguments[8];
    int list = -1;
    if (count > sizeof(arguments) / sizeof(arguments[0]))
    {
        failed = 1;
        return;
    }
    for (unsigned index = count; index > 0; --index)
    {
        arguments[index - 1] = pop();
    }
    int constructor = pop();
    for (unsigned index = 0; index < count; ++index)
    {
        list = emit_arg(list, arguments[index]);
    }
    int value = values++;
    append("    %%v%d: any = as.construct %%v%d", value, constructor);
    if (list >= 0)
    {
        append(", %%v%d", list);
    }
    append("\n");
    push(value);
}

/* Emit a literal bool SSA value; no numeric/target encoding occurs in the frontend. */
void emit_boolean(int truth)
{
    int value = values++;
    append("    %%v%d: bool = const.bool %s\n", value, truth ? "true" : "false");
    push(value);
}

/* Preserve AS coercion: Add2 is dynamic, other arithmetic explicitly converts both operands. */
void emit_binary(int operation)
{
    static const char *const operations[] = {"as.add", "f64.sub", "f64.mul", "f64.div", "as.mod",
        "as.bitand", "as.bitor", "as.bitxor", "as.shl", "as.shr", "as.ushr"};
    int right = pop();
    int left = pop();
    if (operation >= AS2_SUB && operation <= AS2_DIV)
    {
        int converted_left = values++;
        int converted_right = values++;
        append("    %%v%d: f64 = as.to_number %%v%d\n", converted_left, left);
        append("    %%v%d: f64 = as.to_number %%v%d\n", converted_right, right);
        left = converted_left;
        right = converted_right;
    }
    const int value = values++;
    append("    %%v%d: %s = %s %%v%d, %%v%d\n", value, operation == AS2_ADD ? "any" : "f64",
           operations[operation], left, right);
    push(value);
}


/* EN: Combine the captured old value and evaluated RHS, then write once.
 * RU: Объединить сохранённое прежнее значение с вычисленной правой частью и записать один раз. */
void emit_assign(const As2Target *target, int operation, int before)
{
    int after = pop();
    if (operation != AS2_SET)
    {
        push(before);
        push(after);
        emit_binary(operation);
        after = pop();
    }
    store_target(target, after);
    push(after);
}


/* EN: Convert once before updating. A postfix expression returns the old Number.
 * RU: Преобразовать один раз перед изменением. Суффикс возвращает прежнее число. */
void emit_update(const As2Target *target, int increment, int postfix)
{
    const int operand = emit_target_read(target);
    const int before = values++;
    const int one = values++;
    const int after = values++;
    append("    %%v%d: f64 = as.to_number %%v%d\n    %%v%d: f64 = const.f64 1.0\n", before, operand, one);
    append("    %%v%d: f64 = f64.%s %%v%d, %%v%d\n", after, increment ? "add" : "sub", before, one);
    store_target(target, after);
    push(postfix ? before : after);
}

/* Record the first generated syntax/profile failure, copying only scalar source coordinates. */
static void diagnostic_callback(int code, int line, int column, long position)
{
    if (active && !failed)
    {
        active->code = code;
        active->line = line;
        active->column = column;
        active->offset = position;
    }
    failed = 1;
}

/* EN: Lower bytes/size from the dialect selected by as1. Publish output/written
 * only if the generated FIR fits capacity. Retain no caller buffer. Set the
 * optional diagnostic on profile errors. Calls use shared, serialized state.
 * RU: Понизить bytes/size с диалектом as1. Заполнить output/written, только если
 * FIR помещается в capacity. Не удерживать буферы. Ошибку профиля записать в
 * необязательный diagnostic. Вызовы используют общий сериализованный контекст. */
int avm1_view_emit(int as1, const void *bytes, size_t size, unsigned char *output,
                   size_t capacity, size_t *written, Avm1ViewDiagnostic *diagnostic)
{
    unsigned char source[AVM1_VIEW_SOURCE_MAX + 1];
    const unsigned char *input = bytes;
    size_t index;
    /* EN: Use CR/LF boundaries consistently when parsing line comments.
     * RU: Однозначно разделять комментарии и инструкции по границам CR/LF. */
    for (index = 0; index + 2 < size; index++)
    {
        if (input[index] == 0xe2 && input[index + 1] == 0x80 &&
            (input[index + 2] == 0xa8 || input[index + 2] == 0xa9))
        {
            return 0;
        }
    }
    memcpy(source, bytes, size);
    /* A synthetic final newline closes an ordinary EOF line comment. */
    source[size++] = '\n';
    source_as1 = as1;
    used = 0;
    values = 0;
    labels = 0;
    depth = 0;
    failed = 0;
    detached_method = 0;
    asinc_locals_count = 0;
    capture_count = 0;
    inline_body = 0;
    inline_depth = 0;
    next_worker = 0;
    worker_used = 0;
    worker_count = 0;
    limbo_adts_count = 0;
    limbo_adt = NULL;
    limbo_pick = NULL;
    active = diagnostic;
    Custom_Error = diagnostic_callback;
    view_parser_reset();
    if (!view_parser_run(source, (int)size))
    {
        failed = 1;
    }
    Custom_Error = NULL;
    active = NULL;
    append("}\n");
    emit_inline_metadata(0);
    if (failed || depth || !Successful() || used > capacity)
    {
        return 0;
    }
    memcpy(output, fir_text, used);
    *written = used;
    return 1;
}
