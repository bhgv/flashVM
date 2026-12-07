# Sound.duration

[Русский](../ru/Sound.duration.md)

Read the duration of the selected sound in milliseconds. Use getBytesLoaded to track an external request.

## Syntax

```actionscript
duration:Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM uses its linked sound mixer and external MP3 decoder. Actual output and network loading depend on the embedding host.

## Example

Use an authored sound linkage called Bell in the current movie and a player with PCM output.

```actionscript
var sound = new Sound();
sound.attachSound("Bell");
trace(sound.duration);
```

## See also

[Sound](Sound.md) · [Sound.position](Sound.position.md) · [Sound.getBytesLoaded](Sound.getBytesLoaded.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SOUND.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#duration)
