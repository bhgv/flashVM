# endpoint.recv

[Русский](STYX_RPC_RESULT_RECV.ru.md) · [Guide](STYX_RPC_RESULT_CHANNELS.md) · [Implementation](../src/styxrpc/channel_result_endpoint.c#L115)

## Syntax

```actionscript
endpoint.recv(flags = 0):Object
```

Omit `flags`, pass `0` or pass `channel.NOWAIT` for the endpoint's immediate read.

Returns a copied typed value from the peer or `undefined` when the incoming FIFO is empty or no peer sender is waiting in rendezvous mode. A nil string returns `null`. A closed endpoint raises an exception. After consuming a message the method decodes it on the AS owner, where allocation or conversion can still fail. No value is automatically replayed. Call between movie frames or owner steps without waiting for network traffic.

```actionscript
var message = owner.recv(channel.NOWAIT);
if (message !== undefined) {
    latest = message;              // A nil string is a received value.
}
```

[Send](STYX_RPC_RESULT_SEND.md) · [Type mapping](STYX_RPC_VALUE_TYPES.md)
