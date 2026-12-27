# StageVideo и Stage.stageVideos (R10)

[English](AVM2_STAGE_VIDEO.md) · [Классы событий](AVM2_STAGE_VIDEO_EVENTS.ru.md) · [Нативные плоскости](STAGE_VIDEO_PLANES.ru.md) · [Примеры](../examples/actionscript/swf11_stage_video_objects/README.ru.md)

StageVideo — объект вывода владельца над существующим источником NetStream
и нативной видеоплоскостью FlashVM. Это не DisplayObject. Его пиксели
накладываются под обычным display list, без обычного объекта Video.
Первичная привязка AS3 допускает `flash.media.StageVideo`,
`Vector.<StageVideo>` и доступный только для чтения `Stage.stageVideos`
начиная с FP10.2 (SWF 11–12 с AUTO). Базовый EventDispatcher использует
существующий механизм событий. [renderState](AVM2_STAGE_VIDEO_EVENTS.ru.md#доставка-renderstate-владельцем) сообщает готовность CPU-кадра перед обычным render.

Хост настраивает пул из 0–4 нативных видеоплоскостей независимо от
возможностей декодера. Общий desktop/offscreen player включает **одну
CPU-плоскость** в SWF 11 и выше; контексты встраивания по-прежнему начинают
с нуля и выбирают число через [fvm_stage_video_configure](FVM_STAGE_VIDEO_CONFIGURE.ru.md).
Ни одна политика не заявляет аппаратный декодер. Вызывающие фильмы из другой
области безопасности не получают список плоскостей документа.

## Поддержанный API

| Член | Контракт |
| --- | --- |
| `Stage.stageVideos:Vector.<StageVideo>` | Только чтение. Новый снимок текущего пула в виде изначально фиксированного вектора в порядке индексов. Элементы сохраняют идентичность пока существует плоскость. Изменение вектора не меняет пул. |
| `StageVideo` | Выделяется только Stage. Явное конструирование вызывает ArgumentError. |
| `StageVideo.viewPort:Rectangle` | Копируемая область вывода в логических пикселях Stage. Getter возвращает отдельный Rectangle; setter копирует конечные координаты и неотрицательные размеры. Нулевой размер скрывает плоскость. Ошибка геометрии вызывает ArgumentError, не меняя размещение. |
| `StageVideo.depth:int` | Знаковый порядок видеоплоскостей по возрастанию, затем индекс хоста, под обычными объектами. |
| `StageVideo.videoWidth:int`, `videoHeight:int` | Только чтение: размеры удерживаемого представленного изображения источника, ноль без кадра. |
| `StageVideo.attachNetStream(netStream:NetStream):void` | Удерживать поток данного контекста и показывать его снимки. null отвязывает. Без нового декодера, сетевых разрешений и права читать пиксели. |

Объект плоскости — управляемая ссылка, не сырой указатель или номер.
Stage хранит каждый объект в закрытом управляемом кэше, объект удерживает
Stage. GC видит эти связи. Уменьшение пула сразу снимает связи старших
объектов; повторный рост создаёт новые идентичности. Сохранённый удалённый
объект не может читать размещение или вызвать attachNetStream на новой
плоскости с тем же индексом (IllegalOperationError). Замена фильма удаляет
старые объекты и привязки, сохраняя только число плоскостей хоста.
Обычные Video и происхождение данных NetStream не изменяются.

```as3
var planes:Vector.<StageVideo> = stage.stageVideos;
if (planes.length != 0) {
    var plane:* = planes[0];
    plane.viewPort = new Rectangle(0, 0, 320, 180);
    plane.depth = 0;
    plane.attachNetStream(stream);
}
```

Пример использует динамическую ссылку для вызовов членов: закреплённый
независимый SDK ASC объявляет StageVideo, но не полный список его членов.
FlashVM всё равно проверяет точный нативный класс, тип данных и действительный
объект. Реализация не предоставляется заглушкой SDK.

## Проверка и ограничения

[Пример ASC](../examples/actionscript/swf11_stage_video_objects/StageVideoObjectsMovie.as)
проверяет типизированный вектор, идентичность, копирование viewport, откат
ошибки, поля только для чтения, GC, привязку и отвязку. Хост генерирует
собственный сжатый кадр ScreenVideo; проверяются декодированный красный RGBA
и его размещение в композиции без обычного Video. Тест уменьшает, увеличивает
и удаляет плоскости, затем проверяет отказ чтения/привязки старых объектов
и новые идентичности. SWF 10 отклоняется в старых профилях; SWF 11–12
исполняются с обоими настройками ASC и движками VM. Пример desktop проверяет
политику одной плоскости и порядок уведомления availability до render в SDL dummy.

Пока отсутствуют attachCamera из скрипта, pan/zoom, colorSpaces и
согласованные цветовые метаданные,
аппаратный вывод и полная историческая/AIR-совместимость. Тесты покрывают
локальный логический/CPU-тракт, но не все сценарии sandbox и физические устройства.

Реализация: [привязка StageVideo](../src/avm2/stage_video_objects.cpp),
[интеграция Stage](../src/avm2/stage.cpp), [нативный API хоста](../src/capi/stage_video_c.cpp),
[раннер ASC/хоста](../tests/avm2_stage_video_objects.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_stage_video_configure` | function | [include/flashvm/stage_video.h:50](../include/flashvm/stage_video.h#L50) |
<!-- source-links:end -->
