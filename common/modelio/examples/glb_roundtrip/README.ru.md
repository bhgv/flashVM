# GLB: запись и чтение в памяти

[English](README.md) · [ModelIO](../../README.ru.md) · [Контракт GLB](../../doc/GLB.ru.md) · [Исходник](main.c)

Автономная сборка из корня репозитория:

```sh
mkdir -p build/modelio
(cd build/modelio && cmake ../../common/modelio)
cmake --build build/modelio --target modelio_glb_example
./build/modelio/modelio_glb_example
```

Пример создаёт минимальный оригинальный asset JSON с буфером из трёх байтов, записывает контейнер с лимитом 1024 байта, проверяет диапазоны и данные, освобождает результат. Четвёртый байт BIN — нулевое дополнение. Файлы, импорт сцены и GPU не нужны.

API: [modelio_glb_encode](../../doc/modelio_glb_encode.ru.md) (JSON, необязательный BIN, лимит, собственный результат); [modelio_glb_probe](../../doc/modelio_glb_probe.ru.md) (полные байты и заимствованные диапазоны); [modelio_glb_free_bytes](../../doc/modelio_glb_free_bytes.ru.md) (освобождение).
