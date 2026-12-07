# vfs.moduleInfo

[Русский](../ru/vfs.moduleInfo.md)

Read the optional description of the module already represented by a checked proxy.

## Syntax

```actionscript
vfs.moduleInfo(proxy:Object):Object
```

## Parameters

- `proxy` — Live checked module proxy from this context.

## Result and behavior

Returns an independent snapshot with name, source and symbol, or undefined if the peer supplies no description. Wrong or unloaded handles and malformed replies fail. The read can wait for the peer.

## Availability

- FlashVM extension for a mounted session with DisVM. Call it from the movie or a worker context that supplies vfs.

## Example

Mount the typed Limbo example module at /mounted/peer.dis. Its magnitude export has signature fn(int): int.

```actionscript
var proxy = vfs.loadModule("/mounted/peer.dis", ["magnitude"]);
var info = vfs.moduleInfo(proxy);
if (info) { trace(info.name); }
vfs.unload(proxy);
```

## See also

[vfs](vfs.md) · [vfs.loadModule](vfs.loadModule.md) · [vfs.unload](vfs.unload.md) · [vfs.publishObject](vfs.publishObject.md) · [FlashVM implementation guide](../../../flashVM/doc/STYX_RPC_VFS_MODULEINFO.md)
