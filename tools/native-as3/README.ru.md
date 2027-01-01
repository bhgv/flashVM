# Нативный сборщик роликов AS3

**0.3051.** [Пример неявного this](../../flashVM/tests/fixtures/avm2/demo/ImplicitReceiverMovie.as) использует ранее объявленные поля экземпляра, унаследованные свойства сцены, вызов метода до его объявления, массив внутри цикла и параметр, скрывающий поле. Обработчик события можно указать именем метода экземпляра. Для импортированных и локальных функций сохраняется обычный поиск. В статическом методе нет неявного экземпляра. Управляемая переменная, объявленная в блоке, в этом профиле видна только внутри него.

Прямые импорты getTimer без аргументов и getDefinitionByName, getQualifiedClassName, getQualifiedSuperclassName с одним аргументом проверяются как функции пакета flash.utils. Ими нельзя обозначать типы классов. [Тест растров](check_bitmaps.py) проверяет отказ при неизвестном члене, записи в константу, неверном числе аргументов и чтении переменной вне блока. При ошибке сборки сохраняется предыдущий файл.

[Пример сравнения изображений](../../flashVM/examples/actionscript/bitmap_compare/CompareMovie.as) проверяет строку из 2049 пикселей с одним неизменным блоком. После сборки `flashvm_tests_avm2_timeline` выполните `ctest -R as3_compare --output-on-failure` в каталоге сборки FlashVM. Проверяются SWF 9, SWF 43 и AIR 51 в обоих режимах оптимизации FIR.

Для преобразования одного массива или вектора в ролике SWF 10 и новее используйте `Vector.<Number>(values)`. После разрешения класса элемента аргумент вычисляется один раз. Индекс или свойство сразу после вызова обращается к результату. Цель SWF 9 отклоняет неявную фабрику и полные имена классов SWF 10 даже без импорта. [Примеры и тесты](../../flashVM/examples/actionscript/swf10_projective_mesh/README.ru.md) охватывают числа, произвольные значения и ссылки.

Для пакета AIR укажите `--air-swf-version 44`, `50` или `51`. Версия 44 соответствует AIR 33.1. Ключи выбора версии взаимно исключаются. По умолчанию остаётся Player SWF 9. Компилятор создаёт несжатый корневой SWF с ABC 46.16. Для установки приложения отдельно нужны дескриптор, ресурсы и подпись.

```sh
build/native-as3/native-as3-movie --air-swf-version 51 build/bytes.swf flashVM/examples/actionscript/air51_bytes/AirBytesMovie.as
python3 tools/native-as3/run_trace.py --compiler build/native-as3/native-as3-movie --runner build/player/flashvm_tests_avm2_timeline --air-swf-version 51 --require-jit flashVM/examples/actionscript/air51_bytes/AirBytesMovie.as
```

Выполните из корня проекта после сборки компилятора в build/native-as3 и цели flashvm_tests_avm2_timeline в build/player. Первая команда создаёт фильм. Вторая компилирует [пример](../../flashVM/examples/actionscript/air51_bytes/AirBytesMovie.as) в обоих режимах FIR и сравнивает trace с соседним текстовым файлом. На платформе без JIT уберите `--require-jit`. [Проверка профилей](check_air.py) отклоняет несовместимые версии даже при корректном содержимом.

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
`--swf-version N` выбирает версию несжатого SWF от 9 до 43, а
`--no-optimize` отключает оптимизацию FIR. Утилита использует действующие бюджеты
компилятора проекта и исходников. При сбое она печатает диагностику и
возвращает ненулевой код. Размер сцены берётся из настроек компилятора.
Скрипты файлового окна и виджетов задают свои размеры сцены и сохраняют
скомпилированные теги.

Плееру можно передать готовый компилятор через
`-DFVM_NATIVE_AS3_COMPILER=/absolute/path/to/native-as3-movie`.
При кросс-сборке Linux запускайте компилятор роликов на машине сборки.

## Проверка исходного ролика

`run_trace.py` собирает ролик AS3 с оптимизацией FIR и без неё, затем
передаёт его и соседний `.trace.txt` программе проверки AVM2. Эта
программа сверяет результаты интерпретатора и JIT. Сетевая приёмка
использует `--require-jit` для проверки входов в нативный код.
