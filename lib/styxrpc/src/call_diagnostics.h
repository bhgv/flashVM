/* Copyright (c) 2026 bhgv
 * EN: Private caller-side timing boundary shared by hosted StyxRPC adapters.
 * RU: Внутренняя граница замера у клиента для хостовых адаптеров StyxRPC.
 */
#ifndef STYXRPC_CALL_DIAGNOSTICS_H
#define STYXRPC_CALL_DIAGNOSTICS_H
#include "styxrpc/scalar_client.h"

typedef enum StyxRpcCallKind
{
    STYXRPC_CALL_SCALAR,  /* Scalar and compiled scalar tuples. */
    STYXRPC_CALL_MANAGED, /* Managed copied or flat reference values. */
    STYXRPC_CALL_GRAPH,   /* Positional values and graph updates. */
    STYXRPC_CALL_CHANNEL  /* Arguments or results carrying live channels. */
} StyxRpcCallKind;


/* EN: Sample monotonic time if caller reports are enabled. Zero means unavailable.
 * RU: Снять монотонное время при включённых отчётах. Ноль означает отсутствие замера. */
uint64_t styxrpc_call_started(void);


/* EN: Report one elapsed call for kind and return its declared public outcome.
 * Disabled or unavailable samples produce no output. May run on any caller.
 * RU: Вывести длительность вызова kind и вернуть исход результата. При
 * отключении или отсутствии замера вывода нет. Для любого вызывающего потока. */
StyxRpcOutcome styxrpc_call_finished(uint64_t start, StyxRpcCallKind kind, StyxRpcOutcome outcome);


/* EN: Report a native VM exception when the adapter has no public SDK outcome.
 * RU: Вывести исключение нативной VM, если адаптер не возвращает исход SDK. */
void styxrpc_call_raised(uint64_t start, StyxRpcCallKind kind);
#endif
