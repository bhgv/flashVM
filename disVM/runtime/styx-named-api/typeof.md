# Styxnamed.typeof

[Русский](typeof.ru.md) · [Styxnamed](../STYX-NAMED-VALUES.md) · [Module](../../module/styxnamed.m) · [Source](../../limbo/styxnamed_table.b)

```limbo
typeof(table: ref Table): string
```

Load and initialize Styxnamed. Pass a `ref Table` or a selected
slot such as `table["key"]`. Native exports report their declared
`int`, `big` or `string` type without reading the value. A dynamic
cell reports the stored value type at the time of the call. A read from
a shared cell can perform I/O. `nil` returns `"null"`. A closed view or
invalid path raises an exception.

```limbo
typeof: import named;
kind := typeof(table["amount"]);
```
