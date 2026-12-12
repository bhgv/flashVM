# Вызовы через интерфейс SWF 9 и StyxRPC

[English](README.md) · [Интерфейсы AVM2](../../../../../../flashVM/doc/AVM2_INHERITANCE.ru.md#интерфейсы)

[CellMovie.as](bridge/CellMovie.as) открывает `/avm2-cells` и обменивается
живыми ссылками `Ref` с [программой Limbo](../../avm2_cells.b). Limbo
меняет ячейку FlashVM с 4 на 41. Фильм вызывает [ICellChange](bridge/ICellChange.as)
и увеличивает значение до 42. Фильм приводит полученное из Limbo значение
к `Ref`, бросает его и перехватывает типизированным `catch`. Фильм запрашивает вторую живую ячейку у Limbo и передаёт её
[CellDelta](bridge/CellDelta.as). В типизированном `catch` он проверяет
идентичность исходного `Ref`, сохранённого в свойстве Object и элементе
Array. `Function.apply` передаёт список привязанному методу. Сложение
вызывает `CellDelta.valueOf`, который читает и складывает поля живой
записи Limbo. Метод проверяет исходный `Ref` и callee в `arguments`.
[CellChange](bridge/CellChange.as) записывает 57 через эту ссылку. Фильм
выполняет `finally`, проверяет идентичность и возвращает ту же аренду.
Limbo проверяет конфликт ревизии и читает ссылку после закрытия канала.

## Сборка и запуск

Используйте Apache Flex 4.16.1 в `FLEX_HOME` и `playerglobal.swc` для
Flash Player 9 в `$PLAYERGLOBAL_HOME/9.0`. Запускайте команды из этого
каталога. [Channel](stubs/flashvm/Channel.as) и [Ref](stubs/flashvm/Ref.as)
дают компилятору сигнатуры. Внешняя линковка оставляет реализацию FlashVM.

```sh
"$FLEX_HOME/bin/compc" -compiler.source-path=stubs -target-player=9.0.0 \
  -swf-version=9 -include-classes flashvm.Channel flashvm.Ref -output=flashvm-types.swc
"$FLEX_HOME/bin/mxmlc" -compiler.source-path=. -compiler.external-library-path+=flashvm-types.swc \
  -target-player=9.0.0 -swf-version=9 -compiler.debug=false -compiler.omit-trace-statements=false \
  -compiler.compress=false -static-link-runtime-shared-libraries=true -output=CellMovie.swf bridge/CellMovie.as
```

Выполните `ctest -R styxrpc-avm2-interfaces --output-on-failure` в сборке
libstyxrpc с параметрами `STYXRPC_DISVM_SOURCE`, `STYXRPC_DISVM_BUILD` и
`STYXRPC_FLASHVM_PLAYER`. Четыре теста используют интерпретатор и JIT,
локальный сокет и TCP. Проверка ждёт завершения обмена в фильме и Limbo.
[Код проверки](../../avm2_cells.py) ·
[Интеграция StyxRPC](../../../../README.md)

## Тест статического вызова

[StaticCellMovie.as](bridge/StaticCellMovie.as) кладёт именованный `Channel`
в поле класса [StaticCellRelay](bridge/StaticCellRelay.as). Полученный `Ref`
передаётся как удерживаемый [аргумент setTimeout](../../../../../../flashVM/doc/AVM2_BITMAP_TIMER.ru.md#timer-и-отложенные-вызовы).
Таймер сохраняет первую аренду в классе и в [bridgeLease](bridge/bridgeLease.as).
Он запрашивает вторую аренду Limbo, создаёт локальную ячейку и запускает
`StaticCellRelay.updateCell` через [Async.run](stubs/flashvm/Async.as) с 12
аргументами. Поток сверяет независимые ячейки, повторные ссылки, цикл,
обычные значения и rest-массив. В том же графе передаётся копия Table.
Поток открывает связанный итератор, обновляет запись и добавляет ключ.
Курсор читает новое значение и сохраняет исходный набор ключей. Поток
записывает все три ячейки и возвращает граф. Владелец проверяет копию
Table, повторно пишет через возвращённую локальную ссылку и отсылает обе
аренды Limbo. Последний ответ ставится в очередь `Async.post`.

Метод ответа сохраняет аренду под вычисляемым ключом, читает вычисляемый
член Ref и возвращает ту же ссылку из обработчика RangeError. После
отправки динамическое свойство удаляется. Соберите фильм с указанными
выше настройками Flex.

```sh
./build-static-cell.sh /tmp/flashvm-statics
```

Передайте созданный `StaticCellMovie.swf` как `--interface-movie` в
[парный тест](../../avm2_cells.py). Запустите с флагами `--jit` и `--tcp`
и без них, чтобы проверить оба режима исполнения и оба транспорта.

Для актуального статического фильма добавьте `--cancel`. После проверки
аргументов и результата поток ждёт чтения в своём подключении к каналу.
Владелец отменяет его и принимает следующее сообщение. Затем он закрывает
своё подключение вызовом `wire["delete"]()`, снова открывает тот же сервис
в том же сеансе через извлечённый `Channel.open` и возвращает обе исходные
аренды через новое подключение. Тест также вызывает извлечённые функции
`send`, `recv`, `Async.run` и `Task.onDone`.

## Тест строковой ячейки

[TextCellMovie.as](bridge/TextCellMovie.as) читает строку Limbo через живой Ref,
сохраняет её в объекте с циклической ссылкой и меткой `Date` из числовой ячейки.
Фильм сериализует объект через AMF3 и сжимает zlib. После распаковки
он проверяет цикл и идентичность метки. Восстановленное число задаёт ширину
векторной фигуры и линейного градиента через `Matrix`. Фильм переносит фигуру
из временного `Sprite` на нулевой индекс списка фильма. Ширина фигуры
участвует в вычислении ответа для числовой ячейки.
Затем он разбивает строку
через RegExp и находит
границу UTF-16 с помощью `scalarOffset`.
Функция замены форматирует текст перед записью в Limbo.
Math вычисляет результат для числовой ячейки.
Компаратор AS3 читает живые ячейки при сортировке. Тест проверяет
перестановку индексов и сортирует аренды в исходном массиве.
Поиск по Array проверяет идентичность обеих отсортированных ссылок.
Обработчики `map` и `forEach` обновляют значения через эти ссылки и
возвращают исходные аренды DisVM в прежнем порядке.
При сборке фильма выше укажите `bridge/TextCellMovie.as` как исходник
и `TextCellMovie.swf` как результат. Передайте фильм в
[парный тест](../../avm2_cells.py) через `--text-movie`.
