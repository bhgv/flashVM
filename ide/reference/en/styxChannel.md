# styxChannel

[Русский](../ru/styxChannel.md)

Create a typed local queue suitable for an argument to a Dis method.

## Syntax

```actionscript
styxChannel(signature:String, slots:Number):Object
```

## Parameters

- `signature` — Compact element schema from the admitted Dis method. Examples are `"i"` for `int`, `"s"` for `string` and `"a[c[i]]"` for an array of local int channels.
- `slots` — Required integer from 0 to 8. Positive values set queue capacity. Zero allows rendezvous when the queue is lent to Dis.

## Result and errors

Returns an owner-local channel. `send` of a valid value succeeds while there is space. `recv` returns a typed value or `undefined` when empty. Invalid values raise errors. Once a remote call borrows the queue, wait for that call to return before using it locally. `close()` retires the queue for all aliases.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

The one-slot integer queue prints `42` before closing.

```actionscript
var queue = styxChannel("i", 1);
queue.send(42, channel.NOWAIT);
trace(queue.recv(channel.NOWAIT));
queue.close();
```

[Provider guide](../../../flashVM/doc/STYX_RPC_CHANNEL_FACTORY.md) · [Implementation](../../../flashVM/src/styxrpc/channel_local.c)
