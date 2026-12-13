# План завершения SWF 9

[English](SWF9_COMPLETION.md) · [Что уже реализовано](AVM2_ROADMAP.ru.md)

Цель — воспроизведение фильмов Flash Player 9 с AVM1 и AVM2, JIT на всех шести
архитектурах, паритет расширений FlashVM и сборка AS3 из Dis IDE.

| Этап | Что сделать | Критерий готовности | v0.2143 |
| --- | --- | --- | --- |
| 0. Матрица совместимости | Сопоставить теги SWF 9, инструкции ABC и API Player 9 с реализацией и тестами. Для каждой строки указать доступные режимы и ограничения. Учесть API хоста и расширения AVM1. | Добавлено покрытие аксессоров ABC, авторских кнопок и графов в неявных слотах потока. |
| 1. Таймлайн и события | Завершить сцены и метки, переходы между сценами, проброс событий по дереву, Stage, порядок создания и удаления объектов, события кадров и ввод. Сохранить маски и глубины авторского таймлайна. | Авторский SimpleButton меняет Up, Over и Down по цели ввода Stage. Проверяются маска, перетаскивание и отключение. |
| 2. Сцена и ресурсы | Подключить к AS3 нативные трансформации, маски, hit test, Bitmap/BitmapData, текст и шрифты, фильтры, звук и видео. Довести Loader для SWF и изображений, включая прогресс, ошибки и выгрузку. | SWL перенумеровывает элементы состояний кнопки внутри спрайта Flex. Ресурс проверяется через BitmapData и Loader. |
| 3. ABC и библиотеки Player 9 | Закрыть пробелы по инструкциям и типам верификатора, стыки ветвей и области исключений. Дополнить встроенные типы и E4X, ApplicationDomain, таймеры, события, сеть и хранилище по матрице Player 9. | Coco/R выпускает геттеры и сеттеры. Оба режима вызывают унаследованный сеттер и переопределённый геттер через интерфейс Flex. |
| 4. Расширения AVM1 в AVM2 | Сверить расширения по API. Завершить захват полей класса в `Async.run`, живые ссылки `Ref` на поддерживаемые ячейки, их время жизни и права. Повторно использовать UniBus/StyxRPC, дескрипторы, GC и транспорт. | Парный поток получает единый циклический граф через аргументы, пакет и статические поля. Четыре живые ячейки сохраняют идентичность. |
| 5. Компилятор и Dis IDE | Довести фронтенд Coco/R от синтаксиса до дерева и семантики, сгенерировать ABC, связать исходники, SWC и ресурсы в SWF 9, вывести исходные позиции для отладчика. Подключить сборку и запуск в IDE. | Build и Debug сохраняют позиции аксессоров. Неверные сигнатуры и отсутствие сеттера завершают сборку диагностикой. |
| 6. Приёмка и выпуск | Прогнать [матрицу портов](AVM2_ROADMAP.ru.md#7-приёмка-swf-9-и-производительность), SWF 9 с AVM1 и AVM2, исходники сторонних фильмов. Измерить запуск, таймлайн, отладку и сборку мусора. Проверить варианты со StyxRPC и без него. | В матрицу портов входят ввод кнопок, связанные ресурсы, отладчик исходников, Loader и парные проверки по сокету и TCP. |

Этапы 1 и 3 определяют порядок исполнения. Этап 2 опирается на этот порядок при
доставке событий и освобождении ресурсов. Этап 4 использует ту же модель
времени жизни объектов. Эталонные фильмы для этапов 1–4 можно собирать Flex,
пока в этапе 5 появляется генерация ABC. Этап 6 проверяет совместную работу.

## Текущая серия · v0.2143

Нативный AS3 поддерживает `function get name():Number` и
`function set name(value:Number):void` в классах и интерфейсах. Каждая
сторона наследуется отдельно. [Пример Dis IDE](../../ide/dis/examples/as3-inheritance/README.ru.md)
собирает оба аксессора и вызывает их из типизированного кода Flex.

SWF 9 загружает DefineButton2 без действий AVM1 как SimpleButton. Ввод мыши
меняет авторские состояния с учётом геометрии попадания и маски. SWL
перенумеровывает символы каждого состояния. [Проверка ввода](../tests/avm2_button.cpp) ·
[Линкер SWC](../../linker/swl_link_swc_project.ru.md)

Async.run копирует обычные графы и вложенные живые Ref из пакетов и
статических полей вместе с аргументами и замыканиями. Парный тест проверяет
циклы, общие объекты и независимые ссылки. [Значения потока](ASINC_RUN.ru.md#as3-в-swf-9)

Остаются дополнительные типы параметров и полей, программное создание и
состояния SimpleButton, классы шрифтов, совместимость API и инструкций
Player 9, полный паритет расширений и приёмка производительности.

## Перечень API Player 9

В каталоге Flex SDK `9.0/playerglobal.swc` указано 263 экспортируемых
определения. В число входят классы, интерфейсы, функции и константы.
Список пакетов служит основой для привязки отдельных членов API к тестам.

| Пакеты | Число определений по пакетам |
| --- | --- |
| Глобальный пакет, `adobe.utils` | 44, 5 |
| `flash.display`, `flash.filters`, `flash.geom`, `flash.text` | 33, 13, 5, 21 |
| `flash.events`, `flash.errors`, `flash.ui`, `flash.utils`, `flash.xml` | 26, 7, 6, 23, 5 |
| `flash.media`, `flash.net`, `flash.system` | 9, 26, 11 |
| `flash.accessibility`, `flash.external`, `flash.printing` | 3, 1, 3 |
| `flash.debugger`, `flash.profiler`, `flash.sampler`, `flash.trace` | 1, 3, 17, 1 |

[Реестр нативных классов](../src/avm2/builtin_names.cpp) · [Покрытие по возможностям](AVM2_ROADMAP.ru.md) · [Тесты расширений](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.ru.md)

## Проверенные члены API Player 9

| API | Проверка | Исходник |
| --- | --- | --- |
| `InteractiveObject.doubleClickEnabled`, `MouseEvent.DOUBLE_CLICK` | Значение по умолчанию, включение, цель, порядок событий и всплытие | [DoubleClickMovie.as](../tests/fixtures/avm2/demo/DoubleClickMovie.as) |
| `BitmapData.getPixels`, `BitmapData.setPixels` | Обрезка, ARGB, курсор и порядок байтов ByteArray, EOFError и отрисовка | [BitmapsMovie.as](../tests/fixtures/avm2/demo/BitmapsMovie.as) |
| `BitmapData.compare` | Равенство, коды размеров, разность RGB и альфы, null и освобождённый растр | [BitmapsMovie.as](../tests/fixtures/avm2/demo/BitmapsMovie.as) |
| `XML.hasSimpleContent`, `XMLList.hasComplexContent` | Узлы, атрибуты, пустые, одиночные и составные списки | [XmlMovie.as](../tests/fixtures/avm2/demo/XmlMovie.as) |
| `Event.clone` | Копия MouseEvent с координатами цели и сбросом состояния доставки | [DoubleClickMovie.as](../tests/fixtures/avm2/demo/DoubleClickMovie.as) |
| `BitmapData.hitTest` | Точка, прямоугольник, Bitmap и BitmapData, обрезка и альфа-пороги | [BitmapsMovie.as](../tests/fixtures/avm2/demo/BitmapsMovie.as) |
| `XML.text`, `XMLList.text` | Порядок текста и CDATA, родитель и пустой результат | [XmlMovie.as](../tests/fixtures/avm2/demo/XmlMovie.as) |
| `MovieClip.enabled` | Значение по умолчанию, исключение из обхода Tab с заданным индексом и доставка событий мыши | [TabMovie.as](../tests/fixtures/avm2/demo/TabMovie.as) · [DoubleClickMovie.as](../tests/fixtures/avm2/demo/DoubleClickMovie.as) |
| `ColorTransform`, `BitmapData.colorTransform` | Типизированный конструктор, композиция, RGB, обрезка и альфа | [BitmapsMovie.as](../tests/fixtures/avm2/demo/BitmapsMovie.as) |
| `XML.child`, `XMLList.child`, `for...in`, `for each...in` | Индексы, имена атрибутов, числовые ключи и идентичность узлов | [XmlMovie.as](../tests/fixtures/avm2/demo/XmlMovie.as) |
| `Sprite.hitArea` | Скрытая подвижная область попадания, локальные координаты цели и сброс | [HitAreaMovie.as](../tests/fixtures/avm2/demo/HitAreaMovie.as) |
| `DisplayObject.transform`, `Transform` | Локальные и составные снимки, присваивание, пиксельные границы и null | [TransformMovie.as](../tests/fixtures/avm2/demo/TransformMovie.as) |
| `XML.contains`, `XMLList.contains`, `==` | URI пространства имён, порядок атрибутов, сравнение со скалярами и упорядоченные списки | [XmlMovie.as](../tests/fixtures/avm2/demo/XmlMovie.as) |
| `XMLList.(predicate)`, `with` | Фильтры по атрибуту и дочернему элементу, идентичность узлов и замыкания | [FilterProject.as](../tests/fixtures/avm2/demo/FilterProject.as) |
| `ByteArray`, `IDataInput`, авторские классы и интерфейсы | Принадлежность к классу и интерфейсу, приведение и TypeError | [PrototypeMovie.as](../tests/fixtures/avm2/demo/PrototypeMovie.as) |
| `Class`, `SymbolClass`, `BitmapData.draw` | Типизированный класс ресурса Flex создаёт двухкадровый спрайт и сохраняет растровую заливку при замене ID | [assetScore.as](../tests/fixtures/avm2/project/swc-art/art/assetScore.as) |
| `SimpleButton`, `DefineButton2` | Нативный тип, enabled, отдельная область попадания, маска и смена цвета через события Stage. | [Проверка кнопки](../tests/avm2_button.cpp) · [Связанный спрайт](../tests/fixtures/avm2/project/swc-art/art/Panel.as) |

## Инструкции ABC

Таблица сверена с [декодером](../src/avm2/instruction_decode.cpp),
[кодами операций](../src/avm2/opcodes.hpp) и [описанием Adobe AVM2](https://burgerlib.readthedocs.io/en/latest/avm2overview.pdf).
Проверенные методы используют общую семантику в интерпретаторе и JIT.

| Группа | Проверено | Остаётся |
| --- | --- | --- |
| Стек, регистры, числа, ветвления | Константы, локальные регистры, `kill`, числовые и битовые операции, `if*`, `jump`, `lookupswitch`. [Скаляры](../tests/avm2_scalar.cpp) | Сверка типов и правил слияния ветвей в верификаторе. |
| Области, свойства, перечисление | `pushscope`, `pushwith`, `getscopeobject`, `getouterscope`, фиксированные слоты, чтение/запись/удаление публичных имён `MultinameL`, `hasnext2`, `nextname`, `nextvalue`. [Свойства](../tests/avm2_worker_values.cpp) | Динамические квалифицированные имена и пространства имён. |
| Вызовы и типы | `call`, `callstatic`, `callproperty`, `callpropvoid`, `callsuper`, `construct*`, `newfunction`, `newactivation`, `newclass`, `instanceof`, `istype`, `astype`. [Классы и интерфейсы](AVM2_INHERITANCE.ru.md) | `callmethod`, покрытие встроенных классов и явных объектов прототипов. |
| Исключения и E4X | `throw`, `newcatch`, типизированные обработчики, `getdescendants`, `checkfilter`, предикаты XML, экранирование XML. [Обработчики](../tests/avm2_exceptions.cpp) · [XML](AVM2_XML.ru.md) | `dxns`, `dxnslate`, квалифицированные предикаты, изменение дочерних узлов и дополнительная проверка областей обработчиков. |
| Отладочные данные | Имена исходников, строки и локальные объявления в `debugfile`, `debugline`, `debug`. [Тест остановок](../tests/avm2_source_debug.cpp) | Имена локальных переменных из собственного компилятора, условные точки останова и сравнение с Flash Player. |
