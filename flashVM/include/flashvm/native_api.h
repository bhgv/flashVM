/* Copyright (c) 2026 bhgv
 * EN: Versioned, process-local access to the already implemented native C APIs.
 * RU: Версионированный локальный доступ к уже реализованным нативным C API.
 */
#ifndef FLASHVM_NATIVE_API_H
#define FLASHVM_NATIVE_API_H
#include "auxlib.h"
#include "function.h"
#include "gc.h"
#include "gc_roots.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_NATIVE_API_VERSION_1 1UL /* Fixed v1 layout / Фиксированная разметка v1. */


/* EN: One fixed, copied function table for trusted in-process C extensions.
 * Each member follows the original API contract: context ownership, counted
 * input, roots and callback thread restrictions are unchanged. Function
 * addresses are valid only while the host library remains loaded.
 * RU: Фиксированная копируемая таблица для доверенных локальных C-расширений.
 * Каждый член сохраняет исходный договор API: владение контекстом, длины,
 * корни и ограничения потока callback. Адреса действуют, пока загружена библиотека. */
typedef struct FVM_NativeApiV1
{
    size_t struct_size;       /* Exact sizeof(FVM_NativeApiV1) / Точный размер. */
    unsigned long version;   /* Table version / Версия таблицы. */
    unsigned long core_abi;  /* FVM ABI version / Версия ABI ядра. */

    void (*value_undefined)(FVM_Value *);                /* Initialize undefined / Инициализировать undefined. */
    void (*value_number)(FVM_Value *, double);           /* Initialize Number / Инициализировать Number. */
    void (*value_boolean)(FVM_Value *, int);             /* Initialize Boolean / Инициализировать Boolean. */
    FVM_Result (*value_string_bytes)(FVM_Value *, const char *, size_t); /* Borrow counted text / Заимствовать строку. */

    FVM_Result (*object_create)(FVM_Context *, FVM_Object **); /* Create same-context object / Создать объект. */
    FVM_Result (*object_get_bytes)(FVM_Context *, FVM_Object *, const char *, size_t, FVM_Value *); /* Read member / Читать член. */
    FVM_Result (*object_set_bytes)(FVM_Context *, FVM_Object *, const char *, size_t, const FVM_Value *); /* Write member / Записать член. */
    FVM_Result (*get_global_bytes)(FVM_Context *, const char *, size_t, FVM_Value *); /* Read global / Читать глобальное. */
    FVM_Result (*set_global_bytes)(FVM_Context *, const char *, size_t, const FVM_Value *); /* Set global / Записать глобальное. */

    FVM_Result (*register_function_rooted_bytes)(FVM_Context *, const char *, size_t, FVM_NativeFunction, void *, FVM_Object *); /* Register native / Регистрация. */
    FVM_Result (*call_bytes)(FVM_Context *, const char *, size_t, unsigned int, const FVM_Value *, FVM_Value *); /* Call name / Вызов имени. */
    FVM_Result (*function_create_native)(FVM_Context *, FVM_NativeFunction, void *, FVM_Object *, FVM_Object **); /* First-class function / Функция-объект. */
    FVM_Result (*function_invoke)(FVM_Context *, FVM_Object *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *); /* Invoke function / Вызов функции. */

    FVM_Result (*gc_pin)(FVM_Context *, FVM_Object *);      /* Retain object / Удержать объект. */
    FVM_Result (*gc_unpin)(FVM_Context *, FVM_Object *);    /* Release object root / Снять корень. */
    FVM_Result (*gc_roots_begin)(FVM_Context *, FVM_GCRootScope **); /* Open scope / Открыть область корней. */
    FVM_Result (*gc_roots_add)(FVM_GCRootScope *, const FVM_Value *); /* Copy root / Добавить копию корня. */
    FVM_Result (*gc_roots_end)(FVM_GCRootScope *);         /* Close LIFO scope / Закрыть LIFO-область. */

    FVM_Result (*stack_register_cfunction_bytes)(FVM_Context *, const char *, size_t, FVM_CFunction, FVM_Object *); /* Lua-like registration / Lua-подобная регистрация. */
    FVM_Context *(*stack_context)(FVM_Stack *);           /* Borrow local context / Заимствовать контекст. */
    unsigned int (*stack_size)(const FVM_Stack *);        /* Count entries / Число записей. */
    FVM_Result (*stack_get)(const FVM_Stack *, int, FVM_Value *); /* Indexed copy / Копия по индексу. */
    FVM_Result (*stack_push)(FVM_Stack *, const FVM_Value *); /* Push value / Поместить значение. */
    FVM_Result (*stack_settop)(FVM_Stack *, int);          /* Adjust depth / Изменить глубину. */
    FVM_Result (*stack_checknumber)(FVM_Stack *, int, double *); /* Strict Number / Проверить Number. */
    FVM_Result (*stack_pushnumber)(FVM_Stack *, double);  /* Push Number / Поместить Number. */
    FVM_Result (*stack_checkstring_bytes)(FVM_Stack *, int, const char **, size_t *); /* Borrow text / Заимствовать текст. */
    FVM_Result (*stack_pushstring_bytes)(FVM_Stack *, const char *, size_t); /* Copy text / Копировать текст. */
    FVM_Result (*stack_newtable)(FVM_Stack *);            /* Push object / Поместить объект. */
    FVM_Result (*stack_getfield_bytes)(FVM_Stack *, int, const char *, size_t); /* Read field / Читать поле. */
    FVM_Result (*stack_setfield_bytes)(FVM_Stack *, int, const char *, size_t); /* Set field / Записать поле. */
    FVM_Result (*stack_getglobal_bytes)(FVM_Stack *, const char *, size_t); /* Read global / Читать глобальное. */
    FVM_Result (*stack_setglobal_bytes)(FVM_Stack *, const char *, size_t); /* Set global / Записать глобальное. */
} FVM_NativeApiV1;


/* EN: Copy v1 function addresses into caller-owned out. Caller sets
 * out->struct_size to exact sizeof. requested_version must be
 * FVM_NATIVE_API_VERSION_1 and required_core_abi must match fvm_abi_version().
 * Null/bad size: FVM_INVALID_ARGUMENT. Version mismatch: FVM_UNSUPPORTED.
 * Either error leaves out untouched. Success: FVM_OK. No allocation, VM
 * context, loading, permission grant, owner affinity or callback invocation.
 * This is not a serialized, cross-address-space, remote or ANE/FRE ABI.
 * RU: Скопировать адреса v1 в out вызывающего. Инициализировать
 * out->struct_size точным sizeof. requested_version должен быть
 * FVM_NATIVE_API_VERSION_1, required_core_abi — совпадать с fvm_abi_version().
 * NULL/неверный размер: FVM_INVALID_ARGUMENT; несовпадение версий:
 * FVM_UNSUPPORTED. При обеих ошибках out неизменен. Успех: FVM_OK. Без
 * выделений, VM-контекста, загрузки, выдачи разрешений или вызова callback.
 * Это не сериализованный, межпроцессный, удалённый или ANE/FRE ABI. */
FVM_API FVM_Result fvm_native_api_query(unsigned long requested_version,
    unsigned long required_core_abi, FVM_NativeApiV1 *out);

#ifdef __cplusplus
}
#endif
#endif
