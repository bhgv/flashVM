# Styxfield.publishbigref

[Русский](publishbigref.ru.md)

[Native fields](../STYX-NATIVE-FIELDS.md) · [Declaration](../../module/styxfield.m#L63) · [Implementation](../../limbo/styxfield_scalars.b#L79)

Publish a live signed 64-bit integer selected by the hosted Limbo compiler. Include
`sys.m`, `styxnamed.m` and `styxfield.m`. Load and
[initialize Styxfield](init.md) on the paired namespace before calling.

## Syntax / Синтаксис

```limbo
publishbigref: fn[T](path: string, writable: int,
    captured: (T, ref fn(owner: T, operation: int, value: big): (int, big))): ref Field;
```

| Argument | Meaning |
| --- | --- |
| `path` | Unused absolute path `/mounted/<image>/.var/<name>`. Prepare its parent directory. |
| `writable` | `0` for read-only, `1` for read/write. |
| `captured` | Exact receiver and accessor from `ref object.field` or `ref items[index]` of type `big`. |

The compiler evaluates the receiver and index once, retaining them in the
capture. The published owner serves requests in a separate Limbo process.
The peer sees the full signed range. FlashVM represents it as an exact decimal String.

The returned Field owns the registration and its `reference` lease. The
call waits to reserve the path and capture the issued Qid before returning.
Missing services, a busy path, an invalid mode or an unavailable capture
raise an exception. Serialize [Field.close](close.md) against publication
use. Application-level synchronization can coordinate edits to several
original fields.

## Example

```limbo
field := fields->publishbigref("/mounted/demo.dis/.var/total", 1, ref state.total);
port.send(ref RecordMessage.Typed(ref Message.Modref(field.reference))); # Preserve the exact source.
done := port.recv(); # Let the peer assign the decimal String "9007199254740993" before withdrawal.
field.close();
```

`port` is the shared Styxnamed channel. The counterpart receives the
reference into a member and acknowledges its write before retirement.
[Paired Limbo and AS example](../../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.md) · [Typed read](../styx-modref-api/readbig.md)
