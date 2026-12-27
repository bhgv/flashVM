# Embedded video SWF6 / Встроенное видео SWF6

**Build:** executable files are generated from source; see [source-only builds](../../../docs/SOURCE-ONLY.md).


`video-only.swf` contains a two-second Sorenson Spark movie at 160×120 and 12 fps.
`video-audio.swf` adds a 440 Hz, 22,050 Hz mono MP3 stream. Both fixtures are
uncompressed SWF6 files generated from synthetic sources.

Build the desktop player with `MEDIA` and AGG or Cairo using the
[static FFmpeg SDK](../../../flashVM/external/ffmpeg/README.md). Enable SDL audio
to hear the MP3 fixture. Run the following commands from this example folder.

```sh
flashvm_player --frames 24 video-only.swf
flashvm_player --frames 24 video-audio.swf
```

The first film shows moving test graphics. The second uses the same embedded
pictures and the player's root MP3 output. FlashVM reads DefineVideoStream and
VideoFrame and selects pictures using the display placement ratio. The stage
transform, masks and effects use the same bitmap paint path as other SWF art.
The MEDIA build supports Sorenson Spark, ScreenVideo and VP6, including alpha.
A build without the codec returns `FVM_UNSUPPORTED` when importing the scene.
The ActionScript Video and NetStream APIs are outside this embedded path.

## По-русски

`video-only.swf` показывает двухсекундный ролик Sorenson Spark с размером
160×120 и частотой 12 кадров/с. `video-audio.swf` добавляет монофонический MP3
с тоном 440 Гц и частотой дискретизации 22 050 Гц. Оба файла SWF6 созданы
из синтетических источников.

Нужен настольный плеер с MEDIA и AGG или Cairo. Для звука второго ролика
подключите SDL audio. Команды выше запускаются из папки примера. На экране
видна движущаяся тестовая графика. Во втором ролике плеер также воспроизводит
корневую звуковую дорожку. FlashVM читает DefineVideoStream и VideoFrame,
выбирая кадр по Ratio у экземпляра на сцене. Преобразования, маски и фильтры
используют обычную растровую заливку. MEDIA поддерживает Sorenson Spark,
ScreenVideo и VP6, в том числе с альфа-каналом. При отсутствии декодера импорт
сцены возвращает `FVM_UNSUPPORTED`. Классы AS Video и NetStream остаются
отдельной задачей.

## Fixture generation / Генерация примеров

`bash build.sh` regenerates both files with FFmpeg using the SWF muxer, FLV
encoder and libmp3lame. Existing fixtures are ready to run. The player decodes
with library calls using its bundled SDK configuration.

`bash build.sh` создаёт оба файла с помощью FFmpeg с muxer SWF, encoder FLV
и libmp3lame. Готовые файлы уже включены в репозиторий. Плеер декодирует их
библиотечными вызовами SDK.

```sh
ffprobe -v error -show_streams video-audio.swf
ffmpeg -i video-only.swf -frames:v 1 first-frame.png
```
