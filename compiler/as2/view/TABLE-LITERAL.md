# table and readonly table

[Русский](TABLE-LITERAL.ru.md) · [Grammar](view.atg) · [FlashVM implementation](../../../flashVM/src/standard/limbo_table.inc)

Use a Table literal to initialize named and indexed entries and declare which of them can be changed.

```actionscript
var row = table { const tag: "Caption", text: "Ready" };
var view = readonly table { label: "Result", items: [1, 2] };
```

- A key can be an identifier, a quoted String, or a nonnegative decimal integer in the AS2 View literal range 0 through 2,147,483,647. Numeric `2` and String `"2"` select different entries.
- `const` applies to the following key. `readonly` protects the entire new Table from adding, changing, or deleting own slots.
- Each initializer is evaluated once, left to right. The limit is eight entries per literal. A duplicate in one key domain or a direct `ref` initializer for a protected slot fails construction. A protected slot can hold another Table or Array whose own access policy still applies.

The returned Table belongs to the current FlashVM. Creation does no Styx I/O. Read, enumerate and pass the Table as an ordinary value. Assignment to a protected slot leaves it intact and `delete` returns `false`. ActionScript `null`, also written `nil` in AS2 View, is an initialized value.

```actionscript
var item = table { const label: null, count: 1 };
item.label = "ignored";
item.count = 2;
var deleted = delete item.label; // false
view.items[0] = 7;              // The nested Array is writable.
```

StyxRPC snapshots keep this policy. Create an independent mutable Table and put the selected members in it to edit a copy. Its nested values retain their own policies.

[Paired tutorial](../../../lib/styxrpc/tests/flashvm/TABLE-ACCESS.md) · [Limbo values](LIMBO-VALUES.md)
