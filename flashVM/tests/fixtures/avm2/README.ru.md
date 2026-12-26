# Тестовые классы документа и домены SWF 9

**Важно:** готовые SWF отсутствуют в Git. Используйте сборочный рецепт и каталог вывода; см. [source-only](../../../../docs/SOURCE-ONLY.ru.md).

[English](README.md) · [Профиль исполнения ABC](../../../doc/SWF_DOCUMENT_METADATA.md#контейнер-abc)

## Библиотека Flex в нативном проекте AS3

С настройками SDK Player 9 из примера ниже запустите
`./build-swc-project.sh КАТАЛОГ`. Скрипт собирает SWC из
[unitPrice](project/swc/measures/unitPrice.as), отдельного статического
[класса](project/swc/measures/ForeignRate.as) и
[deliveryFee](project/swc/measures/deliveryFee.as).
[SwcQuote](project/swc/SwcQuote.as3) сначала вызывает статический метод,
затем вызывает функции библиотеки с явными аргументами, значениями по
умолчанию и массивом rest.

[Тест Dis](../../../../disVM/runtime/test_as3_project.py) принимает runtime,
каталог `project` рядом с этим README, ключ режима, новый каталог вывода
и собранный `StatefulLibrary.swc`. Он проверяет соседний архив, явно
переданный снимок, диагностику импортов и выпускает фильмы SWF 9 с индексом
исходников. [Тест воспроизведения](../../avm2_native_document.cpp) проверяет
`Library.swf`, `Library-debug.swf` и `Library-labeled.swf` в обоих режимах.
[Отладчик](../../avm2_source_debug.cpp) принимает `--swc` с отладочным фильмом
и индексом. Проверяются именованные сцены, пиксели после сборки мусора,
инициализатор класса Flex и шаг внутрь `ForeignRate.rate`.
Ключ `--static` с файлами `Defaults-debug.swf` и
`Defaults-debug.sources` останавливает отладчик на вызове по имени
класса и проверяет шаг внутрь авторского метода [Payload.amplify](project/Payload.as3).

Необязательный последний аргумент передаёт `StaticCell.swc` для
[парной проверки живых ячеек](../../../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.ru.md).
Тест собирает [NativeCells](project/swc/NativeCells.as3) в `Cells.swf` для
того же обмена по сокету и TCP. Артефакты остаются в каталоге вывода.

## Нативное наследование и ресурсы Flex

`./build-swc-art.sh КАТАЛОГ` собирает `Tile.swc` с теми же настройками Flex
и Player 9. [Генератор](make_swc_art.py) выпускает двухкадровый спрайт
с растровыми заливками, глифом и двумя фигурами морфинга. [Panel](project/swc-art/art/Panel.as)
встраивает его через Flex. Тот же скрипт собирает `RuleScore.swc` для
фильма с конструкторами и интерфейсами. Промежуточный `Interfaces.swc`
передаёт типы Flex. Исходники интерфейсов собирает нативный проект.
С ключом `--combined` скрипт собирает `CombinedArt.swc` со спрайтом
и функцией оценки. Передайте этот архив как графический SWC в проверку
наследования. Линкер сохранит встроенный спрайт и исключит неиспользуемую
функцию оценки.
[Нативный проект](../../../../ide/dis/examples/as3-inheritance/README.ru.md)
связывает архив с библиотекой кода и авторским планом, в котором встречаются
те же ID. Проверяются переопределение, унаследованные поля и кадровые методы,
пиксели, точка останова в переопределённом методе и StyxRPC через
унаследованный метод.

## Класс документа и домены

Эти SWF 9 собраны Apache Flex 4.16.1. [Main.as](demo/Main.as) выводит сообщение
из статического инициализатора, затем записывает `x` нативного корня и
читает координату и номер кадра из конструктора. [Fails.as](demo/Fails.as)
запускает документ с базой `Sprite` и завершается необработанным исключением.
[Тест](../../avm2_document_class.cpp) проверяет порядок инициализации,
идентичность корня, одну попытку на загрузку, циклы кадров, перезагрузку и
ошибку разрешения класса. Тест выбирает интерпретатор и JIT и проверяет
счётчики фактических входов.

[DomainMain.as](demo/DomainMain.as) читает и увеличивает переменную пакета
из [counter.as](demo/counter.as). При штатной оптимизации Flex помещает оба
скрипта в один ленивый `DoABC`. Вторая сборка содержит два тега `DoABC`.
Оба фильма выводят `domain value 18`. [Тест доменов](../../avm2_movie_domains.cpp)
запускает эти файлы на корне и во вложенных клипах с независимым состоянием.
[Тест VFS Styx](../../styxrpc/avm2-movies.c) проверяет загрузку из AVM1 тех же
байтов из файловой системы в памяти, восстановление после ошибки и выгрузку.

[SymbolMovie.as](demo/SymbolMovie.as) создаёт [Badge.as](demo/Badge.as) и
вызывает метод у экземпляра на таймлайне. Flex выпускает один `DoABC` при
штатной оптимизации и два при выключенной. [Тест символов](../../avm2_linked_symbols.cpp)
в памяти добавляет двухкадровый библиотечный спрайт и размещает его на таймлайне.
Тест проверяет независимые поля экземпляров, те же кадры у `new Badge()` и
сохранение снятого с таймлайна потомка через поле экземпляра.

Нужен Apache Flex SDK с файлом Flash Player 9 в
`$PLAYERGLOBAL_HOME/9.0/playerglobal.swc`. Команды выполняются из этого
каталога. Явная настройка `trace` сохраняет сообщения, а
`-compiler.compress=false` даёт Main в FWS. Fails использует штатный CWS.

```sh
export PLAYERGLOBAL_HOME="/path/to/sdk/frameworks/libs/player"
/path/to/sdk/bin/mxmlc -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=Main.swf demo/Main.as
/path/to/sdk/bin/mxmlc -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false \
  -static-link-runtime-shared-libraries=true -output=Fails.swf demo/Fails.as
/path/to/sdk/bin/mxmlc -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=DomainMain.swf demo/DomainMain.as
/path/to/sdk/bin/mxmlc -compiler.source-path=. -compiler.optimize=false -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=DomainSeparate.swf demo/DomainMain.as
/path/to/sdk/bin/mxmlc -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=SymbolMovie.swf demo/SymbolMovie.as
/path/to/sdk/bin/mxmlc -compiler.source-path=. -compiler.optimize=false -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=SymbolMovieSeparate.swf demo/SymbolMovie.as
```

При повторной сборке дата компиляции может измениться. Тест запускает оба
исходных файла и в памяти делает из Main две копии для проверки ошибки и
цикла таймлайна. Соберите `flashvm_tests_avm2_document_class` с
`FVM_BUILD_TESTS=ON`, затем выполните `ctest -R avm2_document_class --output-on-failure`
в каталоге сборки. Первый документ выводит `class initialized` и
`document ready 1 7`. Второй выводит `constructor started` и выбрасывает
`constructor failed`.
Для проверки доменов соберите `flashvm_tests_avm2_movie_domains` и выполните
`ctest -R avm2_movie_domains --output-on-failure`. На Unix с подключённым SDK
Styx соберите `flashvm_tests_styxrpc_avm2_movies` и выполните
`ctest -R styxrpc_avm2_movies --output-on-failure` для проверки загрузки из VFS.
Для проверки связанных с классами спрайтов соберите `flashvm_tests_avm2_linked_symbols`
и выполните `ctest -R avm2_linked_symbols --output-on-failure`. Первый кадр
выводит, среди прочего, `placed 15 5` и `badge 0 2 4 3`. На втором новый
экземпляр при замене выводит `badge 30 2 4 3`.

## Сборка тестов Loader

[LoadMain.as](demo/LoadMain.as) проверяет события `LoaderInfo` на запросах к
VFS в памяти. [LoadChild.as](demo/LoadChild.as) загружает SWF относительно
своего каталога и регистрирует завершение. Оба исходных файла SWF 9 собираются
тем же Flex SDK и используют настройку `PLAYERGLOBAL_HOME` выше.

```sh
/path/to/sdk/bin/mxmlc -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=LoadMain.swf demo/LoadMain.as
/path/to/sdk/bin/mxmlc -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=LoadChild.swf demo/LoadChild.as
```

Соберите `flashvm_tests_avm2_loader` и выполните
`ctest -R avm2_loader --output-on-failure`. Тест получает `init 17 /project/sub/child.swf 1`,
`nested ready /project/sub/leaf.swf` и `former 17 null`, затем события восстановления
и выгрузки. Исправный фильм для восстановления берётся из `Main.swf`.
Тест Styx на Unix запускает сценарий в подключённой сессии.
[Использование Loader и контракты событий](../../../doc/AVM2_SWF_LOADER.ru.md)

## Сборка тестов наследования

[InheritedMovie.as](demo/InheritedMovie.as) наследует [TunedGauge.as](demo/TunedGauge.as)
и [BaseGauge.as](demo/BaseGauge.as) в цепочке MovieClip документа.
Программа также создаёт обычные объекты [Counter.as](demo/Counter.as) и
[ScaledCounter.as](demo/ScaledCounter.as). Flex выпускает один `DoABC` при
штатной оптимизации и пять при выключенной. Используйте настройку
`PLAYERGLOBAL_HOME` выше.

```sh
/path/to/sdk/bin/mxmlc -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=InheritedMovie.swf demo/InheritedMovie.as
/path/to/sdk/bin/mxmlc -compiler.source-path=. -compiler.optimize=false -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=InheritedSeparate.swf demo/InheritedMovie.as
```

Соберите `flashvm_tests_avm2_inheritance` и выполните
`ctest -R avm2_inheritance --output-on-failure`. Тест в памяти добавляет
размещение двухкадрового спрайта через `SymbolClass` и получает из
оптимизированного фильма четыре отклоняемых варианта.
[Наследование и аксессоры](../../../doc/AVM2_INHERITANCE.ru.md)

## Сборка тестов интерфейсов

[InterfaceMovie.as](demo/InterfaceMovie.as) проверяет [IValue](demo/IValue.as),
унаследованный по двум путям через [IMeter](demo/IMeter.as) и
[ICalibration](demo/ICalibration.as). [BaseMeter](demo/BaseMeter.as)
реализует геттер, сеттер и метод. [ScaledMeter](demo/ScaledMeter.as)
переопределяет метод и сохраняет интерфейсы базы. Используйте Flex SDK
в `FLEX_HOME` и указанный выше `PLAYERGLOBAL_HOME` для Flash Player 9.
Запускайте команды из этого каталога. Компилятор выдаёт один и шесть
блоков `DoABC`.

```sh
for optimization in true false; do
  output=InterfaceMovie.swf
  if [ "$optimization" = false ]; then output=InterfaceSeparate.swf; fi
  "$FLEX_HOME/bin/mxmlc" -compiler.source-path=. -compiler.optimize="$optimization" \
    -target-player=9.0.0 -swf-version=9 -compiler.debug=false \
    -compiler.omit-trace-statements=false -compiler.compress=false \
    -static-link-runtime-shared-libraries=true -output="$output" demo/InterfaceMovie.as
done
```

Соберите `flashvm_tests_avm2_interfaces` и выполните
`ctest -R avm2_interfaces --output-on-failure`. Оба фильма выводят
`interface 46 28 true true true false true true`. Числа получены из
переопределённого метода, геттера и извлечённого метода. Флаги показывают
принадлежность интерфейсам, посторонний класс и результаты приведений.
[Тест воспроизведения](../../avm2_interfaces.cpp) ·
[Поиск через интерфейс](../../../doc/AVM2_INHERITANCE.ru.md#интерфейсы)

## Сборка фильмов для проверки исключений

[ExceptionsMovie.as](demo/ExceptionsMovie.as) бросает значения через
вложенные вызовы, проверяет типизированный перехват, `switch` и выход
из цикла через `finally`. После очистки остаётся неперехваченная строка.
Обработчик trace создаёт ошибку ресурса для проверки диагностики из
`catch (problem:Error)`. Используйте те же Flex и playerglobal.

```sh
for optimization in true false; do
  output=ExceptionsMovie.swf
  if [ "$optimization" = false ]; then output=ExceptionsSeparate.swf; fi
  "$FLEX_HOME/bin/mxmlc" -compiler.source-path=. -compiler.optimize="$optimization" \
    -target-player=9.0.0 -swf-version=9 -compiler.debug=false \
    -compiler.omit-trace-statements=false -compiler.compress=false \
    -static-link-runtime-shared-libraries=true -output="$output" demo/ExceptionsMovie.as
done
```

Соберите `flashvm_tests_avm2_exceptions` и запустите
`ctest -V -R avm2_exceptions`. Оба фильма дают одинаковый вывод в
интерпретаторе и машинном коде. Отдельные программы ABC в памяти
проверяют обратный переход и отклонение повреждённых `switch` и `catch`.
[Тест воспроизведения и верификации](../../avm2_exceptions.cpp)

## Сборка тестов статических членов

[StaticsMovie.as](demo/StaticsMovie.as) проверяет статику, аксессоры,
извлечённый метод и исключение инициализатора с API Flash Player 9.
[StaticState.as](demo/StaticState.as) инициализирует поля и создаёт
свой экземпляр. [DerivedStatics.as](demo/derived/DerivedStatics.as)
читает защищённую статику из соседнего пакета.
Настройте `FLEX_HOME` и `PLAYERGLOBAL_HOME`, как выше, и запустите
из этого каталога.

```sh
./build-statics.sh /tmp/flashvm-statics
```

Передайте созданные файлы `Statics-*.swf` в `flashvm_tests_avm2_statics`
для проверки двух вариантов Flex. Без файлов тест собирает ABC в памяти
и проверяет числовые слоты и отклонение неверных записей.
[Тест воспроизведения](../../avm2_statics.cpp)

## Сборка тестов динамических свойств

[DynamicMovie.as](demo/DynamicMovie.as) проверяет независимые экземпляры,
публичные ключи со встроенным нулём, приоритет фиксированных аксессоров,
ошибки закрытых экземпляров и типизированный перехват `EOFError`.
Класс документа совмещает нативное свойство сцены с динамическим свойством.

```sh
./build-dynamic.sh /tmp/flashvm-dynamic
```

Передайте оба фильма тесту [flashvm_tests_avm2_dynamic](../../avm2_dynamic.cpp).
Без аргументов тест проверяет `in`, удаление по вычисляемому ключу и
отклонение недостаточной глубины стека в синтетическом ABC.


## Сборка тестов перечисления и Array

[EnumerationMovie.as](demo/EnumerationMovie.as) проверяет `for in` и вложенные
`for each`, удаление при обходе, динамический класс с фиксированным полем,
прототип и публичное имя со встроенным NUL. Фильм также проверяет конструктор
Array, разреженные индексы, косвенный вызов класса, методы в пространстве AS3
и перехват ошибки длины. Снимок AVM2 хранит ключи как строки с длиной.
Профиль проверяет индексы скомпилированного цикла в пределах его активации.

```sh
./build-enumeration.sh /tmp/flashvm-enumeration
```

Передайте оба фильма тесту [flashvm_tests_avm2_enumeration](../../avm2_enumeration.cpp).
Без аргументов тест создаёт SWF 9 в памяти и проверяет отклонение неверных
номеров регистров и нехватки операндов.

## Сборка тестов вариативных вызовов

[VariadicMovie.as](demo/VariadicMovie.as) проверяет rest, необязательные
параметры, привязанные методы Function, разреженные списки аргументов,
типизированные ошибки и вариативный конструктор предка. Для сборки обоих
вариантов Flex SDK нужен `playerglobal.swc` от Flash Player 9.

```sh
./build-variadic.sh /tmp/flashvm-variadic
```

Передайте оба фильма тесту [flashvm_tests_avm2_variadic](../../avm2_variadic.cpp).
Тест сам составляет ABC для `callstatic`, замыканий с явным получателем
и неверных кадров. Он сверяет вывод и проверяет входы в машинный код.

## Сборка тестов arguments и типов

[ArgumentsMovie.as](demo/ArgumentsMovie.as) проверяет массив фактических
аргументов, рекурсию через привязанный callee, области замыканий Flex,
`typeof`, поздние проверки типов и скалярные преобразования. Для Flex
нужен `playerglobal.swc` Flash Player 9.

```sh
./build-arguments.sh /tmp/flashvm-arguments
```

Передайте оба фильма тесту [flashvm_tests_avm2_arguments](../../avm2_arguments.cpp).
Тест составляет ABC в памяти и проверяет идентичность замыкания, отказ
при несовместимых флагах и отказ при отсутствии регистра arguments.

## Сборка тестов преобразования объектов

[PrimitiveMovie.as](demo/PrimitiveMovie.as) проверяет порядок вызовов при
арифметике, сравнении и преобразовании в строку. Фильм создаёт `Object`
и ловит исключения из преобразований. Для Flex нужен `playerglobal.swc`
Flash Player 9.

```sh
./build-primitives.sh /tmp/flashvm-primitives
```

Передайте оба фильма тесту [flashvm_tests_avm2_primitives](../../avm2_primitives.cpp).
Он составляет ABC для проверки `convert_o` на скаляре, null и undefined
и проверяет вход в выбранный режим исполнения.

## Сборка тестов строк и Math

[TextNumericMovie.as](demo/TextNumericMovie.as) проверяет индексы UTF-16,
встроенные нули, методы по вычисляемым именам, извлечённые функции, преобразования
Math и числовые константы.
Для Flex нужен `playerglobal.swc` Flash Player 9.

```sh
./build-text-numeric.sh /tmp/flashvm-text
```

Передайте оба фильма тесту [flashvm_tests_avm2_text_numeric](../../avm2_text_numeric.cpp).
Без аргументов тест также составляет и исполняет ABC в памяти.

## Сборка тестов методов Array

[ArrayMembersMovie.as](demo/ArrayMembersMovie.as) проверяет строгий поиск,
обработчики разреженных массивов, изменение массива из обработчика, досрочное
завершение обхода, переопределение публичного имени, вызов функции прототипа
для другого получателя и передачу исключений. Проверка сортировки включает
все пять флагов, пропуски, компаратор AS3, дописывающий элемент, и
типизированные геттеры из [ArraySortRecord.as](demo/ArraySortRecord.as). Для Flex нужен
`playerglobal.swc` Flash Player 9.

```sh
./build-array-members.sh /tmp/flashvm-array
```

Передайте `ArrayMembers-true.swf` и `ArrayMembers-false.swf` из каталога
сборки тесту [flashvm_tests_avm2_array_members](../../avm2_array_members.cpp).
Он сверяет вывод и режим исполнения и проверяет остановку большого
поиска по лимиту инструкций. Проверки на ABC собираются в памяти, в том
числе при запуске теста без фильмов Flex.

## Сборка тестов RegExp

[RegExpMovie.as](demo/RegExpMovie.as) проверяет строку с NUL, регистр
Unicode, символ из суррогатной пары, именованные захваты, курсор,
разделение с захватами, функцию замены и доступные флаги RegExp. Для Flex нужен
`playerglobal.swc` Flash Player 9.

```sh
./build-regexp.sh /tmp/flashvm-regexp
```

Передайте оба фильма тесту [flashvm_tests_avm2_regexp](../../avm2_regexp.cpp).
Он сверяет вывод, вход в выбранный движок и сборку мусора после исполнения.
Без аргументов тест выполняет ABC, собранный в памяти.

## Сборка тестов ByteArray

[ByteArrayMovie.as](demo/ByteArrayMovie.as) проверяет оба порядка байтов,
двоичный ввод-вывод через интерфейсы, перекрывающиеся диапазоны, точные
байты UTF-8 и Latin-1 и zlib. Для сборки нужен Flex с `playerglobal.swc`
Flash Player 9.

```sh
./build-byte-array.sh /tmp/flashvm-bytes
```

Передайте оба фильма тесту [flashvm_tests_avm2_byte_array](../../avm2_byte_array.cpp).
Тест сверяет вывод и ошибки AS3, проверяет вход в машинный код и сборку мусора
после воспроизведения. При запуске без аргументов тест строит ABC в памяти.

## Сборка тестов AMF

[AMFMovie.as](demo/AMFMovie.as) сравнивает байты AMF0 и AMF3 с заданным
эталоном. При чтении проверяются плотные и разреженные массивы, общие
ссылки, циклы, строки, фиксированные поля и вложенные буферы. За одну
операцию читается одно значение. При обрезанной записи ожидается
`EOFError`, курсор остаётся в начале записи. Для сборки нужен Flex с
`playerglobal.swc` Flash Player 9.

```sh
./build-amf.sh /tmp/flashvm-amf
```

Передайте оба фильма тесту [flashvm_tests_avm2_amf](../../avm2_amf.cpp).
Тест проверяет вывод и вход в машинный код без отката. Без аргументов
он выполняет минимальный ABC, собранный в памяти.

`build-graphics.sh` собирает все три пары фильмов. Если
`FVM_SWF9_FIXTURES` указывает на каталог вывода, CTest запускает
`flashvm_swf9_ByteArray`, `flashvm_swf9_AMF` и `flashvm_swf9_RegExp`.

## Сборка тестов Date

[DateMovie.as](demo/DateMovie.as) проверяет високосную дату, отрицательное
время, переходы между календарными полями, разбор строк и форматирование.
Для UTC и местного времени проверяются свойства и методы. Эталонные
байты AMF0 и AMF3 проверяют представление даты. AMF3 восстанавливает
повторные ссылки на один экземпляр. Для сборки нужен Flex с
`playerglobal.swc` Flash Player 9.

```sh
./build-date.sh /tmp/flashvm-date
```

Передайте оба фильма тесту [flashvm_tests_avm2_date](../../avm2_date.cpp).
Он сравнивает вывод в интерпретаторе и машинном коде и выполняет сборку
мусора после запуска. При `TZ=UTC0` месячные смещения нулевые. При
`TZ=EST5EDT,M3.2.0/2,M11.1.0/2` проверяются 300 минут зимой и 240 летом.
Без аргументов тест выполняет минимальный ABC, собранный в памяти.

## Сборка тестов Graphics

[GraphicsMovie.as](demo/GraphicsMovie.as) рисует перекрывающиеся фигуры,
контуры с обводкой и полупрозрачную заливку. Тест сверяет типы и порядок
детей, пропуск скрытых и удалённых фигур и результаты `clear`.
Проверка градиентов сверяет цвета, отражение и повтор, внутренний фокус
и смешивание в линейном свете. Тест меняет исходные массивы и матрицу,
пытается задать неверные стили и сравнивает сохранённый результат.
Для сборки нужен Flex с `playerglobal.swc` Flash Player 9.

```sh
./build-graphics.sh /tmp/flashvm-graphics
```

Передайте оба фильма тесту [flashvm_tests_avm2_graphics](../../avm2_graphics.cpp).
Соберите FlashVM с [`GRAPHICS_AGG`](../../../cmake/BuildDefinitions.cmake#L7) и [`JIT`](../../../cmake/BuildDefinitions.cmake#L13), например с профилем
[player-jit.defs](../../../cmake/profiles/player-jit.defs). После сборки мусора
тест читает эталонные пиксели из штатного растеризатора. Без аргументов
он выполняет минимальный ABC, проверяющий идентичность `Graphics`.

Та же сборка создаёт два варианта [OrderMovie.as](demo/OrderMovie.as).
Передайте их тесту [flashvm_tests_avm2_display_order](../../avm2_display_order.cpp).
Тест добавляет в памяти маску ClipDepth и два кадра. Сверка пикселей
проверяет порядок, маску и перемещение на исходной глубине.
Без аргументов проверяются отклонённый перенос и успешный повтор.

## Определения Player 9

Сценарий сборки Graphics создаёт два файла `Player9Definitions-*.swf`.
Трасса сверяет импорт, рефлексию, чтение констант, типы ошибок, поля и
повторную доставку событий в обоих движках.

```sh
for optimize in false true; do
  flashvm_tests_avm2_timeline --reference \
    "/tmp/flashvm-graphics/Player9Definitions-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/player9-definitions.txt 1
done
```

Player9Library-*.swf проверяет записи, типизированные события, IEventDispatcher,
URLVariables, URI-кодеки и функции, полученные через рефлексию.
Повторите ту же команду с Player9Library и
[ожидаемой трассой](demo/player9-library.txt).

[Player9FilterMembersMovie.as](demo/Player9FilterMembersMovie.as) создаёт
девять фильтров, проверяет вычисляемые чтения и записи свойств, затем
сверяет клон после изменения оригинала. В [трассе](demo/player9-filter-members.txt)
записывается одна строка на каждый успешно проверенный фильтр.
[Player9PrimitiveMembersMovie.as](demo/Player9PrimitiveMembersMovie.as)
проверяет граничные случаи Math, строки UTF-16 с длиной, преобразования
чисел и Boolean, поиск и порядок колбэков Array.
[Трасса](demo/player9-primitive-members.txt) содержит результаты проверок.
Оба фильма входят в штатный корпус SWF 9 с двумя вариантами оптимизации Flex.

[Player9HostMovie.as](demo/Player9HostMovie.as) проверяет имена и домены,
контекстное меню, клавиатуру, мышь и учёт объектов профилировщика.
Повторите команду с Player9Host и [его трассой](demo/player9-host.txt).

[Player9StageMembersMovie.as](demo/Player9StageMembersMovie.as) проверяет
размеры области показа и содержимого, порядок потомков, отмену события
и ограниченные сеттеры Stage. [Player9URLRequestMovie.as](demo/Player9URLRequestMovie.as)
проверяет начальные значения, допустимые методы и ошибки приёма в VFS.
[Player9TextFormatMovie.as](demo/Player9TextFormatMovie.as) проверяет
преобразования примитивов и объектов и независимость массива табуляций.
[Тест символов](demo/TextCharactersMovie.as) со шрифтами проверяет,
что TextField отражает нормированный стиль.

[Player9ServicesMovie.as](demo/Player9ServicesMovie.as) проверяет старый
XML, слабые ключи Dictionary, CSS, рефлексию, общие службы, данные VFS,
начальное состояние медиа и диагностику. Запустите проверку таймлайна с
`--service-reference` и [ожидаемой трассой](demo/player9-services.txt).

## Сборка тестов таймлайна

Тот же `build-graphics.sh` собирает `Timeline-true.swf` и `Timeline-false.swf`
из [TimelineMovie.as](demo/TimelineMovie.as) с двумя настройками оптимизации Flex.
Передайте оба фильма [flashvm_tests_avm2_timeline](../../avm2_timeline.cpp).
Тест достраивает три кадра и две метки в памяти. Он сверяет порядок
`enterFrame`, `frameConstructed`, скриптов кадра и `exitFrame`,
переходы по метке и номеру, остановленный клип, удаление слушателя и скрипта,
возврат к первому кадру при проигрывании и сохранение обработчиков после сборки мусора. Без файлов тест выполняет сырой ABC.
Сборка с JIT проверяет вход в машинный код. Режим
`--reference SWF TRACE TICKS` сверяет готовый SWF с текстовой трассой
обоими движками в пределах указанного числа тиков. Исходник проверяет
кадровую доставку вне сцены и сборку слабого обработчика и получателя.
[Эталонные SWF](../../../doc/SWF9_COMPLETION.ru.md#таймлайн-замеры-и-внешний-корпус) ·
[Контракт таймлайна](../../../doc/avm2-display/README.ru.md#таймлайн)

Сборка графических примеров также размещает авторский объект на втором
кадре [LateSeekMovie.as](demo/LateSeekMovie.as). Для
`LateSeek-authored-false.swf` и варианта с оптимизацией укажите
[late-seek.txt](demo/late-seek.txt) и два тика.
Для `LateSeek-chained-false.swf` и варианта с оптимизацией укажите
[late-seek-chained.txt](demo/late-seek-chained.txt) и два тика.
Обработчик `ADDED` потомка переводит родителя на третий кадр.
Скрипт этого кадра выполняется до первого `exitFrame`.

Графическая сборка также выпускает `ArrayInheritance-false.swf` и
`ArrayInheritance-true.swf` из [ArrayInheritanceMovie.as](demo/ArrayInheritanceMovie.as).
Передайте любой вариант с [array-inheritance.txt](demo/array-inheritance.txt)
и двумя тиками. Тест собирает мусор между конструктором и слушателем
`enterFrame`, затем проверяет два уровня наследования, именованные
и индексные свойства, удаление элемента и сокращение длины.

Для `Playhead-labelled-false.swf` и варианта с оптимизацией сравните
шесть тиков с [playhead.txt](demo/playhead.txt). Трасса Adobe фиксирует
выбранный кадр и метку в `enterFrame`, а также скрипты кадров при остановке,
возобновлении, переходе по кругу и явном переходе.
[Исходник](demo/PlayheadMovie.as)

Для `SealedArray-false.swf` и варианта с оптимизацией сравните один тик
с [sealed-array.txt](demo/sealed-array.txt). Трасса проверяет открытое
чтение в `join`, `toString`, `indexOf` и `forEach`, а также нативные `pop`
и `push` на заполненном и пустом подклассах.
[Исходник](demo/SealedArrayMovie.as)

Передайте следующие результаты `build-graphics.sh` в
`flashvm_tests_avm2_timeline --reference SWF TRACE TICKS`.
Повторите каждый прогон с настройками оптимизации Flex `false` и `true`.

| SWF | Трасса | Тики | Что проверяет |
| --- | --- | ---: | --- |
| `BroadcastOrder-{false,true}.swf` | [broadcast-order.txt](demo/broadcast-order.txt) | 4 | Свой порядок регистрации для каждого события, включая Stage, смену родителя и объекты вне сцены. |
| `WrapPlayback-authored-{false,true}.swf` | [wrap-playback.txt](demo/wrap-playback.txt) | 4 | `numChildren` видит ожидающую позицию. Поиск и удаление в ней возвращают `null`. После конструктора объект связывается с `arrival`. Уходящий клип выполняет скрипт выбранного кадра и получает рассылку вне сцены. |
| `SeekPlacement-authored-{false,true}.swf` | [seek-placement.txt](demo/seek-placement.txt) | 5 | Явный переход из `enterFrame` заменяет нативную позицию, возобновляет остановленную шкалу и сохраняет нового потомка до следующей рассылки. |
| `NamedPlacement-authored-{false,true}.swf` | [named-placement-trace.txt](demo/named-placement-trace.txt) | 4 | При обычном воспроизведении и явном переходе обработчики добавления и удаления читают именованный слот, родителя, корень, Stage, число потомков, принадлежность к дереву и поиск по имени. |
| `RemovalReentry-authored-{false,true}.swf` | [removal-reentry.txt](demo/removal-reentry.txt) | 4 | Обработчик удаления переходит на первый кадр. Затем внешний переход публикует третий кадр и выполняет его скрипт. |
| `ArrayMutation-{false,true}.swf` | [array-mutations.txt](demo/array-mutations.txt) | 1 | Конструктор с длиной, запись по индексу и имени, `slice`, `splice` и проверка собственных свойств закрытых и динамических подклассов. |
| `PropertyEnumeration-{false,true}.swf` | [property-enumeration.txt](demo/property-enumeration.txt) | 1 | Перечислимость открытых свойств, объявленные поля, имена Array и обход индексных элементов. Проверяется арность и прямой и заимствованный вызовы по вычисляемым ключам. |
| `PrototypeMembership-{false,true}.swf` | [prototype-membership.txt](demo/prototype-membership.txt) | 1 | `isPrototypeOf` для Object, Array и авторских классов. Проверяются пропущенный аргумент, примитивы и вызов с переданным получателем. |
| `GeometryMethods-{false,true}.swf` | [geometry-methods.txt](demo/geometry-methods.txt) | 1 | Расстояние, интерполяция, полярные координаты и строковое представление Point. Вложение, расширение и смещение Rectangle. Проверяются извлечённые методы и ошибки аргументов. |

## Сцены и события

Тот же `build-graphics.sh` собирает `Scenes-{true,false}.swf` и
`Events-{true,false}.swf` из [ScenesMovie.as](demo/ScenesMovie.as) и
[EventsMovie.as](demo/EventsMovie.as). Передайте обе сборки каждого
исходника соответственно [flashvm_tests_avm2_scenes](../../avm2_scenes.cpp)
и [flashvm_tests_avm2_display_events](../../avm2_display_events.cpp).
Первый тест добавляет в памяти 133 кадра, два диапазона сцен, метки и
отдельные случаи повреждённого тега. Второй проверяет Stage, нативный
resize, захват и всплытие, изменение дерева в обработчике и отмену
действия по умолчанию. Оба режима сверяют одну ожидаемую трассу.
[Справка](../../../doc/AVM2_SCENES_EVENTS.ru.md)

Скрипт также собирает Input, Focus, Lifecycle, AuthoredEvents и LoaderEvents.
Передайте каталог сборки в [`flashvm_tests_avm2_input`](../../avm2_input.cpp).
Тест подаёт ввод через публичные функции, проецирует теги размещения,
изменения и удаления и загружает фильм через тестовую VFS. Каждый исходник
собирается с оптимизацией и без неё. Оба режима сверяют вывод. Сборки с JIT
проверяют реальные входы в машинный код и число переходов в интерпретатор.
[FocusMovie.as](demo/FocusMovie.as) проверяет отмену, смену и перенаправление фокуса мышью.
Передайте `FocusSameTab-true.swf` и `FocusSameTab-false.swf` тесту
`flashvm_tests_avm2_focus_same_tab`, чтобы проверить обход единственной
цели. Предварительное событие всплывает до Stage, когда цель уже имеет фокус.
Обработчик отменяет прямой Tab и меняет фокус из следующего Shift+Tab.
[FocusSameTabMovie.as](demo/FocusSameTabMovie.as) · [Проверка хоста Tab](../../avm2_focus_same_tab.cpp)

## Растры и таймеры

Тот же скрипт собирает [BitmapsMovie.as](demo/BitmapsMovie.as) и
[TimersMovie.as](demo/TimersMovie.as) с оптимизацией и без неё. Передайте
результат собранным тестовым программам.

```sh
flashvm_tests_avm2_bitmaps /tmp/flashvm-graphics/Bitmaps-*.swf
flashvm_tests_avm2_timers /tmp/flashvm-graphics/Timers-*.swf
```

[Тест растров](../../avm2_bitmaps.cpp) проверяет ARGB, операции по областям,
преобразования, габариты, попадания и пиксели трёх кадров.
[Тест таймеров](../../avm2_timers.cpp) проверяет параметры вызовов, отмену,
новые сроки, типизированные события, обновление экрана и время ожидания.
Оба прогоняют сборку мусора, интерпретатор и JIT. Без путей к фильмам
CTest пропускает эти проверки.
[Справка API](../../../doc/AVM2_BITMAP_TIMER.ru.md)

## Возврат SWF из задачи

`build-worker-domains.sh` собирает `WorkerReturnedPlans` в двух режимах
оптимизации Flex. CTest проверяет доставку события Loader внутри задачи,
возврат экземпляра и его класса, связанный метод и повторную передачу
графа через вторую задачу. [Исходник фильма](demo/WorkerReturnedPlansMovie.as)

Оба фильма обмениваются классовыми ссылками между локальными кучами AVM2.
Фильм с возвращаемым планом проверяет объявления полей экземпляра и класса,
отказ для непереносимого начального значения и отказ при записи поздно
загруженного класса, недоступного другому держателю. Фильм с разными
доменами проверяет отказ для одноимённого класса из независимого домена
и запись совместимого подкласса, затем возвращает аренду в результате
и через локальный канал.
[Фильм с разными доменами](demo/WorkerDomainsMovie.as) · [Эталон](demo/worker-domains.txt)

Тот же сценарий собирает `WorkerLifetime-*.swf`,
`WorkerLifetimeBranch-*.swf` и `WorkerLifetimeLeaf-*.swf`. Главный фильм
загружает ветвь, а та загружает конечный фильм вторым запросом VFS.
Последний запускает задачу с пустым локальным Channel. Основной фильм
ждёт подтверждения входа в движок через живой Ref, затем выгружает внешний
Loader. Тест проверяет отмену, отсутствие колбэка выгруженного фильма и
одно кадровое событие в слушатель основного фильма от удерживаемого
потомка. Обе сборки Flex запускаются командой
`ctest -R '^flashvm_swf9_WorkerLifetime_' --output-on-failure`.
[Основной фильм](demo/WorkerLifetimeMovie.as) · [Эталонная трасса](demo/worker-lifetime.txt)

## Текст и фокус

`build-graphics.sh` собирает `Text-true.swf` и `Text-false.swf` из
[TextMovie.as](demo/TextMovie.as). Соберите FlashVM с FONTS, GRAPHICS_AGG
и JIT. Передайте шрифт TrueType и оба фильма
[проверке текста](../../avm2_text.cpp).

```sh
flashvm_tests_avm2_text /path/to/DejaVuSans.ttf /tmp/flashvm-graphics/Text-*.swf
```

В обоих режимах проверяются смещения UTF-16, разрывы и переносы строк,
форматы, метрики, положение поля на сцене и пиксели глифов и фона.
В профиле со шрифтами и растеризатором корпус SWF 9 использует
включённый в репозиторий шрифт `geometry.ttf`. [Фильм ввода](demo/InputMovie.as)
проверяет переходы фокуса и поиск класса.
[Текст и поиск классов](../../../doc/AVM2_TEXT_REFLECTION.ru.md)

[TextSelectionMovie.as](demo/TextSelectionMovie.as) проверяет границы
диапазона по обе стороны суррогатной пары, связанный вызов `setSelection` и
сохранение выделения при смене фокуса. Передайте оба варианта Flex той же
сборке с поддержкой шрифтов.

```sh
flashvm_tests_avm2_text --selection /path/to/DejaVuSans.ttf /tmp/flashvm-graphics/TextSelection-*.swf
```

[RollMovie.as](demo/RollMovie.as) собирается тем же сценарием. Передайте
каталог сборки в `flashvm_tests_avm2_input`. Трасса проверяет переходы указателя
между родителем и детьми, отсутствие всплытия и поле `relatedObject`.
Та же команда проверяет [DoubleClickMovie.as](demo/DoubleClickMovie.as)
включая порядок событий, отключённую цель, всплытие и отпускание над
другим объектом.

## Встроенные шрифты

Запустите команды из корня репозитория в том же окружении Flex с SWC Player 9.
Соберите профиль текста и пары из клиентского SWF и библиотеки шрифтов.

```sh
cmake -S flashVM -B build/text -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/text-jit.defs"
cmake --build build/text --target flashvm_tests_avm2_text
flashVM/tests/fixtures/avm2/build-fonts.sh build/text/fonts
build/text/flashvm_tests_avm2_text --registered-fonts flashVM/tests/fixtures/geometry.ttf \
  build/text/fonts/Font-false.swf build/text/fonts/FontLibrary-false.swf \
  build/text/fonts/Font-true.swf build/text/fonts/FontLibrary-true.swf
```

[FontLibraryMovie.as](demo/FontLibraryMovie.as) проверяет привязанные обычный
и жирный шрифты, покрытие символов, свойства для чтения, регистрацию и порядок
перечисления. Для сгенерированных Flex подклассов в тесте есть [база
FontAsset](font-support/mx/core/FontAsset.as). [FontMovie.as](demo/FontMovie.as)
загружает библиотеку и выгружает её перед выбором зарегистрированного шрифта.
Тест запускает GC между тактами и проверяет освобождение домена библиотеки
и пиксели глифа в основном MovieClip. Каждая пара запускается в
интерпретаторе и JIT. [API Font](../../../doc/AVM2_TEXT_REFLECTION.ru.md#встроенные-шрифты-font)

## XML и авторские медиа

Тот же сценарий собирает [XmlMovie.as](demo/XmlMovie.as) с оптимизацией Flex
и без неё. Передайте оба фильма тесту E4X для проверки выборок, глубоких
копий, родителей и индексов. ABC в памяти проверяет `checkfilter` с XML
и Number. Тест медиатегов создаёт SWF 9
в памяти и проверяет отсчёты PCM и пиксели ScreenVideo по таймлайну.
Сборка с JIT проверяет оба режима.

```sh
flashvm_tests_avm2_xml /tmp/flashvm-graphics/Xml-*.swf
flashvm_tests_avm2_media
```

[Тест E4X](../../avm2_xml.cpp) · [Тест медиатегов](../../avm2_media.cpp) · [Сборка скалярного ABC](../../../../fir/v1/doc/fir1_abc.ru.md)

## Обход Tab и загрузка изображений

Тот же сценарий собирает [TabMovie.as](demo/TabMovie.as) и
[LoaderImageMovie.as](demo/LoaderImageMovie.as). Передайте тесту пару Tab
и LoaderImage для каждого варианта оптимизации. Тест доставляет Tab в обе
стороны и проверяет отмену, порядок, исключение поддерева и управление
обходом документа через `Stage.tabChildren`. Через VFS
выдаётся PNG, затем усечённый файл. С декодерами проверяются два пикселя
RGBA и порядок событий Loader. В сборке без декодеров проверяется событие
ошибки чтения. [Тест хоста](../../avm2_tab_image.cpp)

[Пример операторов](scalar/operators.as) собирается через драйвер IDE с
AS3 и `--swf9`. FWS без оптимизации и CWS с оптимизацией должны дать строки
из [operators.txt](scalar/operators.txt). Передайте пары из эталонного
текста и SWF тесту `flashvm_tests_avm2_scalar_build`.
[Сборка через FIR](../../../../fir/v1/doc/fir1_abc.ru.md)

## Loader из памяти и отладка исходников

Запустите [build-loader-bytes.sh](build-loader-bytes.sh) с каталогом вывода
и тем же окружением Flex. Передайте полученные `LoaderBytes-true.swf` и
`LoaderBytes-false.swf` в
[`flashvm_tests_avm2_loader_bytes`](../../avm2_loader_bytes.cpp).
С потомком по умолчанию тот же сценарий собирает `LoaderDomain-{false,true}.swf`.
Передайте обе сборки в `flashvm_tests_avm2_timeline --reference SWF TRACE 4`
с [loader-domain.txt](demo/loader-domain.txt). Конструктор потомка находит
своё определение через `currentDomain`. Два Loader сохраняют разные домены
даже после изменения одного `LoaderContext` вслед за отправкой запроса.

| Фильм из той же сборки | Ожидаемая трасса | Тики |
| --- | --- | --- |
| `SharedLoaderDomain-{false,true}.swf` | [shared-loader-domain.txt](demo/shared-loader-domain.txt). Два SWF используют импортированный класс. Проверяются типизированные слоты и `catch`, доступ к публичным полям и аксессорам, вычисляемые имена, связанные методы, наследование внутри поставщика, статические члены и отклонение записи константы. Корень создаёт экземпляр сохранённого класса и вызывает его метод после выгрузки. | 4 |
| `LoaderMetadata-{false,true}.swf` | [loader-metadata.txt](demo/loader-metadata.txt) с кодеками изображений или [loader-metadata-no-images.txt](demo/loader-metadata-no-images.txt) в профиле без кодеков. | 5 |

`build-graphics.sh` также собирает `DispatcherTarget-{false,true}.swf`.
Передайте тому же тесту [dispatcher-target.txt](demo/dispatcher-target.txt)
и один тик. Проверка охватывает переданную цель, всплытие, поиск подписок
и отмену действия при повторной отправке.

`EventSubclass-{false,true}.swf` проверяются за один тик по
[event-subclass.txt](demo/event-subclass.txt). Фильм проверяет виртуальный
`clone()`, вложенную доставку через `IEventDispatcher`, аксессоры прогресса
`uint` и вычисляемые обращения к константам `Event` и `EventPhase` Player 9.
[EventSubclassMovie.as](demo/EventSubclassMovie.as)

Соберите [DebugMovie.as](demo/DebugMovie.as) в Flex с отладочной информацией.
Соберите [compile-debug.b](scalar/compile-debug.b) компилятором Limbo DisVM
и запустите в каталоге с [control.as](scalar/control.as). Программа выводит
байты SWF 9 из нативного сервиса компиляции в hex. Передайте SWF от Flex и
декодированный SWF от DisVM в
[`flashvm_tests_avm2_source_debug`](../../avm2_source_debug.cpp).

## Классы документов ASC в именованных пакетах

При сборке одного класса документа из именованного пакета явно укажите его полное имя с точками. ASC выдаёт класс с объявленным именем; SWF SymbolClass требует полного имени, а не только основы имени файла. Для класса в пакете по умолчанию прежний режим сохраняется. Аргумент несовместим с несколькими исходниками и набором vector-oracles.

Для старого ролика фильтров, из корня репозитория:

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --swf-version 9 --ticks 4 --document-class demo.FiltersMovie flashVM/tests/fixtures/avm2/demo/FiltersMovie.as
```

Сверьте [семь ожидаемых строк трассы](demo/FiltersMovie.trace.txt) в двух нативных режимах исполнения и двух вариантах оптимизации ASC. Проверяется исходник Flex-фикстур; это не замена Flex-пайплайну и его пиксельным проверкам.

## Фильтры и числовые функции

[FiltersMovie.as](demo/FiltersMovie.as) и [NumberMovie.as](demo/NumberMovie.as)
собираются тем же скриптом. Передайте `Filters-*.swf` в
`flashvm_tests_avm2_bitmaps` после `--filters`. Проверяются пиксели, все
девять типов фильтров, копии параметров и режим кэширования после очистки.
Передайте `Bitmaps-*.swf` до `--filters`, чтобы проверить обрезку,
запись little-endian, частичный EOF и отрисовку общего BitmapData.
[BitmapsMovie.as](demo/BitmapsMovie.as)

Передайте [prototype.txt](demo/prototype.txt) и каждый `Prototype-*.swf`
как пару в `flashvm_tests_avm2_scalar_build`. Тест проверяет `instanceof`,
встроенные типы, пользовательские интерфейсы и коды ошибок.

Передайте [number.txt](demo/number.txt) и `Number-true.swf` как пару в
`flashvm_tests_avm2_scalar_build`, затем повторите для `Number-false.swf`.
Тест сверяет префиксы числа, строки с нулевым символом, основания и ошибку
числа аргументов в обоих режимах.
## Связанный проект E4X

[FilterProject.as](demo/FilterProject.as) получает XML из
[FilterCatalog.as](demo/FilterCatalog.as) и строит две цели для указателя.
`build-filter-project.sh OUTPUT_DIR` использует `FLEX_HOME` и
`PLAYERGLOBAL_HOME` для сборки в двух режимах оптимизации со строками
отладки. Выходной каталог передаётся вторым каталогом в
`flashvm_tests_avm2_input`. В `flashvm_tests_avm2_source_debug` оба SWF
передаются после отладочных фильмов Flex и Coco/R для проверки точки
останова и шага по строкам предикатов.

## Вычисляемые имена super

[RuntimeSuperMovie.as](demo/RuntimeSuperMovie.as) использует динамическое
пространство с буквальным именем и с вычисляемым ключом. У наследника свои
геттер, сеттер и методы. Обращения через `super` используют определения базы,
а последний обычный вызов использует метод наследника.

Из этого каталога соберите оба варианта Flex с SWC Player 9.
Укажите путь к тестовой сборке FlashVM в `FVM_TEST_BUILD`.

```sh
out=$(mktemp -d)
printf '%s\n' '<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>' > "$out/flex.xml"
for optimize in false true; do
  "$FLEX_HOME/bin/mxmlc" -load-config="$out/flex.xml" -compiler.source-path=. \
    -compiler.external-library-path="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
    -target-player=9.0.0 -swf-version=9 -compiler.omit-trace-statements=false \
    -compiler.optimize="$optimize" -output="$out/runtime-super-$optimize.swf" \
    demo/RuntimeSuperMovie.as
  "$FVM_TEST_BUILD/flashvm_tests_avm2_timeline" --reference \
    "$out/runtime-super-$optimize.swf" demo/runtime-super.txt 1
done
```

Тест запускает каждый SWF в обоих режимах и сравнивает [трассу](demo/runtime-super.txt).

## Вычисляемые имена и наборы пространств

[ComputedNamespaceMovie.as](demo/ComputedNamespaceMovie.as) проверяет
буквальные и вычисляемые имена в пользовательских пространствах, ближайшее
и неоднозначное объявления, чтение и запись через `super`, статику,
аксессоры и открытые динамические свойства. Тест Dictionary различает
два объекта QName с одинаковым именем.

Возьмите [команду сборки теста super](#вычисляемые-имена-super).
Подставьте исходник `demo/ComputedNamespaceMovie.as` и ожидаемую трассу
[computed-namespaces.txt](demo/computed-namespaces.txt). Оба варианта
оптимизации Flex запускаются в обоих режимах.

## Переопределения прототипов E4X

[E4XPrototypeMovie.as](demo/E4XPrototypeMovie.as) заменяет, удаляет и
восстанавливает методы прототипов XML и XMLList. Трасса проверяет получателя
публичного вызова, выбор встроенного метода через пространство AS3,
прямое чтение дочерних узлов и ошибку при вызове свойства без функции.

```sh
flashVM/tests/fixtures/avm2/build-graphics.sh build/flashvm/fixtures
for optimize in false true; do
  build/flashvm/flashvm_tests_avm2_timeline --reference \
    "build/flashvm/fixtures/E4XPrototype-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/e4x-prototype.txt 1
done
```

## Наборы имён E4X и вычисляемые глобалы

[E4XNamespaceSetMovie](demo/E4XNamespaceSetMovie.as) проверяет именованные,
вычисляемые и вложенные выборки, сложение XML, правку, пробельный текст и
запись инструкций обработки. [RuntimeGlobalMovie](demo/RuntimeGlobalMovie.as)
проверяет чтение и запись переменной, вызов функции и защиту константы из
разных скриптов ABC. Отсутствующее объявление даёт ReferenceError 1065.
Соберите обе версии Flex штатной командой и сравните трассы.

```sh
flashVM/tests/fixtures/avm2/build-graphics.sh build/flashvm/fixtures
for optimize in false true; do
  build/flashvm/flashvm_tests_avm2_timeline --reference \
    "build/flashvm/fixtures/E4XNamespaceSet-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/e4x-set.txt 1
  build/flashvm/flashvm_tests_avm2_timeline --reference \
    "build/flashvm/fixtures/RuntimeGlobal-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/runtime-global.txt 1
done
```

## Нативный проект AS3

[Main.as3](project/Main.as3) импортирует [Quote.as3](project/Quote.as3), а тот
вызывает [UnitPrice.as3](project/UnitPrice.as3).
[Пример Dis](../../../../ide/dis/examples/as3-project/main.b) собирает
оптимизированный и отладочный варианты. Проверки сверяют
[вывод](project/trace.txt) и шаги между файлами. Тест Loader загружает
собранный проект, если передать его вторым аргументом
`build-loader-bytes.sh`. Для этого фильма `flashvm_tests_avm2_loader_bytes`
принимает `--project` и сверяет вывод дочернего проекта.

[Document.as3](project/Document.as3) объявляет класс документа и рисует
прямоугольник. В двухкадровой копии метка `second` ведёт на кадр,
где выполняется [FrameArrival.as3](project/FrameArrival.as3). Рабочий
процесс также собирает Sprite из безымянного пакета с неявным конструктором.
Передайте [test_as3_project.py](../../../../disVM/runtime/test_as3_project.py)
собранный Dis, каталог `project`, режим `--jit` или `--no-jit` и каталог вывода.
`flashvm_tests_avm2_native_document` принимает `Document.swf`,
`Document-debug.swf`, `Document-labeled.swf` и `DefaultSprite.swf`
в этом порядке. Проверяются кадр, обработчик, пиксели после GC и машинные
входы. Ключ `--document` выбирает шаги по карте отладочного фильма и
проверку Loader со встроенным `Document.swf`.

[StatefulDocument.as3](project/StatefulDocument.as3) добавляет тела методов,
начальные значения Number и связанный частный обработчик кадра.
[StatefulDocument.swlp](project/StatefulDocument.swlp) задаёт две сцены
и авторский спрайт. Рабочий процесс Dis связывает этот план с проектом.
Передайте три варианта StatefulDocument с `--scene` для сверки спрайта
и Graphics. Ключ `--members` проверяет шаг из конструктора в метод экземпляра
и импортированную библиотеку.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `GRAPHICS_AGG` | DEFS switch | [cmake/BuildDefinitions.cmake:7](../../../cmake/BuildDefinitions.cmake#L7) |
| `JIT` | DEFS switch | [cmake/BuildDefinitions.cmake:13](../../../cmake/BuildDefinitions.cmake#L13) |
<!-- source-links:end -->
