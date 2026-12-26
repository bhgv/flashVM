# GraphicsStroke: повторно используемый стиль линии

[English](README.md) · [Справка GraphicsStroke](../../../doc/AVM2_SWF10_GRAPHICS_STROKE.ru.md) · [C ABI пакета](../../../doc/FVM_GRAPHICS_CLIP_DRAW_DATA.ru.md)

Урок подготавливает сплошную обводку, рисует путь, изменяет живую запись и рисует новый путь. Прежняя оранжевая линия сохраняет толщину и цвет. Вторая линия синяя и тоньше; null в fill отключает последующие обводки.

## Сборка и запуск

Из корня репозитория настройте профиль player-images (CMake, компилятор C++98, Ninja), соберите runner таймлайна. Используйте фиксированный ASC и Java по [инструкции SWF10](../swf10_geometry/README.md).

```sh
cmake -S flashVM -B build-r04 -G Ninja -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
cmake --build build-r04 --target flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_graphics_stroke/GraphicsStrokeTutorial.as
```

1. Создайте GraphicsSolidFill и GraphicsStroke с заданными толщиной, торцами и соединениями.
2. Добавьте открытый GraphicsPath в Vector.<IGraphicsData>. drawGraphicsData копирует обводку и геометрию.
3. Повторно используйте объекты. Измените толщину на 4, цвет и путь; снова нарисуйте.
4. Установите `fill = null`, чтобы отключить перо следующим пакетом.

Runner сравнивает [ожидаемый trace](GraphicsStrokeTutorial.trace.txt) в интерпретаторе и JIT. Проверка пикселей сплошной, градиентной и bitmap-обводок есть в [реальном растровом тесте](../../../tests/fixtures/avm2/graphics_stroke_data/GraphicsStrokeDataMovie.as). Урок не требует Stage3D.

## Продемонстрированные API

- [GraphicsStroke: thickness, caps, joints, fill](../../../doc/AVM2_SWF10_GRAPHICS_STROKE.ru.md)
- [GraphicsSolidFill и IGraphicsData](../../../doc/AVM2_SWF10_GRAPHICS_DATA.ru.md)
- [GraphicsPath: moveTo, lineTo, commands, data](../../../doc/AVM2_SWF10_GRAPHICS_PATH_OBJECT.ru.md)
- [drawGraphicsData, транзакционный C API](../../../doc/FVM_GRAPHICS_CLIP_DRAW_DATA.ru.md)

[Исходник с комментариями EN/RU](GraphicsStrokeTutorial.as).
