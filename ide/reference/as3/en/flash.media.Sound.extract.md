# flash.media.Sound.extract

[Русский](../ru/flash.media.Sound.extract.md) · [API](../../../../flashVM/doc/AVM2_SOUND_EXTRACT.md)

`extract(target:ByteArray, length:Number, startPosition:Number = -1):Number`

From SWF 10, read completed external MP3 data as stereo float32 at 44.1 kHz. Count and source position are in stereo frames, the ByteArray cursor is in bytes. Return actual written frame count, advance the byte cursor, and resume the Sound cursor when startPosition is omitted. Requires admitted source provenance; no mixer or audio device needed.

[Open runnable tutorial](../../../../flashVM/examples/actionscript/swf10_sound_extract/README.md)
