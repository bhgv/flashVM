# vfs.intVariable

[Русский](../ru/vfs.intVariable.md)

Open a live signed Int32 variable published under a mounted module’s `.var` tree.

## Syntax

```actionscript
vfs.intVariable(path:String[, writable:Boolean = false]):Object
```

## Parameters

- `path` — Exact published cell path containing its `.var` directory. Leading slash is optional.
- `writable` — Omit or pass `false` for read-only access. `true` requests a writable fid.

## Result and errors

Returns a proxy holding an open fid. Each access to `value` performs a read or a write. Writable values must be exact signed 32-bit integers. A failed write can be uncertain when its acknowledgement is lost. Collection retires the fid outside GC. The ordinary file methods hide the `.var` service.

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
