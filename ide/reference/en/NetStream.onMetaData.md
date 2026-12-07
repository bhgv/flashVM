# NetStream.onMetaData

[Русский](../ru/NetStream.onMetaData.md)

Read the first recognized AMF0 metadata object when media is ready to advance.

## Syntax

```actionscript
onMetaData:Function
```

## Parameters

- `callback argument` — AMF0 metadata object or ECMA array. Its fields depend on the authoring tool.

## Result and behavior

Read metadata on the owner. In SWF 8, seeking back to zero can replay available initial metadata.

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM delivers the callback on the movie owner when the corresponding media provider is active.

## Example

Use FLV media with an AMF0 metadata tag at the start.

```actionscript
var connection = new NetConnection();
connection.connect(null);
var stream = new NetStream(connection);
stream.onMetaData = function(info) { trace(info.duration); };
stream.play("demo.flv");
```

## See also

[NetStream.play](NetStream.play.md) · [NetStream.time](NetStream.time.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_STREAM.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#onMetaData)
