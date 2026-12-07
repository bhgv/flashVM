# Channel.close

[Русский](../../ru/types/Channel.close.md)

Close this channel handle.

## Syntax

```actionscript
port.close():Void
```

## Result and errors

Returns `undefined`. On a paired Styx session it retires this handle's fid.
Other participants can drain the FIFO. The last close discards unread frames
and their holds. References with independent leases remain usable. The local
adapter without Styx closes the shared native channel.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

The second participant on the same session prints `42` after the sender closes.

```actionscript
var port = new Channel(1);
var peer = new Channel(port.token);
port.send(42);
port.close();
trace(peer.recv());
peer.close();
```

[Channel.send](Channel.send.md) · [Channel.recv](Channel.recv.md) · [Provider guide](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
