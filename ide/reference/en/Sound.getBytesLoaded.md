# Sound.getBytesLoaded

[Русский](../ru/Sound.getBytesLoaded.md)

Read the number of source bytes delivered for the current external MP3 request.

## Syntax

```actionscript
getBytesLoaded():Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM uses its linked sound mixer and external MP3 decoder. Actual output and network loading depend on the embedding host.

## Example

Supply bell.mp3 through the resource provider.

```actionscript
var sound = new Sound();
sound.onLoad = function(ready) { trace(sound.getBytesLoaded()); };
sound.loadSound("bell.mp3", false);
```

## See also

[Sound](Sound.md) · [Sound.getBytesTotal](Sound.getBytesTotal.md) · [Sound.loadSound](Sound.loadSound.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SOUND.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#getBytesLoaded%28%29)
