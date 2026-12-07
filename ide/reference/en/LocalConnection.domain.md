# LocalConnection.domain

[Русский](../ru/LocalConnection.domain.md)

Read the domain used to resolve ordinary channel names. The value comes from the source of the calling movie.

## Syntax

```actionscript
domain():String
```

## Result and behavior

FlashVM uses superdomains for SWF 6 channel naming and exact hostnames for security when either endpoint uses SWF 7 or later.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM supports AMF0 messages in SWF 6–8. In addition to contexts sharing a runtime, native Linux hosts can enable same-user process communication.

## Example

```actionscript
var receiver = new LocalConnection();
trace(receiver.domain());
```

## See also

[LocalConnection](LocalConnection.md) · [LocalConnection.connect](LocalConnection.connect.md) · [LocalConnection.send](LocalConnection.send.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_CONNECTIONS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/LocalConnection.html#domain%28%29)
