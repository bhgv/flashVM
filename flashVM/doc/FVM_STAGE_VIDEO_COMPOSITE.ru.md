# fvm_stage_video_composite — CPU-композиция видеоплоскостей

[English](FVM_STAGE_VIDEO_COMPOSITE.md) · [Нативные плоскости](STAGE_VIDEO_PLANES.ru.md) · [Пример C90](../examples/embedding/stage_video/README.ru.md)

Синхронная операция доверенного хоста: накладывает последние представленные
снимки видео на существующий растр RGBA8 с прямой альфой. Сначала очистите
фон, затем наложите видео, затем рисуйте обычные объекты Stage поверх него.
Это не BitmapData.draw, не чтение пикселей гостем и не GPU API.

## Объявление

Подключите `flashvm/stage_video.h` и библиотеку FlashVM.

```c
FVM_Result fvm_stage_video_composite(FVM_Context *context,
    FVM_RasterSurface *dst, const FVM_Affine *view);
```

| Аргумент | Контракт |
| --- | --- |
| context | Заимствованный живой контекст в потоке владельца вне GC и завершения. |
| dst | Растр RGBA8 с прямой альфой, принадлежит вызывающему; pixels не null, обе стороны 1..[FVM_STAGE_VIDEO_MAX_RASTER_SIDE](../include/flashvm/stage_video.h#L158) (4096), stride ≥ width × 4 байт, stride × height помещается в size_t. Padding не записывается. Вызывающий обеспечивает память для каждой строки, без перекрытия с собственными буферами VM. |
| view | Заимствованная конечная обратимая аффинная матрица из логических пикселей сцены в пиксели растра; масштаб, перенос, поворот и скос. |

## Результаты и семантика

- [FVM_OK](../include/flashvm/flashvm.h#L44): наложены все видимые снимки. Пустой, скрытый или ошибочный
  кадр не меняет растр. Очистки нет. Depth возрастает к переднему плану;
  при равных значениях порядок возрастает по индексу.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): неверный контекст, растр, матрица или
  переполнение видимой геометрии. Все плоскости проверяются до записи,
  при ошибке растр неизменен. Положительный размер, настолько малый,
  что исключающая граница не представима, считается пустым.

Source-over с прямой альфой и ближайшая выборка по центрам пикселей:
обратное преобразование проверяет полуоткрытый логический прямоугольник
до чтения пикселя. Отсечение по растру пересчитывается при каждом вызове.
Функция не выделяет память, не исполняет гостевой код, не удерживает растр
или матрицу и не меняет положение, привязку, флаг обновления и revision.
Работа ограничена четырьмя площадями растра.

Вызывайте после штатного опроса медиа в потоке владельца. API не зависит
от графического SDK и не создаёт аппаратных плоскостей. Он не меняет
обычный BitmapData.draw и detached render recordings. Новых файловых,
сетевых разрешений и доступа к устройствам не даётся.

Источник дополнительно выбирается по сохранённому [pan/zoom](FVM_STAGE_VIDEO_SET_SAMPLING.ru.md):
нормированный интервал 1/zoom и начало (1-интервал) × (pan+1)/2. Прямоугольник
назначения и отсечение не меняются; исходный кадр не обрезается в памяти.

## Последовательность кадра

```c
/* Сначала очистить dst выбранным цветом Stage. */
FVM_Result result = fvm_stage_video_composite(context, dst, viewport);
if (result == FVM_OK)
{
    result = fvm_movieclip_render_view(context, root, dst, viewport);
}
```

См. [реализацию](../src/capi/stage_video_composite.cpp),
[desktop player](../frontend/common/player_impl/presentation.inc),
[пиксельный тест](../tests/stage_video_composite.cpp) и
[реальный декодированный ScreenVideo](../tests/stage_video_planes.cpp).

Для полного кадра после подготовки используйте [общий вывод слоёв](FVM_STAGE_RENDER_FRAME.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_movieclip_render_view` | function | [include/flashvm/movieclip.h:189](../include/flashvm/movieclip.h#L189) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_RasterSurface` | struct | [include/flashvm/raster.h:16](../include/flashvm/raster.h#L16) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_video_composite` | function | [include/flashvm/stage_video.h:173](../include/flashvm/stage_video.h#L173) |
| `FVM_STAGE_VIDEO_MAX_RASTER_SIDE` | macro / define | [include/flashvm/stage_video.h:158](../include/flashvm/stage_video.h#L158) |
<!-- source-links:end -->
