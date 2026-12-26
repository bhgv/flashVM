# Урок AS3: переиспользуемые данные градиента

[English](README.md) · [Исходник](GraphicsGradientFillTutorial.as) · [API](../../../doc/AVM2_SWF10_GRAPHICS_GRADIENT_FILL.ru.md)

Запись удобна для рисования одного редактируемого градиента на нескольких фигурах. `GraphicsGradientFill` удерживает переданные `Array` и `Matrix`. Вызов `drawGraphicsData` копирует текущие численные параметры стиля, поэтому последующее изменение ввода не перекрашивает ранее нарисованный прямоугольник.

## Сборка и запуск

Подготовить сборку `player-images` и закреплённый ASC по [уроку геометрии SWF10](../swf10_geometry/README.ru.md). Из корня репозитория:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_graphics_gradient_fill/GraphicsGradientFillTutorial.as
```

Runner компилирует с оптимизацией ASC и без неё, запускает каждый SWF в интерпретаторе и нативном JIT. Stage3D и внешние изображения не требуются.

## Последовательность

1. Конструктор готовит два RGB-цвета, соответствующие alpha и позиции. Позиции занимают диапазон от 0 до 255. `createGradientBox` вписывает градиент в локальные 80 × 40 пикселей.
2. `GraphicsGradientFill` хранит эти живые объекты. `GraphicsPath` описывает прямоугольник, `GraphicsEndFill` завершает текущий стиль. Типизированный список удерживает все три записи.
3. `drawGraphicsData` публикует список целиком лишь при успехе. Сохраняемый путь владеет численной копией градиента и матрицы, а не изменяемыми входными массивами.
4. Изменяем первый цвет и перенос исходных объектов. Свойства записи покажут оба изменения; прежний рисунок останется неизменным. Проверка попадания различает внутреннюю и внешнюю точки.

Ожидаемая трасса:

```text
live 65280 20
coverage true false
```

| API | Назначение и владение |
|---|---|
| [GraphicsGradientFill](../../../doc/AVM2_SWF10_GRAPHICS_GRADIENT_FILL.ru.md) | Удерживать типизированные Array/Matrix; параметры проверяются при присваивании. |
| [Matrix](../../../doc/GEOMETRY_CLASSES.md) | Создать отображение координат градиента в локальные пиксели. |
| [GraphicsPath](../../../doc/AVM2_SWF10_GRAPHICS_PATH_OBJECT.ru.md) | Накопить живые команды и координаты. |
| [Graphics.drawGraphicsData](../../../doc/FVM_GRAPHICS_CLIP_DRAW_DATA.ru.md) | Синхронно копировать и публиковать стиль без callback и частичной публикации. |
| [hitTestPoint](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md) | Проверить покрытие в координатах сцены. |

Для изменения нарисованного градиента нужен новый вызов. Неверные длины точек, разреженные или нечисловые элементы, сингулярные матрицы отклоняются транзакционным пакетом; частичная фигура не добавляется. Управляемые объекты не требуют ручного удаления. [Независимая пиксельная регрессия](../../../tests/avm2_graphics_gradient_data_render.cpp) проверяет прямой и отложенный растр сверх трассы урока.
