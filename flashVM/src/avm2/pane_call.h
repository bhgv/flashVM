/* Copyright (c) 2027 bhgv
 * EN: Private owner-thread calling convention for paired pane updates.
 * RU: Внутреннее соглашение о вызове обновлений панели в потоке владельца.
 */
#ifndef FVM_AVM2_PANE_CALL_H
#define FVM_AVM2_PANE_CALL_H
#include "flashvm/value.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_PANE_OBJECT_ARGS 1U   /* One rooted request or list. */
#define FVM_PANE_REVISION_ARGS 2U /* A pane and its unboxed revision. */
#define FVM_PANE_VOID (-1)        /* No Boolean result for a successful stamp. */


/* EN: The whole reply fits in the SysV x64 integer return register.
 * RU: Весь ответ помещается в целочисленный регистр возврата SysV x64. */
typedef struct FVM_PaneReply
{
    FVM_Result status; /* Native status, including a pending exception. */
    int accepted;      /* Boolean or FVM_PANE_VOID. */
} FVM_PaneReply;


/* [GC:] EN: The VM roots the request and owns the callback barrier. Borrow
 * the view and request for this call only. Unary calls pass zero. The last argument
 * preserves an optional primitive metatable on a stored numeric revision.
 * RU: VM удерживает запрос и ставит барьер вызова. Вид и запрос доступны
 * только на время вызова. У унарной операции ревизия равна нулю.
 * Последний аргумент сохраняет метатаблицу при записи числовой ревизии. */
typedef FVM_PaneReply (*FVM_PaneOperation)(FVM_Context *, void *, FVM_Object *, double, FVM_Object *);


/* EN: The view owns the binding as long as its terminal can receive calls.
 * RU: Вид владеет привязкой, пока терминал может принимать вызовы. */
typedef struct FVM_PaneBinding
{
    FVM_PaneOperation operation; /* Typed implementation shared by both callers. */
    void *view;                  /* Borrowed host state, no managed references. */
    unsigned int arity;          /* One of the two signatures above. */
} FVM_PaneBinding;


/* EN: Validate boxed arguments for the binding in data and box a successful
 * reply in out. The terminal receiver is already checked by the dispatcher.
 * RU: Проверить аргументы для привязки data и упаковать ответ в out.
 * Получатель терминала уже проверен диспетчером. */
FVM_Result fvm_avm2_pane_adapter(FVM_Context *context, FVM_Object *receiver, unsigned int count,
                                 const FVM_Value *args, FVM_Value *out, void *data);

#ifdef __cplusplus
}
#endif
#endif
