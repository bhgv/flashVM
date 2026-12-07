# Styxnamed.open

[Русский](open.ru.md) · [Declaration](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_record.b) · [Guide](../STYX-NAMED-VALUES.md)

```limbo
open: fn(target: string): ref RecordPort;
```

Load and initialize `Styxnamed` in the shared Styx session. An absolute
`target` opens a named rendezvous with zero slots. FlashVM uses `vfs.chan(path)`
for the same rendezvous. An empty `target` creates a growing private queue.
Pass the 48 lowercase hex digits from `port.token` to join a private channel
on a separate fid. ActionScript `new Channel(token)` accepts the same value.
The default receive mode is `MixedRecords`.

A successful call returns an owned port. Enrollment can wait for VFS I/O
and finishes without waiting for another participant. A rejected path or
failed I/O raises a Limbo exception. Serialize calls on the port and
close it when done.

```limbo
port := named->open("/jobs");
job := port.recv();
port.close();
```

[RecordPort.send](record_send.md) · [RecordPort.recv](record_recv.md) · [Private FIFO example](../../../lib/styxrpc/tests/flashvm/PRIVATE_CHANNEL.md)
