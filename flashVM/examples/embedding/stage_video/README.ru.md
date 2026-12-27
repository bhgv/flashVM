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

Ожидаемый результат: PASS C90 native video plane placement and empty snapshot.
Пример не имитирует декодер или фактический вывод. Для настоящего потока
и общих снимков: [тесты ScreenVideo и AVC](../../../doc/STAGE_VIDEO_PLANES.ru.md#проверка).

| API | Назначение и владение |
| --- | --- |
| [fvm_stage_video_configure](../../../doc/FVM_STAGE_VIDEO_CONFIGURE.ru.md) | Число плоскостей хоста; отключение освобождает корни источников. |
| [fvm_stage_video_count](../../../doc/FVM_STAGE_VIDEO_COUNT.ru.md) | Прочитать число в локальную память. |
| [fvm_stage_video_place](../../../doc/FVM_STAGE_VIDEO_PLACE.ru.md) | Скопировать геометрию; не удерживает структуру вызывающего. |
| [fvm_stage_video_info](../../../doc/FVM_STAGE_VIDEO_INFO.ru.md) | Скопировать описатель после установки struct_size. |
| [fvm_stage_video_copy](../../../doc/FVM_STAGE_VIDEO_COPY.ru.md) | Для пустой плоскости явно возвращает NOT_FOUND. |
| [fvm_stage_video_composite](../../../doc/FVM_STAGE_VIDEO_COMPOSITE.ru.md) | Наложить плоскости на заимствованные пиксели; без кадра растр неизменен. |
| [fvm_stage_video_attach](../../../doc/FVM_STAGE_VIDEO_ATTACH.ru.md) | Следующий шаг с загруженным NetStream; VM удерживает его до отвязки. |

Всё выполняется синхронно в потоке владельца. Отказ ведёт на общий
cleanup; генерируемое медиа и бинарники не коммитятся.

Пример также проверяет, что композиция плоскости без кадра сохраняет цвет фона.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_stage_video_attach` | function | [include/flashvm/stage_video.h:64](../../../include/flashvm/stage_video.h#L64) |
| `fvm_stage_video_composite` | function | [include/flashvm/stage_video.h:108](../../../include/flashvm/stage_video.h#L108) |
| `fvm_stage_video_configure` | function | [include/flashvm/stage_video.h:50](../../../include/flashvm/stage_video.h#L50) |
| `fvm_stage_video_copy` | function | [include/flashvm/stage_video.h:90](../../../include/flashvm/stage_video.h#L90) |
| `fvm_stage_video_count` | function | [include/flashvm/stage_video.h:55](../../../include/flashvm/stage_video.h#L55) |
| `fvm_stage_video_info` | function | [include/flashvm/stage_video.h:79](../../../include/flashvm/stage_video.h#L79) |
| `fvm_stage_video_place` | function | [include/flashvm/stage_video.h:71](../../../include/flashvm/stage_video.h#L71) |
<!-- source-links:end -->
