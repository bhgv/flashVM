# Sound.onSoundComplete

[Русский](../ru/Sound.onSoundComplete.md)

Receive notification after the last requested repeat of a started sound has finished.

## Syntax

```actionscript
onSoundComplete:Function
```

## Result and behavior

The handler takes no arguments. A stop or source reset cancels any queued completion.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM delivers the callback on the movie owner when the corresponding media provider is active.

## Example

Export an audio asset under the linkage name Bell.

```actionscript
var bell = new Sound();
bell.attachSound("Bell");
bell.onSoundComplete = function() { trace("Finished"); };
bell.start(0, 2);
```

## See also

[Sound.start](Sound.start.md) · [Sound.stop](Sound.stop.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SOUND.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#onSoundComplete)
