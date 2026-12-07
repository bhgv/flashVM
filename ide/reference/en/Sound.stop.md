# Sound.stop

[Русский](../ru/Sound.stop.md)

Stop matching audio playback and cancel its completion callback. Specify a linkage to limit the stop to that sound.

## Syntax

```actionscript
stop([linkageID:String]):Void
```

## Parameters

- `linkageID` — Optional library linkage. Omitting it stops the matching group or the movie's audio for an untargeted linked Sound. An external MP3 receiver stops its own external voices.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM uses its linked sound mixer and external MP3 decoder. Actual output and network loading depend on the embedding host.

## Example

Use an authored sound linkage called Bell in the current movie and a player with PCM output.

```actionscript
var sound = new Sound();
sound.attachSound("Bell");
sound.start();
var timer = setTimeout(function() { sound.stop("Bell"); }, 250);
```

## See also

[Sound](Sound.md) · [Sound.start](Sound.start.md) · [stopAllSounds](stopAllSounds.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SOUND.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#stop%28%29)
