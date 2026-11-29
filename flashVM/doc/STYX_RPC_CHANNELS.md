# Live UniBus channels over Styx RPC

[Русский](STYX_RPC_CHANNELS.ru.md) · [FlashVM–DisVM bridge](STYX_RPC.md) · [Independent C SDK](../../lib/styxrpc/reference/channel_leases.md)

A typed Limbo function can return channels that remain live after the function replies. The transport keeps the issuing function fid open. Each operation opens the module's authenticated `.unibus` on the same mounted connection. The final channel release retires the function fid, which revokes the issued token and pending operations.

## Use DisVM channels from ActionScript

1. Publish the compiled Dis module on the bidirectional Styx connection. Keep the host's delegated caller PID available on the reverse session.
2. Register [the channel import](STYX_RPC_CHANNEL_IMPORT.md) with the mounted session, PID, exact signature and shapes. The client checks the scoped `.interface`, positional `.ref-fields` and `.unibus-version` on the held module before its first write.
3. Call the imported global from AS. Channel references in the result, including in arrays or tuples, become owner-local objects. Repeated references to the same channel share one AS object. A nil channel becomes `null`.

| Method | Result |
| --- | --- |
| `send(value)` | `true` on a confirmed send. Waits for space or for a receiver. |
| `recv()` | One confirmed typed value. Waits for an element. |
| `send(value, channel.NOWAIT)` | `true` on a confirmed send, `false` on a confirmed idle selection. |
| `recv(channel.NOWAIT)` | One typed value or `undefined` on an idle selection. |
| `select(guards)` | One [native selection](STYX_RPC_CHANNEL_SELECT.md) that waits for a send or receive guard on the same bus. |
| `trySelect(guards)` | One immediate selection. An idle reply gives `undefined`. |
| `close()` | Disarms this object and its aliases. Repeated close succeeds. Other distinct channels from the same call keep their lease. |

Methods run synchronously on the FlashVM owner. A timeout, refusal or uncertain transport outcome raises an exception. A timeout can occur after an operation has taken effect. Release discarded objects normally through GC or call `close()` for explicit release.

In a detached task, [`cancel()`](ASINC_CANCEL.md) stops a pending
`send()`, `recv()` or `select()`. The paired client can
flush the bus walk, open, token authentication or guard exchange by tag.
Before a guard is written, the selection has not been submitted.
After submission a matching peer may already have consumed or sent a
value. Cancellation retires the temporary operation fid and keeps
the route and family lease available to other holders.
Releasing the last channel separately retires its issuing lease.
[SDK contract](../../lib/styxrpc/reference/channel_lease_exchange_until.md).

A queue payload uses the [typed value mapping](STYX_RPC_VALUE_TYPES.md). For example, a channel leased as `c[a[b]]` exchanges copied arrays of signed 64-bit integers. The leased route stays live across multiple messages.

## Use FlashVM channels from Limbo

1. Define an AS initializer and [bind a channel export](STYX_RPC_CHANNEL_EXPORT.md) using the compiled Limbo offer. The initializer receives copied values and admitted graph arguments. Its graph changes go into the checked reply. Its return value supplies one initial element to a FIFO. Returning `undefined` creates an empty channel. Use capacity zero for a rendezvous.
2. Publish the descriptors with [the C channel module](../../lib/styxrpc/reference/channel_module_init.md). The host supplies an entropy callback and serves it on the FlashVM context owner.
3. Mount the provider in DisVM and `load` the compiled interface. Send, receive and `alt` use ordinary Limbo syntax. Each call gets a separate queue or rendezvous and its own token.

The AS bindings support copied inputs and channel elements, including `int`, counted strings, arrays and tuples. Exports and imports support multiple channels in a composite result. FlashVM can [lend local channels as arguments to DisVM](STYX_RPC_CHANNEL_ARGUMENTS.md). DisVM also lends arguments to [FlashVM channel handlers](STYX_RPC_CHANNEL_ARGUMENTS.md). Those handlers can issue a separate live result channel in the same call. ActionScript can [receive and echo nested Dis-owned channels](STYX_RPC_NESTED_CHANNELS.md) on the same bus. FlashVM can [issue a group of nested result channels](STYX_RPC_NESTED_CHANNELS.md#issue-nested-channels-owned-by-flashvm) under one token. A movie can retain an owner endpoint through `vfs.resultChannel`. The native C channel APIs continue to expose the full routed protocol.

[DisVM provider fixture](../../lib/styxrpc/tests/flashvm/channel_owner.b) · [Limbo caller fixture](../../lib/styxrpc/tests/flashvm/channel_client.b) · [FlashVM initializer fixture](../tests/styxrpc/channel-service.c)

## Combine a graph with a channel

A compiled schema can carry a `ref ADT` or hybrid table and a channel in separate argument and result positions. For example, the Limbo method `combine: fn(box: ref Box, input: chan of int): (ref Box, chan of big);` uses arguments `(r[b]c[i])` and result `((r[b]c[b]))`. One function fid carries the request with the caller PID and the reply with the result and ref changes. FlashVM applies copy-back after validation and preserves the returned `box` alias.

Copied ref fields and channel messages follow the same [scoped schema check](../../lib/styxrpc/reference/channel_schema_valid.md). Hosted exports accept graph arguments and composite results with copy-back. Use [the handler](STYX_RPC_CHANNEL_HANDLER_EXPORT.md) for borrowed input channels. The result lease keeps its issuing fid live after the module binding is released.

[Paired example](../../lib/styxrpc/examples/disvm/LIVE_STAGE.md)

[Composite result and owner endpoint](STYX_RPC_RESULT_CHANNELS.md).
