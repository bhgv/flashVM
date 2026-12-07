# Live variable references in ActionScript

[Русский](STYX_RPC_LIVE_VARIABLES.ru.md) · [ActionScript ref](AS_VARIABLE_REFS.md) · [Named channels](STYX_RPC_PEER_CHANNELS.md) · [Limbo references](../../disVM/runtime/STYX-MODULE-REFS.md)

The owner sends `ref variable` over a named Styx RPC channel. The receiver can read, assign to, or forward the same cell. The source value stays with its owner. A cell can hold numbers, strings, Boolean values and supported objects, arrays or hybrid tables. Use an explicit `ref` to share a selected member.

## Exchange a string

Run these fragments in separate tasks attached to the same Styx RPC namespace. The channel name identifies the exchange. Each reference keeps its own lease after the channel closes.

```actionscript
// Owner
var pipe = vfs.chan("/jobs");
var status = "waiting";
pipe.send(ref status);
pipe.recv();                    // Wait for the receiver's acknowledgement.
trace(status);                  // "ready"
pipe.delete();
```

```actionscript
// Receiver
var pipe = vfs.chan("/jobs");
var state = [];
state.status = pipe.recv();     // Keep the received reference in an own slot.
state.status = "ready";        // Update the owner's variable through the reference.
pipe.send(true);
pipe.delete();
```

Assigning to a plain local variable that holds a reference rebinds that local name. To write through the reference, use a slot such as `state.status`. A published native reference keeps the access granted by its owner. Assignment through a read-only reference raises an exception. Access to a withdrawn publication fails even if the owner later publishes a node with the same name. [Send](STYX_RPC_NAMED_SEND.md) · [Receive](STYX_RPC_NAMED_RECV.md)

## Access from Limbo and the debugger

Limbo exchanges shared cells with [Styxnamed](../../disVM/module/styxnamed.m) and published native references with [Styxmodref and Styxfield](../../disVM/runtime/STYX-MODULE-REFS.md). Use [typed managed calls](STYX_RPC_VALUE_TYPES.md) to pass snapshots with argument or result types.

From FlashVM 0.2004, ordinary ActionScript file APIs hide Styx RPC service nodes. Applications obtain a live variable from a reference sent by its owner. The [native debugger](STYX_RPC_DEBUG.md) uses its own control interface, and [native VFS projections for C clients](../../lib/styxrpc/LIVE_VALUES.md) document service access for those providers and clients.
