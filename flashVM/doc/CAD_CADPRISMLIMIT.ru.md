# cadPrismLimit

Регрессия проверяет вычитание между гранями основы, наращивание до отдельной плоской грани и до аппроксимированной криволинейной B-сплайн-грани; это не гарантия для произвольной ограничивающей поверхности.

[English](CAD_CADPRISMLIMIT.md) · [Модуль CAD](CAD_MODULE.ru.md)

Добавить или вычесть призму до ограничивающей грани.

`cadPrismLimit(base,profile,sketch,until,dx,dy,dz,add[,from])`

Исходная фигура, плоский профиль, опорная грань эскиза, целевая грань, ненулевое направление, add=1 для объединения или 0 для вычитания, необязательная начальная грань. Опора должна принадлежать основе или профилю. Ядро требует совместимых пересечений.

## Результат

String: новый непрозрачный handle фигуры текущего открытия.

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
