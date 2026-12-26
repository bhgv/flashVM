# flash.media.Sound.play

[English](../en/flash.media.Sound.play.md) · [API](../../../../flashVM/doc/AVM2_SOUND_PLAY.ru.md)

`play(startTime:Number = 0, loops:int = 0, sndTransform:SoundTransform = null):SoundChannel`

Запустить декодированный источник или, начиная с SWF 10, динамический Sound с подпиской sampleData и потоковым хостом. Блоки запрашиваются в потоке VM, первый — после возврата play, не в нативном аудиопотоке. Остановка канала отменяет генерацию; короткий последний блок доигрывает и доставляет SOUND_COMPLETE. Null означает отсутствие допущенного источника или хоста.

[Открыть запускаемый урок](../../../../flashVM/examples/actionscript/swf10_dynamic_sound/README.ru.md)
