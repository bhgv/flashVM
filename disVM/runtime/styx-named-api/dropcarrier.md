# Styxnamed.dropcarrier

[Русский](dropcarrier.ru.md) · [Declaration](../../module/styxnamed.m) · [Carriers](../STYX-NAMED-VALUES.md) · [Implementation](../../limbo/styxnamed_carrier.b)

```limbo
dropcarrier(frame: array of byte)
```

Load and initialize Styxnamed. Supply a complete carrier frame obtained from [a raw native channel read](../STYX-NAMED-VALUES.md#native-byte-channels). If it contains a ticket, retire that ticket in the paired registry. Complete ordinary frames need no cleanup. Releasing an already claimed ticket is harmless. The call can perform I/O and raises when the frame is invalid or the registry fails.
