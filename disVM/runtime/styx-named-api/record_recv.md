# RecordPort.recv

[Русский](record_recv.ru.md) · [Declaration](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_record.b) · [Guide](../STYX-NAMED-VALUES.md#byte-frames)

```limbo
record := port.recv();
body := port.recv(Styxnamed->ByteRecords);
```

Read the oldest S-record from an open `ref RecordPort` in the paired
namespace. With an empty queue, the call waits for a writer. Serialize
operations on the same port.

| Mode | Return value |
| --- | --- |
| Omitted or `DefaultRecords` | The mode selected at open time |
| `MixedRecords` | A decoded `RecordMessage` pick, with any live references attached |
| `RawRecords` | `RecordMessage.Framed` with the complete checked record |
| `ByteRecords` | `RecordMessage.Bytes` with the checked body and its original schema |

The hosted Limbo compiler supplies the omitted mode. An explicit mode
applies only to its call. An invalid mode raises before consuming a
record. A closed port, malformed frame or failed I/O raises a Limbo
exception. A returned frame or body containing a registry cell owns an
independent lease. Its nested records can be forwarded after the port
advances or closes. Keeping only a copy returned by `bytes()` keeps the
bytes. Keep the view alive while replaying the cell. Close decoded live
references when finished with them.

[RecordPort.send](record_send.md) · [S-record format](../../../flashVM/doc/UNIBUS_SRECORD.md)
