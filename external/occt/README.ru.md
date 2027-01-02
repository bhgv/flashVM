# Необязательное ядро CAD

[English](README.md) · [API CAD FlashVM](../../flashVM/doc/CAD_MODULE.ru.md)

Неизменённое подмножество исходников [Open CASCADE Technology 7.6.3](https://github.com/Open-Cascade-SAS/OCCT/tree/V7_6_3).
SHA-256 исходного архива:
`3f95808e2c5060c5b5001770b5e42c7d9a849b23d925272bc70a5a2377413aa9`.
В `upstream/` находится 5915 текстовых файлов (около 49 МБ):
`TKernel TKMath TKG2d TKG3d TKGeomBase TKBRep TKGeomAlgo TKTopAlgo TKPrim TKShHealing TKBO TKBool TKFillet TKOffset TKMesh TKFeat`,
их пакеты исходников, заголовок сообщений, метаданные сборки и лицензия.
Нет тестов, примеров, дерева документации upstream, Draw, модулей визуализации,
обмена данными, готовых библиотек или submodule. Опущены три файла настроек
UnitsAPI не в UTF-8 (CurrentUnits, MDTVBaseUnits, MDTVCurrentUnits): адаптер
CAD использует единицы модели без сервиса настроек единиц. Профиль CMake `profile/adm/RESOURCES` через штатный BUILD_PATCH ограничивает установку
тремя сохранёнными ресурсами (без изменения upstream). STEPcode остаётся
существующим слоем обмена.

Лицензия upstream — LGPL 2.1 с исключением OCCT, не MIT FlashVM.
При распространении сохранять [лицензию](upstream/LICENSE_LGPL_21.txt) и
[исключение](upstream/OCCT_LGPL_EXCEPTION.txt). OCCT собирается заменяемыми
разделяемыми библиотеками; модуль CAD использует существующую таблицу C API
и не линкуется непосредственно с ВМ. Адаптер собственный, его C++11
не меняет C++98 ядра ВМ.

Из корня репозитория (CMake 3.10):

```sh
mkdir build-cad
cd build-cad
cmake ../flashVM -DFVM_BUILD_OCCT_CAD=ON -DCMAKE_BUILD_TYPE=Release
cmake --build . --target fvm_cad -- -j4
```

По умолчанию ключ OFF. CMake собирает исходники и частный SDK, не скачивает
и не ищет системную установку CAD. Модуль и разделяемые зависимости лежат
вместе в `bundled/occt/sdk/lib` (Windows: `bundled/occt/sdk/bin`).
Загрузчику доверенных расширений передаётся абсолютный путь к модулю.
`FVM_OCCT_JOBS` задаёт необязательный параллелизм Makefiles. Переопределения
каталогов исходников, сборки и установки предназначены для разработки;
по умолчанию используются встроенные исходники и текущее дерево сборки.
Семантика операций и ограничения — в справке API.
