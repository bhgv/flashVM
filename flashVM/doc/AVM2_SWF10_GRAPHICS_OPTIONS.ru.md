# Классы параметров Graphics SWF 10

[English](AVM2_SWF10_GRAPHICS_OPTIONS.md) · [Graphics.drawPath](AVM2_GRAPHICS_DRAWPATH.ru.md) · [Graphics.drawTriangles](AVM2_GRAPHICS_DRAWTRIANGLES.ru.md) · [Объект GraphicsPath](AVM2_SWF10_GRAPHICS_PATH_OBJECT.ru.md)

Используйте три класса из flash.display. Численные селекторы общие с C API пути; второго декодера команд нет.

[flash.text.engine](AVM2_SWF10_TEXT_OPTIONS.ru.md)

| Класс | Статические константы | Нативные значения |
|---|---|---|
| GraphicsPathCommand | NO_OP, MOVE_TO, LINE_TO, CURVE_TO, WIDE_MOVE_TO, WIDE_LINE_TO | 0, 1, 2, 3, 4, 5 |
| GraphicsPathWinding | EVEN_ODD, NON_ZERO | evenOdd, nonZero |
| TriangleCulling | NONE, POSITIVE, NEGATIVE | none, positive, negative |

```actionscript
import flash.display.GraphicsPathCommand;
import flash.display.GraphicsPathWinding;
import flash.display.TriangleCulling;
```

[Имена классов](../src/avm2/display_options.cpp#L290) · [Полные имена](../src/avm2/display_options.cpp#L338) · [Таблица констант](../src/avm2/display_options.cpp#L94) · [Чтение константы](../src/avm2/display_options.cpp#L421) · [Селекторы C](../include/flashvm/graphics_path.h#L14).

Константа — фиксированный собственный неперечисляемый член, присваивание даёт ReferenceError #1074. Токены используют существующий механизм нативных классов параметров. Явная типизация экземпляров и исчерпывающая историческая рефлексия конструктора не заявлены. CUBIC_CURVE_TO отложен до профиля SWF 13; численная кубика C API уже существует.

[Общая проверка версии](../src/avm2/builtin_version.hpp#L27) определяет [допуск ABC](../src/avm2/prepare.cpp#L185) и [поиск определений через рефлексию](../src/avm2/reflection_definitions.inc#L83). SWF 9 не допускает прямых ссылок на новые классы; рефлективный hasDefinition возвращает false для этих нативных имён, getDefinitionByName даёт ReferenceError #1065. Прежние имена векторов/геометрии SWF 10 используют ту же проверку. Сначала ищутся доступные пользовательские определения в домене; семантика смешанных версий Loader требует отдельной проверки.

[Урок](../examples/actionscript/swf10_graphics_options/README.ru.md) · [Ролик SWF 10](../tests/fixtures/avm2/graphics_options/GraphicsOptionsMovie.as) · [Рефлективный тест SWF 9](../tests/fixtures/avm2/graphics_options_gate/GraphicsOptionsGateMovie.as) · [Статический тест SWF 9](../tests/fixtures/avm2/graphics_options_static_gate/GraphicsOptionsStaticGateMovie.as) · [Runner допуска](../tests/avm2_graphics_options_admission.cpp)
