# Mixed channel message schema

[Русский](channel_messages.ru.md) · [Identity](../include/styxrpc/channel_messages.h) · [Custom messages](custom_messages.md)

The standard mixed exchange registers `styxrpc.srecord` version 1.
Each payload contains one complete checked S-record. Its tag describes
the value. The direction-local UniBus declaration maps the transport
tag to the schema name and version. It has no effect on the tag of the
S-record inside that payload.

| S-record tag | Body |
| --- | --- |
| 18, Int32 | Four bytes, signed big-endian. |
| 3, Number | Eight binary64 bytes, big-endian. |
| 5, Boolean | One byte, zero or one. |
| 4, String | Counted UTF-8/WTF-8 bytes, including embedded zero bytes. |
| 6, null | Empty. |
| 2, IntRef | An [Int32 reference descriptor](int_variable_refs.md) in the server's issuer session. |

The [exchange](exchange.md) API accepts and returns these scalar kinds in
their local SDK representation. In wire view it returns the complete
record. Publish a custom exchange root with
[styxrpc_messages_publish](messages_publish.md) and register the chosen
incoming handlers and outgoing identities. Use the owner thread and
keep callback state alive until close. [messages_flush](messages_flush.md)
sends pending bytes from a client.
