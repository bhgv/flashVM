# Protected Table entries across FlashVM and DisVM

[Русский](TABLE-ACCESS.ru.md) · [AS2 literal](../../../../compiler/as2/view/TABLE-LITERAL.md) · [Limbo Table](../../../../disVM/runtime/STYX-NAMED-TABLE.md) · [Wire attributes](../../reference/table_access.md)

The [entry SWF](table-access_pair.as) opens `/table-access-rpc`, sends its Table by value and reads two replies. [The AS2 source fixture](table-access_source.as) uses a string key `"2"` and a numeric key `2`. The first begins at `null` with protection and the second can be assigned. A numeric constant at index 3 leaves the string key `"3"` independent.

1. The AS fixture tries assignment and deletion on each protected slot and deletes one writable member. It holds an Array inside a readonly Table and changes an Array element.
2. The [Limbo application](table-access_pair.b) reads the snapshot and opens a view of a writable Cell containing that graph. A write through a second path to the same Table honors the same constant key. The Limbo code changes numeric `2` and the nested Array, then sends the updated snapshot and closes both leases.
3. Limbo creates its own Table. It calls [Table.lock](../../../../disVM/runtime/styx-named-api/table_lock.md) on `label`, deletes a scratch field and calls [Table.seal](../../../../disVM/runtime/styx-named-api/table_seal.md) on the root. It sends the sealed table and closes its local view.
4. [The AS2 reply fixture](table-access_returned.as) checks both graphs, writes the writable keys, and tries replacing or deleting protected slots. It returns a proof string and retires its channel participant. Limbo prints `PASS native table-access RPC paired VMs` after checking the exact results.

The companion [pick tutorial](PICK-RECORD.md) shows the same protection on a live `tag`. The underlying active Limbo record still exposes its writable fields.

```sh
ctest --test-dir <build> -R 'styxrpc-native-(table-access|pick-record)' --output-on-failure
```

Use a [paired test build](../../README.md) with DisVM, FlashVM, AS2 View, FIR and the SWF linker. The runner exercises the interpreter and JIT over Unix sockets and TCP.
