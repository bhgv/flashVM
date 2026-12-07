# Table

[Русский](../ru/Table.md)

Create a local table with separate numeric and named keys. It can be created without a VFS session.

```actionscript
var table = new Table();
table[1] = 42;
table["1"] = "label";
trace(table[1]);
```
