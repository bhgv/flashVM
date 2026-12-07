# Sound.getBytesTotal

[Русский](../ru/Sound.getBytesTotal.md)

Read the total source byte count reported for the current MP3 request. A zero total can indicate an unknown size.

## Syntax

```actionscript
getBytesTotal():Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM uses its linked sound mixer and external MP3 decoder. Actual output and network loading depend on the embedding host.

## Example

Supply bell.mp3 through the resource provider.

```actionscript
var sound = new Sound();
sound.onLoad = function(ready) { trace(sound.getBytesTotal()); };
sound.loadSound("bell.mp3", false);
```

## See also

[Sound](Sound.md) · [Sound.getBytesLoaded](Sound.getBytesLoaded.md) · [Sound.loadSound](Sound.loadSound.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SOUND.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#getBytesTotal%28%29)
