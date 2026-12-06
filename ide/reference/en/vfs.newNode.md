# vfs.newNode

[Русский](../ru/vfs.newNode.md)

Publish a callback-backed file in the movie’s exported VFS.

## Syntax

```actionscript
vfs.newNode(path:String, permissions:String, callback:Function[, length:Number]):Boolean
```

## Parameters

- `path` — Path under the movie’s export root, independent of the working directory. Missing parent directories are created. Reserved names, `.` and `..` are rejected.
- `permissions` — Distinct letters drawn from `r`, `w` and `x`, selecting read, write and execute operations.
- `callback` — Owner-side function `(operation, buffer, length)` returning a byte count from 0 through `length`. Read and execute supply their reply in the leading bytes of `buffer`. Write accepts a prefix of that buffer. A positioned file passes a fourth offset argument.
- `length` — Optional exact byte length from `0` to `2⁵³−1`. A positioned read is limited by EOF and a write crossing the declared end fails.

## Result and errors

Returns `true` after publication. A conflicting name or invalid callback fails. The movie retains the function until [removeNode](vfs.removeNode.md) or shutdown. An invalid reply count or error in the callback fails that request.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

Keep this movie running so an attached peer can open `/reference/byte` and read the byte `42`. The declared one-byte extent bounds reads.

```actionscript
function readOne(operation, buffer, length) {
    if (length) {
        buffer[0] = 42;
    }
    return Math.min(length, 1);
}
var published = vfs.newNode("/reference/byte", "r", readOne, 1);
```

[vfs.removeNode](vfs.removeNode.md) · [vfs.exec](vfs.exec.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_NEWNODE.md) · [Implementation](../../../flashVM/src/styxrpc/session_nodes.cpp)
