# SWF 11–12 · Данные событий StageVideo и доступность хоста

[English](README.md) · [API](../../../doc/AVM2_STAGE_VIDEO_EVENTS.ru.md) · [Исходник](StageVideoEventsMovie.as)

Сконфигурируйте FlashVM с `-DFVM_RUFFLE_ASC_ROOT=/path/to/ruffle` и при
необходимости JIT, затем из каталога сборки выполните:

```sh
cmake --build . --target flashvm_tests_avm2_stage_video_events
ctest -R '^flashvm_tests_avm2_stage_video_events(_swf10|_swf12)?$' -V
```

ASC компилирует исходник в двух режимах оптимизации; бинарный SWF не нужен.
Документ останавливает шкалу кадров, выводит публичные константы, создаёт
события с пропущенными и заданными данными и разрешает классы по имени.
Регистрирует слушатель renderState и посылает искусственное отменяемое
событие; обработчик читает две строки и вызывает preventDefault, поэтому
dispatchEvent возвращает false. Затем Stage подписывается на доступность хоста.

Раннер C++ задаёт число плоскостей хоста, продвигает первый кадр,
подготавливает Stage, меняет число и снова подготавливает вывод. При
начальном нуле ожидается unavailable, available, unavailable. Также
проверяются начальная доступность, отсутствие повтора, объединение изменений,
GC, изоляция контекстов и отказ до исполнения в старых версиях.
Полная [трасса](StageVideoEventsMovie.trace.txt) соответствует начальному нулю.
Тест уничтожает контексты; привязка плоскости, медиафайл и разрешение устройства
не нужны. События не выделяют объекты StageVideo в скрипте.

API: [классы событий](../../../doc/AVM2_STAGE_VIDEO_EVENTS.ru.md),
[fvm_stage_video_configure](../../../doc/FVM_STAGE_VIDEO_CONFIGURE.ru.md),
[fvm_stage_prepare_render](../../../doc/FVM_STAGE_PREPARE_RENDER.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_stage_prepare_render` | function | [include/flashvm/stage.h:118](../../../include/flashvm/stage.h#L118) |
| `fvm_stage_video_configure` | function | [include/flashvm/stage_video.h:68](../../../include/flashvm/stage_video.h#L68) |
<!-- source-links:end -->
