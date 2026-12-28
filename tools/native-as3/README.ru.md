# Нативный сборщик роликов AS3

[English](README.md) · [Контракт компилятора](../../disVM/compiler/dvm_compile_as3_project_ex.ru.md)

`native-as3-movie` читает входной исходник ActionScript 3 и явно заданные
снимки его зависимостей. Он использует тот же нативный компилятор проектов,
что и DesktopIDE, и создаёт несжатый SWF с классом документа. Coco/R
генерирует анализатор на C. FIR компилирует код, а SWL собирает ролик.

Плеер Linux автоматически собирает исполняемый файл для своего
[файлового окна](../../flashVM/doc/LINUX_SWF_FILE_WINDOW.ru.md).
[Отдельные виджеты](../../ide/widgets/README.ru.md) IDE собирает через
уже подключённую библиотеку компилятора.

## Сборка и запуск

Из корня репозитория запустите CMake с нативным C-компилятором.

```sh
cmake -S tools/native-as3 -B build/native-as3 -DCMAKE_BUILD_TYPE=Release
cmake --build build/native-as3 --target native-as3-movie
build/native-as3/native-as3-movie output.swf Entry.as3 Dependency.as3
build/native-as3/native-as3-movie --swf-version 10 --no-optimize output.swf Entry.as
```

После ключей передайте выходной файл, входной исходник и исходники
зависимостей. По умолчанию утилита создаёт SWF 9 с оптимизацией.
`--swf-version N` выбирает версию несжатого SWF от 9 до 17, а
`--no-optimize` отключает оптимизацию FIR. Утилита использует действующие бюджеты
компилятора проекта и исходников. При сбое она печатает диагностику и
возвращает ненулевой код. Размер сцены берётся из настроек компилятора.
Скрипты файлового окна и виджетов задают свои размеры сцены и сохраняют
скомпилированные теги.

Плееру можно передать готовый компилятор через
`-DFVM_NATIVE_AS3_COMPILER=/absolute/path/to/native-as3-movie`.
При кросс-сборке Linux запускайте компилятор роликов на машине сборки.
