# Port.recv

[Русский](port_recv.ru.md) · [Declaration](../../module/styxnamed.m#L62) · [Implementation](../../limbo/styxnamed_port.b#L65) · [Byte frame guide](../STYX-NAMED-VALUES.md#byte-frames)

```limbo
port.recv(): array of byte
```

Take the oldest queued frame from an open `ref Port` in the paired
namespace, or wait for a writer. The returned byte array belongs to
the caller and contains one complete message frame. A closed port,
malformed reply or failed I/O raises a Limbo exception. Serialize
operations on this port.

A frame can contain cell descriptors. The reading fid holds those
cells through its next operation or close. Use [`unpack`](unpack.md)
to decode the message and attach any needed references before that point.

```limbo
frame := port.recv();
message := named->unpack(frame);
```

[`recvval`](recvval.md) performs both operations in one call.
