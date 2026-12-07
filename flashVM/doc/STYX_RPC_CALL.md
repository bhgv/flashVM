# vfs.call

[Русский](STYX_RPC_CALL.ru.md) · [Session binding](STYX_RPC_SESSION.md) · [Implementation](../src/styxrpc/session_calls.c#L91)

Use `vfs.call` when you have a module path, the name of a published function
and its arguments, and want the result of one call.

```actionscript
vfs.call(module:String, name:String[, args:Array]):*
```

| Parameter | Meaning |
| --- | --- |
| `module` | Path to the module within the session. A leading slash starts at the session root. Relative paths start at [`vfs.pwd()`](STYX_VFS_PWD.md). If the DisVM owner supports loading a visible `.dis` file, the method can open it for the call. |
| `name` | Exact name of one published function, as declared by its provider. |
| `args` | Arguments in call order, with a value at each position. Omit the array or pass `[]` for a function with no arguments. Pass an array argument as one item. The published signature specifies the argument count and the type of each item. |

FlashVM discovers the published interface on the chosen module and selects
the corresponding scalar, managed, graph or channel adapter. It checks the
argument shape before sending the invocation. Publication permissions still
apply. A scoped call requires the caller's authority, and reference or channel
arguments use their existing owner routes.

The result has the declared type. For example, an Int32 or real result is a
`Number`, a string result is a `String`, and a function with no return value
produces `undefined`. A successful call can also return a reference-backed
result supported by the adapter. A live result channel retains the module
lease it needs after the temporary call binding closes.

An unavailable export, argument mismatch, execution error or broken session
raises a script error. If transport fails after submission, the provider may
already have applied the call. The method is synchronous for the caller.
Use it inside an `asinc` task for file-backed calls that can wait, or load a
module once with [`loadModule`](STYX_RPC_LOAD_MODULE.md) for repeated use.

```actionscript
// The provider publishes magnitude(int) and realMagnitude(real, string).
var integer = vfs.call("/mounted/peer.dis", "magnitude", [-8]);
var real = vfs.call("/mounted/peer.dis", "realMagnitude", [-12.5, "signed"]);
trace(integer); // 8
trace(real);    // 12.5
```

See the [example provider](../tests/styxrpc/peer-provider.as) and
[its caller](../tests/styxrpc/peer-caller.as) for publication and wiring.
Available in FlashVM 0.2003 and later with a Styx RPC session. The provider can be a DisVM module or
an object published by a connected FlashVM. For an executable file node
that exchanges bytes, use [`vfs.exec`](STYX_VFS_EXEC.md).


## Channel from ActionScript to Limbo and back

The mounted `/library/target.dis` publishes `bounce`. Selector 1 prepares an argument endpoint for the declared `chan of int`. Each channel has one buffered slot.

```actionscript
var request = vfs.chan(1, "i", 1);
request.send(41, channel.NOWAIT);
var reply = vfs.call("/library/target.dis", "bounce", [request]);
trace(reply.recv()); // 42
reply.close();
request.close();
```

```limbo
implement Library;

Library: module {
    bounce: fn(source: chan of int): chan of int;
};

bounce(source: chan of int): chan of int
{
    value := <-source;
    result := chan[1] of int;
    result <-= value + 1;
    return result;
}
```

[AS](../../lib/styxrpc/tests/flashvm/live-dis_direct.as) · [Limbo](../../lib/styxrpc/tests/flashvm/live-dis_library.b)
