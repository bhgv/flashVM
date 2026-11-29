# Table.asbig

[Русский](table_asbig.ru.md) · [Projection](project.md) · [Implementation](../../limbo/styxnamed_table.b)

```limbo
table.asbig(): big
```

Read a signed Limbo `big` from the selected path of an open Table. A copied value or registry cell must contain an exact integral Number in range or canonical decimal text. A live module export preserves its native integer bytes. Missing data, nonintegral values, overflow, an invalid decimal or a closed/stale lease raises an exception.

Use a loaded Styxnamed module and a selected Table. Live I/O may block and uses the existing lease. Serialize access to that handle.

```limbo
wide := big view.data[0];
```
