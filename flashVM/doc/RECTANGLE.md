# flash.geom.Rectangle

Rectangle добавлен в управляемое пространство flash.geom и реестр C API
`flash.geom.Rectangle`. Данные x/y/width/height остаются обычными свойствами.
Доступны left/top/right/bottom, topLeft/bottomRight/size; последние три
возвращают новые Point. Изменение левой/верхней стороны сохраняет противоположную
сторону; установка правой/нижней меняет размер. Значения сторон складываются
по правилам AS2 +, включая строки и NUL.

Реализованы clone, setEmpty, isEmpty, inflate, inflatePoint, offset, offsetPoint,
contains, containsPoint, containsRectangle, intersection, intersects, union,
equals, toString. Проверенная основа — числовая геометрия. contains включает
левую/верхнюю границы и исключает правую/нижнюю. Касающиеся прямоугольники дают
пустое пересечение. setEmpty присваивает поля в порядке height/width/y/x.
Частичный конструктор сохраняет undefined; без аргументов вызывается публичный
setEmpty. Объединение/пересечение и intersects учитывают публичные методы
isEmpty/clone/intersection. Фабрики удерживают Point и Rectangle через корни GC.

standard_rectangle.cpp проверяет все публичные методы и производные свойства,
границы, пустые/отрицательные размеры, ActionNewMethod через flash.geom,
вызов переопределённого intersection, очередь/файл/loopback TCP и GC в принимающем контексте
без стандартной библиотеки. rectangle_allocation.cpp перебирает отказы памяти
для clone, intersection, union и Point-свойств; исходные области сохраняются.
Установка библиотеки с отказами покрыта geometry_allocation.cpp.
Учебный AS2 пример: examples/embedding/geometry/example_as2.as.

При восстановлении графа поля конструктора и метода выбирают обработчики
Rectangle, а поля геттеров и сеттеров выбирают аксессоры MovieClip там, где
их исторические номера совпадают. Поэтому ранее записанный прямоугольник
снова поддерживает clone и фабрики.
[Восстановление обработчиков](../src/capi/serialization_c.cpp)

В загруженном SWF присваивание `undefined` свойству `topLeft` делает
`x` и `y` неопределёнными, а размеры становятся `NaN`. Для `bottomRight`
в `NaN` переходят только размеры. Присваивание `size` сохраняет
`undefined` в ширине и высоте. Без аргументов `containsPoint()` возвращает
`undefined`, `offsetPoint()` записывает `NaN` в координаты, а
`inflatePoint()` записывает `NaN` и в координаты, и в размеры.

В загруженном SWF методы включения сохраняют результат `undefined`, если
сравнение с неопределённой координатой прерывает проверку. Пересечение и
объединение вызывают переопределённые `isEmpty`, `clone` и `setEmpty` и
складывают координаты с размерами по правилам AVM1. Для строк это может
означать конкатенацию перед вычислением ширины. `equals` проверяет класс
Rectangle и сравнивает его поля с приведением типов. [Операции AVM1](../src/standard/rectangle_avm1.inc)

В SWF 8 `for…in` сначала возвращает перечислимые методы и свойства
`Rectangle.prototype`, затем собственные поля экземпляра. Методы и
производные свойства прототипа перечисляются вместе в обратном порядке
установки. Все 630 строк эталонной трассы совпали в интерпретаторе и JIT,
включая эти перечисления. Для прогона у фильма из корпуса Ruffle изменён
только байт версии в заголовке с 15 на 8.
[Регистрация свойств](../src/standard/rectangle.cpp) ·
[Проверка перечисления](../tests/avm1_enumerate_values.cpp) ·
[Эталонный фильм](https://github.com/ruffle-rs/ruffle/tree/b614c26873bd1fb247d8998e3a1108bc2ea50540/tests/tests/swfs/avm1/rectangle)

Это контрольная точка, а не полная совместимость. Точный порядок всех
getter/valueOf, строковые сравнения, все случаи NaN/Infinity, абстрактное
сравнение equals и Math overrides требуют эталонных сценариев и доработки.
Loopback TCP проверяется в обоих направлениях в одном процессе; отдельные
процессы и удалённые адреса для Rectangle пока не проверены. Transform, ColorTransform
и остальные задачи графики/текста/медиа остаются открытыми.

## English

Rectangle is a managed flash.geom class with ordinary coordinate/extent fields,
seven derived accessors and the listed fifteen instance methods. Basic numeric
geometry uses half-open point bounds; touching rectangles have empty intersection.
Default construction dispatches public setEmpty, while partial construction keeps
undefined fields. Point-valued accessors and Rectangle factories retain their
class/prototype graphs across queue/file serialization and collection.

standard_rectangle.cpp exercises every method/accessor, AVM1 NewMethod,
selected override dispatch, queue/file/loopback TCP restoration without installed standard
classes and GC. rectangle_allocation.cpp injects allocation failure through
result factories and verifies unchanged inputs; standard installation injection
is covered separately. The AS2 tutorial is intended for an external compiler.

Graph restoration uses the constructor or method slot to resolve historical
Rectangle IDs that share numbers with MovieClip getter and setter slots.
Previously saved rectangles can call clone and use their factories.
[Callback restoration](../src/capi/serialization_c.cpp)

In a loaded SWF, assigning `undefined` to `topLeft` sets `x` and `y`
to undefined and computes NaN dimensions. Assigning it to `bottomRight`
computes NaN dimensions. Assigning it to `size` sets both dimensions to
undefined. With no arguments, `containsPoint()` returns undefined,
`offsetPoint()` writes NaN to the origin and `inflatePoint()` writes NaN
to the origin and dimensions.

Loaded containment methods can return undefined when a short-circuited
comparison encounters a missing coordinate. Intersection and union dispatch
public `isEmpty`, `clone` and `setEmpty` and compute edges with AVM1 addition.
String coordinates and dimensions can concatenate before width is computed.
`equals` checks the Rectangle class and compares its fields with AVM1 coercion.
[AVM1 operations](../src/standard/rectangle_avm1.inc)

In SWF 8, `for…in` returns the enumerable methods and accessors of
`Rectangle.prototype` before the instance's own fields. The prototype's
methods and accessors share one reverse registration order. All 630 lines
of the reference trace match in the interpreter and JIT, including these
enumerations. The probe changes only the Ruffle fixture's header version
byte from 15 to 8.
[Property registration](../src/standard/rectangle.cpp) ·
[Enumeration test](../tests/avm1_enumerate_values.cpp) ·
[Reference movie](https://github.com/ruffle-rs/ruffle/tree/b614c26873bd1fb247d8998e3a1108bc2ea50540/tests/tests/swfs/avm1/rectangle)

Complete getter/coercion order, string comparisons, exceptional numeric values,
abstract equals and overridden Math behavior remain conformance work. Bidirectional loopback TCP uses separate contexts in one process;
independent-process and remote-host Rectangle coverage is pending. No roadmap stage or full Flash equivalence is certified.

## Проверки v0.34 / Validation

Linux: headless 190, AGG 200, Cairo 200, portable 181. Один portable тест
не запустился из-за execute permissions и прошёл после восстановления прав.
Strict C89/C++98: 187 тестов/примеров с ASan/UBSan; ASan stack и LeakSanitizer
отключены из-за среды, heap/global ASan и UBSan включены;
container_exceptions проверен только UBSan. Остальные ОС не проверены.

All listed Linux cases passed, including the permission-related portable retry.
The sanitizer limitations are explicit above; this is not cross-platform or
complete Flash Player acceptance. Generated validation logs remain outside Git.
