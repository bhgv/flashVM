# CAD.edgePath

[English](CAD_CADEDGEPATH.md) · [Модуль CAD](CAD_MODULE.ru.md) · [CAD.sweepSections](CAD_CADSWEEPSECTIONS.ru.md) · [CAD.faceAt](CAD_CADFACEAT.ru.md)

Возвращает существующее невырожденное топологическое ребро в виде проволоки из одного ребра, сохраняя кривую и представление на исходной грани. Используйте её как траекторию относительно поверхности вместо аппроксимации ребра точками.

`CAD.edgePath(shape, index)`

- `shape`: действующий handle того же открытия CAD.
- `index`: номер уникального топологического ребра с единицы. Номер относится к данной фигуре и не является постоянным именем топологии.

Результат — новый handle String. Неверный handle, нецелый/нулевой/отрицательный номер либо вырожденное ребро: INVALID_ARGUMENT. Положительное целое вне таблицы рёбер: NOT_FOUND. Отказ ядра: ERROR; переполнение лимита/нехватка памяти: OUT_OF_MEMORY. Исходная фигура остаётся доступной. Проволока разделяет точную геометрию ребра и хранит её после снятия исходного handle; освобождается через CAD.drop/CAD.clear. Для опорной протяжки необходим действующий handle соответствующей грани. Синхронный вызов в локальном контексте владельца через штатный ABI расширений.

```actionscript
import flashvm.Extensions;
var CAD:Object = Extensions.CAD;
var boundary:String = CAD.wire("0 0 0 0 0 5 0 3 5 0 3 0", 1);
var face:String = CAD.face(boundary);
var spine:String = CAD.edgePath(face, 1);
```

Выбранное первое ребро прямоугольной грани направлено вдоль Z. Последующая протяжка по опорной поверхности принимает `spine` и `face` как отдельные handle. [Реализация](../../external/occt/extension/cad_profiles.cpp) · [Проверка](../tests/native_module/cad_guided_sweeps.inc).
