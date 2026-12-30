# fvm_stage_video_attach_camera

[English](FVM_STAGE_VIDEO_ATTACH_CAMERA.md) · [Руководство](STAGE_VIDEO_PLANES.ru.md) · [Источник камеры](AVM1_CAMERA.ru.md) · [Пример](../examples/actionscript/swf11_stage_video_objects/README.ru.md)

```c
#include "flashvm/stage_video.h"
FVM_Result fvm_stage_video_attach_camera(FVM_Context *context, unsigned int index, FVM_Object *camera);
```

В потоке владельца привязать index из [0,count) к текущей зарегистрированной Camera того же контекста. Null отвязывает Camera или NetStream. Получить объект из существующей регистрации Camera (fvm_get_global(context, "Camera", ...) и fvm_object_call для get, как в [примере C90](../examples/embedding/stage_video/README.ru.md)), а не указателя скрипта или произвольного ресурса. Повторная привязка того же разрешённого объекта ничего не меняет; положение и pan/zoom сохраняются при смене источника. Первая привязка копирует имеющийся локальный кадр; несколько плоскостей используют один снимок. Привязка не запускает захват, не предоставляет разрешения устройства/сети и не вызывает скрипт.

[fvm_avm1_camera_frame](AVM1_CAMERA.ru.md) публикует принятые RGBA кадры хоста в общую таблицу плоскостей. Mute очищает изображение, сохраняя связь. Отзыв/замена источника хостом через [fvm_avm1_set_camera_source](../include/flashvm/avm1_camera.h#L34) отвязывает все плоскости старой камеры; новое разрешение не привязывает их автоматически. Повторная привязка отозванного объекта отклоняется. [fvm_stage_video_info](FVM_STAGE_VIDEO_INFO.ru.md) сообщает состояние кадра и размеры.

**Результаты:** [FVM_OK](../include/flashvm/flashvm.h#L44) — привязка принята; ошибки кадра отдельно в frame_status. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — неверный контекст, индекс, фаза или источник, состояние не изменено. [FVM_ERROR](../include/flashvm/flashvm.h#L45) — нарушение внутреннего инварианта слотов (не ожидается при корректном вызове).

```c
fvm_stage_video_attach_camera(context, 0, camera);
fvm_stage_video_attach_camera(context, 0, 0);
```

Только доверенный нативный хост, синхронно, вне GC/освобождения/завершения. Не реализует физическую камеру. [Реализация](../src/capi/stage_video_c.cpp).

[Гостевой AS3-адаптер FP11.4](AVM2_STAGE_VIDEO_ATTACH_CAMERA.ru.md) использует этот же API владельца; допуск профиля проверяется до вызова.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_camera_frame` | function | [include/flashvm/avm1_camera.h:60](../include/flashvm/avm1_camera.h#L60) |
| `fvm_avm1_set_camera_source` | function | [include/flashvm/avm1_camera.h:34](../include/flashvm/avm1_camera.h#L34) |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_get_global` | function | [include/flashvm/value.h:125](../include/flashvm/value.h#L125) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `fvm_object_call` | function | [include/flashvm/value.h:184](../include/flashvm/value.h#L184) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_video_attach_camera` | function | [include/flashvm/stage_video.h:93](../include/flashvm/stage_video.h#L93) |
| `fvm_stage_video_info` | function | [include/flashvm/stage_video.h:144](../include/flashvm/stage_video.h#L144) |
<!-- source-links:end -->
