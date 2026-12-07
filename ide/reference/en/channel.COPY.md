# channel.COPY

[Русский](../ru/channel.COPY.md)

Ask a named Styx channel to sample supported nested live slots when sending an object graph.

## Syntax

```actionscript
channel.COPY:Number = 2
```

## Result and errors

The received graph has ordinary copied values at the sampled positions. Repeated aliases to one cell are sampled once per graph. A top-level explicit `ref` or an unreadable nested cell fails before enqueue. Omitting the flag preserves supported explicit nested references.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

With a named port at `/jobs` and a receiver ready to accept the message, the receiver gets `42` as a copied slot.

```actionscript
var port = vfs.chan("/jobs");
var count = 42;
var packet = ["sample", [ref count]];
port.send(packet, channel.COPY);
port.delete();
```

[ref](../../../flashVM/doc/AS_VARIABLE_REFS.md) · [vfs.chan](vfs.chan.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_NAMED_SEND.md) · [Implementation](../../../flashVM/src/capi/channel_options.h)
