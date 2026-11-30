[Русская версия](channel_ref.ru.md) · [C SDK](../README.md)

# styxrpc_channel_ref

Publish a native object on the reverse program server for a typed
`unibus-channel-4` result channel. The returned node is the element's
`ref ADT` definition. Wrap it in a typed channel element and send it using
[leased exchange](channel_lease_exchange.md). An echo on the issuing route
carries the original key and PID. A module-owned result can issue a
relative key under its authenticated result lease.

```c
#include <styxrpc/channel_ref.h>

StyxRpcStatus styxrpc_channel_ref(StyxRpcServer *server, const StyxRpcChannelRef *owner,
    unsigned index, void *bytes, size_t capacity, size_t *used, uint32_t *pid);
```

| Argument | Contract |
| --- | --- |
| `server` | Program dispatcher on the same authenticated connection as the receiving peer. |
| `owner` | Root key, borrowed object context and field callback. Generate an unpredictable nonzero root key. The server copies the descriptor. |
| `index` | Definition index in the enclosing graph, from 0 to 255. |
| `bytes`, `capacity`, `used` | Caller buffer, its capacity and the written extent on success. |
| `pid` | Initialize to zero to allocate a grant. Reusing that PID with the same owner and key encodes another occurrence of the reference. |

To issue a relative key, pass NULL for both `server` and `pid`. Set
`registry.live_refs = 1` before publishing the module. Assign the field
descriptor to `StyxRpcChannelOutput.fields`. The SDK calls
`release_fields(fields.context)` at lease retirement when supplied.

Call outside server callbacks. The function does no wire I/O.
`STYXRPC_OK` reports issuance or reuse. `STYXRPC_INVALID` covers invalid
arguments, a mismatched PID, insufficient buffer, and registry allocation
failure. On refusal the caller's PID stays unchanged.

The dispatcher invokes the callback on its owner thread with a validated
request frame. The callback validates the object or array key, ordinal,
index and value type against its own schema before reading or changing the
original storage. A view request returns the captured array key and length
or nil. When `count` is nonzero, a read returns a graph with one typed
array of that length. A replacement range carries the same graph and the
callback validates it before committing the range. For a write, leave the
output extent at zero. For a read, return one
complete typed field record. For a compare mismatch, return `STYXRPC_MORE`
without modifying the field. Requests may arrive from other threads via the
dispatcher. Synchronize direct C access to shared fields with the callback.

The C application owns the original object and retains it through
[program server revocation](program_server_revoke.md) or server destruction.
Revocation closes operation and retention fids before returning. A retained
reference can outlive its enclosing channel lease while the owner still
serves the same connection.
The optional `owner.pin` callback receives 1 on each read-only retention
open and 0 on its close. The callback runs on the issuer's dispatch thread.

[Declaration](../include/styxrpc/channel_ref.h) · [Dispatcher](../src/serve_channel_refs.inc) · [Runnable scenario](../examples/disvm/CHANNEL_RESULTS.md#live-adt-field-profile)
