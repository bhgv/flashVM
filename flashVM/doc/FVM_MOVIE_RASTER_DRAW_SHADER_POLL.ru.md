# fvm_movie_raster_draw_shader_poll

[English](FVM_MOVIE_RASTER_DRAW_SHADER_POLL.md) · [Удерживаемые Shader-слои](PBJ_SHADER_LAYER.ru.md) · [Туториал C90](../examples/embedding/movie_raster_poll/README.ru.md)

## C ABI

Публичный заголовок: [flashvm/movie_raster.h](../include/flashvm/movie_raster.h).
Непрозрачная запись независима от исходной VM. API предоставляет захват,
обычный вывод, вывод с опросом и освобождение без закрытых заголовков C++.
Собирается с FlashVM и растровым бэкендом.

```c
FVM_Result fvm_movie_raster_draw_shader_poll(
    const FVM_MovieRaster *job, FVM_RasterSurface *surface,
    size_t scratch_limit, FVM_PbjGridPoll poll, void *opaque);
```

| Аргумент | Контракт |
| --- | --- |
| job | Заимствованная допустимая запись из [`fvm_movie_raster_capture`](../include/flashvm/movie_raster.h#L19) или внутреннего регистратора; размеры фиксированы. |
| surface | RGBA8-строки вызывающего с совпадающими положительными размерами и шагом не меньше width × 4. Память остаётся живой и доступной на запись до возврата. |
| scratch_limit | Максимум частного растра кадра и вложенных временных слоёв в байтах, ограничен существующим пределом воспроизведения 96 МиБ. Не глобальный лимит аллокатора: декодер, план и кэш имеют отдельные существующие лимиты. |
| poll | Необязательный callback [`FVM_PbjGridPoll`](../include/flashvm/pbj_grid.h#L39) перед каждым *выполняемым* выходным отсчётом PBJ: (opaque, completed, total). Отсчёт начинается заново для каждого выполнения шейдера. Null отключает callback. |
| opaque | Данные вызывающего, заимствованные только до возврата. |

Callback возвращает [FVM_OK](../include/flashvm/flashvm.h#L44) для продолжения или иной статус для остановки.
Не изменять запись, не входить повторно в неё или VM и не бросать исключения
через C ABI. Callback не сохраняется в записанном состоянии. Готовые
пиксели из кэша и операции не-PBJ не вызывают опрос отсчётов. Отказ опроса
не является ошибкой выделения для повторной попытки или поводом пропустить
обязательный фильтр.

## Публикация

Функция рисует в новом приватном упакованном кадре, включая фон и вложенные
слои. При успехе видимые байты строк копируются в surface, лишние байты шага
сохраняются. При любом отказе весь целевой растр вызывающего остаётся без
изменений. Полностью завершённые независимые записи кэша могут оставаться
пригодными к повторному использованию, даже если отказал более поздний
слой. Незавершённый слой не кэшируется.

Прежний [`fvm_movie_raster_draw`](../include/flashvm/movie_raster.h#L24) доступен приложениям, которым не нужен
приватный выходной кадр или опрос. Захват выполняет владелец, после успеха
освобождать запись через [`fvm_movie_raster_destroy`](../include/flashvm/movie_raster.h#L70). Публичный ABI общий
для сцен из интерпретатора и JIT.

Синхронная композиция в потоке владельца использует тот же рубеж отсчёта
с существующим счётчиком работы и проверкой остановки рабочего потока.
BitmapData.draw уже выполняет временную растеризацию и при отказе не
публикует результат. При обычном рендеринге movieclip более ранние команды
могут быть выполнены до отказа; для полного отката кадра использовать
атомарный API с опросом.

## Проверка

[Нативная регрессия](../tests/display_shader_filter.cpp) проверяет отказ на
последнем отсчёте, точную сохранность кадра, слишком малый бюджет,
заполнение строк, попадание в готовый кэш и общий бюджет владельца с
внешним scope. [Туториал C90](../examples/embedding/movie_raster_poll/main.c)
захватывает фильм AS3 в интерпретаторе и JIT, уничтожает VM, отклоняет
последний отсчёт, повторяет вывод и проверяет точные пиксели. Собранные
фильмы в репозитории не хранятся.

Текущая область: CPU-опрос отсчётов PBJ. Растеризация путей вне PBJ,
разборщик/компиляция плана, GPU и полные физические испытания этим опросом
не покрыты.

При выводе владельца подготовка и число декодированных команд на отсчёт также входят в общий бюджет. Callback хоста только для отсчётов не меняется. См. [опрос подготовки PBJ](PBJ_PREPARE_POLL.ru.md).

[Отдельный атомарный вход с учётом работы](FVM_MOVIE_RASTER_DRAW_SHADER_WORK_POLL.ru.md) также опрашивает подготовку и сообщает статическое число команд; прежний вход остаётся только для отсчётов.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_movie_raster_capture` | function | [include/flashvm/movie_raster.h:19](../include/flashvm/movie_raster.h#L19) |
| `fvm_movie_raster_destroy` | function | [include/flashvm/movie_raster.h:70](../include/flashvm/movie_raster.h#L70) |
| `fvm_movie_raster_draw` | function | [include/flashvm/movie_raster.h:24](../include/flashvm/movie_raster.h#L24) |
| `fvm_movie_raster_draw_shader_poll` | function | [include/flashvm/movie_raster.h:38](../include/flashvm/movie_raster.h#L38) |
| `FVM_MovieRaster` | struct | [src/render/movie_raster.cpp:147](../src/render/movie_raster.cpp#L147) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_PbjGridPoll` | callback typedef | [include/flashvm/pbj_grid.h:39](../include/flashvm/pbj_grid.h#L39) |
| `FVM_RasterSurface` | struct | [include/flashvm/raster.h:16](../include/flashvm/raster.h#L16) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
