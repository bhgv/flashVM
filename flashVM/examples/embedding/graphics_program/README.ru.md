# Одна программа AGAL без GPU

[English](README.md) · [Концепция](../../../doc/GRAPHICS_PROGRAM.ru.md) · [Исходник](main.c)

Пример формирует по одной команде MOV для каждой стадии из полей формата.
Готового скомпилированного шейдера не нужно. Применяется общий нативный API
устройства, который готовится для Stage3D. Для обычного минимального
профиля достаточно компилятора C и CMake 3.10; зависимости описаны в
справке сборки проекта.

Из корня репозитория:

```sh
ROOT="$PWD"
mkdir -p build/graphics-program
cd build/graphics-program
cmake "$ROOT/flashVM" -DFVM_DEFS_FILE="$ROOT/flashVM/cmake/profiles/minimal-jit.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_DESKTOP_FRONTEND=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build . --target flashvm_examples_embedding_graphics_program_main
./flashvm_examples_embedding_graphics_program_main
```

Ожидаемый вывод: `AGAL color: 0.25 0.50 0.75 1.00`.

1. `make_mov` формирует заголовок, маркер стадии, полный выход
   и константный регистр 0. Неиспользуемые байты остаются нулевыми.
2. Инициализировать входную и выходную записи точного размера,
   заполнить константу 0 четырьмя конечными значениями. Настройки устройства
   по умолчанию задают конечный бюджет.
3. Создать CPU-устройство и [программу](../../../doc/FVM_GRAPHICS_PROGRAM_CREATE.ru.md).
   [Загрузка](../../../doc/FVM_GRAPHICS_PROGRAM_UPLOAD.ru.md) копирует
   планы, связывает компоненты varying, не удерживает массивы стека.
4. [Вычислить](../../../doc/FVM_GRAPHICS_PROGRAM_RUN.ru.md) фрагмент,
   читающий константу 0. Результат — числа цвета, не отрисованный пиксель.
5. [Dispose](../../../doc/FVM_GRAPHICS_PROGRAM_DISPOSE.ru.md) аннулирует
   токен. Удаление устройства при успехе и отказе освобождает оставшиеся
   ресурсы. Ошибка даёт ненулевой код выхода.

Настроенная поверхность не нужна. Нет выборки, компиляции драйвером и
отрисовки. C90 тест `flashvm_tests_graphics_program` генерирует гораздо
более широкий корпус.


## Независимый GLSL тест (необязательно)

После сборки `flashvm_tests_graphics_program_glsl` использовать библиотеки
Mesa EGL/GLES тестового хоста (новой зависимости runtime нет).
Все выходные файлы находятся в игнорируемом build:

```sh
cmake --build . --target flashvm_tests_graphics_program_glsl
mkdir -p shaders
./flashvm_tests_graphics_program_glsl shaders/v120.vert shaders/f120.frag shaders/all120.frag shaders/v100.vert shaders/f100.frag shaders/all100.frag shaders/rel120.vert shaders/rel100.vert
python3 "$ROOT/flashVM/tests/graphics_program_mesa.py" shaders/v120.vert shaders/f120.frag shaders/all120.frag shaders/v100.vert shaders/f100.frag shaders/all100.frag shaders/rel120.vert shaders/rel100.vert
```

Тест C проверяет точный размер, откат при малом буфере и детерминированный
текст. Mesa компилирует корпус выражений и рисует треугольник в каждом
диалекте для прямых и косвенных констант вершины (включая строки матрицы). Пиксель RGBA (64, 96, 128, 255) совпадает с CPU.
См. [fvm_graphics_program_glsl](../../../doc/FVM_GRAPHICS_PROGRAM_GLSL.ru.md).
Физический GPU и отрисовка внутри плеера не участвуют.

## Банк контекста

Пример также [привязывает](../../../doc/FVM_GRAPHICS_PROGRAM_BIND.ru.md)
программу, [копирует](../../../doc/FVM_GRAPHICS_PROGRAM_SET_CONSTANTS.ru.md)
один регистр fc0, обнуляет исходные константы и
[вычисляет](../../../doc/FVM_GRAPHICS_PROGRAM_RUN_BOUND.ru.md) фрагмент
с банком контекста. Вторая строка:
`Bound AGAL color: 0.25 0.50 0.75 1.00`. Отдельные банки vc/fc, смена
программы, ошибочные значения и потеря контекста проверяются в C90-тесте.
Это не рисование и не передача констант драйверу.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_program_glsl` | function | [include/flashvm/graphics_program.h:243](../../../include/flashvm/graphics_program.h#L243) |
<!-- source-links:end -->
