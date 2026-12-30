# Кадры камеры хоста в AVM1

[English](AVM1_CAMERA.md) · [Видео AVM1](AVM1_VIDEO.ru.md) · [Мультимедиа](MULTIMEDIA_BRIDGES.md)

Встраиваемое приложение может предоставить контексту FlashVM одну явно
разрешённую камеру. Приложение открывает и останавливает устройство и
управляет его разрешениями. Источник доступен фильмам в данном контексте.
Выберите контекст, фильмы которого должны иметь этот доступ.

SWF 11–12 также могут показывать источник в [плоскости StageVideo](AVM2_STAGE_VIDEO.ru.md#живая-камера). Отзыв разрешения удаляет все такие привязки.

Установите стандартную библиотеку и вызовите
[`fvm_avm1_set_camera_source`](../include/flashvm/avm1_camera.h#L34) в потоке-владельце с непустым именем UTF-8.
Для SWF 6 и новее в `Camera.names` появляется одна запись.
`Camera.get()` и `Camera.get(0)` возвращают эту камеру. Другие индексы
и обращение в контексте без камеры возвращают null.

Для отображения используйте авторскую поверхность Video с именем
например `preview`.

```actionscript
var camera = Camera.get();
if (camera != null) {
    preview.attachVideo(camera);
    camera.onStatus = function(info) {
        trace(info.code);
    };
}
```

Камера предоставляет `name`, `index`, `width`, `height`, `fps` и `muted`.
Размеры берутся из последнего полученного кадра и до него равны нулю.
Первый кадр переводит `muted` в false и доставляет `Camera.Unmuted`.
Отключение вывода очищает присоединённые поверхности и при активном
захвате доставляет `Camera.Muted`. Скрипт может заменить источник на
NetStream или отсоединить его через `preview.attachVideo(null)`.

`camera.setMode(320, 240, 15, true)` запрашивает новый режим захвата.
Значения по умолчанию составляют 160 × 120 пикселей, 15 кадров/с и приоритет
размеров кадра. `fps` сообщает запрошенную частоту. Хост применяет запрос
к разрешённой камере между вызовами сценария. [API запроса режима](FVM_AVM1_CAMERA_TAKE_MODE.ru.md)

`camera.setCursor(visible)` запрашивает видимость курсора в следующих
кадрах источника, способного включать курсор в захват. Хост может забрать
последний запрос между вызовами сценария. Кадры Linux V4L2 сохраняют
пиксели, которые выдало устройство. Указатель рабочего стола независимо
управляется вызовами AS3 `Mouse.hide()` и `Mouse.show()`.
[API запроса курсора](FVM_AVM1_CAMERA_TAKE_CURSOR.ru.md)

`currentFps` возвращает частоту получения кадров за интервал до 16 последних
кадров. До получения хотя бы двух кадров с метками времени, при отключённой
камере или после секунды без кадров возвращается ноль. Смена режима,
размеров кадра или разрыв последовательности меток запускает новый замер.
[Измерение частоты](../src/standard/camera_rate.inc)

## Захват с камеры в Linux

```sh
flashvm_player --list-cameras
flashvm_player --camera /dev/video0 preview.swf
```

Первая команда выводит доступные номерные устройства с потоковым захватом YUYV.
Вторая разрешает доступ к указанному устройству первому локальному
контексту SWF. Запускайте с этим разрешением только доверенный фильм и код,
который он загружает. После замены корня новый фильм запускается без камеры.
Параметр рассчитан на один локальный SWF и синхронное воспроизведение.
Без `--camera` плеер оставляет устройства закрытыми. `--mute` управляет звуком.

Устройство должно поддерживать одноплоскостный прогрессивный захват YUYV
и буферы V4L2 с отображением в память. Плеер запрашивает 640 × 480 и
использует согласованный драйвером размер в заданных пределах. Получение
кадров не блокирует цикл плеера. При отключении устройства контекст отзывает
доступ и очищает присоединённые поверхности. Плеер применяет `setMode` к тому
же дескриптору V4L2. При отказе драйвера он по возможности восстанавливает
прежний режим. Если устройство сообщает дискретные размеры и интервалы
кадров, `favorArea=false` задаёт приоритет частоты. Хост передаёт монотонные
метки V4L2 для расчёта `currentFps`. Детектор движения и публикация потока
остаются в работе.

Для проверки с выделенным устройством задайте
`FLASHVM_TEST_V4L2_DEVICE=/dev/video0` при запуске тестов CTest
`flashvm_native_camera`. Они проверяют частоту захвата в AVM1 и читают пиксели из `Video`.
Задайте `FLASHVM_TEST_V4L2_RESIZE=320x180`, чтобы проверить переключение во
время захвата, если устройство поддерживает этот режим.

## Контракт хоста

```c
FVM_Result fvm_avm1_set_camera_source(FVM_Context *context, const char *name);
FVM_Result fvm_avm1_camera_frame(FVM_Context *context, const FVM_MediaFrame *frame);
```

Обе функции работают с действующим контекстом в потоке-владельце между
вызовами скрипта и нативных обработчиков. При регистрации VM копирует
`name`. Null отзывает доступ и очищает прежний источник. Новое имя
заменяет камеру. Старая ссылка Camera остаётся выключенной. Предел имени
задаёт [`FVM_AVM1_CAMERA_NAME_MAX_BYTES`](../include/flashvm/avm1_camera.h#L13).

Для показа передайте один кадр [`FVM_MEDIA_VIDEO`](../include/flashvm/multimedia.h#L21) в формате RGBA8. В строке
должны помещаться все её пиксели, а `size` должен покрывать все строки.
VM копирует пиксели до возврата функции и учитывает отступы `stride`.
Null вместо кадра выключает вывод и оставляет камеру доступной для
`Camera.get()`. Если устройство работает в другом потоке, передайте
готовый кадр потоку-владельцу перед публикацией. Установите
`has_timestamp` и передайте `seconds` из одних монотонных часов захвата,
если они доступны. Иначе частота определяется по времени доставки в
потоке-владельце. Хост с [`fvm_camera_open`](../include/flashvm/multimedia.h#L156)
может использовать результат [`fvm_media_read`](../include/flashvm/multimedia.h#L161) в пределах срока жизни кадра.

При успехе возвращается [`FVM_OK`](../include/flashvm/flashvm.h#L44). Недопустимые аргументы, геометрия кадра и
вложенный вызов из обработчика дают [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Публикация без
зарегистрированной камеры и регистрация до установки стандартной библиотеки
возвращают [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49). Ошибки выделения памяти, отрисовки или
`Camera.onStatus` передаются вызывающему.

[Открытые объявления](../include/flashvm/avm1_camera.h) · [Реализация](../src/standard/camera.cpp) · [Проверка Video](../tests/swf_video_class.cpp)

Ограничение выдачи по URL фильма — [fvm_avm2_set_camera_source_for_movie](AVM2_CAPTURE_GRANTS.ru.md) · [fvm_avm2_set_microphone_source_for_movie](AVM2_CAPTURE_GRANTS.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_camera_frame` | function | [include/flashvm/avm1_camera.h:60](../include/flashvm/avm1_camera.h#L60) |
| `FVM_AVM1_CAMERA_NAME_MAX_BYTES` | macro / define | [include/flashvm/avm1_camera.h:13](../include/flashvm/avm1_camera.h#L13) |
| `fvm_avm1_set_camera_source` | function | [include/flashvm/avm1_camera.h:34](../include/flashvm/avm1_camera.h#L34) |
| `fvm_avm2_set_camera_source_for_movie` | function | [include/flashvm/avm1_camera.h:50](../include/flashvm/avm1_camera.h#L50) |
| `fvm_avm2_set_microphone_source_for_movie` | function | [include/flashvm/avm1_microphone.h:43](../include/flashvm/avm1_microphone.h#L43) |
| `fvm_camera_open` | function | [include/flashvm/multimedia.h:156](../include/flashvm/multimedia.h#L156) |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_media_read` | function | [include/flashvm/multimedia.h:161](../include/flashvm/multimedia.h#L161) |
| `FVM_MEDIA_VIDEO` | macro / define | [include/flashvm/multimedia.h:21](../include/flashvm/multimedia.h#L21) |
| `FVM_MediaFrame` | struct | [include/flashvm/multimedia.h:40](../include/flashvm/multimedia.h#L40) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
