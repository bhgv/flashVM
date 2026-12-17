# Чтение запроса Camera.setCursor

[English](FVM_AVM1_CAMERA_TAKE_CURSOR.md) · [Подключение камеры](AVM1_CAMERA.ru.md)

```c
#include <flashvm/avm1_camera.h>

FVM_Result fvm_avm1_camera_take_cursor(FVM_Context *context, int *visible);
```

Вызывайте в потоке-владельце действующего `context` между обработчиками.
При [`FVM_OK`](../include/flashvm/flashvm.h#L44) функция записывает 0, чтобы скрыть курсор, или 1, чтобы
включить его в кадр, и снимает запрос. Возвращается последнее значение
для текущей разрешённой камеры. Замена или отзыв источника сбрасывает
его запрос.

[`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) означает, что запросов нет. При null в выходном
аргументе, недействующем контексте или вызове из обработчика функция
возвращает [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). При ошибке выходное значение
сохраняется. Память результата принадлежит хосту. Вызов обходится
без выделения памяти, запуска сценария и настройки устройства.
Источник с поддержкой курсора может применить запрос к следующим
кадрам. [Объявление](../include/flashvm/avm1_camera.h)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_camera_take_cursor` | function | [include/flashvm/avm1_camera.h:61](../include/flashvm/avm1_camera.h#L61) |
| `FVM_Context` | struct | [src/core/runtime.hpp:371](../src/core/runtime.hpp#L371) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
