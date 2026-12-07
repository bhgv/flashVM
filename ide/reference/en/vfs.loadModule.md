# vfs.loadModule

[Русский](../ru/vfs.loadModule.md)

Load a mounted Dis module through checked export descriptors. The result is a proxy object exposing those named methods.

## Syntax

```actionscript
vfs.loadModule(path:String, firstMethod:Array, [...otherMethods]):Object
```

## Parameters

- `path` — Path in the mounted session namespace, optionally starting with a slash.
- `firstMethod` — Required dense descriptor. One field is the export name for fn(int): int. For a shaped export use [name, profile, signature, arguments, result].
- `otherMethods` — Up to seven additional descriptors. The profile is managed or graph, signature is an exact nonzero UInt32, and schema strings describe the wire tuples.

## Result and behavior

The entire contract is checked against the current image before returning the proxy. The owning call can wait for the peer. Calls through the proxy verify the current export and can fail if it changed.

## Availability

- FlashVM extension for a mounted session with DisVM. Call it from the movie or a worker context that supplies vfs.

## Example

Mount the typed Limbo example module at /mounted/peer.dis. Its magnitude export has signature fn(int): int.

```actionscript
var proxy = vfs.loadModule("/mounted/peer.dis", ["magnitude"]);
trace(proxy.magnitude(0 - 42));
vfs.unload(proxy);
```

## See also

[vfs](vfs.md) · [vfs.moduleInfo](vfs.moduleInfo.md) · [vfs.unload](vfs.unload.md) · [vfs.call](vfs.call.md) · [FlashVM implementation guide](../../../flashVM/doc/STYX_RPC_LOAD_MODULE.md)
