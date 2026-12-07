# vfs.call

[Русский](../ru/vfs.call.md)

Call a function published by a module in the mounted Styx session. Use this
when the module path and function name are known at the call site.

```actionscript
vfs.call(module:String, name:String[, args:Array]):*
```

| Parameter | Meaning |
| --- | --- |
| `module` | Absolute session path or a path relative to [`vfs.pwd()`](vfs.pwd.md). |
| `name` | Exact published function name. |
| `args` | Ordered array. Omit the array or pass `[]` for zero arguments and wrap a function's array argument as one item. |

The publication determines the argument types and return value. The call
waits in its current context and raises an error for an unavailable function,
invalid arguments, or a failed exchange. A lost reply can leave the outcome
unknown. Available to AS1/AS2 from FlashVM 0.2003 with an attached Styx session.

```actionscript
// The peer publishes a function taking a real and a string.
var result = vfs.call("/mounted/peer.dis", "realMagnitude", [-12.5, "signed"]);
trace(result); // 12.5
```

[Live variable references](../../../flashVM/doc/STYX_RPC_LIVE_VARIABLES.md) · [`vfs.exec`](vfs.exec.md) · [Full contract](../../../flashVM/doc/STYX_RPC_CALL.md)
