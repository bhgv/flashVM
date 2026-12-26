# Урок AS3: рисование пространственного MovieClip в BitmapData

[English](README.md) · [Исходник](SpatialBitmapDrawTutorial.as) · [Пространственный вывод](../../../doc/AVM2_SPATIAL_RENDER.ru.md)

## Сборка и запуск

Используйте профиль player-images (ASC и объявления загружаются согласно [runner тестов](../../../tests/fixtures/avm2/swf10/run_asc_trace.py)). Из корня репозитория:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline \
  flashVM/examples/actionscript/swf10_spatial_bitmap_draw/SpatialBitmapDrawTutorial.as
```

## Пошаговый разбор

1. Создайте отсоединённый MovieClip. Его x=200 — будущее положение на Stage, а не смещение bitmap. Задайте явную камеру с центром (0,0) и фокусом 100 пикселей.
2. Добавьте потомка в (20,20,100) и зелёную заливку 40×40. Положительная глубина уменьшает XY вдвое: проекция занимает (10,10)…(30,30).
3. Выделите непрозрачный BitmapData 60×60 с тёмно-синим фоном. Передайте Matrix в draw: проекция сдвигается на (5,8), изображение занимает (15,18)…(35,38). Положение родителя не добавляется.
4. Проверьте внутренний пиксель (20,25) и внешний (45,25) через getPixel. Ожидается `bitmap tutorial|true|true` в обоих движках. false означает регрессию геометрии или рисования.
5. Покажите bitmap на Stage через объект Bitmap. Он удерживает BitmapData; вызывайте dispose только когда пиксели больше никому не нужны.

## API и реализация

| API | Назначение |
|---|---|
| [PerspectiveProjection](../../../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md) | Задать локальную камеру. |
| [DisplayObject.z](../../../doc/AVM2_DISPLAYOBJECT_Z.ru.md) | Перевести потомка в пространство. |
| [BitmapData.draw](../../../doc/BITMAP_DRAW.md) | Рисовать в базисе источника, а не Stage. |
| [Общий C ABI](../../../doc/FVM_SCENE3D_CLIP_SUBTREE_PROJECTION_STATE.ru.md) | Получить геометрию поддерева для общего вывода. |

Это ограниченный вывод display list SWF10, не Stage3D; специальные группы масок, текст, Scale9 и точная совместимость с эталонным плеером требуют дальнейшей работы. Вырожденная поза корня, невидимая геометрия и отсечение получателя проверяются в [регрессионном тесте](../../../tests/fixtures/avm2/swf10/SpatialBitmapDrawMovie.as).
