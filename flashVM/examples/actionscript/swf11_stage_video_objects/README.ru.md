# SWF 11–12 · Объекты StageVideo, NetStream и Camera


**Исторический профиль:** Camera теперь привязывает хозяин через C API; гостевой attachCamera отсутствует до FP11.4 (R23).
[English](README.md) · [API](../../../doc/AVM2_STAGE_VIDEO.ru.md) · [Исходник](StageVideoObjectsMovie.as)

Сконфигурируйте FlashVM вне дерева исходников с `-DFVM_RUFFLE_ASC_ROOT=/path/to/ruffle`.
Соберите и запустите:

```sh
cmake --build . --target flashvm_tests_avm2_stage_video_objects
ctest -R '^flashvm_tests_avm2_stage_video_objects(_swf10|_swf12)?$' -V
```

Хост первоначально настраивает две плоскости. Фильм получает типизированный
вектор, удерживает две идентичности, копирует Rectangle в viewPort и меняет
исходный Rectangle и копию getter для проверки независимости. Отрицательный
размер и запись videoWidth отвергаются. Проверяются начальные pan/zoom, копии Point, независимые оси, отклонение NaN/неверного диапазона и типа, пустой независимый colorSpaces. Фильм привязывает локальный NetStream
к первой плоскости и запрашивает clip.flv; раннер доставляет оригинальный
сжатый красный кадр ScreenVideo, сверяет нативные размеры, пиксельные данные
и CPU-композицию в области (3,4). Следующие render-обработчики сравнивают
снимки гостя с пулом хоста при изменениях 2→1→2→0→1, отвязывают источник
и отвергают старые объекты до и после повторного создания. Слушатель StageVideoEvent проверяет начальное unavailable, software после кадра и переходы при отвязке/повторной привязке; два одинаковых состояния не создают повтор. События не поступают во время доставки данных декодером. Проверяются цель события, отсутствие всплытия/отмены и null colorSpace. [Трасса](StageVideoObjectsMovie.trace.txt)
сверяется точно в интерпретаторе и JIT, в обоих режимах ASC.

Для проверки политики одной плоскости desktop player соберите также
`flashvm_player` и выполните `ctest -R '^flashvm_stage_video_desktop_host$' -V`.
[Исходник desktop](StageVideoPlayerMovie.as) проверяет CPU-плоскость,
viewport и порядок availability и render через SDL dummy.
После восстановления пула хост подаёт синтетический кадр камеры с padding. Гость проверяет типизированную привязку, mute, возобновление и отзыв; раннер сверяет RGBA и углы области вывода. Физическая камера, дисплей, GPU или медиафайл не нужны.

API: [StageVideo](../../../doc/AVM2_STAGE_VIDEO.ru.md),
[события](../../../doc/AVM2_STAGE_VIDEO_EVENTS.ru.md),
[нативные плоскости](../../../doc/STAGE_VIDEO_PLANES.ru.md).
