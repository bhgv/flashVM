# Table.capture

[Русский](table_capture.ru.md) · [Guide](../STYX-NAMED-TABLE.md) · [Declaration](../../module/styxnamed.m#L91) · [Implementation](../../limbo/styxnamed_table.b#L58)

```limbo
capture: fn(table: self ref Table): ref Cell;
```

Acquire an independent Cell lease for a borrowed live Table path. The
result retains the token and every selected key, including its type.
This call waits for attachment to the issuing registry. The source may
close as soon as the call returns. The caller owns the result and closes
it with [Cell.close](../../module/styxnamed.m#L177).

| Condition | Result |
| --- | --- |
| Root view with no selectors | A new lease on the root cell. |
| Selected member, including a missing terminal key | A lease that resolves the path when used. |
| Closed source, invalid path encoding or failed attachment | A Limbo exception. |

Paths allow up to 32 keys and 65,536 bytes including the token and tag.
Read the current value with [Cell.getval](getval.md). Mutate the
shared entry with [Cell.setval](setval.md). Serialize operations on
a single lease.

```limbo
entry := ref cell.items[2]; # Hosted syntax for cell.items[2].capture().
port.send(ref RecordMessage.Typed(ref Message.Shared(entry)));
entry.close();
```

The hosted syntax uses `Cell` and `Table` imported from the loaded
Styxnamed module. The [paired example](../../../lib/styxrpc/tests/flashvm/named_typed_paths.b)
also sends the string key `"2"`.
