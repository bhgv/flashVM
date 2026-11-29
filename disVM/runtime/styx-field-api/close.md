# Styxfield.Field.close

[Русский](close.ru.md) · [Guide](../STYX-NATIVE-FIELDS.md) · [Declaration](../../module/styxfield.m#L18) · [Implementation](../../limbo/styxfield.b#L167)

```limbo
close: fn(field: self ref Field);
```

Withdraw the publication of a non-nil Field, close its own reference
and wait for the serving process to acknowledge retirement. After
acknowledgement the old Qid stops serving requests. The call can wait for
an active callback. A later close on the same Field is harmless.

Serialize Field operations on their owner. A write already
executed by the callback can be visible. After withdrawal, existing and
deferred references to the old Qid become stale. The reference's own
[Cell.close](../styx-modref-api/close.md) releases only that fid.

```limbo
field.close(); # Retire this publication after the last intended use.
```
