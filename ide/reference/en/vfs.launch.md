# vfs.launch

[Русский](../ru/vfs.launch.md)

Submit one named program launch on a binding that carries the caller’s program identity.

## Syntax

```actionscript
vfs.launch(name:String, startup:String):Number
```

## Parameters

- `name` — Single registered program name in the peer’s named launch service.
- `startup` — Counted string of startup bytes, including any NUL. The complete request with caller context and framing must fit the service’s 64-byte frame.

## Result and errors

Returns a positive binding-local token on acknowledged admission, `-1` if it was never sent or `0` when delivery is uncertain. At most eight tickets can be open. The call is synchronous. Read the completion via [status](vfs.status.md) and retire the ticket via [close](vfs.close.md).

## Availability

FlashVM extension for a host-provided Styx binding with a nonzero program PID and the named launch service. The ordinary paired movie binding has no program PID and returns `-1`.

[C and AS acceptance fixture](../../../flashVM/tests/styxrpc/launch.c) · [vfs.status](vfs.status.md) · [vfs.close](vfs.close.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_SESSION.md) · [Implementation](../../../flashVM/src/styxrpc/session_launch.c)
