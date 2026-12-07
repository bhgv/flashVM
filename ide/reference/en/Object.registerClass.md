# Object.registerClass

[Русский](../ru/Object.registerClass.md)

Associate an exported MovieClip linkage identifier with a constructor. A later attachment of that linkage can initialize a scripted instance.

## Syntax

```actionscript
registerClass(name:String, theClass:Function):Boolean
```

## Parameters

- `name` — Linkage identifier assigned to an exported symbol.
- `theClass` — Constructor or null to remove the registration.

## Result and behavior

Returns whether the registration changed successfully. Case matching depends on the loaded movie version.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

Export a MovieClip in the library under the linkage ID Badge.

```actionscript
var initBadge = function() { this.caption = "Ready"; };
trace(Object.registerClass("Badge", initBadge));
var instance = _root.attachMovie("Badge", "badge", 1);
```

## See also

[Object](Object.md) · [MovieClip.attachMovie](MovieClip.attachMovie.md) · [FlashVM implementation guide](../../../flashVM/doc/OBJECT_REGISTER_CLASS_CASE.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Object.html#registerClass%28%29)
