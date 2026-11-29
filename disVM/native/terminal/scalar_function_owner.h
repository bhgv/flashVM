/* Copyright (c) 2026 bhgv
 * EN: Local Unibus routes for a mounted Dis function.
 * RU: Локальные маршруты Unibus для смонтированной функции Dis.
 */
#ifndef STYX_SCALAR_FUNCTION_OWNER_H
#define STYX_SCALAR_FUNCTION_OWNER_H
#include "unibus_inbox.h"
#include "load_profile.h"
struct StyxScalarFunction;
#include <stdint.h>

typedef struct StyxScalarFunctionOwner
{
    DVM_Provider *request; /* Owned mailbox read by the Dis service. */
    DVM_Provider *reply;   /* Owned mailbox written by the service. */
    unsigned long request_tag; /* Compiled-width mailbox tag, fixed at publication. */
    StyxCallShape shape; /* Stored schema for a dynamic owner route. */
    size_t result_cells; /* Number of meaningful results in the local four-cell reply. */
    int retired;           /* Dispatcher-only flag after an ambiguous exchange. */
} StyxScalarFunctionOwner;

int styxscalarfunctiondispatch(void *state, int64_t argument, int64_t *value);


/* EN: Call a live owner through a private reply. Borrow state and cancel, write
 * the scalar or error code to value after a confirmed reply, return 0 for an owner error or -1 on route loss.
 * RU: Вызвать живого владельца с отдельным ответом. Заимствовать state и cancel,
 * записать число или код ошибки в value после ответа, вернуть 0 при ошибке
 * владельца либо -1 при обрыве. */
int styxlivescalardispatch(void *state, struct DVM_Cancel *cancel, int64_t argument, int64_t *value);

/* EN: Create the local mailbox pair and select the compiled callback.
 * RU: Создать локальную пару приёмников и выбрать callback по ABI. */
int styxscalarownerconfigure(StyxScalarFunctionOwner *owner, struct StyxScalarFunction *function,
    int big, int tuple, int ref, int call, int ref_pair);
/* EN: Select the exact owner callback for an unscoped tag. The caller owns routes.
 * RU: Выбрать обработчик владельца по тегу без PID. Маршруты принадлежат вызывающему. */
int styxscalarownerbind(StyxScalarFunctionOwner *owner, struct StyxScalarFunction *function, unsigned long tag);
#endif
