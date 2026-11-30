# Styxnamed.unpacklegacy

[Русский](unpacklegacy.ru.md) · [Declaration](../../module/styxnamed.m) · [Carriers](../STYX-NAMED-VALUES.md) · [Implementation](../../limbo/styxnamed.b)

```limbo
unpacklegacy(frame: array of byte): ref Message
```

Load and initialize Styxnamed. Decode one previous-profile frame into an owned Message. The call may open attached references. Close independently attached cells after use. Invalid frames and stale or foreign references raise.
