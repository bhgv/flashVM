# Настройка нативных видеоплоскостей (C90)

[English](README.md) · [Руководство](../../../doc/STAGE_VIDEO_PLANES.ru.md) · [Исходник](main.c)

Нативный хост FlashVM может объявить видеоплоскости без окна и внешней
медиабиблиотеки. Пример создаёт VM, задаёт две плоскости, размещает первую
в (10,20) размером 320×180 логических пикселей, забирает запрос обновления,
читает пустой описатель и проверяет, что несуществующий кадр не изменяет
буфер. Затем отключает плоскости, освобождает контекст и runtime.

Настроить с FVM_BUILD_EXAMPLES=ON и FVM_BUILD_TESTS=ON в отдельном каталоге
сборки. Пример C90 работает для NO_MEDIA и MEDIA.

```sh
cmake --build . --target flashvm_examples_embedding_stage_video_main
./flashvm_examples_embedding_stage_video_main
```

Ожидаемый результат: PASS C90 native video plane placement, sampling, camera and empty snapshot.
Пример не имитирует декодер или фактический вывод. Для настоящего потока
и общих снимков: [тесты ScreenVideo и AVC](../../../doc/STAGE_VIDEO_PLANES.ru.md#проверка).

| API | Назначение и владение |
| --- | --- |
| [fvm_stage_video_configure](../../../doc/FVM_STAGE_VIDEO_CONFIGURE.ru.md) | Число плоскостей хоста; отключение освобождает корни источников. |
| [fvm_stage_video_count](../../../doc/FVM_STAGE_VIDEO_COUNT.ru.md) | Прочитать число в локальную память. |
| [fvm_stage_video_place](../../../doc/FVM_STAGE_VIDEO_PLACE.ru.md) | Скопировать геометрию; не удерживает структуру вызывающего. |
| [fvm_stage_video_set_sampling](../../../doc/FVM_STAGE_VIDEO_SET_SAMPLING.ru.md) | Скопировать область источника; не удерживает структуру. |
| [fvm_stage_video_get_sampling](../../../doc/FVM_STAGE_VIDEO_GET_SAMPLING.ru.md) | Получить независимые значения pan/zoom в память хоста. |
| [fvm_stage_video_info](../../../doc/FVM_STAGE_VIDEO_INFO.ru.md) | Скопировать описатель после установки struct_size. |
| [fvm_stage_video_copy](../../../doc/FVM_STAGE_VIDEO_COPY.ru.md) | Для пустой плоскости явно возвращает NOT_FOUND. |
| [fvm_stage_video_composite](../../../doc/FVM_STAGE_VIDEO_COMPOSITE.ru.md) | Наложить плоскости на заимствованные пиксели; без кадра растр неизменен. |
| [fvm_stage_video_attach](../../../doc/FVM_STAGE_VIDEO_ATTACH.ru.md) | Следующий шаг с загруженным NetStream; VM удерживает его до отвязки. |
| [fvm_stage_video_attach_camera](../../../doc/FVM_STAGE_VIDEO_ATTACH_CAMERA.ru.md) | Привязать разрешённую хостом Camera; без доступа к устройству. |
| [fvm_avm1_set_camera_source и fvm_avm1_camera_frame](../../../doc/AVM1_CAMERA.ru.md) | Явное разрешение, синтетический RGBA кадр, mute и отзыв. |

Всё выполняется синхронно в потоке владельца. Отказ ведёт на общий
cleanup; генерируемое медиа и бинарники не коммитятся.

Пример также проверяет, что композиция плоскости без кадра сохраняет цвет фона. Далее через публичный API хост разрешает синтетическую камеру, получает объект Camera.get, привязывает его, подаёт и копирует один RGBA-пиксель, выключает вывод и отзывает разрешение. Физическое устройство не открывается.

Пример задаёт 90° по часовой стрелке, читает оба угла и восстанавливает AUTO перед привязкой камеры.

[fvm_stage_video_set_rotation](../../../doc/FVM_STAGE_VIDEO_SET_ROTATION.ru.md) · [fvm_stage_video_get_rotation](../../../doc/FVM_STAGE_VIDEO_GET_ROTATION.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_camera_frame` | function | [include/flashvm/avm1_camera.h:60](../../../include/flashvm/avm1_camera.h#L60) |
| `fvm_avm1_set_camera_source` | function | [include/flashvm/avm1_camera.h:34](../../../include/flashvm/avm1_camera.h#L34) |
| `fvm_stage_video_attach` | function | [include/flashvm/stage_video.h:82](../../../include/flashvm/stage_video.h#L82) |
| `fvm_stage_video_attach_camera` | function | [include/flashvm/stage_video.h:93](../../../include/flashvm/stage_video.h#L93) |
| `fvm_stage_video_composite` | function | [include/flashvm/stage_video.h:173](../../../include/flashvm/stage_video.h#L173) |
| `fvm_stage_video_configure` | function | [include/flashvm/stage_video.h:68](../../../include/flashvm/stage_video.h#L68) |
| `fvm_stage_video_copy` | function | [include/flashvm/stage_video.h:155](../../../include/flashvm/stage_video.h#L155) |
| `fvm_stage_video_count` | function | [include/flashvm/stage_video.h:73](../../../include/flashvm/stage_video.h#L73) |
| `fvm_stage_video_get_rotation` | function | [include/flashvm/stage_video.h:120](../../../include/flashvm/stage_video.h#L120) |
| `fvm_stage_video_get_sampling` | function | [include/flashvm/stage_video.h:128](../../../include/flashvm/stage_video.h#L128) |
| `fvm_stage_video_info` | function | [include/flashvm/stage_video.h:144](../../../include/flashvm/stage_video.h#L144) |
| `fvm_stage_video_place` | function | [include/flashvm/stage_video.h:100](../../../include/flashvm/stage_video.h#L100) |
| `fvm_stage_video_set_rotation` | function | [include/flashvm/stage_video.h:113](../../../include/flashvm/stage_video.h#L113) |
| `fvm_stage_video_set_sampling` | function | [include/flashvm/stage_video.h:136](../../../include/flashvm/stage_video.h#L136) |
<!-- source-links:end -->
