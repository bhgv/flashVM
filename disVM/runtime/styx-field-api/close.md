# Styxfield.Field.close

[Русский](close.ru.md) · [Guide](../STYX-NATIVE-FIELDS.md) · [Declaration](../../module/styxfield.m#L18) · [Implementation](../../limbo/styxfield.b#L139)

```limbo
close: fn(field: self ref Field);
```

Retire the publication owned by the non-nil Field from
[publishint](publishint.md). Release its reference fid, signal the owner
and wait for the owner to release the registration. The native fd close
worker can finish removing the entry after this function returns.
Depublish before reusing the pathname and wait until the old entry is gone.

Call from a serialized owner of the Field. Successive close calls are
harmless. The wait includes any callback in progress. A write already
executed by the callback can be visible. After withdrawal, existing and
deferred references to the old Qid become stale. The reference's own
[Cell.close](../styx-modref-api/close.md) releases only that fid.

```limbo
field.close(); # Retire this publication after the last intended use.
```
