# vfs.intVariable

[Русский](../ru/vfs.intVariable.md)

Open a live signed Int32 variable published by a mounted module. Use it when
two programs need to see or change the same counter, flag, or other integer cell.

## Syntax

```actionscript
vfs.intVariable(path:String[, writable:Boolean = false]):Object
```

## Parameters

- `path` — Exact path from the session root to the published cell under `.var`. The leading slash is optional.
- `writable` — Omit or pass `false` for read-only access. `true` requests a writable fid.

## Result and errors

Returns a proxy holding an open fid. Each access to `value` performs a read or a write. Writable values must be exact signed 32-bit integers. A failed write can be uncertain when its acknowledgement is lost. Collection retires the fid outside GC. The ordinary file methods hide the `.var` service.

Use `ref counter.value` to hold a reference to the same cell.
[Passing live references](../../../flashVM/doc/STYX_RPC_PEER_CHANNELS.md) · [Typed collections](../../../flashVM/doc/STYX_RPC_LIVE_VARIABLE.md)

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

With a published writable cell and no concurrent writers, this prints the value read back as `42`.

```actionscript
var counter = vfs.intVariable("/mounted/peer.dis/.var/count", true);
counter.value = 42;
trace(counter.value);
```

[Provider guide](../../../flashVM/doc/STYX_RPC_INT_VARIABLE.md) · [Implementation](../../../flashVM/src/styxrpc/session_modules.c)
