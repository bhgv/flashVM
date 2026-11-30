# Share a native Limbo ADT field

[Русский](STYX-NATIVE-FIELDS.ru.md) · [Module declaration](../module/styxfield.m) · [Transport](STYX-MODULE-REFS.md) · [Native groups](STYX-NATIVE-GROUPS.md)

`Styxfield` lets a peer read and edit an `int`, `big` or `string` field
of an existing Limbo ADT. It can also capture one element of a native
array. The compiler keeps the exact receiver or array and its
once-evaluated index. The publisher serves requests in a separate Limbo
process. Direct Limbo operations and remote aliases use the same storage.

The adapter publishes a file with the selected scalar kind and captures
its exact Qid. `Message.Modref` carries one reference. In
`Message.Structure`, several references can supply the names and
indices of one copied graph. The peer uses ordinary AS reads and
assignments at those locations. DisVM and the C SDK use the same wire
formats. [Reference format](../../lib/styxrpc/reference/module_refs.md) ·
[Structured message](../../lib/styxrpc/reference/named_channel.md#structured-graph-with-live-slots)

## Limbo publisher

Include `sys.m`, `styxnamed.m` and `styxfield.m` in the application.
Load and [initialize Styxfield](styx-field-api/init.md). The parent
directory of the example export must exist. The example uses
`/mounted/counter.dis/.var/count`.

```limbo
Counter: adt {
    count: int; # Live field of the native Limbo instance.
};

# Import Field from loaded fields and Message from loaded named.
counter := ref Counter(41);
entry := ref counter.count; # Save the selected instance and field now.
field := fields->publishintref("/mounted/counter.dis/.var/count", 1, entry);
port.send(ref RecordMessage.Typed(ref Message.Modref(field.reference))); # Transfer the writable reference.
proof := port.recv(); # Wait for AS to complete its write.
current := counter.count; # 99 after the ActionScript example.
field.close(); # Withdraw the publication and release its reference.
```

You can also pass `ref counter.count` directly to
[publishintref](styx-field-api/publishintref.md). The compiler evaluates
the receiver expression once, including a computed receiver such as
`ref pickcounter().count`. A saved capture continues to select the
original instance after assigning another ADT to `counter`. Capture
itself performs no network I/O. A field selected inside a `pick` arm
retains the variant check in the generated accessor. An accessor called
with an incompatible tag declines before touching the field.

Choose mode `0` for read-only publication. If the application needs
validation or other logic on access, supply your own typed callback
with [publishint](styx-field-api/publishint.md). Both APIs publish an
Int32. Use application synchronization for changes across several fields.

## ActionScript participant

```actionscript
var port = vfs.chan("/jobs"); // Join the same named session as the publisher.
var fields = []; // Use a fresh member for the incoming binding.
fields.count = port.recv(); // Attach the published Int32 field.
var before = fields.count; // 41 from the native Limbo instance.
fields.count = 99; // Send one write to that same field.
var written = port.send(true); // Let Limbo read the original ADT and close the field.
var closed = port.delete(); // Retire this channel participant.
```

To relay the reference, use `port.send(ref fields.count)`. To send its current
value, use `port.send(fields.count)`. A top-level ActionScript assignment
to a local alias replaces the binding. Member assignment to `fields.count`
writes through it. [AS recv](../../flashVM/doc/STYX_RPC_NAMED_RECV.md) ·
[AS send](../../flashVM/doc/STYX_RPC_NAMED_SEND.md)

## Lifetime and acceptance

Closing the channel leaves references usable while the publication lives.
The publisher calls [Field.close](styx-field-api/close.md) to withdraw the
field. Withdrawal retires its Qid. A later publication at that path has a
fresh identity. Explicit close withdraws the publication before returning.
Collection can later retire the auxiliary fid.

[Runnable example](../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.md) ·
[Styxfield.publishintref](styx-field-api/publishintref.md) · [Styxfield.init](styx-field-api/init.md)

## Other scalar kinds

| Limbo | Limbo access | AS value |
| --- | --- | --- |
| `int` | `Cell.read()`, `Cell.write(value)` | Exact signed Int32 Number. |
| `big` | `Cell.readbig()`, `Cell.writebig(value)` | Decimal String. Assigning `"9007199254740993"` keeps every bit. |
| `string` | `Cell.readstring()`, `Cell.writestring(value)` | String of up to 1024 UTF-8 bytes or null for nil. |

```limbo
entry := ref state.values[index]; # state.values is array of big.
value := fields->publishbigref("/mounted/counter.dis/.var/value", 1, entry);
port.send(ref RecordMessage.Typed(ref Message.Modref(value.reference)));
```

A native array keeps its length. The capture holds the original array
even if the program assigns a fresh array to `state.values`.
A nested field such as `ref state.child.count` holds the selected child ADT.
To present those locations as `q.items[2]` and `q.child.count` in AS,
map paths to references in `Message.Structure`. The paired example maps
four distinct slots.
[Runnable pair](../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.md) ·
[publishbigref](styx-field-api/publishbigref.md) ·
[publishstringref](styx-field-api/publishstringref.md)

The capture `ref rows[index].amount` also accepts an inline ADT field. The compiler evaluates the array and index once. Later read and write operations follow the current record at that position. [Paired example](../../lib/styxrpc/tests/flashvm/INLINE-RECORD.md)
