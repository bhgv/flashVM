# Нативное графическое устройство: первый пиксель

[English](README.md) · [Архитектура и API](../../../doc/GRAPHICS_DEVICE.ru.md).

Из каталога сборки CMake 3.10 с включёнными примерами:

```sh
cmake --build . --target flashvm_examples_embedding_graphics_device_main
./flashvm_examples_embedding_graphics_device_main
```

Ожидается:

```text
pipeline viewport 4 x 3
RGBA 18 52 86 255
lost: all payload released
```

[main.c](main.c) инициализирует логический бюджет, выбирает CPU без
окна и GPU, настраивает две поверхности 4 на 3. Пакет из трёх записей точного размера CLEAR, PRESENT и FINISH очищает back, копирует его во front и синхронизирует. Проверяется завершение всех трёх. Readback копирует ровно 48 плотных байт
в стек вызывающего кода. Первый пиксель получает указанный цвет.
Явная потеря удаляет обе поверхности, info видит нулевой объём данных,
restore оставляет пустой контекст, destroy удаляет устройство на путях
успеха и ошибки. Каждый статус проверяется. Настоящий рендеринг, шейдеры
и pipeline — оставшиеся этапы R12–R18.

Пример также задаёт [состояние pipeline](../../../doc/FVM_GRAPHICS_DEVICE_SET_PIPELINE.ru.md) и проверяет принятый viewport. Пока это только состояние: отрисовки треугольников и depth нет, clear очищает всю поверхность.

Пример проверяет 96 байт двух поверхностей RGBA8 размером 4×3 и нулевой расход после потери через [fvm_graphics_device_memory](../../../doc/FVM_GRAPHICS_DEVICE_MEMORY.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_memory` | function | [include/flashvm/graphics_device.h:148](../../../include/flashvm/graphics_device.h#L148) |
<!-- source-links:end -->
