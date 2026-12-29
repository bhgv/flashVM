# StageVideo.attachCamera (SWF17 / FP11.4)

[English](AVM2_STAGE_VIDEO_ATTACH_CAMERA.md) · [StageVideo](AVM2_STAGE_VIDEO.ru.md) ·
[C API владельца](FVM_STAGE_VIDEO_ATTACH_CAMERA.ru.md) · [Источник Camera](AVM1_CAMERA.md)

```actionscript
public function attachCamera(camera:Camera):void
```

Начиная с FlashVM 0.2756 метод доступен вызывающему SWF с допуском FP11.4
(SWF17 с AUTO либо FP11.4). Старый вызывающий не может читать или
вызывать метод даже с плоскостью или связанным методом из нового домена.
Метод — фиксированный неперечисляемый трейт; `in` и `hasOwnProperty`
отражают тот же допуск. Его нельзя перезаписать.

Хост предварительно настраивает видеоплоскость и разрешает Camera через
существующий API камеры. Гость передаёт текущую Camera, полученную
`Camera.getCamera()`, либо null для отвязки текущего источника. Метод
синхронный в потоке владельца, не открывает устройство и не запрашивает
разрешения. Он не предоставляет доступ к чтению кадров или сети.
Все нативные потребители источника используют общий удерживаемый кадр.
Повторная привязка того же источника ничего не изменяет; размещение и
pan/zoom сохраняются при смене источника. Mute очищает изображение,
сохраняя привязку; отзыв/замена камеры владельцем удаляет все её привязки.
Новая разрешённая Camera требует явной привязки. Удалённые объекты
плоскостей не связываются заново, даже при повторном использовании индекса.

| Ошибка | Результат |
| --- | --- |
| Вызывающему недоступен FP11.4 | ReferenceError 1069 (чтение/вызов); запись отсутствующего члена 1056 |
| Попытка заменить допустимый метод | ReferenceError 1074 |
| Неверное число аргументов | ArgumentError 1063 |
| Неверный тип | TypeError 1034 |
| Прежде разрешённая, но отозванная Camera | ArgumentError 2004 |
| Удалённая плоскость | IllegalOperationError 2014 |

При этих ошибках источник не изменяется. Null отвязывает как NetStream,
так и Camera. Undefined приводится к null существующим преобразованием
ссылочных типов. Старый `attachNetStream(null)` сохраняет поведение.
Владелец передаёт `renderState` (software/unavailable) только при изменении
на границе вывода; это готовность CPU-кадра, не заявление об аппаратуре.

## Пример

```actionscript
import flash.media.Camera;
import flash.media.StageVideo;
import flash.events.StageVideoEvent;

if (stage.stageVideos.length != 0) {
    var video:StageVideo = stage.stageVideos[0];
    video.viewPort = new flash.geom.Rectangle(0, 0, 320, 240);
    video.addEventListener(StageVideoEvent.RENDER_STATE, function(e:StageVideoEvent):void {
        trace(e.status);
    });
    var camera:Camera = Camera.getCamera();
    if (camera != null) {
        video.attachCamera(camera);
    }
}
```

Нужны разрешение владельца и настроенная плоскость. Пример иллюстративный;
[самостоятельный ABC-тест](../tests/avm2_stage_video_camera.cpp) работает
без ASC и физического устройства. Он проверяет оба движка, смешанные
домены SWF13–17, захват метода, точную копию пикселей и семь переходов
renderState владельца, mute/revoke и удалённые объекты. Приёмка на
аппаратуре и историческом Adobe Player остаётся отдельной задачей.

[Версионный диспетчер](../src/avm2/stage_video_attach.cpp) ·
[Плоскости владельца](../src/capi/stage_video_c.cpp) · [События](AVM2_STAGE_VIDEO_EVENTS.ru.md).

Ограничение выдачи по URL фильма — [fvm_avm2_set_camera_source_for_movie](AVM2_CAPTURE_GRANTS.ru.md) · [fvm_avm2_set_microphone_source_for_movie](AVM2_CAPTURE_GRANTS.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm2_set_camera_source_for_movie` | function | [include/flashvm/avm1_camera.h:50](../include/flashvm/avm1_camera.h#L50) |
| `fvm_avm2_set_microphone_source_for_movie` | function | [include/flashvm/avm1_microphone.h:43](../include/flashvm/avm1_microphone.h#L43) |
<!-- source-links:end -->
