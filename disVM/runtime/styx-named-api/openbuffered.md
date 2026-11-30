# Styxnamed.openbuffered

[Русский](openbuffered.ru.md) · [Declaration](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_port.b) · [Guide](../STYX-NAMED-VALUES.md)

```limbo
openbuffered: fn(path: string, slots: int): ref Port;
```

Load `styxnamed.dis` in the paired DisVM namespace and call `init()`.
Pass a canonical absolute VFS `path` under a writable, traversable
directory. The port converts local tag-plus-body frames to and from
nested S-records. Use zero slots for a rendezvous or 1 through
`Styxnamed->Maxslots` (8) for a FIFO. Other participants join with the same
capacity, including those using [Styxnamed.openrecord](openrecord.md).

Success returns an owned `ref Port` backed by a read/write control fid.
Invalid capacity, a conflicting path or failed I/O raises a Limbo
exception. Enrollment can wait for Styx I/O and returns without waiting
for another participant. Serialize calls on each Port. Release your
participation with `port.close()`. The last close discards queued messages
and frees their cell pins.

```limbo
port := named->openbuffered("/jobs", 2);
port.send(named->packlegacy(ref Message.Data(codec->text("queued"))));
port.close(); # Another enrolled participant can still read the queued message.
```

[`Port.send`](port_send.md) · [`Port.recv`](port_recv.md) · [Complete FlashVM and Limbo example](../../../lib/styxrpc/tests/flashvm/NAMED_BUFFER.md)
