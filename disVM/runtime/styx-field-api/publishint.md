# Styxfield.publishint

[Русский](publishint.ru.md) · [Guide](../STYX-NATIVE-FIELDS.md) · [Declaration](../../module/styxfield.m#L53) · [Implementation](../../limbo/styxfield.b#L145)

```limbo
publishint: fn[T](path: string, writable: int, owner: T,
    access: ref fn(owner: T, operation, value: int): (int, int)): ref Field;
```

Publish a live field of an existing native Limbo instance as an exact
StyxRPC Int32 reference. Call [init](init.md) first. The paired registry
must expose the positioned publication and reverse reference services.

| Argument | Meaning |
| --- | --- |
| `path` | Available canonical absolute export path of the form `/prefix/.var/name`. The parent directory must already exist. |
| `writable` | `0` for read-only, `1` for read/write. |
| `owner` | Non-nil native reference, such as `ref Counter`. Its original instance is retained by the serving process. |
| `access` | Non-nil typed function reference. Receives `owner` with `Styxfield->Get` or `Styxfield->Set`. The signed Int32 input is meaningful on Set. |

The accessor returns `(1, current)` on success or `(0, 0)` to decline
before any effect. A successful Set writes through to the ADT. On Set,
the returned integer is ignored. The dedicated Limbo process invokes
one callback at a time. Complete each callback without waiting on
another request to the same field. Exceptions from the accessor retire
the publication. Uncertainty follows the ordinary
[module-reference contract](../STYX-MODULE-REFS.md).

The result owns the publication and its first `Styxmodref.Cell` in
`reference`. Call [Field.close](close.md) to retire the publication.
The function waits for local publication and exact capture. Invalid
arguments, unavailable initialization, publication refusal or capture
failure raise an exception. Failed capture releases the registration.
Accesses over the returned reference can wait for the peer. Serialize
operations per reference fid.

```limbo
# accesscount has the concrete signature for ref Counter.
field := fields->publishint("/mounted/counter.dis/.var/count", 1, counter, accesscount);
port.send(ref RecordMessage.Typed(ref Message.Modref(field.reference))); # Send the exact field.
```

The [paired example](../../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.md)
publishes two fields from one instance with different permissions.

Use [publishintref](publishintref.md) with `ref object.field` to get a generated accessor.
