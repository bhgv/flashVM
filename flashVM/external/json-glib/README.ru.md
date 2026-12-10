# JSON-GLib для Clutter3D

[English](README.md) · [SDK Clutter3D](../clutter3d/README.md)

Оба профиля Clutter3D для Linux собирают статическую библиотеку JSON-GLib 1.6.6
из включённых в этот каталог [исходников](upstream/json-glib). Сборщик
устанавливает библиотеку, заголовки,
`json-glib-1.0.pc` и `COPYING` в каталог SDK. Нужны CMake 3.10+, компилятор
C99, pkg-config, файлы разработки GLib/GIO 2.54+ и утилита `glib-mkenums`.
Рядом с исходниками сохранены [лицензия LGPL](upstream/COPYING) и
[точная ревизия upstream](PROVENANCE.json).

Для отдельной сборки библиотеки выполните из этого каталога.

```sh
sdk="$PWD/build/sdk"
cmake -H. -Bbuild -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$sdk"
cmake --build build --target install
PKG_CONFIG_PATH="$sdk/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}" \
  pkg-config --modversion json-glib-1.0
```

Последняя команда выводит `1.6.6`. Сборка Clutter3D выполняет эти шаги автоматически.
