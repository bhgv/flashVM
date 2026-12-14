# План завершения SWF 9

[English](SWF9_COMPLETION.md) · [Что уже реализовано](AVM2_ROADMAP.ru.md)

Цель — воспроизведение фильмов Flash Player 9 с AVM1 и AVM2, JIT на всех шести
архитектурах, паритет расширений FlashVM и сборка AS3 из Dis IDE.

| Этап | Что сделать | Критерий готовности | v0.2163 |
| --- | --- | --- | --- |
| 0. Матрица совместимости | Сопоставить теги SWF 9, инструкции ABC и API Player 9 с реализацией и тестами. Для каждой строки указать доступные режимы и ограничения. Учесть API хоста и расширения AVM1. | Каждая позиция матрицы содержит ссылку на проверку либо описание пробела. | Найдено 255 из 263 позиций. [Проверка каталога](#поиск-определений-player-9) |
| 1. Таймлайн и события | Завершить сцены и метки, переходы между сценами, проброс событий по дереву, Stage, порядок создания и удаления объектов, события кадров и ввод. Сохранить маски и глубины авторского таймлайна. | Оба режима дают одинаковый порядок кадров, событий и ввода. | Слабый метод переживает сборку мусора, пока жив получатель. |
| 2. Сцена и ресурсы | Подключить к AS3 нативные трансформации, маски, hit test, Bitmap/BitmapData, текст и шрифты, фильтры, звук и видео. Довести Loader для SWF и изображений, включая прогресс, ошибки и выгрузку. | Связанные ресурсы сохраняют идентичность и пиксели. Loader загружает и освобождает нужный домен. | Контур обновления рисуется при прямом выводе и записывается для отложенного вывода. |
| 3. ABC и библиотеки Player 9 | Закрыть пробелы по инструкциям и типам верификатора, стыки ветвей и области исключений. Дополнить встроенные типы и E4X, ApplicationDomain, таймеры, события, сеть и хранилище по матрице Player 9. | Поведение и диагностика Player 9 проверяются исходниками и ABC. | Proxy и двоичный Socket проверяются на SWF 9 из исходников. |
| 4. Расширения AVM1 в AVM2 | Сверить расширения по API. Завершить захват полей класса в `Async.run`, живые ссылки `Ref` на поддерживаемые ячейки, их время жизни и права. Повторно использовать UniBus/StyxRPC, дескрипторы, GC и транспорт. | Копии графов сохраняют общие ссылки. Живые ячейки сохраняют идентичность в локальном и парном транспорте. | Проверки живых ячеек и смешанного RPC выполняются через парный транспорт. |
| 5. Компилятор и Dis IDE | Довести фронтенд Coco/R от синтаксиса до дерева и семантики, сгенерировать ABC, связать исходники, SWC и ресурсы в SWF 9, вывести исходные позиции для отладчика. Подключить сборку и запуск в IDE. | Build и Debug выдают рабочий SWF 9 с привязкой диагностики и остановок к исходникам. | Нативные Build и Debug и регрессии рабочего стола проверяют этап IDE. |
| 6. Приёмка и выпуск | Прогнать [матрицу портов](AVM2_ROADMAP.ru.md#7-приёмка-swf-9-и-производительность), SWF 9 с AVM1 и AVM2, исходники сторонних фильмов. Измерить запуск, таймлайн, отладку и сборку мусора. Проверить варианты со StyxRPC и без него. | Опубликованы результаты матрицы портов и воспроизводимые замеры для каждого профиля. | [Приёмка серии](#текущая-серия--v02163) содержит результаты по портам и замеры. |

Этапы 1 и 3 определяют порядок исполнения. Этап 2 опирается на этот порядок при
доставке событий и освобождении ресурсов. Этап 4 использует ту же модель
времени жизни объектов. Эталонные фильмы для этапов 1–4 можно собирать Flex,
пока в этапе 5 появляется генерация ABC. Этап 6 проверяет совместную работу.

## Сквозная проверка Build и Debug

Тест использует DisVM с сервисом компиляции и модулем `as3-project.dis`.
Из корня репозитория соберите runtime и укажите его при настройке тестов
FlashVM.

```sh
./build-workspace.sh --projects disvm-runtime --no-install --no-player
cmake -S flashVM -B build/as3-playback \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-jit.defs" \
  -DFVM_DISVM_AS3_RUNTIME="$PWD/build/workspace/disvm-runtime/disvm"
cmake --build build/as3-playback --target flashvm_avm2_native_project_checks
ctest --test-dir build/as3-playback --output-on-failure -R '^flashvm_avm2_native_project_'
```

В каждом режиме DisVM штатный обработчик выпускает Build и Debug из одних
снимков исходников. FlashVM загружает результаты в обоих режимах и проверяет
трассу, авторские и скриптовые состояния сцены, шкалы с метками и шаги
отладчика в связанный код. Для этой проверки нужны Python 3 и собранный
[сервис компиляции](../../ide/COMPILER-SERVICE.ru.md).
[Код сквозной проверки](../../disVM/runtime/test_as3_project_playback.py)

## Текущая серия · v0.2163

Пять определений доводят покрытие каталога Player 9 до 255 из 263 позиций.

| Добавлено | Проверка в SWF 9 |
| --- | --- |
| `flash.utils.Proxy` | Чтение, запись, вызов, удаление, проверка наличия и перебор через авторские методы. Обычные трейты сохраняют своё поведение, квалифицированные динамические имена передаются как QName. |
| `flash.net.Socket` | Двоичный обмен с локальным сервером, включая нулевой байт, через IDataInput и IDataOutput с асинхронными событиями. Тот же SWF проверяет запрет хоста. |
| `flash.events.WeakFunctionClosure`, `flash.events.WeakMethodClosure` | Слабый метод живого получателя вызывается после сборки мусора. Временная функция и метод освобождённого получателя исчезают из списка подписок. |
| `flash.profiler.showRedrawRegions` | Контур заданного цвета появляется на границе окна в прямом выводе и при воспроизведении записи кадра. |

Socket использует существующие TCP-поток, отмену и авторизацию XMLSocket.
Он буферизует двоичные данные и отправляет их без разделителей сообщений.
Преобразование многобайтовых кодировок остаётся открытым. Proxy обрабатывает
операции над открытыми именами и явными ключами QName. Операнды ABC с
динамическим пространством имён и полный выбор атрибутов и потомков XML
ещё открыты. Диагностика показывает границу всей области просмотра,
которую перерисовывает FlashVM. Внеэкранный BitmapData использует обычный
путь отрисовки сцены.

[Сборка и запуск проверок](../tests/fixtures/avm2/README.md#player-9-proxy-socket-and-weak-listeners)

Осталось восемь определений. В набор средств разработки входят
`adobe.utils.CustomActions`, `MMEndCommand`, `MMExecute`, `ProductManager`
и `XMLUI`. Другие открытые позиции — `PrintJob`, `TextRenderer` и `heapDump`.

### Приёмка

Обе сборки проверок Proxy и слабых подписок прошли в интерпретаторе и JIT
на шести архитектурах Linux. На той же матрице воспроизведены медиа и AMF3
и восемь внешних трасс таймлайна. На пяти портах под QEMU прошли по 14
проверок CTest, а также проверка политики и обмена данными через Socket.
[Настройка портов](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

На x86‑64 прошли 46 выбранных проверок CTest. Сборки из исходников
дополнительно проверили Socket, пиксели контура обновления, каталог,
BitmapData и фильтры, текст, Tab, обработку изображений в профиле без кодеков и таймеры. Регрессия
AVM1 XMLSocket прошла. Двенадцать парных прогонов DisVM и FlashVM покрыли
живые ячейки, интерфейсы и смешанный RPC через пары сокетов и TCP.
Нативные Build и Debug прошли в обоих движках DisVM.
В итоговом последовательном прогоне прошли все десять проверок IDE.
Они покрывают списки сцены, SVG Test в развёрнутом редакторе и Debug Start
с SWD и без него в обоих режимах DisVM. В ранних прогонах встречались
сбои открытия окон. В том же окружении сбой открытия списков сцены
воспроизвёлся и на базовой v0.2162.

В трёх [замерах таймлайна](#таймлайн-замеры-и-внешний-корпус) на x86‑64
продвижение кадра занимало 31–37 мкс CPU в интерпретаторе и 38–56 мкс в
JIT. Сборка мусора занимала 20–26 мкс и 20–30 мкс соответственно. Запуск
занимал 0,58–0,70 мс и 0,65–1,02 мс.

<a id="текущая-серия--v02162"></a>

## v0.2162

Девять дополнений доводят покрытие каталога SWC Player 9 до 250 из 263 определений.

| Добавлено | API Player 9 | Проверка в SWF |
| --- | --- | --- |
| Сцена и авторский текст | Video, StaticText, TextSnapshot | Размер до первого кадра, подключение и очистка видео, текст глифов, переносы, поиск и выделение |
| Динамические свойства AMF3 | DynamicPropertyOutput, IDynamicPropertyOutput, IDynamicPropertyWriter | Выбор свойств из AS3 и ссылка объекта на себя, проверка типов при вызове и закрытие потока |
| Пользовательская сериализация AMF3 | IExternalizable, ObjectInput, ObjectOutput | Зарегистрированный класс, число в little-endian, циклический граф, общие описания типов, хвост ByteArray и закрытие потока |

Video использует существующее подключение камеры и потока. Статический
текст сохраняет коды символов встроенного шрифта. Снимок собирает текст в
порядке отрисовки. Геометрия участков текста, поиск по координатам и визуальная
подсветка выделения ещё открыты. AMF3 создаёт зарегистрированные обычные
классы в текущем домене. Потоки используют общие таблицы ссылок AMF3 и
закрываются при выходе из пользовательского метода. Обработчик динамических
свойств применяется к анонимным объектам данных. Обычные типизированные
объекты AMF и пользовательская сериализация AMF0 ещё открыты.

[Тестовый SWF 9 и команда запуска](../tests/fixtures/avm2/README.md#player-9-media-and-amf3)

Осталось 13 позиций. В группу средств разработки входят
`adobe.utils.CustomActions`, `MMEndCommand`, `MMExecute`, `ProductManager`
и `XMLUI`. Внутренние типы событий — `WeakFunctionClosure` и `WeakMethodClosure`.
Остальные позиции — `Socket`, `PrintJob`, `heapDump`, `showRedrawRegions`,
`TextRenderer` и `Proxy`.

### Приёмка

Обе версии тестового SWF и девять внешних трасс таймлайна прошли в
интерпретаторе и JIT на x86‑64, x86, ARMv7, AArch64, RISC‑V 32 и RISC‑V 64.
На каждой из пяти архитектур под QEMU прошли 14 выбранных проверок CTest.
На x86‑64 со StyxRPC прошли 45 проверок CTest и ещё восемь проверок с
фильмами, собранными из исходников. Профиль с кодеками без StyxRPC повторил
трассу медиа и AMF3, загрузку PNG и Loader.loadBytes.
[Настройка портов](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

Шестнадцать парных прогонов покрыли живые ячейки, интерфейсы и смешанный
RPC AVM1/AVM2 через пары сокетов и TCP. Нативные Build и Debug прошли в
интерпретаторе и JIT DisVM.
Десять проверок IDE в обоих режимах DisVM покрыли списки сцены, SVG Test
в развёрнутом редакторе и Debug Start на правой полке с SWD и без него.

В трёх [замерах таймлайна](#таймлайн-замеры-и-внешний-корпус) на x86‑64
при параллельной приёмке продвижение кадра занимало 34–75 мкс CPU в
интерпретаторе и 50–88 мкс в JIT. Сборка мусора занимала 24–50 мкс и
27–62 мкс соответственно. Запуск занимал 0,79–1,63 мс и 0,99–1,52 мс.

<a id="текущая-серия--v02161"></a>

## v0.2161

Поиск находит 241 из 263 позиций каталога Player 9. Добавлены
34 определения, использующие службы VM в контексте владельца.

| Добавлено | API Player 9 |
| --- | --- |
| 14 общих служб | XMLNode, XMLDocument, XMLParser, FileReference, FileReferenceList, NetConnection, NetStream, XMLSocket, LocalConnection, SharedObject, Security, ExternalInterface, Camera, Microphone |
| 6 определений для данных и медиа | URLLoader, URLStream, Responder, Dictionary, StyleSheet, SoundMixer |
| 8 определений сцены, медиа и диагностики | MorphShape, AVM1Movie, AccessibilityImplementation, SetIntervalTimer, IME, Trace, Sound, SoundChannel |
| 6 функций | registerClassAlias, getClassByAlias, sendToURL, describeType, profile, enterDebugger |

Старый API XML использует нативное дерево и сохраняет идентичность
узлов и атрибутов между вызовами. XMLParser заполняет XMLTag токенами
начальных и конечных тегов, текста, CDATA и объявлений. Dictionary
учитывает идентичность объектов и типы скаляров и умеет хранить слабые
ключи. StyleSheet собирает таблицу селекторов и копий объявлений.
Полный разбор CSS и применение стилей в TextField остаются открытыми задачами.
[Привязки служб](../src/avm2/library_services.cpp) ·
[Dictionary](../src/avm2/library_dictionary.cpp) ·
[XMLParser](../src/avm2/library_xml_parser.cpp) ·
[StyleSheet](../src/avm2/library_styles.cpp)

URLLoader и URLStream читают VFS хоста относительно фильма. События
успеха и ошибки используют бюджет текущего вызова AS3. URLStream
читает данные через ByteArray. URLRequest предоставляет адрес URL.
sendToURL отправляет GET без выдачи ответа скрипту через разрешённую
службу данных хоста. Сеть и медиа используют существующие разрешения и
провайдеры хоста. Доступные члены общих служб перечислены в таблице
нативных привязок. Открыты полная доставка событий AS3, сетевые режимы
и проверки на физических устройствах и файловых диалогах.
[Службы данных](../src/avm2/library_data.cpp) ·
[Таблица общих членов](../src/avm2/library_legacy_members.inc) ·
[Sound и SoundChannel](../src/avm2/library_sound.cpp)

Псевдонимы классов регистрируются и читаются в контексте владельца.
Интеграция с AMF для типизированных объектов остаётся открытой.
describeType показывает класс и поддерживаемые открытые трейты.
Trace вызывает обработчик на входе в метод. profile управляет выборкой
в профилировщике VM, а enterDebugger запрашивает следующую остановку
в подключённом отладчике. IME сообщает об отсутствии адаптера ввода.
Базовая реализация доступности предоставляет записываемые поля.
[Привязки функций](../src/avm2/library_service_globals.cpp) ·
[Диагностика](../src/avm2/library_diagnostics.cpp)

[Соберите два варианта Flex](../tests/fixtures/avm2/README.ru.md#сборка-тестов-graphics)
и запустите [проверку служб](../tests/fixtures/avm2/demo/Player9ServicesMovie.as)
с VFS в памяти в обоих движках.

```sh
for optimize in false true; do
  build/swf9/flashvm_tests_avm2_timeline --service-reference \
    "build/swf9/fixtures/Player9Services-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/player9-services.txt 2
done
```

Профиль x86-64 со StyxRPC прошёл 45 проверок CTest. Восемь других
проверок прошли с файлами SWF. Профиль с кодеками повторил проверки
PNG и загрузчика из памяти. Каждый из пяти портов QEMU прошёл по
14 выбранных проверок CTest. Обе сборки проверки служб и девять
внешних трасс совпали в интерпретаторе и JIT на Linux x86-64, x86,
ARMv7, AArch64, RISC-V 32 и RISC-V 64.

На x86-64 прошли 16 парных прогонов с DisVM через пары сокетов и TCP.
Проверены нативные Build и Debug, списки сцены, Test в развёрнутом
SVG-редакторе и Debug Start на полке в обоих движках DisVM.
Три [замера таймлайна](#таймлайн-замеры-и-внешний-корпус) во время
параллельных проверок дали 45–68 мкс CPU на переход кадра в
интерпретаторе и 61–87 мкс в JIT.

<a id="текущая-серия--v02160"></a>

## v0.2160

Поиск находит 207 из 263 определений Player 9. В предыдущей версии
находилось 174. Проверки SWF 9 вызывают новые API из ActionScript.

| Добавлено | API Player 9 |
| --- | --- |
| 4 определения имён и пространств имён | Namespace, QName, AS3, flash_proxy |
| 3 класса доменов | ApplicationDomain, SecurityDomain, LoaderContext |
| 1 класс меню | ContextMenu |
| 8 определений для работы с хостом | Keyboard, Mouse, System, Capabilities, Accessibility, FSCommand, fscommand, navigateToURL |
| 17 определений профилировщика | Sample, StackFrame, NewObjectSample, DeleteObjectSample, startSampling, pauseSampling, stopSampling, clearSamples, getSamples, getSampleCount, getSize, getMemberNames, getInvocationCount, getGetterInvocationCount, getSetterInvocationCount, isGetterSetter, _getInvocationCount |

ApplicationDomain ищет определения в выбранном фильме и цепочке его
родительских доменов. Изолированный домен видит встроенные определения.
Обычный запрос Loader принимает LoaderContext по умолчанию и отдаёт
домен загруженного фильма через LoaderInfo. Такой домен хранит слабую
ссылку на родительский домен фильма. Выбор произвольного домена при
загрузке и загрузка политики остаются открытыми задачами.
Namespace и QName предоставляют типизированные значения. Операции
с пространствами имён XML и диспетчеризация пользовательских Proxy
требуют доработки E4X и Proxy.
[Реализация доменов](../src/avm2/library_domains.cpp) ·
[Проверка Loader](../tests/fixtures/avm2/demo/LoaderBytesMovie.as)

InteractiveObject сохраняет свой ContextMenu. Клонирование копирует
встроенные флаги и пользовательские элементы. Видимость курсора и
индикаторы клавиатуры опираются на текущее состояние ввода. FSCommand
и навигация вызывают синхронный обработчик URL хоста. Навигацией
управляет хост. Поддерживаемый запрос URLRequest использует метод по
умолчанию и пустые данные. System запускает сборку мусора, возвращает
приблизительный размер ячеек VM и хранит настройку кодовой страницы.
Буфер обмена, IME, системная доступность и отрисовка меню остаются открытыми.
[Меню и значения](../src/avm2/library_objects.cpp) ·
[Привязки хоста](../src/avm2/library_host.cpp)

Профилировщик записывает входы в методы VM, создание объектов и их
сборку. В контексте хранится до 256 записей и 256 идентификаторов
объектов. Запись сохраняет до четырёх имён методов и метку времени.
Поля пути и строки источника имеют значения по умолчанию. Слабые
ссылки позволяют сохранить запись после сборки её объекта. Оценка
размера учитывает собственную память объекта. Запросы членов и
вызовов охватывают поддерживаемые публичные трейты, нативные свойства
и управляемые объекты.
[API профилировщика](../src/avm2/library_sampler.cpp) ·
[Состояние профилировщика](../src/core/sampler_state.cpp)

[Соберите два варианта Flex](../tests/fixtures/avm2/README.ru.md#сборка-тестов-graphics).
[Проверка AS3](../tests/fixtures/avm2/demo/Player9HostMovie.as) сравнивает
поиск определений, значения, идентичность доменов и меню, вызовы и время
жизни объектов при сборке в интерпретаторе и JIT.

```sh
for optimize in false true; do
  build/swf9/flashvm_tests_avm2_timeline --reference \
    "build/swf9/fixtures/Player9Host-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/player9-host.txt 1
done
```

Сборка x86-64 со StyxRPC прошла 45 проверок CTest. Восемь других
проверок прошли с файлами SWF. Сборка с кодеками повторила проверки
загрузки PNG и загрузки из памяти. Тест с обработчиком хоста получил
оба запроса URL и прочитал обновлённое состояние курсора через API ввода.

Каждый из пяти портов QEMU прошёл по 14 выбранных проверок CTest.
Обе сборки проверки SWF 9 и девять внешних трасс совпали в
интерпретаторе и JIT на Linux x86-64, x86, ARMv7, AArch64, RISC-V 32
и RISC-V 64.

На x86-64 прошли 16 парных прогонов с DisVM в обоих движках через
пары сокетов и TCP. В обоих движках DisVM прошли нативные Build и Debug,
списки сцены, Test в развёрнутом SVG-редакторе и Debug Start.
Три [замера таймлайна](#таймлайн-замеры-и-внешний-корпус) на x86-64
дали 33–43 мкс CPU на переход кадра в интерпретаторе и 63–67 мкс в JIT.
Сборка мусора занимала 27–34 и 34–36 мкс соответственно.

<a id="текущая-серия--v02159"></a>

## v0.2159

Поиск находит 174 из 263 определений Player 9. Прирост на 48 позиций
включает 32 новых определения с работающими API и рефлексию для 16 ранее
реализованных функций и констант.

| Новые определения | API Player 9 |
| --- | --- |
| 14 закрытых записей и элементов меню | AccessibilityProperties, ID3Info, SoundLoaderContext, SoundTransform, URLRequestHeader, FileFilter, PrintJobOptions, TextLineMetrics, CSMSettings, TextExtent, TextRun, ContextMenuBuiltInItems, XMLTag, ContextMenuItem |
| 6 классов событий | AsyncErrorEvent, ContextMenuEvent, IMEEvent, NetFilterEvent, NetStatusEvent, SyncEvent |
| 9 строковых функций | decodeURI, decodeURIComponent, encodeURI, encodeURIComponent, escape, unescape, escapeMultiByte, unescapeMultiByte, isXMLName |
| 3 определения | IEventDispatcher, URLVariables, PrintJobOrientation |

Проверка сверяет значения по умолчанию, приведение, копирование и хранение
ссылок. URLVariables разбирает повторяющиеся поля, пробелы формы и UTF-8,
а затем сериализует их для повторного чтения. Тест использует IEventDispatcher
на нативном ContextMenuItem. Системное меню, подключение к аудиомикшеру и
связывание пользовательского класса с прямым implements IEventDispatcher
остаются открытыми задачами.

[Соберите обе версии SWF 9](../tests/fixtures/avm2/README.ru.md#сборка-тестов-graphics)
и сверьте их трассы в обоих движках.

```sh
for optimize in false true; do
  build/swf9/flashvm_tests_avm2_timeline --reference \
    "build/swf9/fixtures/Player9Library-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/player9-library.txt 1
done
```

[AS3 fixture](../tests/fixtures/avm2/demo/Player9LibraryMovie.as) ·
[Records](../src/avm2/slot_records.cpp) ·
[URLVariables](../src/avm2/url_variables.cpp)

Сборка x86-64 со StyxRPC прошла 45 проверок CTest. Восемь других
проверок прошли с файлами SWF. Loader проверен в обеих сборках, включая
загрузку PNG и замену на обрезанное изображение в профиле с кодеками.
Каждый из пяти портов QEMU прошёл по 14 выбранных проверок CTest.
Обе сборки новой проверки и девять внешних трасс совпали в интерпретаторе
и JIT на всех шести архитектурах Linux.

На x86-64 прошли 16 парных прогонов с DisVM. Нативные Build и Debug,
списки сцены, SVG Test и Debug Start проверены в обоих движках DisVM.
Три [замера таймлайна](#таймлайн-замеры-и-внешний-корпус) на x86-64 дали
40–48 мкс CPU на тик в интерпретаторе и 51–85 мкс в JIT во время сборки портов.

<a id="текущая-серия--v02158"></a>

### v0.2158

Значения констант, сигнатуры конструкторов и наследование новых классов
сверены с SWC Player 9. Поиск находит 126 из 263 определений.
Обе сборки проверки покрывают прямое и вычисляемое чтение констант,
точные типы ошибок, значения конструкторов, запись полей, копирование,
типизированную доставку и рефлексию.

| Новые определения | API Player 9 |
| --- | --- |
| 13 классов констант | SWFVersion, URLLoaderDataFormat, URLRequestMethod, SharedObjectFlushStatus, IMEConversionMode, SecurityPanel, AntiAliasType, GridFitType, TextColorType, TextDisplayMode, TextFormatDisplay, KeyLocation, XMLNodeType |
| 6 типов ошибок | DefinitionError, UninitializedError, InvalidSWFError, MemoryError, ScriptTimeoutError, StackOverflowError |
| 8 классов событий | TextEvent, ErrorEvent, SecurityErrorEvent, DataEvent, ActivityEvent, FullScreenEvent, HTTPStatusEvent, StatusEvent |

Существующий IOErrorEvent поддерживает вызов конструктора и наследует
ErrorEvent. В проверке загрузки изображений реальная ошибка ввода-вывода
приводится к ErrorEvent в обработчике и сохраняет сообщение в копии.
[Проверка определений](../tests/fixtures/avm2/demo/Player9DefinitionsMovie.as) ·
[Проверка Loader](../tests/fixtures/avm2/demo/LoaderImageMovie.as)

После [сборки проверок Flex](../tests/fixtures/avm2/README.ru.md#сборка-тестов-graphics)
сверьте обе новые сборки SWF 9 с ожидаемой трассой.

```sh
for optimize in false true; do
  build/swf9/flashvm_tests_avm2_timeline --reference \
    "build/swf9/fixtures/Player9Definitions-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/player9-definitions.txt 1
done
```

Сборка x86-64 со StyxRPC прошла 45 проверок CTest. Ещё восемь проверок
прошли с файлами SWF. Loader проверен в обеих сборках, включая успешную
загрузку PNG и замену на обрезанное изображение в сборке с кодеками.
Каждый из пяти портов QEMU прошёл по 14 выбранных проверок CTest.
На всех шести архитектурах Linux совпали трассы двух сборок новой проверки
и девяти внешних примеров в обоих движках.

На x86-64 прошли 16 парных прогонов с DisVM. В IDE проверены списки сцены,
SVG Test с развёрнутым редактором и Debug Start с SWD и без SWD.
Три [замера таймлайна](#таймлайн-замеры-и-внешний-корпус) дали
33–41 мкс CPU на тик в интерпретаторе и 55–67 мкс в JIT.

<a id="текущая-серия--v02157"></a>

### v0.2157

В этой серии добавлены десять классов констант `flash.display`. Проверка
SWF 9 сверяет все 48 значений со статическими ссылками из Player 9 SWC
в интерпретаторе и JIT. В ней проверяются также чтение и запись
`DisplayObject.blendMode`, параметры Stage, обводка Graphics и копирование
канала BitmapData. [Исходник проверки](../tests/fixtures/avm2/demo/DisplayOptionsMovie.as)

В Build и Debug проверены запись и чтение `blendMode` из Coco/R.
Пять портов QEMU без StyxRPC прошли по 14 выбранных тестов и сверили обе
сборки проверки констант. На всех шести архитектурах Linux совпали девять
внешних трасс шкалы. В профиле x86-64 со StyxRPC прошли 16 парных прогонов.

После [сборки проверок Flex](../tests/fixtures/avm2/README.ru.md#сборка-тестов-graphics)
сверьте оба варианта с ожидаемой трассой.

```sh
for optimize in false true; do
  build/swf9/flashvm_tests_avm2_timeline --reference \
    "build/swf9/fixtures/DisplayOptions-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/display-options.txt 1
done
```

Три [замера таймлайна](#таймлайн-замеры-и-внешний-корпус) на x86-64 дали
36–43 мкс CPU на тик в интерпретаторе и 53–60 мкс в JIT.

<a id="текущая-серия--v02156"></a>

### v0.2156

Импортёр SWF 9 сохраняет глубину 0 при размещении и удалении в AVM2 и
принимает DefineSprite с нулём кадров и одним заголовком. Экземпляр
связанного класса получает один пустой кадр. Переход из конструктора
обрабатывается после `frameConstructed` в том же такте. Внешняя трасса
`swf_9_queued_goto_scripts_construct` за два такта проверяет конструктор,
именованный клип на глубине 0, порядок кадровых скриптов и `exitFrame`.
[Импорт SWF](../src/swf/timeline_read.cpp) ·
[Кадровые фазы](../src/avm2/frame_phases.cpp)

Линковка принимает подклассы DefineFont2/3 и метаданные DefineFontName от
Flex. Проверки шрифтов используют оптимизированные и не оптимизированные
SWF и сравнивают пиксели глифа после выгрузки Loader и сборки его домена.
Сквозная проверка Build и Debug для AS3 читает оба свойства меток на
именованном кадре и сверяет вывод перед первым `exitFrame`.
[Проверки шрифтов](../tests/fixtures/avm2/README.ru.md#встроенные-шрифты) ·
[Исходник проверки компилятора](../tests/fixtures/avm2/project/StatefulDocument.as3)

Профиль x86-64 со StyxRPC прошёл 16 парных прогонов через пары сокетов
и TCP. Через CTest прошли 45 проверок x86-64. Ещё восемь проверок с
внешними входными файлами прошли с собранными SWF. Списки сцены, Test для
SVG и AS2 Debug Start с SWD и без него прошли в обоих движках DisVM.
Каждый из пяти портов QEMU без StyxRPC прошёл 14 выбранных тестов.
Девять внешних трасс таймлайна и две трассы библиотеки шрифтов совпали
в интерпретаторе и JIT на всех шести архитектурах Linux.
[Настройка портов](CROSS_LINUX_ZIG.ru.md)

<a id="текущая-серия--v02154"></a>

### v0.2154

Отложенные переходы из собственного скрипта кадра выполняются после его
возврата. Скрипт читает исходный кадр до завершения вызова. Переход на тот же
кадр обновляет режим проигрывания без повторного запуска скрипта. Внешние
проверки `swf_9_queued_goto_scripts` и `movieclip_queued_noop_goto_swf9`
сверяют порядок событий и кадров.
[Навигация](../src/avm2/frame_phases.cpp) ·
[Проверка таймлайна](../tests/avm2_timeline.cpp)

Команда **Build → Test** на правой полке запускает AS2 в гостевом потоке.
Десктоп забирает готовые кадры и вывод. Test Movie и Output открываются
с отдельными потоками размещения. Развёрнутый SVG-редактор следует за
прокруткой рабочего стола и сохраняет обычный порядок окон.
[Проверка IDE](../../ide/tests/check_movie_test_maximize.py)

В обоих режимах DisVM на x86-64 прошли проверки Build и Debug для AS3.
Живые ячейки, интерфейсы, смешанный RPC и проект с унаследованной живой
ячейкой прошли 16 парных прогонов через сокет и TCP в интерпретаторе и JIT.
Каждый из пяти портов QEMU со StyxRPC, отключённым в сборке, прошёл 14
выбранных тестов. Восемь внешних трасс таймлайна совпали на всех шести
архитектурах Linux.
[Настройка портов](CROSS_LINUX_ZIG.ru.md)

### v0.2153

Три кадровых события доходят до живых получателей вне сцены при тике
основного фильма. Регистрация получателя не закрепляет его в GC.
`useWeakReference` задаёт слабую ссылку на функцию обработчика.
Проверка собирает мусор перед `enterFrame` и сверяет доставку живым
подписчикам. Отдельный SWF проверяет кадровый обработчик на удержанном
потомке после `Loader.unload()`.
[Подписки кадра](../src/avm2/frame_subscriptions.cpp) ·
[Слабые ссылки GC](../src/gc/common/weak_object.cpp) ·
[Проверка Loader](../tests/fixtures/avm2/demo/LoaderEventsMovie.as)

`EventPhase` доступен по статической ссылке и через `getDefinitionByName`.
Coco/R выпускает `this.addEventListener`, `this.removeEventListener` и
связанный метод с параметром `*` для Build и Debug.
[Исходник проверки IDE](../tests/fixtures/avm2/project/StatefulDocument.as3)

Поиск через `getDefinitionByName` и статические ссылки используют общие
привязки встроенных классов. Проверены `Math`, `Endian` и классы
параметров градиентов и фильтров.
[Проверка идентичности класса](../tests/fixtures/avm2/demo/TextMovie.as)

На x86-64 сборки Build и Debug прошли в обоих движках DisVM. Парные
проверки живых ячеек, интерфейсов и смешанного RPC, включая проект с
наследованием и SWC живых ячеек, дали 16 успешных прогонов через пару
сокетов и TCP в обоих движках. Пять портов QEMU без StyxRPC прошли по
14 выбранных тестов. Шесть внешних трасс проверены на всех
шести архитектурах Linux.
[Настройка портов](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

## Проверки предыдущих серий

Компилятор Dis IDE поддерживает управление мышью и обходом Tab на
поддерживаемых базовых классах. Фильмы Build и Debug проверяют присваивания
в конструкторах `SimpleButton` и `MovieClip`.
[Профиль компилятора](../../ide/COMPILER-SERVICE.ru.md#проекты-as3)

В AS3 доступны `TextFormatAlign`, `FontStyle` и `FontType` с константами
Player 9. Фильм из исходника применяет `TextFormatAlign` через `TextFormat`,
проверяет вычисляемый ключ и защиту констант от записи.
[Справка по тексту](AVM2_TEXT_REFLECTION.ru.md)

Тест потока передаёт два пути к одной `Ref` внутри копируемого объекта.
Запись из потока достигает исходной ячейки владельца, а в возвращённом
графе оба пути сохраняют общую ссылку.
[Проверка графа](../tests/avm2_worker_values.cpp)

На x86-64 выполнены 12 парных прогонов ячеек, интерфейсов и смешанного RPC
в интерпретаторе и JIT через пару сокетов и TCP. На пяти гостевых ABI под
QEMU без StyxRPC прошли по 14 тестов ABC, таймлайна, Loader, событий,
потоков и живых ячеек.
[Настройка портов](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

Команда **Debug → Start** в Dis IDE открывает снимок AS2-сцены с пустым
блоком SWD и останавливается на первой инструкции AVM1. При наличии
символов остановка происходит на первой размеченной строке.
[Проверка парного запуска](../../ide/tests/check_movie_debug_start.py)

В предыдущей серии на x86-64 выполнены 49 выбранных тестовых программ. Восемь потребовали
SWF или отладочные файлы, собранные отдельно от штатного запуска CTest.
Текст и PNG также проверены в сборке со шрифтами и декодерами изображений.
На пяти гостевых ABI под QEMU выполнены семь проверок языка, таймлайна,
Loader, потоков, GC и отладчика. [Команды сборки фильмов Flex](../tests/fixtures/avm2/README.ru.md)

Кнопка `SimpleButton`, созданная скриптом, удерживает до четырёх объектов
DisplayObject. Stage выбирает видимое состояние по отдельной геометрии
попадания. Чтение возвращает тот же объект, присваивание заменяет ссылку.
Подкласс может вызвать нативный конструктор без SymbolClass.
[SimpleButton](avm2-display/SimpleButton.ru.md) · [Проверка SWF](../tests/avm2_simple_button.cpp)

Компилятор Dis IDE читает и записывает `visible` как Boolean для нативных
экранных баз и `enabled` для MovieClip и SimpleButton. В тесте оба свойства
используются в конструкторе кнопки.
[Исходник проверки](../tests/fixtures/avm2/project/BoundButton.as3)

`Async.run` копирует нативные объекты `flash.geom.Matrix`. Принимающий поток
может вызвать `translate` на своей матрице. Общие ссылки в полученном графе
указывают на один объект. [Проверка потоков](../tests/avm2_worker_values.cpp)

Авторские DefineButton2 предоставляют те же четыре свойства. Графика SWF
сохраняет идентичность после сборки мусора и переключения состояний. Проверка
охватывает замену графики, маску при вводе, сброс области попадания и работу
в интерпретаторе и JIT. Coco/R выпускает чтение и присваивание этих свойств
в подклассе SimpleButton в Build и Debug.
[Авторская кнопка](../tests/avm2_button.cpp) · [Звук кнопки](../tests/swf_button_sound.cpp)

Остаются поиск системных шрифтов, дополнительные
типы параметров и полей, совместимость ABC и API Player 9, полный паритет
расширений и приёмка производительности.

## Поиск определений Player 9

Из корня репозитория соберите программу записи трассы и тест исполнения
в двух движках. `FLEX_HOME` указывает на Flex SDK, `PLAYERGLOBAL_HOME` —
на каталог с `9.0/playerglobal.swc`.

```sh
cmake -S flashVM -B build/swf9 -DCMAKE_BUILD_TYPE=Release \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-jit.defs" \
  -DFVM_BUILD_REFERENCE_RUNNER=ON -DFVM_BUILD_TESTS=ON
cmake --build build/swf9 --target flashvm_reference_swf flashvm_tests_avm2_scalar_build flashvm_tests_avm2_timeline
python3 flashVM/scripts/check_swf9_definitions.py \
  --mxmlc "$FLEX_HOME/bin/mxmlc" --playerglobal "$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
  --runner build/swf9/flashvm_reference_swf --playback build/swf9/flashvm_tests_avm2_scalar_build
```

Сценарий собирает SWF 9 и запрашивает каждое определение из SWC. Затем он
сверяет трассу в интерпретаторе и JIT. Для каждого имени выводится результат
поиска. Из 263 имён находится 241, для 22 поиск возвращает ошибку отсутствия
определения. Покрытие отдельных членов API ведётся в таблице ниже.

## Таймлайн, замеры и внешний корпус

Запустите замер на двух SWF из исходника после
[сборки проверок Flex](../tests/fixtures/avm2/README.ru.md).

```sh
flashVM/tests/fixtures/avm2/build-graphics.sh build/swf9/fixtures
build/swf9/flashvm_tests_avm2_timeline --benchmark build/swf9/fixtures/Timeline-*.swf
```

Замер сверяет трассу в каждом прогоне. Он отдельно измеряет процессорное
время загрузки SWF из памяти и исполнения первого кадра, продвижения
таймлайна на один тик и явной сборки мусора между тиками.

Три прогона v0.2156 на Linux x86-64 с `text-jit.defs` и StyxRPC
выполнили по 200 загрузок и 1 400 тиков на движок. Диапазоны показывают
процессорное время на операцию в микросекундах.

| Движок | Загрузка и первый кадр | Тик | Сборка мусора |
| --- | ---: | ---: | ---: |
| Интерпретатор | 911–993 | 31–41 | 27–33 |
| JIT | 1 083–1 194 | 57–63 | 31–33 |

Внешние проверки Ruffle из семейства `swf_9_goto_in_…_handler` сверяют
полную трассу пяти тиков в обоих движках. Скачайте `test.swf` и
`output.txt` из каталога выбранной проверки.
[Фиксированная версия проверок](https://github.com/ruffle-rs/ruffle/tree/a10a49fed1b75ad1bac00fc56726f44746950eb1/tests/tests/swfs/avm2)

```sh
build/swf9/flashvm_tests_avm2_timeline --reference /path/to/test.swf /path/to/output.txt 5
```

| Обработчик перехода | Сверка трассы |
| --- | --- |
| `exitFrame`, `addedToStage`, `added` | Полное совпадение в интерпретаторе и JIT. |
| `enterFrame`, `frameConstructed`, `removedFromStage` | Полное совпадение в обоих движках, включая порядок конструкторов, событий и скриптов кадра. |
| `swf_9_queued_goto_scripts`, `movieclip_queued_noop_goto_swf9` | Полное совпадение в обоих движках на одном и двух тиках соответственно. |
| `swf_9_queued_goto_scripts_construct` | Полное совпадение в обоих движках на двух тиках, включая глубину 0 и переход из конструктора во время первого такта. |

Остаются порядок удалений при циклах и реконструкции кадра и скрипты
новых потомков после поздних переходов.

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
| `EventPhase`, `Event.ENTER_FRAME`, `addEventListener(..., useWeakReference)` | Поиск класса, константы фаз, достижимость получателя и слабого обработчика после GC | [TimelineMovie.as](../tests/fixtures/avm2/demo/TimelineMovie.as) |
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
| `SimpleButton`, `DefineButton2` | Живые состояния Up, Over, Down и HitTest, enabled, маска при попадании, замена графики и звуковые переходы. | [Проверка кнопки](../tests/avm2_button.cpp) · [Звук кнопки](../tests/swf_button_sound.cpp) |
| `SimpleButton` из скрипта | Четыре состояния, замена ссылок, отдельная зона попадания, отрисовка Up, Over и Down. | [Проверка SWF](../tests/avm2_simple_button.cpp) |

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
