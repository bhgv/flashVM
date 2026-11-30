# RecordPort.send

[Русский](record_send.ru.md) · [Declaration](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_record.b) · [Guide](../STYX-NAMED-VALUES.md#byte-frames)

```limbo
port.send("OK");
```

`port.send(value [, mode])` accepts simple values, `ref Table`,
`SRecord`, `SRecordData` and explicit `RecordMessage` picks. Use
`RawRecords` for bytes of a complete frame, or `ByteRecords` for body bytes.

Send one `ref RecordMessage` on an open `ref RecordPort` in the paired
namespace. A value is encoded under its schema. A `Bytes` variant is
framed with its original schema, or the byte-data tag for a standalone
body. A `Framed` variant forwards the complete S-record.

The call waits for a reader or a FIFO slot and returns when accepted.
The queue retains the live cells carried by an accepted record until
the receiver can attach them. A missing value, invalid frame, rejected
descriptor, closed port or failed I/O raises a Limbo exception.
Serialize operations on the port.

[RecordPort.recv](record_recv.md) · [S-record format](../../../flashVM/doc/UNIBUS_SRECORD.md)
