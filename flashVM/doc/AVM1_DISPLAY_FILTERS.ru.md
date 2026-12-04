# Применение фильтров в SWF 8

[English](AVM1_DISPLAY_FILTERS.md) · [Команды сцены](SWF_SCENE_CONTROLS.md) · [Совместимость SWF 1–8](SWF8_ROADMAP.ru.md)

Присвойте массив объектов из `flash.filters` клипу MovieClip, кнопке
Button или полю TextField. Плеер применяет фильтры по порядку к растровому слою объекта.
Те же эффекты действуют при отрисовке записанной сцены в потоке рендера.

Поместите на шкалу SWF 8 экземпляр MovieClip с именем `preview`.
Этот сценарий кадра создаёт зелёное свечение и увеличивает его ширину.

```actionscript
var glow = new flash.filters.GlowFilter(0x00ff00, 1, 6, 6, 2, 1);
preview.filters = [glow];
var updated = preview.filters;
updated[0].blurX = 12;
preview.filters = updated;
```

Конструктор принимает цвет, прозрачность, размытие по горизонтали и
вертикали, силу и качество. При записи и чтении свойства значения
копируются. Чтобы применить изменения, поправьте полученные объекты и
присвойте массив снова. `preview.filters = []` снимает эффекты. Те же
операции работают с именованными экземплярами Button и TextField.

Поддерживаются BlurFilter, ColorMatrixFilter, ConvolutionFilter,
DropShadowFilter, GlowFilter, BevelFilter, GradientGlowFilter и
GradientBevelFilter. Последние пять предоставляют конструкторы,
редактируемые свойства и `clone()`. Массив содержит типизированные копии
даже для фильтров из PlaceObject3. Плеер читает ограниченные значения
из первых 32 позиций массива и копирует поддерживаемые объекты.

Сцена хранит собственные параметры и сохраняет их при переносе графа.
Последующие команды шкалы могут заменить или очистить список. Параметры
теней и рельефа нормализуются при создании, клонировании и присваивании.
Полное совпадение преобразований свойств и пикселей с Flash ещё требует
сверки. DisplacementMapFilter, пять эффектов тени и
рельефа в BitmapData.applyFilter и кэширование растров остаются в работе.

[Свойство VM](../src/standard/clip_filters.cpp) · [Классы теней и рельефа](../src/standard/shade_filter_classes.cpp) · [Проверка сцены](../tests/swf_display_effects.cpp) · [Проверка TextField](../tests/swf_edit_text.cpp)
