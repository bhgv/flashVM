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


/* EN: Borrow immutable target names for one timed call on its calling thread.
 * RU: Заимствовать неизменяемые имена цели на один замер в вызывающем потоке. */
typedef struct StyxRpcCallSample
{
    uint64_t start;        /* Monotonic start, or zero with reporting disabled. */
    const char *module;    /* Module or its mounted path until the call ends. */
    const char *function;  /* Requested export name until the call ends. */
    StyxRpcCallKind kind;  /* Selected adapter type. */
} StyxRpcCallSample;


/* EN: Capture the start and borrowed identity. NULL names represent an absent target.
 * RU: Снять время начала и заимствовать имя. NULL обозначает отсутствующую цель. */
StyxRpcCallSample styxrpc_call_started(StyxRpcCallKind kind, const char *module, const char *function);


/* EN: Report one elapsed call and return its declared outcome. Borrow sample.
 * RU: Вывести длительность вызова и вернуть его исход. Sample заимствуется. */
StyxRpcOutcome styxrpc_call_finished(const StyxRpcCallSample *sample, StyxRpcOutcome outcome);


/* EN: Report the sampled call ending in a native VM exception.
 * RU: Вывести замер вызова, завершившегося исключением VM. */
void styxrpc_call_raised(const StyxRpcCallSample *sample);
/* EN: Borrow the configured host label or the default SDK label.
 * RU: Заимствовать метку хоста либо стандартную метку SDK. */
const char *styxrpc_call_diagnostics_engine(void);

#endif
