# Sound.onLoad

[Русский](../ru/Sound.onLoad.md)

Observe completion of an external Sound request.

## Syntax

```actionscript
onLoad:Function
```

## Parameters

- `callback argument` — Boolean success status.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM delivers the callback on the movie owner when the corresponding media provider is active.

## Example

Place bell.mp3 next to the SWF and enable loading.

```actionscript
var sound = new Sound();
sound.onLoad = function(success) { if (success) { sound.start(); } };
sound.loadSound("bell.mp3", false);
```

## See also

[Sound.loadSound](Sound.loadSound.md) · [Sound.start](Sound.start.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SOUND.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#onLoad)
