# LocalConnection.connect

[Русский](../ru/LocalConnection.connect.md)

Register this object as the receiver for one name. The method is delivered later through the owner loop.

## Syntax

```actionscript
connect(connectionName:String):Boolean
```

## Parameters

- `connectionName` — Case-insensitive channel name. A normal name uses the current domain. An unqualified name beginning with _ selects a shared name.

## Result and behavior

Returns whether registration succeeded. Releasing the receiver allows the name to be registered again.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM supports AMF0 messages in SWF 6–8. In addition to contexts sharing a runtime, native Linux hosts can enable same-user process communication.

## Example

```actionscript
var receiver = new LocalConnection();
receiver.updateLabel = function(text) { trace(text); };
trace(receiver.connect("preview"));
```

## See also

[LocalConnection](LocalConnection.md) · [LocalConnection.send](LocalConnection.send.md) · [LocalConnection.close](LocalConnection.close.md) · [LocalConnection.domain](LocalConnection.domain.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_CONNECTIONS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/LocalConnection.html#connect%28%29)
