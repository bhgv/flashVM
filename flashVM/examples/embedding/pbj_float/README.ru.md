# Исполнение конечного float-отсчёта PBJ из C90

[English](README.md) · [Руководство](../../../doc/PBJ_FLOAT_PLAN.ru.md) · [Исходник](main.c)

Туториал формирует в памяти PBJ версии 1 с одним float-выходом и LOAD
константы 2.0. Не нужны внешний шейдер, GPU, AS-компилятор или контекст VM.
Результат — сырое float-значение, не RGBA-пиксель.

```sh
cmake -S flashVM -B build-pbj -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/minimal-jit.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-pbj --target flashvm_examples_embedding_pbj_float_main
./build-pbj/flashvm_examples_embedding_pbj_float_main
```

Ожидаемый stdout: `PBJ float output: 2.0`.

## Шаги

1. Записать VERSION, скалярный параметр OUTPUT для регистра 0/R и LOAD
   с маской R в старшей тетраде. Четыре байта константы кодируют binary32 2.0
   big-endian. Комментарии исходника объясняют поля.
2. [fvm_pbj_open](../../../doc/FVM_PBJ_OPEN.ru.md) копирует и структурно
   проверяет сформированные байты.
3. [fvm_pbj_float_plan_create](../../../doc/FVM_PBJ_FLOAT_PLAN_CREATE.ru.md)
   проверяет семантику, строит собственный отдельный план и сообщает 0 входных
   ячеек, 1 выходную и 1 команду.
4. [fvm_pbj_close](../../../doc/FVM_PBJ_CLOSE.ru.md) освобождает исходный
   каталог: план владеет независимыми командами.
5. [fvm_pbj_float_plan_run](../../../doc/FVM_PBJ_FLOAT_PLAN_RUN.ru.md)
   вычисляет отсчёт без входов. При ошибке выход не меняется. При успехе
   сырое float-значение впоследствии может забрать рендерер/адаптер буфера.
6. [fvm_pbj_float_plan_destroy](../../../doc/FVM_PBJ_FLOAT_PLAN_DESTROY.ru.md)
   освобождает план после всех вызовов. Каждый путь ошибки освобождает владеющий объект.

Пример использует только конечное прямолинейное float-подмножество. Другие возможности плана включают [типизированные регистры](../pbj_typed/README.ru.md) и [структурные условия](../pbj_flow/README.ru.md); полная совместимость Pixel Bender не заявлена.
[Регрессия](../../../tests/pbj_float.c) проверяет swizzle, арифметику,
семантические ошибки и необязательные внешние PBJ.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_close` | function | [include/flashvm/pbj.h:134](../../../include/flashvm/pbj.h#L134) |
| `fvm_pbj_float_plan_create` | function | [include/flashvm/pbj_float.h:43](../../../include/flashvm/pbj_float.h#L43) |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../../../include/flashvm/pbj_float.h#L65) |
| `fvm_pbj_float_plan_run` | function | [include/flashvm/pbj_float.h:57](../../../include/flashvm/pbj_float.h#L57) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../../../include/flashvm/pbj.h#L70) |
<!-- source-links:end -->
