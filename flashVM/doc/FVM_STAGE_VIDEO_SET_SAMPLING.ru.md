# fvm_stage_video_set_sampling

[English](FVM_STAGE_VIDEO_SET_SAMPLING.md) · [Нативные плоскости](STAGE_VIDEO_PLANES.ru.md) · [Чтение](FVM_STAGE_VIDEO_GET_SAMPLING.ru.md)

Задать область выборки источника существующей плоскости без изменения
прямоугольника назначения, декодированных данных, часов медиа или привязки.
Подключите `flashvm/stage_video.h` и библиотеку FlashVM.

```c
FVM_Result fvm_stage_video_set_sampling(FVM_Context *context, unsigned int index,
    const FVM_StageVideoSampling *sampling);
```

| Параметр | Значение |
| --- | --- |
| context | Заимствованный живой контекст VM в потоке владельца вне GC, освобождения ресурсов и уничтожения. |
| index | Индекс плоскости с нуля, строго меньше настроенного числа. |
| sampling | Ненулевой заимствованный вход; копируются все четыре конечных значения. `pan_x`, `pan_y` — нормированные смещения [-1,1]; `zoom_x`, `zoom_y` — независимые множители приближения [1,8]. По умолчанию pan=(0,0), zoom=(1,1). |

Для каждой оси исходного кадра нормированный видимый интервал равен
1/zoom, а его начало — (1-интервал) × (pan+1)/2. При zoom=1 смещение
не влияет на изображение. CPU-композитор преобразует центры пикселей
того же viewport в область выборки ближайшего пикселя. Копии исходного
кадра и сообщаемые размеры описывают кадр целиком. Выборка сбрасывается
при отзыве плоскости или смене фильма, но не при привязке нового NetStream.
ABI структур размещения и описателя не меняется.

**Результаты:** [`FVM_OK`](../include/flashvm/flashvm.h#L44) — принято; изменение обновляет revision и
запрашивает перерисовку, одинаковые значения ничего не меняют.
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) — недопустимый контекст/индекс, null, выход из
диапазона, бесконечность или NaN; прежнее состояние, revision и флаг
перерисовки сохраняются. Без выделения, декодирования, I/O, ожидания и
гостевого обработчика; указатель входа не удерживается.

```c
FVM_StageVideoSampling crop = {-1.0, 0.0, 2.0, 1.0};
FVM_Result result = fvm_stage_video_set_sampling(context, 0, &crop);
```

Выбирается левая половина и полная высота, если существует плоскость 0.
Проверьте результат перед отрисовкой. [Полный пример C90](../examples/embedding/stage_video/README.ru.md)
проверяет чтение и пустую плоскость. [Пиксельный тест](../tests/stage_video_composite.cpp)
проверяет обе оси, поворот и сохранение состояния при ошибке.
См. [CPU-композицию](FVM_STAGE_VIDEO_COMPOSITE.ru.md) и [AS3 pan/zoom](AVM2_STAGE_VIDEO.ru.md).

[Заголовок](../include/flashvm/stage_video.h) · [Реализация](../src/capi/stage_video_c.cpp).

Поворот StageVideo — [fvm_stage_video_set_rotation](FVM_STAGE_VIDEO_SET_ROTATION.ru.md) · [fvm_stage_video_get_rotation](FVM_STAGE_VIDEO_GET_ROTATION.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_video_get_rotation` | function | [include/flashvm/stage_video.h:120](../include/flashvm/stage_video.h#L120) |
| `fvm_stage_video_set_rotation` | function | [include/flashvm/stage_video.h:113](../include/flashvm/stage_video.h#L113) |
| `fvm_stage_video_set_sampling` | function | [include/flashvm/stage_video.h:136](../include/flashvm/stage_video.h#L136) |
| `FVM_StageVideoSampling` | struct | [include/flashvm/stage_video.h:39](../include/flashvm/stage_video.h#L39) |
<!-- source-links:end -->
