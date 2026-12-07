# SharedObject.clear

[Русский](../ru/SharedObject.clear.md)

Remove the stored record and replace the live data property with an empty object. Existing references to the old data are independent afterwards.

## Syntax

```actionscript
clear():Void
```

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM maintains local records in SWF 6–8. Persistence between runs requires host storage, which the desktop player supplies per profile.

## Example

```actionscript
var temporary = SharedObject.getLocal("help-demo-temporary");
if (temporary) { temporary.clear(); }
```

## See also

[SharedObject](SharedObject.md) · [SharedObject.getLocal](SharedObject.getLocal.md) · [SharedObject.flush](SharedObject.flush.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SHARED_OBJECT.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/SharedObject.html#clear%28%29)
