# Прочитать запрос Camera.setMode

[English](FVM_AVM1_CAMERA_TAKE_MODE.md) · [Интеграция камеры](AVM1_CAMERA.ru.md)

```c
#include <flashvm/avm1_camera.h>

FVM_Result fvm_avm1_camera_take_mode(FVM_Context *context, FVM_AVM1CameraMode *out);
```

Вызывайте функцию между обработчиками в потоке владельца живого `context`.
Перед вызовом установите `out->struct_size` в `sizeof(FVM_AVM1CameraMode)`.
При [`FVM_OK`](../include/flashvm/flashvm.h#L44) результат содержит запрошенные ширину и высоту в пикселях,
частоту в кадрах в секунду и `favor_area`. Ненулевое значение `favor_area`
означает приоритет размеров. До чтения VM хранит только последний запрос.
Допустимы размеры от 1 до 2880 пикселей и частота от 1 до 240 кадров в секунду.
Нативный режим выбирает хост.

[`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) означает отсутствие ожидающего запроса у действующей камеры.
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) означает ошибку контекста, места вызова или размера
результата. При отказе `out` сохраняется. Функция обходится без выделения
памяти, вызовов сценария и открытия устройства. Смена либо отзыв источника
снимает его необработанный запрос.

Плеер Linux читает запрос перед получением очередного кадра и меняет режим
уже открытого дескриптора. Следующий кадр обновляет `Camera.width` и
`Camera.height` размерами, выбранными драйвером. [Код плеера](../frontend/linux/camera.c)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_camera_take_mode` | function | [include/flashvm/avm1_camera.h:52](../include/flashvm/avm1_camera.h#L52) |
| `FVM_AVM1CameraMode` | struct | [include/flashvm/avm1_camera.h:18](../include/flashvm/avm1_camera.h#L18) |
| `FVM_Context` | struct | [src/core/runtime.hpp:352](../src/core/runtime.hpp#L352) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
