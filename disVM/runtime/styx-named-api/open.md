# Styxnamed.open

[Русский](open.ru.md) · [Declaration](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_record.b) · [Guide](../STYX-NAMED-VALUES.md)

```limbo
open: fn(path: string): ref RecordPort;
```

Load and initialize `Styxnamed`. Pass a canonical absolute path in the
paired namespace. This opens a rendezvous with the unified nested S-record
profile and typed receives by default. Both participants use the same
path with zero slots. FlashVM uses `vfs.chan(path)` for the same rendezvous.

A successful call returns an owned port. Enrollment can wait for VFS I/O
and finishes without waiting for another participant. A rejected path or
failed I/O raises a Limbo exception. Serialize calls on the port and
close it when done.

```limbo
port := named->open("/jobs");
job := port.recv();
port.close();
```

[RecordPort.send](record_send.md) · [RecordPort.recv](record_recv.md)
