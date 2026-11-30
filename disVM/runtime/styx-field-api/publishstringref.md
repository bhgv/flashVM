# Styxfield.publishstringref

[Русский](publishstringref.ru.md)

[Native fields](../STYX-NATIVE-FIELDS.md) · [Declaration](../../module/styxfield.m#L68) · [Implementation](../../limbo/styxfield_scalars.b#L93)

Publish a live UTF-8 string selected by the hosted Limbo compiler. Include
`sys.m`, `styxnamed.m` and `styxfield.m`. Load and
[initialize Styxfield](init.md) on the paired namespace before calling.

## Syntax / Синтаксис

```limbo
publishstringref: fn[T](path: string, writable: int,
    captured: (T, ref fn(owner: T, operation: int, value: string): (int, string))): ref Field;
```

| Argument | Meaning |
| --- | --- |
| `path` | Unused absolute path `/mounted/<image>/.var/<name>`. Prepare its parent directory. |
| `writable` | `0` for read-only, `1` for read/write. |
| `captured` | Exact receiver and accessor from `ref object.field` or `ref items[index]` of type `string`. |

The compiler evaluates the receiver and index once, retaining them in the
capture. The published owner serves requests in a separate Limbo process.
The peer sees a String or null. Each text value fits in 1024 UTF-8 bytes. A value that exceeds this length refuses a read or a write.

The returned Field owns the registration and its `reference` lease. The
call waits to reserve the path and capture the issued Qid before returning.
Missing services, a busy path, an invalid mode or an unavailable capture
raise an exception. Serialize [Field.close](close.md) against publication
use. Application-level synchronization can coordinate edits to several
original fields.

## Example

```limbo
field := fields->publishstringref("/mounted/demo.dis/.var/label", 1, ref state.labels[index]);
port.send(ref RecordMessage.Typed(ref Message.Modref(field.reference))); # Preserve the exact source.
done := port.recv(); # Let the peer assign the String "ready" before withdrawal.
field.close();
```

`port` is the shared Styxnamed channel. The counterpart receives the
reference into a member and acknowledges its write before retirement.
[Paired Limbo and AS example](../../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.md) · [Typed read](../styx-modref-api/readstring.md)
