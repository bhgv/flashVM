/* FlashVM: C embedding API: stack.
 * File: src/capi/stack_c.cpp.
 */

#include "flashvm/function.h"
#include "../core/native_call_guard.hpp"
#include "flashvm/stack.h"
#include "flashvm/auxlib.h"
#include <climits>
#include "flashvm/callable.h"
#include "../core/runtime.hpp"
#include "../core/property_key.hpp"
#include "../gc/common/value_buffer.hpp"
#include <new>
#include <cstring>


/* Define FVM_Stack struct and its representation. */
struct FVM_Stack
{
    FVM_Context *context;
    FVM_GCValueBuffer values; /* [GC:] Owned values and write-time root projection. */
};


/* Compute and return valid. */
static int valid(FVM_Context *c, const FVM_Value *v)
{
    return fvm_validate_value(c, v) == FVM_OK;
}

extern "C"
{ /* Create stack. */


/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
FVM_Result fvm_stack_create(FVM_Context *c, FVM_Stack **out)
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{ /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (!c || !out)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_INVALID_ARGUMENT;
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    *out = new (std::nothrow) FVM_Stack;
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (!*out)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_OUT_OF_MEMORY;
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    (*out)->context = c;
    (*out)->values.track_losses(&c->gc_background.loss_debt, c);
    /* [GC:] Сохраняем корректное состояние сборщика при исключениях. */
    try
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Регистрируем временный стек значений среди корней контекста. */
        c->gc_stacks.push_back(&(*out)->values);
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    /* [GC:] Сохраняем корректное состояние сборщика при исключениях. */
    catch (...)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Удаляем запись или область корней после завершения работы с ней. */
        delete *out;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        *out = 0;
        /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_OUT_OF_MEMORY;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
    return FVM_OK;
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
}
/* Destroy stack. */


/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
void fvm_stack_destroy(FVM_Stack *s)
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{ /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (!s)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return;
    }
    /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
    for (size_t i = 0; i < s->context->gc_stacks.size(); ++i)
    { /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
        if (s->context->gc_stacks[i] == &s->values)
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        { /* [GC:] Регистрируем временный стек значений среди корней контекста. */
            s->context->gc_stacks.erase(s->context->gc_stacks.begin() + i);
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            break;
            /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        }
    }
    /* [GC:] Удаляем запись или область корней после завершения работы с ней. */
    s->values.release_roots();
    delete s;
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
}


/* Compute and return stack size. */
unsigned int fvm_stack_size(const FVM_Stack *s)
{
    return s ? (unsigned int)s->values.size() : 0;
}


/* Read stack. */
FVM_Result fvm_stack_get(const FVM_Stack *s, int index, FVM_Value *out)
{
    long n, pos;
    if (!s || !out || index == 0)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Computation / Вычисление и обновление состояния. */
    n = (long)s->values.size();
    pos = index > 0 ? (long)index - 1 : n + (long)index;
    if (pos < 0 || pos >= n)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = s->values[(size_t)pos];
    return FVM_OK;
}


/* Push stack. */
FVM_Result fvm_stack_push(FVM_Stack *s, const FVM_Value *v)
{
    if (!s || !valid(s->context, v))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        s->values.push_back(*v);
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
    return FVM_OK;
}


/* Pop stack. */
FVM_Result fvm_stack_pop(FVM_Stack *s, unsigned int count)
{
    if (!s || count > s->values.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    while (count--)
    {
        s->values.pop_back();
    }
    return FVM_OK;
}


/* Clear stack. */
FVM_Result fvm_stack_clear(FVM_Stack *s)
{
    if (!s)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_stack_pop(s, (unsigned int)s->values.size());
}


}

#include "stack_calls.inc"
#include "stack_bindings.inc"
#include "stack_values.inc"
