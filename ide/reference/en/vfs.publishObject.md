# vfs.publishObject

[Русский](../ru/vfs.publishObject.md)

Publish selected methods of an ActionScript receiver as a typed module for the paired DisVM. The receiver stays on the FlashVM owner.

## Syntax

```actionscript
vfs.publishObject(name:String, receiver:Object, [info:Object], ...descriptors):Boolean
```

## Parameters

- `name` — Module basename exposed to the peer under mounted/. Use a single filename component.
- `receiver` — Object retained for the publication. Its named methods must handle the declared parameter and result types.
- `info` — Optional module description before the descriptors. Export names and signatures in the description must match the published methods.
- `descriptors` — Pass 1–8 method descriptions. [export, member] declares fn(int): int. A shaped description also supplies the signature, argument schema and result schema. Graph and channel profiles add their profile field.

## Result and behavior

Returns true after admission. Duplicate or malformed publications fail. The movie retains one published image until it is replaced or disconnected.

## Availability

- FlashVM extension available on the movie owner in a paired player with a local Styx publisher. Use the paired DisVM connection to consume it.

## Example

```actionscript
var receiver = new Object();
receiver.apply = function(value) { return value + 1; };
trace(vfs.publishObject("help-sample.dis", receiver, ["update", "apply"])); // true
```

## See also

[vfs](vfs.md) · [vfs.loadModule](vfs.loadModule.md) · [vfs.resultChannel](vfs.resultChannel.md) · [vfs.moduleInfo](vfs.moduleInfo.md) · [FlashVM implementation guide](../../../flashVM/doc/STYX_RPC_PUBLISH_OBJECT.md)
