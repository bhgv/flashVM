# vfs.callInt

[Русский](../ru/vfs.callInt.md)

Call a remote `fn(int): int` after verifying its compiled signature.

## Syntax

```actionscript
vfs.callInt(module:String, name:String, argument:Number):Number
```

## Parameters

- `module` — Relative path to the published module in this session.
- `name` — Single exact export name in that module.
- `argument` — Exact signed 32-bit integer, from `−2³¹` through `2³¹−1`.

## Result and errors

Returns the signed Int32 reply. Signature mismatch, invalid input, remote failure and transport uncertainty raise script errors. The method closes the function fid on return. It waits during the call, including up to 1000 ms of reply polling in addition to the session I/O deadlines.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

If the peer publishes this module and a magnitude function, the output is `12`.

```actionscript
var absolute = vfs.callInt("mounted/peer.dis", "magnitude", 0 - 12);
trace(absolute);
```

[Provider guide](../../../flashVM/doc/STYX_RPC_SESSION_CALL_INT.md) · [Implementation](../../../flashVM/src/styxrpc/session_calls.c)
