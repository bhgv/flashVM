# Урок AS3: запись живой bitmap-заливки

[English](README.md) · [Исходник](GraphicsBitmapFillTutorial.as) · [API](../../../doc/AVM2_SWF10_GRAPHICS_BITMAP_FILL.ru.md)

Подготовить сборку player-images и ASC по [уроку геометрии SWF10](../swf10_geometry/README.ru.md). Из корня репозитория:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_graphics_bitmap_fill/GraphicsBitmapFillTutorial.as
```

1. Создать BitmapData 2×2 и Matrix масштабирования в 20 раз.
2. Создать нативный GraphicsBitmapFill и квадратный GraphicsPath; поместить их в типизированный список с GraphicsEndFill.
3. Нарисовать один раз. Изменить матрицу и пиксель. Запись показывает живые объекты, опубликованная матрица — копия.
4. Проверить внутреннюю и внешнюю точки.

Ожидается:
```text
live true 16711680
coverage true false
```

| API | Назначение |
|---|---|
| [GraphicsBitmapFill](../../../doc/AVM2_SWF10_GRAPHICS_BITMAP_FILL.ru.md) | Создать запись живого bitmap-стиля. |
| [GraphicsPath](../../../doc/AVM2_SWF10_GRAPHICS_PATH_OBJECT.ru.md) | Создать квадрат. |
| [Graphics.drawGraphicsData](../../../doc/FVM_GRAPHICS_CLIP_DRAW_DATA.ru.md) | Опубликовать пакет. |
| [hitTestPoint](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md) | Проверить покрытие. |

Stage3D не требуется. Нативная пиксельная регрессия отдельно проверяет копию матрицы и позднюю запись пикселя в прямом и отложенном растре.
