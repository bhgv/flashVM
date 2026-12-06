# vfs.removeNode

[Русский](../ru/vfs.removeNode.md)

Withdraw one callback file the movie previously published.

## Syntax

```actionscript
vfs.removeNode(path:String):Boolean
```

## Parameters

- `path` — UTF-8 path relative to the movie’s export root, with an optional leading slash. Up to 1024 bytes excluding that slash. The working directory has no effect.

## Result and errors

Returns `true` when the node is withdrawn. Its existing fids are retired and a later publication will have a new identity. An absent, reserved or directory path returns `false`, as does a withdrawal attempt from a callback. Invalid parameter types, embedded NUL or excessive length raise an error. For ordinary peer files use [rm](vfs.rm.md).

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

After the [newNode example](vfs.newNode.md), this prints `true` and retires the published file.

```actionscript
var removed = vfs.removeNode("/reference/byte");
trace(removed);
```

[vfs.newNode](vfs.newNode.md) · [vfs.rm](vfs.rm.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_RMNODE.md) · [Implementation](../../../flashVM/src/styxrpc/player_services.c)
