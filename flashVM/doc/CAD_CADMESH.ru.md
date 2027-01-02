# cadMesh

[English](CAD_CADMESH.md) · [Модуль CAD](CAD_MODULE.ru.md)

Получить сетку OBJ с плавными нормалями внутри каждой грани.

`cadMesh(shape,linear,angular)`

Handle фигуры; линейное отклонение ≥1e-4 единиц модели, угловое 0.01–π радиан. Триангулируется копия; вершины/нормали и ориентированные треугольники возвращаются текстом, без доступа к диску. Резкие рёбра между гранями BRep сохраняются.

## Результат

Текст OBJ в UTF-8.

Загрузить доверенный модуль через [`fvm_native_module_open`](../include/flashvm/native_module.h#L136) и зарегистрировать экспорт через [`fvm_native_module_register`](../include/flashvm/native_module.h#L165). Локальный синхронный callback стека; неверные параметры дают INVALID_ARGUMENT, отказ ядра ERROR, превышение лимита OUT_OF_MEMORY. Общие лимиты и жизненный цикл — в обзоре модуля.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_native_module_open` | function | [include/flashvm/native_module.h:136](../include/flashvm/native_module.h#L136) |
| `fvm_native_module_register` | function | [include/flashvm/native_module.h:165](../include/flashvm/native_module.h#L165) |
<!-- source-links:end -->
