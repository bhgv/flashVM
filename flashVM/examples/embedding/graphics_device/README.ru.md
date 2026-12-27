# Нативное графическое устройство: первый пиксель

[English](README.md) · [Архитектура и API](../../../doc/GRAPHICS_DEVICE.ru.md).

Из каталога сборки CMake 3.10 с включёнными примерами:

```sh
cmake --build . --target flashvm_examples_embedding_graphics_device_main
./flashvm_examples_embedding_graphics_device_main
```

Ожидается:

```text
RGBA 18 52 86 255
lost: all payload released
```

[main.c](main.c) инициализирует логический бюджет, выбирает CPU без
окна и GPU, настраивает две поверхности 4 на 3. Clear пишет back;
present копирует его во front. Readback копирует ровно 48 плотных байт
в стек вызывающего кода. Первый пиксель получает указанный цвет.
Явная потеря удаляет обе поверхности, info видит нулевой объём данных,
restore оставляет пустой контекст, destroy удаляет устройство на путях
успеха и ошибки. Каждый статус проверяется. Настоящий рендеринг, шейдеры
и pipeline — оставшиеся этапы R12–R18.
