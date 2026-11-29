# Share a native Limbo ADT field

[Русский](STYX-NATIVE-FIELDS.ru.md) · [Module declaration](../module/styxfield.m) · [Transport](STYX-MODULE-REFS.md)

Use `Styxfield` when an application already holds a native Limbo ADT and
another participant needs to read or write one of its `int` fields.
Hosted Limbo captures the field with `ref object.field`. Styxfield keeps the original
instance in a dedicated Limbo process and serves each access on that
process. Other Limbo code can still read and assign the original field.
The remote binding follows the published instance when a Limbo variable
is later rebound.

The adapter publishes a four-byte file with
[Styxnodes.publishat](styx-nodes-publishat.md) and captures its exact Qid
through [Styxmodref.capturelocal](styx-modref-api/capturelocal.md).
[Message.Modref](../module/styxnamed.m#L23) carries that Int32 reference
across the same StyxRPC session. A C SDK client can open the same descriptor
with the [module reference port](../../lib/styxrpc/reference/module_ref_port.md).
The file access and the forwarded reference use the ordinary module-reference profile.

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
port.sendvalue(ref Message.Modref(field.reference)); # Transfer the writable reference.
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
fresh identity. Closing the registration hands retirement to the native
FD worker, so wait for the old entry to disappear before reusing the name.

[Runnable example](../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.md) ·
[Styxfield.publishintref](styx-field-api/publishintref.md) · [Styxfield.init](styx-field-api/init.md)
