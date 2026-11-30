# Index a shared cell as a table in Limbo

[Русский](STYX-NAMED-TABLE.ru.md) · [Named values](STYX-NAMED-VALUES.md) · [AS and Limbo paths](../../flashVM/doc/STYX_RPC_NAMED_PATH_REFS.md) · [Whole hybrid tables in AS](../../flashVM/doc/STYX_RPC_NAMED_MEMBERS.md)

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
scalar. Use `entry.val()` for owned data when its type is dynamic.
The result may be a scalar or a snapshot of the selected subtree.
`entry.putval(value)` accepts ordinary tagged values, including a
portable graph. Direct assignment to a selected entry accepts `int`,
`real`, `string`, or another Table view. A source on the same cell
adds an edge to the selected node, preserving aliases and cycles.
A source on a different cell supplies an independent copy.

## Send a live entry

`ref cell.items[2]` acquires an independent `ref Cell` for that path.
The equivalent explicit call is `cell.items[2].capture()`. The selector
runs once and later operations follow its saved keys against the current
root. A capture can outlive the Table used to create it.

```limbo
# Cell, Table and Message are imported from the loaded Styxnamed module.
numeric := ref cell.items[2];           # Capture numeric index 2.
textual := cell.items["2"].capture();   # Capture the name "2".
port.send(ref RecordMessage.Typed(ref Message.Shared(numeric)));
port.send(ref RecordMessage.Typed(ref Message.Shared(textual)));
numeric.close();
textual.close();
```

This example assumes `items` contains a hybrid table. Its two keys address
separate entries in both VMs. Pass `cell.items[2].val()` in
`Message.Data` to send a snapshot. A received `Cell` exposes
`getval()`, `setval()`, `view()` and `payload()` with the same
saved key types. [Table.capture](styx-named-api/table_capture.md)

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
The [wire descriptor](../../lib/styxrpc/reference/named_cell.md)
retains numeric and string key types. [Cell.at](styx-named-api/at.md)
can append string keys using canonical decimal coercion while preserving
any typed prefix.

## Run the paired example

The [hybrid table test](../../lib/styxrpc/tests/flashvm/named_table_view.b)
covers distinct numeric and text keys, sparse growth and same-cell aliases.
The [AS and Limbo exchange](../../lib/styxrpc/tests/flashvm/named_path_refs.b)
writes through the Limbo syntax and checks the same value in FlashVM.
The typed round trip shows [capture and validation in Limbo](../../lib/styxrpc/tests/flashvm/named_typed_paths.b)
and [live edits and forwarding in AS](../../lib/styxrpc/tests/flashvm/named_typed_paths.as).

The test builds the nested graph with [Styxvalue.Node and DataGraph](../module/styxvalue.m#L43).
It calls [Styxnamed.Port.send and recv](../module/styxnamed.m) with
[Message.Mixed and Field.Shared](../module/styxnamed.m#L14) to carry both aliases
in one rendezvous. FlashVM changes the numeric and named entries and forwards
both aliases. Limbo checks both paths, a copied Array and an AS root reassignment.

Use the [paired test command](STYX-CHANNEL.md#acceptance) with
`--named`, optionally `--tcp` or `--jit`. The success marker is
`PASS native named RPC paired VMs`.

Protect an individual key or the whole container of a local Table. Protection is shallow and remains in the portable snapshot. [Table.lock](styx-named-api/table_lock.md) · [Table.seal](styx-named-api/table_seal.md) · [Table.delete](styx-named-api/table_delete.md)

## Reference

[`Cell.view`](styx-named-api/view.md) · [`Table.selectname`](styx-named-api/table_selectname.md) · [`Table.selectindex`](styx-named-api/table_selectindex.md) · [`Table.selectbig`](styx-named-api/table_selectbig.md) · [`Table.capture`](styx-named-api/table_capture.md) · [`Table.val`](styx-named-api/table_val.md) · [`Table.putval`](styx-named-api/table_putval.md) · [`Table.asint`](styx-named-api/table_asint.md) · [`Table.asreal`](styx-named-api/table_asreal.md) · [`Table.asstring`](styx-named-api/table_asstring.md) · [`Table.putint`](styx-named-api/table_putint.md) · [`Table.putreal`](styx-named-api/table_putreal.md) · [`Table.putstring`](styx-named-api/table_putstring.md) · [`Table.puttable`](styx-named-api/table_puttable.md) · [`Table.close`](styx-named-api/table_close.md)
