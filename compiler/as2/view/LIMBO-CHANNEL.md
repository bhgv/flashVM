# Packet.channel(slots)

[Русский](LIMBO-CHANNEL.ru.md) · [Limbo values in AS2](LIMBO-VALUES.md) · [Lowering](emit_lim_types.inc) · [Local channel factory](../../../flashVM/doc/ASINC_LOCAL_CHANNEL.md)

```actionscript
var port = Packet.channel(slots);
```

`Packet` is an ADT declared earlier in the AS2 View source unit. `slots` is an integer from 0 to 8. Each slot holds one copied record. Zero selects a rendezvous, which can be used by a scoped native peer during a loan. The View backend calls `vfs.localChannel` in the current FlashVM context using the structural type and an Array of the direct field names.

Returns a new owner-local channel. `send(value, channel.NOWAIT)` accepts a compatible record with own directly stored fields or an exact dense Array in declaration order. `recv(channel.NOWAIT)` creates an Object with the direct field names, or returns `undefined` when idle. Nested tuples in this local factory use Arrays. All fields use the checked element types. An invalid capacity, unsupported type, empty or invalid field map, or allocation failure aborts creation. A value that cannot be encoded fails the send before queue mutation.

Local operations do not wait for a peer. A synchronous RPC can lend this endpoint for its call duration. Close it with `close()` after the loan has returned. Build against AS2 View and run in a FlashVM context with the hosted Styx argument bus.

```actionscript
Packet: adt { sequence: int; text: string; };
var port = Packet.channel(1);               // One element can wait without a consumer.
var sent = port.send(Packet(8, "ready"), channel.NOWAIT); // Copies the two fields into the queue.
var packet = port.recv(channel.NOWAIT);             // A new Object with sequence and text.
var closed = port.close();                  // Frees the queue contents.
```

[Tested FlashVM and DisVM example, with setup and Limbo declarations](../../../lib/styxrpc/examples/disvm/LIVE_STAGE.md#limbo-values-in-as2-code)
