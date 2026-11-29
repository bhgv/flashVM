# Index a shared cell as a table in Limbo

[Русский](STYX-NAMED-TABLE.ru.md) · [Named values](STYX-NAMED-VALUES.md) · [AS and Limbo paths](../../flashVM/doc/STYX_RPC_NAMED_PATH_REFS.md)

Use `Styxnamed->Table` to read and write a shared data graph whose fields
are known at runtime. The hosted Limbo compiler resolves `cell.items`
as a string selector and `cell[index]` as a typed selector. The resulting
path retains the cell and resolves against the current value. Limbo can
work with plain Array, Object and hybrid table nodes in the same graph.

## Use the view

Load and initialize `Styxnamed`. Import both `Cell` and `Table` from the
loaded variable. The borrowed `root` below is a live `ref Cell`, such as
one obtained from `Message.Shared` on the named channel.

```limbo
Cell, Table: import named; # named is the loaded Styxnamed module.

cell := root.view();      # Own an independent lease to this shared data graph.
root.close();             # cell and its child views still hold their lease.
n: int;
n = cell["items"][2];     # Read the value using the declared destination type.
cell.items[2] = 99;       # Write the same entry. The peer sees the change.
entry := cell.items[2];   # Inference retains a Table path for repeated use.
current := int entry;     # Read the current Number as an exact Int32.
cell.close();             # Close the lease shared by cell and entry.
```

An explicit `real entry` or `string entry` reads the corresponding
scalar. Use `entry.value()` for owned data when its type is dynamic.
The result may be a scalar or a snapshot of the selected subtree.
`entry.putvalue(value)` accepts ordinary tagged values, including a
portable graph. Direct assignment to a selected entry accepts `int`,
`real`, `string`, or another Table view. A source on the same cell
adds an edge to the selected node, preserving aliases and cycles.
A source on a different cell supplies an independent copy.

## Keys

| Container | Key rules |
| --- | --- |
| FVMG hybrid table | Integers select numeric slots. Strings select named fields. `cell[2]` and `cell["2"]` are distinct. |
| Plain Array | Canonical decimal strings and integer indices select the same entry. `length` can be read, and a write at a supported index extends the Array. |
| Plain Object | Keys select own data. Canonical decimal names use indexed storage. |

Numeric selectors accept `int` and `big` in the UInt32 graph range
0 through 4,294,967,294. Array writes allow 0 through 2,147,483,646.
A terminal missing key produces an undefined boxed value. Reading it as
a scalar raises. A missing intermediate container raises on access.
Use brackets for a field with a name that collides with an ADT member.
A view preserves up to 32 selectors. The bound includes any inherited
path from the original Cell.

## Writes and lifetime

A selected read gets one current frame. A selected write edits a portable
own-data graph and commits at the sampled root revision. A conflict permits
at most eight total attempts. An I/O error can leave the outcome uncertain
after submission. Read the current value before repeating a write.
The frame limit is 65,536 bytes including the tag. When Limbo rebuilds
the graph it preserves portable own data. Prototypes, callbacks and
other VM-specific metadata are outside that data model.

All subviews of one `view()` share its fid. Serialize their operations.
Two calls to `view()` own separate fids and can operate independently.
The named-cell protocol is unchanged. Typed selector kinds stay in these
Limbo views. Use the existing [Cell.at](styx-named-api/at.md) path
descriptor for transmission under its existing key rules.

## Run the paired example

The [hybrid table test](../../lib/styxrpc/tests/flashvm/named_table_view.b)
covers distinct numeric and text keys, sparse growth and same-cell aliases.
The [AS and Limbo exchange](../../lib/styxrpc/tests/flashvm/named_path_refs.b)
writes through the Limbo syntax and checks the same value in FlashVM.
Use the [paired test command](STYX-CHANNEL.md#acceptance) with
`--named`, optionally `--tcp` or `--jit`. The success marker is
`PASS native named RPC paired VMs`.

## Reference

[`Cell.view`](styx-named-api/view.md) · [`Table.selectname`](styx-named-api/table_selectname.md) · [`Table.selectindex`](styx-named-api/table_selectindex.md) · [`Table.selectbig`](styx-named-api/table_selectbig.md) · [`Table.value`](styx-named-api/table_value.md) · [`Table.putvalue`](styx-named-api/table_putvalue.md) · [`Table.asint`](styx-named-api/table_asint.md) · [`Table.asreal`](styx-named-api/table_asreal.md) · [`Table.asstring`](styx-named-api/table_asstring.md) · [`Table.putint`](styx-named-api/table_putint.md) · [`Table.putreal`](styx-named-api/table_putreal.md) · [`Table.putstring`](styx-named-api/table_putstring.md) · [`Table.puttable`](styx-named-api/table_puttable.md) · [`Table.close`](styx-named-api/table_close.md)
