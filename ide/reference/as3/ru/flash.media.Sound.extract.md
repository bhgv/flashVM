# flash.media.Sound.extract

[English](../en/flash.media.Sound.extract.md) · [API](../../../../flashVM/doc/AVM2_SOUND_EXTRACT.ru.md)

`extract(target:ByteArray, length:Number, startPosition:Number = -1):Number`

С SWF 10 читает завершённые внешние MP3 в stereo float32 44,1 кГц. Число и позиция источника в стереокадрах, позиция ByteArray в байтах. Возвращает число записанных кадров, продвигает байтовую позицию и продолжает позицию Sound при отсутствии startPosition. Нужен допущенный источник; микшер и звуковое устройство не нужны.

[Исполняемый урок](../../../../flashVM/examples/actionscript/swf10_sound_extract/README.ru.md)
