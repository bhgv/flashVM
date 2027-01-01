# Graphics.drawTriangles

[English](AVM2_GRAPHICS_DRAWTRIANGLES.md) · [Урок AS3](../examples/actionscript/swf10_graphics_triangles/README.ru.md) · [Общий C ABI](FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.ru.md)

```actionscript
drawTriangles(vertices:Vector.<Number>, indices:Vector.<int> = null,
              uvtData:Vector.<Number> = null, culling:String = "none"):void
```

Минимум SWF 10. Общая [таблица методов](../src/avm2/graphics_methods.inc#L19) обслуживает привязку, рефлексию и вызов. [Нативный мост](../src/avm2/graphics.cpp#L356) проверяет типы и учитывает работу VM за каждый копируемый элемент. Интерпретатор и нативный JIT входят в один мост.

| Аргумент | Назначение |
|---|---|
| vertices | Обязательные пары x/y локальных пикселей. |
| indices | Необязательные тройки индексов. Null — последовательные тройки вершин; пустой Vector ничего не рисует. |
| uvtData | Необязательные UV или UVT на вершину; UV — нормализованное пространство bitmap, T — вес интерполяции. |
| culling | none, positive (по часовой при y вниз), negative (против часовой при y вниз); исключает заданную ориентацию до экранного преобразования. |

Начните заливку, вызовите drawTriangles, завершите заливку. Численные векторы копируются. Bitmap остаётся живым до отрисовки, а независимая запись копирует его пиксели. Обычная аффинная одноцветная/явная bitmap UV/UVT-заливка использует [общий растр mesh](FVM_GRAPHICS_MESH_DRAW.ru.md). Контур положительного обхода служит для геометрии и hit test. Вырожденные треугольники пропускаются. Ошибка не добавляет частичного рисования.

Некорректные селекторы и геометрия дают ArgumentError #2004; null vertices — TypeError #2007; неверные типы векторов — TypeError #1034. Это текущий контракт реализации, а не исчерпывающий исторический эталон. SWF 9 исключает метод. Потолок допуска проигрывателя пока SWF 10.

### Оставшаяся совместимость

[TriangleCulling](AVM2_SWF10_GRAPHICS_OPTIONS.ru.md) доступен с SWF 10. [GraphicsTrianglePath и IGraphicsData](AVM2_SWF10_GRAPHICS_DATA.ru.md) поддержаны через [drawGraphicsData](FVM_GRAPHICS_CLIP_DRAW_DATA.ru.md). Явные bitmap UV/UVT при Matrix3D используют [ограниченную проекцию устройства](FVM_GRAPHICS_MESH_PROJECT_DEVICE.ru.md) с отсечением до деления и композицией текстурного веса с обратной глубиной. Нет явных UV градиента, Stage3D и гарантии AA. [Обводки normal положительной ширины](FVM_PATH_STROKE_OUTLINE.ru.md) используют проекцию покрытия и обратную выборку; экранозависимые режимы остаются открытыми. Одноцветная проекция/векторный sink используют контур; обычная bitmap/gradient без UV — [перспективную заливку пути](FVM_PROJECTIVE_PAINT.ru.md) при Matrix3D. Обводка и покрытие наследуют реализацию путей. Реальные ролики тестируются отдельно от ворот допуска.

[Ролик SWF 10](../tests/fixtures/avm2/graphics_triangles/GraphicsTrianglesMovie.as) · [Ворота SWF 9](../tests/fixtures/avm2/graphics_triangles_gate/GraphicsTrianglesGateMovie.as) · [Пиксельный тест](../tests/avm2_graphics_triangles_render.cpp)

[Shader-заливка без явных UVT](AVM2_SWF10_GRAPHICS_SHADER_FILL.ru.md) использует обычную плоскость стиля индексированных треугольников в текущем CPU-профиле FlashVM; см. независимый [пиксельный туториал перспективы](../examples/actionscript/swf10_shader_projective/README.ru.md). Явные UVT Shader не поддерживаются.
