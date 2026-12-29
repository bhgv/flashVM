# fvm_stage_video_get_sampling

[English](FVM_STAGE_VIDEO_GET_SAMPLING.md) · [Установка](FVM_STAGE_VIDEO_SET_SAMPLING.ru.md) · [Нативные плоскости](STAGE_VIDEO_PLANES.ru.md)

Прочитать область выборки даже скрытой или отвязанной плоскости.
Подключите `flashvm/stage_video.h` и библиотеку FlashVM.

```c
FVM_Result fvm_stage_video_get_sampling(FVM_Context *context, unsigned int index,
    FVM_StageVideoSampling *out);
```

- `context`: заимствованный живой контекст VM только в потоке владельца
  вне GC, освобождения ресурсов и уничтожения.
- `index`: индекс плоскости с нуля, меньше настроенного числа.
- `out`: ненулевой доступный для записи буфер вызывающего. При успехе
  содержит четыре независимых double: нормированные pan_x/pan_y [-1,1],
  zoom_x/zoom_y [1,8]. Начальные значения 0,0,1,1.

[`FVM_OK`](../include/flashvm/flashvm.h#L44) — копия записана; [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) — неверный контекст,
индекс или выходной буфер, прежний выход сохраняется. Без выделения,
ожидания, декодирования, запроса перерисовки, вызова скрипта, удержания
указателя и изменения revision. Изменение копии не меняет плоскость.

```c
FVM_StageVideoSampling copy;
FVM_Result result = fvm_stage_video_get_sampling(context, 0, &copy);
```

Проверьте результат перед чтением. [Пример C90](../examples/embedding/stage_video/README.ru.md) ·
[Заголовок](../include/flashvm/stage_video.h) · [Реализация](../src/capi/stage_video_c.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_video_get_sampling` | function | [include/flashvm/stage_video.h:128](../include/flashvm/stage_video.h#L128) |
| `FVM_StageVideoSampling` | struct | [include/flashvm/stage_video.h:39](../include/flashvm/stage_video.h#L39) |
<!-- source-links:end -->
