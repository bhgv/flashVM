# Button._url

[Русский](../ru/Button._url.md)

Read the URL of the movie supplying the button. FlashVM uses loaded movie metadata in the display tree.

## Syntax

```actionscript
_url:String
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes the prototype on authored SWF 6–8 buttons. SWF 8 adds visual filters and blending. Works through the same renderer in the paired player.

## Example

Place an authored button named actionButton on the root timeline. The examples use that live instance.

```actionscript
var button = _root.actionButton;
trace(button._url);
```

## See also

[Button](Button.md) · [MovieClip._url](MovieClip._url.md) · [FlashVM implementation guide](../../../flashVM/doc/SWF_BUTTON_GRID.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Button.html#_url)
