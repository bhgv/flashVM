# Нативный модуль точной геометрии CAD

[Модель фланца и генератор](../../ide/as3/models/README.ru.md) используют публичный C ABI для построения и экспорта OBJ.

[English](CAD_MODULE.md) · [Сборка ядра](../../external/occt/README.ru.md) · [C ABI с состоянием](NATIVE_MODULE_STACK.ru.md)

Необязательный модуль хранит точные фигуры OCCT BRep в нативном состоянии и экспортирует операции через тот же удерживаемый локальный Lua-подобный стек. ВМ владеет только строковыми идентификаторами с длиной и созданным текстом OBJ, а не указателями. Сетка служит для вывода/обмена, изменения выполняются над точной геометрией. Сглаженные нормали сохраняются в OBJ; простой AS3-путь просмотра OBJ пока проверяет их индексы и освещает плоские треугольники, не интерполирует нормали. GPU и системная установка CAD не нужны. STEPcode остаётся независимым.

Доверенный хост загружает абсолютный путь и создаёт объект CAD. Одно открытие владеет не более чем 128 фигурами; лишние handle освобождаются CAD.drop/CAD.clear. Отсоединение владельца или закрытие модуля освобождает всё; обычный GC ВМ не может определить по простой строке, нужна ли нативная фигура. Идентификаторы принадлежат сеансу, не являются токенами авторизации или постоянными именами топологии. Числовые входные параметры конечны и ограничены ±1e6. Не более 512 входных точек, 50 000 уникальных топологических подфигур в принятом результате, 300 000 вершин сетки, 200 000 треугольников, 16 МиБ текста OBJ. Это лимиты допуска/выхода, не жёсткая квота кучи или CPU OCCT: ядро может выделить память до проверки результата. Вызовы синхронные. Удалённый транспорт DisVM, опора из нескольких граней, изменение ширины по кривым/составным направляющим, экспорт материалов/текстур, преобразование STEP в BRep, параметрическая история, постоянная нумерация топологии и редактирование CAD в IDE пока не реализованы.

## Использование

Хост создаёт и публикует объект CAD до запуска скрипта. В C-хосте:

```c
FVM_NativeModule *module = 0;
FVM_Object *cad = 0;
FVM_Result status = fvm_native_module_open(context, absolute_path, 0, &module);
if (status == FVM_OK) {
    status = fvm_native_module_object(module, &cad);
}
if (status == FVM_OK) {
    status = fvm_native_extension_publish(context, "CAD", 3, cad);
}
```

На AS3 импортируйте общее пространство расширений и получите объект CAD:

```actionscript
import flashvm.Extensions;
var CAD:Object = Extensions.CAD;
var box:String = CAD.box(10, 10, 10);
var rounded:String = CAD.fillet(box, 0.5);
```

В AS1/AS2 доступно `Extensions.CAD.box(...)`; хост может дополнительно
опубликовать сам объект CAD через [`fvm_set_global`](../include/flashvm/value.h#L129), а не отдельные методы.
На C вызовите `fvm_object_call(context, cad, "box", ...)`. Каждое новое
открытие с [`fvm_native_module_open`](../include/flashvm/native_module.h#L136) даёт независимую таблицу фигур, даже
при одном [FVM_Context](../src/core/runtime.hpp#L382). Во втором объекте handle первого не действует.
Прежние глобальные `cadBox`, `cadFillet` и другие заменены короткими именами
методов объекта; загрузчик не устанавливает их в глобальную область.

Вызовите `CAD.drop(handle)` или `CAD.clear()` для освобождения фигур внутри
сеанса. При завершении хост сначала отзывает функции и освобождает состояние
через `fvm_native_module_close(module)`, затем удаляет запись через
`fvm_native_extension_unpublish(context, "CAD", 3, cad)` (если публикация
прошла). Если закрытие не прошло, handle необходимо сохранить и повторить
закрытие после завершения активного вызова. Ссылки на старые методы после
успешного close не входят в библиотеку. При ошибке сборки/публикации объекта
закрыть открытый handle. См. [общий механизм](NATIVE_EXTENSION_OBJECTS.ru.md).

Точные профили можно составлять из дуг окружностей, эллипсов и полиномиальных
кривых Безье; `CAD.join` соединяет рёбра/контуры без аппроксимации.
`CAD.face(outer,hole1,...)` строит плоскость с отверстиями. Перенос,
вращение и равномерный масштаб создают новые фигуры, сохраняя исходные handle.

## Экспорты

| Функция | Операция |
| --- | --- |
| [CAD.box](CAD_CADBOX.ru.md) | Создать тело-параллелепипед от начала координат. |
| [CAD.wire](CAD_CADWIRE.ru.md) | Построить ломаный контур. |
| [CAD.curve](CAD_CADCURVE.ru.md) | Интерполировать гладкий B-сплайн-контур. |
| [CAD.face](CAD_CADFACE.ru.md) | Построить плоскую грань с необязательными отверстиями. |
| [CAD.surface](CAD_CADSURFACE.ru.md) | Аппроксимировать C2 B-сплайн-поверхность. |
| [CAD.extrude](CAD_CADEXTRUDE.ru.md) | Выдавить точный контур прямолинейно. |
| [CAD.revolve](CAD_CADREVOLVE.ru.md) | Вращать контур вокруг оси. |
| [CAD.sweep](CAD_CADSWEEP.ru.md) | Протянуть профиль вдоль кривой. |
| [CAD.sweepSections](CAD_CADSWEEPSECTIONS.ru.md) | Протянуть до 16 разных сечений по траектории с выбором репера. |
| [CAD.loft](CAD_CADLOFT.ru.md) | Построить переход от контура к контуру. |
| [CAD.offset](CAD_CADOFFSET.ru.md) | Сместить грань/оболочку по нормали. |
| [CAD.thicken](CAD_CADTHICKEN.ru.md) | Создать тело заданной толщины по нормали к поверхности. |
| [CAD.fuse](CAD_CADFUSE.ru.md) | Найти булево объединение. |
| [CAD.cut](CAD_CADCUT.ru.md) | Вычесть вторую фигуру из первой. |
| [CAD.common](CAD_CADCOMMON.ru.md) | Найти булево пересечение. |
| [CAD.fillet](CAD_CADFILLET.ru.md) | Скруглить точные рёбра постоянным радиусом. |
| [CAD.chamfer](CAD_CADCHAMFER.ru.md) | Построить фаски на точных рёбрах. |
| [CAD.volume](CAD_CADVOLUME.ru.md) | Измерить объём точного замкнутого тела. |
| [CAD.mesh](CAD_CADMESH.ru.md) | Получить сетку OBJ с плавными нормалями внутри каждой грани. |
| [CAD.drop](CAD_CADDROP.ru.md) | Освободить одну фигуру. |
| [CAD.clear](CAD_CADCLEAR.ru.md) | Освободить все фигуры текущего открытия. |
| [CAD.faceAt](CAD_CADFACEAT.ru.md) | Выбрать точную грань из топологии. |
| [CAD.prismLimit](CAD_CADPRISMLIMIT.ru.md) | Добавить или вычесть призму до ограничивающей грани. |
| [CAD.edgePath](CAD_CADEDGEPATH.ru.md) | Выбрать точное ребро в виде проволоки с представлением на поверхности. |
| [CAD.circle](CAD_CADCIRCLE.ru.md) | Построить точную окружность как замкнутый контур. |
| [CAD.ellipse](CAD_CADELLIPSE.ru.md) | Построить точный эллиптический контур. |
| [CAD.arc](CAD_CADARC.ru.md) | Построить точную дугу окружности. |
| [CAD.bezier](CAD_CADBEZIER.ru.md) | Построить точный полиномиальный контур Безье. |
| [CAD.join](CAD_CADJOIN.ru.md) | Соединить связанные точные контуры или рёбра. |
| [CAD.translate](CAD_CADTRANSLATE.ru.md) | Перенести независимую точную копию. |
| [CAD.rotate](CAD_CADROTATE.ru.md) | Повернуть независимую точную копию. |
| [CAD.scale](CAD_CADSCALE.ru.md) | Равномерно масштабировать независимую точную копию. |

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `fvm_native_extension_publish` | function | [include/flashvm/native_module.h:221](../include/flashvm/native_module.h#L221) |
| `fvm_native_extension_unpublish` | function | [include/flashvm/native_module.h:231](../include/flashvm/native_module.h#L231) |
| `fvm_native_module_close` | function | [include/flashvm/native_module.h:252](../include/flashvm/native_module.h#L252) |
| `fvm_native_module_object` | function | [include/flashvm/native_module.h:196](../include/flashvm/native_module.h#L196) |
| `fvm_native_module_open` | function | [include/flashvm/native_module.h:136](../include/flashvm/native_module.h#L136) |
| `FVM_NativeModule` | struct | [src/capi/native_module.cpp:26](../src/capi/native_module.cpp#L26) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `fvm_object_call` | function | [include/flashvm/value.h:184](../include/flashvm/value.h#L184) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_set_global` | function | [include/flashvm/value.h:129](../include/flashvm/value.h#L129) |
<!-- source-links:end -->
