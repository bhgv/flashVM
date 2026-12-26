# Урок AS3: проецирование маски внутри источника BitmapData

[English](README.md) · [Исходник](SpatialBitmapMaskTutorial.as) · [Пространственный вывод](../../../doc/AVM2_SPATIAL_RENDER.ru.md) · [Базовый урок draw](../swf10_spatial_bitmap_draw/README.ru.md)

## Сборка и запуск

Используйте профиль player-images и ASC по [runner тестов](../../../tests/fixtures/avm2/swf10/run_asc_trace.py). Из корня репозитория:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline \
  flashVM/examples/actionscript/swf10_spatial_bitmap_mask/SpatialBitmapMaskTutorial.as
```

## Пошаговый разбор

1. Создайте отсоединённый MovieClip с локальным центром камеры (0,0) и фокусом 100 пикселей. Рисование происходит относительно этого источника, а не Stage.
2. Разместите зелёную цель в (20,20,100) и залейте прямоугольник 60×60. Проекция занимает (10,10)…(40,40).
3. Поместите отдельную белую маску в (50,40,100). Прямоугольник 50×20 проецируется в (25,20)…(50,30). Назначьте tile.mask, а не рисуйте её поверх зелёной области. Получается геометрическое пересечение (25,20)…(40,30); белая заливка не видна.
4. Выделите непрозрачный bitmap с тёмным фоном и вызовите draw. Проверьте (30,25) внутри пересечения, (15,25) вне маски, но внутри цели, и (45,25) только внутри маски. Ожидается `mask tutorial|true|true|true` в интерпретаторе и JIT. Ошибка означает изменение геометрии, композиции маски или правила видимости.
5. Объект Bitmap удерживает BitmapData; освобождайте данные или вызывайте dispose только после окончания показа. Присвойте tile.mask = null для снятия связи.

## Реализация и границы

- [BitmapData.draw](../../../doc/BITMAP_DRAW.md): вывод в транзакционный scratch-растр и публикация результата.
- [PerspectiveProjection](../../../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md): локальная камера.
- [Проекция поддерева](../../../doc/FVM_SCENE3D_CLIP_SUBTREE_PROJECTION_STATE.ru.md): общий C API готовой геометрии.
- [Рисование script mask](../../../src/standard/movieclip_script_mask_render.inc): и цель, и маска используют общий путь относительно источника без обращения матрицы корня.
- [Регрессия](../../../tests/fixtures/avm2/swf10/SpatialBitmapMaskMovie.as): вырожденный корень, отдельный родитель маски, отсоединение источника и снятие связи.

Урок покрывает геометрические маски с двумя узлами внутри удерживаемого источника. Внешние маски используют прежнее отображение, а сочетание групп script mask с alpha coverage не поддержано. Полная эталонная совместимость, пространственный текст и Scale9 вне этой проверки.
