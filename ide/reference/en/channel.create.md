# channel.create

[Русский](../ru/channel.create.md)

Open a queue in memory, a file with serialized records, or a reference queue local to one context.

## Syntax

```actionscript
channel.create([capacity:Number = 0]):Channel
channel.create("file", path:String[, mode:String = "rw"]):Channel
channel.create("ref", capacity:Number):Channel
```

## Parameters

- `capacity` — Maximum messages in a memory FIFO. An integer zero or omission means unbounded. For `"ref"`, the required integer is `1..65536`.
- `path` — Nonempty path without embedded NUL. The context’s filesystem resolves it.
- `mode` — For a file, `"r"` reads an existing record stream, `"w"` writes a new or truncated stream and `"rw"` reads and appends. Mounted providers can restrict open modes.

## Result and errors

Returns the new handle. File opens can block and fail because of the provider or permissions. Reference queues probe readiness by default and can carry [channel.ref](channel.ref.md) values without copying their cells. Memory queues can use blocking or [NOWAIT](channel.NOWAIT.md) calls.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

One slot accepts `42`. Receive consumes the slot before close.

```actionscript
var port = channel.create(1);
port.send(42, channel.NOWAIT);
trace(port.recv(channel.NOWAIT));
port.close();
```

[File records](../../../flashVM/doc/FILE_CHANNELS.md) · [Reference queues](../../../flashVM/doc/AS_VARIABLE_REFS.md) · [Provider guide](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../flashVM/src/capi/extensions_c.cpp)
