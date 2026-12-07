# vfs.unload

[Русский](../ru/vfs.unload.md)

Retire a checked module proxy and release its session lease. Previously extracted methods share the retired state.

## Syntax

```actionscript
vfs.unload(module:Object):Boolean
```

## Parameters

- `module` — Checked proxy from this context, returned by loadModule or a checked file load.

## Result and behavior

The first close returns true, repeats return false. Returned channels own their lease separately. Closing can wait for Styx acknowledgements.

## Availability

- FlashVM extension for a mounted session with DisVM. Call it from the movie or a worker context that supplies vfs.

## Example

Mount the typed Limbo example module at /mounted/peer.dis. Its magnitude export has signature fn(int): int.

```actionscript
var proxy = vfs.loadModule("/mounted/peer.dis", ["magnitude"]);
trace(vfs.unload(proxy)); // true
trace(vfs.unload(proxy)); // false
```

## See also

[vfs](vfs.md) · [vfs.loadModule](vfs.loadModule.md) · [vfs.resultChannel](vfs.resultChannel.md) · [FlashVM implementation guide](../../../flashVM/doc/STYX_RPC_UNLOAD.md)
