# Styxnamed.packlegacy

[Русский](packlegacy.ru.md) · [Declaration](../../module/styxnamed.m) · [Carriers](../STYX-NAMED-VALUES.md) · [Implementation](../../limbo/styxnamed.b)

```limbo
packlegacy(message: ref Message): array of byte
```

Load and initialize Styxnamed. Encode a non-nil typed Message as an owned byte array for an original-profile peer, including `vfs.refChannel(carrier, "legacy")`. The call may read attached references. Keep publications alive during use. Malformed data or closed attachments raise.
