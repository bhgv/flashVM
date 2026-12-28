# MovieClip.isPlaying и кубический GraphicsPath (FP11.0 / SWF13)

[English](AVM2_TIMELINE_PATHS.md) · [Учебный пример](../examples/actionscript/swf13_timeline_paths/README.ru.md)

## Наблюдение локального таймлайна

`MovieClip.isPlaying:Boolean` — свойство только для чтения. Оно сообщает
нативный локальный флаг воспроизведения, а не изменение кадров по часам
или приостановку всего хоста. Команды `play()`, `stop()`,
`gotoAndPlay()`, `gotoAndStop()` меняют одно состояние для интерпретатора,
JIT и хоста. Свойства нет у Sprite и Stage. Остановка таймлайна родителя
не останавливает дочерний клип.

Getter использует существующий открытый C ABI
[`fvm_movieclip_get_playback_info`](../include/flashvm/movieclip.h#L105)
без выделения памяти и вызовов пользовательских getter. Начальное и
однокадровое поведение соответствует нативному флагу FlashVM;
дифференциальная проверка с оригинальным Adobe Player пока открыта.

## Кубический GraphicsPath

`GraphicsPath.cubicCurveTo(controlX1:Number, controlY1:Number,
controlX2:Number, controlY2:Number, anchorX:Number, anchorY:Number):void`
дописывает команду `GraphicsPathCommand.CUBIC_CURVE_TO` (6) и шесть
координат в существующие живые векторы или создаёт недостающие.
Общие C-функции проверки и добавления сохраняют идентичность векторов;
неверные координаты и фиксированные векторы отклоняются без частичной
записи. Результат поступает в имеющийся конвейер drawPath.

```actionscript
var path:GraphicsPath = new GraphicsPath();
path.moveTo(10, 10);
path.cubicCurveTo(10, 90, 90, 90, 90, 10);
path.lineTo(10, 10);
graphics.beginFill(0x5080C0);
graphics.drawPath(path.commands, path.data);
graphics.endFill();
```

Три новых трейта допускаются по эффективному профилю вызывающего фильма:
FP11.0 в SWF13. Они фиксированы и не перечисляются. Старые профили
сохраняют прежние методы GraphicsPath без новых имён. C ABI контуров
по-прежнему принимает явную версию контейнера; исторический допуск всех
прямых методов Graphics и потребителей необработанных векторов требует
отдельного аудита.

Исторический контекст: [MovieClip](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display/MovieClip.html),
[GraphicsPath](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display/GraphicsPath.html).
Тесты ASC собираются из исходников; это не полный дифференциальный
набор Adobe и не тест скорости GPU.
См. также: [stopAllMovieClips](AVM2_STOP_ALL_MOVIE_CLIPS.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_movieclip_get_playback_info` | function | [include/flashvm/movieclip.h:105](../include/flashvm/movieclip.h#L105) |
<!-- source-links:end -->
