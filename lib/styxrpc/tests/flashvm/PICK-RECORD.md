# Publish a native Limbo pick record

[Русский](PICK-RECORD.ru.md) · [Styxfield.publishrecord](../../../../disVM/runtime/styx-field-api/publishrecord.md) · [Styxfield.publishrecords](../../../../disVM/runtime/styx-field-api/publishrecords.md) · [AS2 View toTuple](../../../../compiler/as2/view/LIMBO-TO-TUPLE.md)

The paired [Limbo application](pick-record_pair.b) defines and owns this ADT.

```limbo
Choice: adt {
    id: int;
    pick {
    Title or Caption =>
        text: string;
        marks: array of int;
    Count =>
        amount: big;
    Empty =>
    }
};
```

`Title` and `Caption` share a layout and retain their individual names. `Count` has a distinct payload. `Empty` has only the common field `id`.

1. The runner creates `/mounted/pick-record.dis/.var/`. Limbo initializes Styxfield and Styxnamed, constructs a `Caption` and publishes it by passing its inferred case reference to `publishrecord`. Compiler-generated accessors reserve the common and active fields. The group sends its Table shape and exact live references on `/pick-record-rpc`.
2. The [AS2 entry point](pick-record_pair.as) reads the message with `port.recv()`. [The single-record example](pick-record_single.as) declares the same fields in AS2 View, where labels sharing a layout are declared separately. `Choice.toTuple(original)` reads the exact `Caption` tag and gives the Array `[7, "native", marks]`. `marks[0]` is 12. The script also constructs a local `Title` and gets its tuple without declaring a variable type. The unrecognized lowercase tag `caption` yields `undefined`. Assignments to `original.tag` leave the case unchanged, and deleting it returns `false`.
3. After this acknowledgement Limbo closes the first group and publishes an Array containing two aliases of the same `Caption`, a `Count`, a nil slot and an `Empty`. It checks that the inactive `amount` export does not exist under the `Caption`. It also writes a common field through an alias in a local [Table projection](../../../../disVM/runtime/styx-named-api/project.md).
4. The [AS2 array example](pick-record_rows.as) writes `rows[0].id = 19`, `rows[2].text = "flash"` and `rows[2].marks[0] = 27`. Both indices access the same native object. It writes the decimal String `"9007199254740993"` to `rows[1].amount` to retain all 64 bits. Nil is seen as `null` and the `Empty` tuple contains just `id`.
5. Limbo checks the original objects with `pick`. It closes the group, verifies that the live index was withdrawn, and closes the port. The program prints `PASS native pick-record RPC paired VMs`. StyxRPC carries the same Table and reference frames as for ordinary groups. A busy publication path raises an exception and releases the new group's partial reservations.

Configure the StyxRPC test build with the installed DisVM and FlashVM runner and compiler paths. The registered tests run with the interpreter and JIT over Unix sockets and TCP.

```sh
ctest --test-dir <build> -R 'styxrpc-native-pick-record' --output-on-failure
```

[Paired build options](../../README.md) · [Runner](mixed_pair.py) · [Ordinary native record and recursive value example](AGGREGATE.md)
