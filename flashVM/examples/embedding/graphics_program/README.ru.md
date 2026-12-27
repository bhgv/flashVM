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
