# vfs.resultChannel

[Русский](../ru/vfs.resultChannel.md)

Allocate an owner endpoint to return a typed channel from an exported method. The paired connection hands the other end to the caller.

## Syntax

```actionscript
vfs.resultChannel(elementType:String, slots:Number):Object
```

## Parameters

- `elementType` — Copied element schema without outer tuple parentheses, for example i, s, b or a[s]. Match the declared chan of T.
- `slots` — Exact integer 0–8 per direction. Zero selects a synchronous rendezvous.

## Result and behavior

Construction performs no Styx transfer. The first successful use as a result ties the publication to its result fid. A closed or already transferred endpoint cannot be returned again.

## Availability

- FlashVM extension for a mounted session with DisVM. Call it from the movie or a worker context that supplies vfs.

## Example

```actionscript
var endpoint = vfs.resultChannel("i", 1);
var seeded = endpoint.send(21, channel.NOWAIT);
trace(seeded);
endpoint.close();
```

## See also

[vfs](vfs.md) · [vfs.localChannel](vfs.localChannel.md) · [vfs.publishObject](vfs.publishObject.md) · [FlashVM implementation guide](../../../flashVM/doc/STYX_RPC_RESULT_CHANNEL.md)
