# SharedObject.flush

[Русский](../ru/SharedObject.flush.md)

Encode the current record and ask the host to save it now. The desktop store returns a Boolean.

## Syntax

```actionscript
flush([minDiskSpace:Number]):Object
```

## Parameters

- `minDiskSpace` — Optional minimum free space requested, in bytes.

## Result and behavior

The local SOL writer supports AMF0 data with a 1 MiB record cap. Functions and native handles are omitted. Use a host store for persistence.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM maintains local records in SWF 6–8. Persistence between runs requires host storage, which the desktop player supplies per profile.

## Example

```actionscript
var prefs = SharedObject.getLocal("help-demo");
if (prefs) { prefs.data.theme = "light"; trace(prefs.flush(1024)); }
```

## See also

[SharedObject](SharedObject.md) · [SharedObject.getLocal](SharedObject.getLocal.md) · [SharedObject.getSize](SharedObject.getSize.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SHARED_OBJECT.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/SharedObject.html#flush%28%29)
