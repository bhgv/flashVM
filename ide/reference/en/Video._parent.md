# Video._parent

[Русский](../ru/Video._parent.md)

Read the MovieClip holding this Video instance.

## Syntax

```actionscript
_parent:MovieClip
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM uses its SWF display and decoder support in both players. Optional MEDIA codecs, camera grants and stream providers depend on the host.

## Example

Place an authored Video named screen on the same timeline before running this code.

```actionscript
trace(screen._parent._name);
```

## See also

[Video](Video.md) · [MovieClip._parent](MovieClip._parent.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_VIDEO.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Video.html#_parent)
