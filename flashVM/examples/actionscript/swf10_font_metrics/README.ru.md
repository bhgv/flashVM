# Измерение шрифта и нативная компоновка строки

[English](README.md) · [API](../../../doc/AVM2_SWF10_FONT_METRICS.ru.md) · [getFontMetrics](../../../doc/AVM2_ELEMENT_FORMAT_GET_FONT_METRICS.ru.md) · [C-хост](../../../tests/avm2_font_metrics_device.cpp)

Два самостоятельных класса документа SWF 10 и дополнительный ролик со встроенным CFF. FontMetricsMovie проверяет контракт объекта в любой сборке, DeviceMetricsMovie измеряет шрифт, установленный C-хостом, а [Font4Movie](../swf10_font4/README.ru.md) — CFF самого фильма. Системные шрифты или окно не нужны.

## Сборка и запуск

Из корня репозитория: Git, инструменты C/C++, CMake, Ninja, Python 3 и Java. Пропустите первые три команды, если закреплённый ASC уже получен. Собственный тестовый шрифт CFF уже в репозитории; платформенные шрифты не нужны.

```sh
git clone --filter=blob:none --no-checkout https://github.com/ruffle-rs/ruffle.git ruffle-asc
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc checkout 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
cmake -S flashVM -B build-text -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/text-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
cmake --build build-text --parallel 4 --target flashvm_tests_avm2_timeline \
  flashvm_tests_font_fte_metrics flashvm_tests_avm2_font_metrics_device
ctest --test-dir build-text --output-on-failure --no-tests=error \
  -R '^flashvm_tests_(font_fte_metrics|avm2_font_metrics_device)$'
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
  --runner build-text/flashvm_tests_avm2_timeline --ruffle ruffle-asc --swf-version 10 \
  flashVM/examples/actionscript/swf10_font_metrics/FontMetricsMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
  --runner build-text/flashvm_tests_avm2_font_metrics_device --ruffle ruffle-asc --swf-version 10 \
  flashVM/examples/actionscript/swf10_font_metrics/DeviceMetricsMovie.as
python3 flashVM/tests/fixtures/avm2/font4/run.py --ruffle ruffle-asc \
  --runner build-text/flashvm_tests_avm2_timeline
```

Все прогоны ASC собирают оптимизированный и неоптимизированный ABC и исполняют интерпретатором и настоящим JIT. Упаковщик CFF проверяет FWS и CWS и удерживает снимок до второго кадра с GC. Для профиля без шрифтов замените text-jit.defs на minimal-jit.defs, собирайте в отдельном каталоге; запустите оба CTest и FontMetricsMovie, но пропустите SWF DeviceMetricsMovie и Font4Movie. Прямая проверка регистрации хоста ожидает UNSUPPORTED.

## Разбор исходников и результата

- [FontMetricsMovie.as](FontMetricsMovie.as): конструктор с явным прямоугольником и девятью полями. Проверка идентичности и вывод значений. Заменить прямоугольник и толщину, сохранив прежний Rectangle. Через Object проверить закрытые поля и несовместимое присвоение. Несуществующий шрифт вызывает Error; лишний аргумент метода — ArgumentError. См. [трассу](FontMetricsMovie.trace.txt).
- [DeviceMetricsMovie.as](DeviceMetricsMovie.as): создать FontDescription семейства FVM Device, вес bold, затем ElementFormat размера 20. C-хост до запуска VM регистрирует обычное и жирное начертания из собственного тестового CFF. Снимок даёт y=-16, ширину 20, неизвестный масштаб нижнего индекса NaN. Изменить размер на 10: y=-8, ширина 10, прежняя ширина остаётся 20. Запросить отсутствующее italic. См. [трассу](DeviceMetricsMovie.trace.txt).
- [Font4Movie.as](../swf10_font4/Font4Movie.as): упаковщик включает DefineFont4 и SymbolClass. Запросить встроенный bold-italic, сравнить независимые emBox, изменить размер, проверить прежний снимок и собрать мусор между кадрами. Тот же класс и C API, но другой владелец шрифта.
- [Прямой тест C](../../../tests/font_fte_metrics.c): реальный шрифт с отсутствующими OS/2 метриками, затем точные поля в частной копии фикстуры. Проверяются единицы, знаки, коэффициенты, размеры 20/40/0 px и сохранение результата при отказе. Копия байтов и нативный дескриптор освобождаются независимо.

Попробуйте изменить имя шрифта DeviceMetricsMovie или запросить незарегистрированное начертание. Перехватите Error вместо неявной подстановки. Перед сравнением точной трассы восстановите авторский исходник.

Примеры FontMetrics измеряют квадрат em, а не ширину текста. DeviceMetricsMovie создаёт заблокированный TextElement и TextBlock. Вызовите createTextLine с шириной 100, затем передайте первую строку для продолжения: длины UTF-16 равны 5 и 3. Проверьте связи, поиск индекса, недостаток ширины и fitSomething. Освободите вторую строку, измените текст, убедитесь в инвалидировании и пересоздайте строки. Добавьте первую через addChild, установите x=10, y=30 (базовая линия). C-хост после GC проверяет связи и пиксели глифов сцены, затем отдельно проверяет [независимую компоновку](../../../doc/AVM2_FTE_LINE_LAYOUT.ru.md). [API TextLine](../../../doc/AVM2_SWF10_TEXT_LINE.ru.md) описывает все поддержанные настройки и ошибки. Не меняйте тестовую строку при сверке эталонной трассы.

### Атомы и неизменяемые строки

Продолжите учебный SWF: вызовите getAtomBounds(1) и получите логический прямоугольник второго атома относительно базовой линии. Два UTF-16-индекса дополнительного скаляра указывают на один атом, а CRLF за сформированным диапазоном — на −1. Во второй строке табуляция начинается с x=12 и занимает 24 пикселя. Слово AAAA принудительно переносится; первый атом следующей строки не начинает новое слово. Проверьте объединённую графему A с комбинируемым знаком. Функции checkAtoms и checkSceneAtoms сверяют геометрию, масштаб и пространственное преобразование; к строке также можно добавить и снять Sprite для выделения. checkValidity помечает строку временной меткой и восстанавливает valid. Правка содержимого создаёт необратимую нативную инвалидизацию. checkStatic фиксирует строку: связи с блоком и таблица атомов исчезают, но она продолжает рисоваться на сцене. C-хост после GC проверяет эти свойства, точные пиксели статической строки, владение таблицей и сохранение пользовательской метки из памяти C. [Справочник атомов и validity](../../../doc/AVM2_FTE_ATOMS.ru.md).

Процедура checkBoundaries проходит по сохранённым краям атомов и границам слов Unicode. Скомпонуйте четыре узкие строки AAAA до поиска конца слова; неполное или недействительное покрытие вызывает Error. Трасса проверяет строгий поиск в UTF-16, сохранение суррогатов/CRLF и составных кластеров, RangeError, временную инвалидизацию и восстановление. См. [Навигацию TextBlock](../../../doc/AVM2_FTE_BOUNDARY.ru.md).

Процедура checkGroupedSource создаёт вложенные группы с общим заблокированным форматом и составной последовательностью в двух листьях. Проверьте два атома, границу слова всего текста и исходное владение. Правка потомка инвалидирует строку; разные локали отклоняются атомарно, восстановление исходного формата разрешает новую строку. См. [Компоновку однородных групп](../../../doc/AVM2_FTE_GROUP_LAYOUT.ru.md).

Процедура checkMixedFaces компонует реальные шрифты 20/10 px с продвижениями 12/6, проверяет пропорциональные метрики при переносе и отвергает смену шрифта внутри составного кластера. См. [Разные шрифты FTE](../../../doc/AVM2_FTE_MIXED_FACES.ru.md).

Проверка checkMixedPaint: два листа A, красный alpha 1 и зелёный alpha 0,5, ширина 24 px; после переноса шириной 12 px вторая строка сохраняет зелёную краску. C-хост проверяет отдельные контуры и реальные пиксели после GC. См. [цветовые контуры](../../../doc/AVM2_FTE_MIXED_PAINT.ru.md).

Проверка checkStartTabs: позиции 20 и 50, затем 86, ширина 98 px; изменение исходного вектора не влияет на блок. Затем CENTER в 25 привязывает середину буквы и DECIMAL в 50 — начало токена A (позиции 19 и 50); END в 25 даёт позицию 13. Повторное присваивание вектора инвалидирует прежнюю строку; createTextLine создаёт новый снимок. См. [табуляции](../../../doc/AVM2_FTE_START_TABS.ru.md) и [C90](../../../doc/FVM_FTE_COMPOSE_LINE_ALIGNED_TABS.ru.md).

При lineOffset 6 проверяются локальные START-позиции 14 и 80 вместо 20 и 86, а также обычная сетка с шириной строки 42 px. C-тесты проверяют отрицательные и положительные начала сетки.
