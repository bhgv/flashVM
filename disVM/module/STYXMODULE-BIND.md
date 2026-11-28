# Styxmodule.bind

[Русский](STYXMODULE-BIND.ru.md) · [Declaration](styxmodule.m#L15) · [Implementation](../limbo/styxmodule.b#L86) · [Guide](../COMPILED-INTERFACES.md)

## Syntax and parameters

```limbo
bind: fn(mount, image: string): ref Held;
```

`mount` is an absolute path to a Styx mount offering live Dis loading. `image` is a relative provider path ending in `.dis`, with at most 1024 UTF-8 bytes and no empty, `.` or `..` path components. Pass an initialized loader. The provider applies its admission rules to the path.

## Result and lifetime

Returns a `ref Held` with the exact generation directory and its open request fid. Use `held.directory` in ordinary typed `load`. The call can wait on remote I/O. It allows up to 4000 ms for polling after submission, in addition to the underlying blocking I/O. Invalid input, an inaccessible service, a failed request or an invalid or overdue response raises an exception. Release the request with `Held.close` after finishing the typed calls.

## Example

```limbo
Held: import loader;
held := loader->bind("/peer", "catalogue.dis");
catalogue := load Catalogue held.directory;
```

[See also](STYXMODULE-HELD-CLOSE.md) · [Runnable example](../../lib/styxrpc/examples/disvm/embedded-interface/README.md)
