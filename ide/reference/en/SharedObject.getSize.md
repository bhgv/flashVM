# SharedObject.getSize

[Русский](../ru/SharedObject.getSize.md)

Measure the encoded current record size in bytes. Use this estimate before a flush or to diagnose growth.

## Syntax

```actionscript
getSize():Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM maintains local records in SWF 6–8. Persistence between runs requires host storage, which the desktop player supplies per profile.

## Example

```actionscript
var prefs = SharedObject.getLocal("help-demo");
if (prefs) { prefs.data.volume = 60; trace(prefs.getSize()); }
```

## See also

[SharedObject](SharedObject.md) · [SharedObject.flush](SharedObject.flush.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SHARED_OBJECT.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/SharedObject.html#getSize%28%29)
