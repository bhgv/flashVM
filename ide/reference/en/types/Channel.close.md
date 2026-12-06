# Channel.close

[Русский](../../ru/types/Channel.close.md)

Close a shared native channel and wake waiting participants.

## Syntax

```actionscript
port.close():Void
```

## Result and errors

Returns `undefined`. Closing a regular memory channel rejects future sends and leaves accepted messages available to receive. A `"ref"` queue drops its contents on close. A file channel closes its descriptor. Scope other owners’ cleanup around the last sender.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

The accepted `42` can be drained after a memory channel closes.

```actionscript
var port = channel.create(1);
port.send(42);
port.close();
trace(port.recv());
```

[Channel.send](Channel.send.md) · [Channel.recv](Channel.recv.md) · [Provider guide](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
