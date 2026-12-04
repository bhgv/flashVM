# SWF trace runner / Запуск эталонных проверок

Configure with `-DFVM_BUILD_REFERENCE_RUNNER=ON`, build `flashvm_reference_swf`,
and run `flashvm_reference_swf path/to/test.swf > output.txt`. The C89 tool
loads a bounded (64 MiB input) SWF, installs standard objects and the host trace
sink, then executes top-level DoAction tags in file order. Trace writes counted
bytes plus one newline; diagnostics go to stderr. Exit status is 0 on completed
action execution, 1 on load/execution/output failure, 2 for invalid invocation.
The interpreter instruction budget is ten million. FWS and CWS use the normal
VM loader. This is not a frame/input scheduler; it does not run nested sprite
timelines, initialize a display root, or certify complete movie compatibility.

Инструмент собирается явно через FVM_BUILD_REFERENCE_RUNNER и не добавляется
как тест без входного SWF. Вывод отделён от ошибок; ненулевой exit status
нельзя считать успешной эталонной сверкой даже при совпавшем префиксе вывода.
Проверены минимальные FWS/CWS с Trace, повреждённый вход и неверный запуск.

First external probe at pinned [Ruffle commit](https://github.com/ruffle-rs/ruffle/tree/2372a4e148a67d68efd796f4477b3cddd4f880cd/tests/tests/swfs/avm1):
`undefined_to_string_swf6` (original SWF 6) exposes missing legacy string
coercion and undefined-owner CallMethod semantics: execution currently fails
and output differs. `array_slice` and `array_sort` assets in that pinned corpus
are SWF 15, outside FlashVM's requested <=8 range, and are rejected. They cannot
serve as <=8 acceptance evidence without independently compiling their source
for a supported player version. Fixtures/results stay outside the repository.
These findings are open issues, not passing conformance results.

Первый настоящий SWF 6 выявил различия undefined/toString/CallMethod.
Два выбранных Array файла имеют версию 15 и не подтверждают совместимость SWF 8.
Стадии 1/2 остаются открытыми до исправлений и повторного сравнения.

## v0.92 — First exact external SWF match

The original `undefined_to_string_swf6/test.swf` now completes with exit 0 and
exactly matches the pinned 22-byte output file. Ordinary ToString/Add2 use an
empty undefined string below SWF 7; Trace keeps `undefined`. Null/undefined
CallMethod consumes validated operands and returns undefined.

Настоящий SWF 6 завершился без ошибки; все 22 байта совпали с закреплённым
эталоном. avm1_version_strings проверяет переключение SWF 5–8, обе стороны
конкатенации, null, trace и корректность числа аргументов у пустого receiver.
Host C string conversion is unchanged. Numeric parsing, dynamic method-name
coercion and full call semantics remain open. New external probes
`swf6_string_as_bool` and `equals_swf5` complete but still differ in historic
numeric string parsing. Other selected original SWF 4/8 probes encounter
unsupported actions; their output prefixes are not passing acceptance results.

## v0.93 — Three matching external probes

Original SWF 6 `swf6_string_as_bool` (97 bytes) and SWF 5 `equals_swf5`
(261 bytes) now join `undefined_to_string_swf6` (22 bytes) with successful
execution and exact pinned expected output. Files were not patched or relabelled.
Три исходных SWF завершились успешно; вывод полностью совпал с эталоном.
Other corpus probes remain open; top-level DefineLocal and missing actions still
block selected SWF 4/8 tests. No stage is closed by these three matches.

## v0.95 — SWF 8 shift probe

Original SWF 8 biturshift_swf8 now completes with exact 93-byte expected output.
Top-level declarations and the SWF 8 signed URShift result were both necessary.
Четвёртый внешний SWF совпал с эталоном; полная AVM1 приёмка остаётся открытой.

## v0.106 — Root timeline comparison

`flashvm_reference_swf --timeline TICKS INPUT.swf` imports the actual root
MovieClip, publishes `_root` and `_level0`, then advances 1–10000 ticks.
Loading never substitutes an empty clip for unsupported resource/control tags:
those inputs fail explicitly. The original no-option mode remains available.
This bounded mode does not simulate host input, audio or rendering schedules.
The optional `flashvm_reference_runner` test generates two-frame FWS/CWS files
and checks root receiver identity, frame progression, argument limits, corrupt
input and unsupported resource tags. Standard installation follows loading so
SWF version information is already available.

Six additional original pinned Ruffle assets complete with exit 0 and exact
output: equals2_swf5 (7487 bytes), equals2_swf6/7 (7488 each),
lessthan2_swf5/6 (10642 each), lessthan2_swf7 (11000). Together with the four
previous matches this gives ten passing external probes, without patched assets.
The broader `swf4_actions_coercion_order` asset now reaches both GetURL2
coercions. Running past the request requires an explicit host callback.
With a no-I/O callback, the trace differs from the later-player reference
at four SetProperty value conversions for missing targets. Original Flash
Player 7 and 8 skip those conversions.

Режим `--timeline` загружает настоящий корневой MovieClip и исполняет заданное
число тактов. Шесть эталонов SWF 5–7 полностью совпали, включая `this`/`_root`.
Теперь точно совпадают десять внешних проверок. Неизвестные теги, отсутствующие
Action-коды и полная совместимость сцены остаются открытыми; этапы не закрыты.

## v0.122 — explicit host quit acknowledgement / подтверждение quit

`--acknowledge-quit` explicitly installs a host sink that accepts only the
complete ASCII-case-insensitive `fscommand:quit` URL with zero flags. The tool
continues bounded execution after the request; it does not exit, navigate or
perform network/file requests. This is a selected host policy, not proof of
actual player-quit semantics. Other URLs and request flags remain unsupported.
The option precedes optional `--timeline TICKS`. Default behavior is unchanged.

The C89 runner test checks default rejection, acknowledgement in both modes,
continued post-request traces, GetURL/GetURL2, unknown URLs/flags and arguments.
Original `add_swf5` completes with 229 exact expected bytes in action mode, and
`array_trivial` SWF 6 completes with 1447 exact bytes through the actual root
timeline, both with acknowledgement. No headers/tags/outputs were edited.
Together with ten earlier matches this gives twelve whole-probe matches under
the documented runner/host policies; no roadmap stage is closed.

Явный параметр устанавливает обработчик только запроса `fscommand:quit` без
флагов. Он подтверждает запрос и продолжает ограниченное выполнение, без выхода
и внешних действий; остальные URL отклоняются. Это тестовая политика хоста,
а не подтверждение поведения завершения настоящего проигрывателя. Два исходных
SWF 5/6 полностью совпали с эталонами; теперь проверены двенадцать проб с
указанными режимами и политиками, без изменения файлов. Все стадии открыты.

## Flash 7/8 literal and display-property probes

The [AVM1 player fixture](../scripts/test_avm1_player_reference.py) verifies the
literal reader shared by Push and ConstantPool. In the Flash Player 7/8 SWF
path, four-byte UTF-8 produces U+FFFD. Encoded high and low surrogate units
are preserved individually. Standalone continuation bytes widen to their
byte values. Incomplete trailing sequences are discarded. Complete two-byte
and three-byte sequences consume their full width and produce U+FFFD if a
continuation is invalid. The fixture checks `String.length`, `charCodeAt()`
and relational comparisons using UTF-16 unit order.

The Flash 7 profile truncates `Push` and `ConstantPool` at an overlong
U+0000. In the SWF 8 profile direct `Push` preserves a counted zero when
bytes follow it. A final encoded zero is discarded. `ConstantPool` keeps
truncating at the first decoded zero. Flash Player 8 also preserves internal
zeros when it runs older SWFs. FlashVM retains the Flash 7 profile for those
older files.

The same fixture checks mixed-case reads and assignments on supported classic
MovieClip properties, both as explicit members and via a target path. It
checks case-sensitive ordinary objects, `_root` and `_parent` in SWF 7/8.

Сгенерированный SWF проверяет прямую загрузку строк и пул констант, замену
четырёхбайтовой последовательности одним U+FFFD и сохранение отдельных
суррогатов UTF-16. Одиночные байты продолжения сохраняют свои числовые
значения, а неполная последовательность в конце отбрасывается. Некорректный
байт продолжения внутри полной двух- или трёхбайтовой последовательности
даёт U+FFFD за всю последовательность. Профиль Flash 7 завершает `Push`
и `ConstantPool` на длинной кодировке нуля. Для SWF 8 прямой `Push`
сохраняет ноль, если за ним есть байты. Последний закодированный ноль
отбрасывается, а `ConstantPool` завершает строку на первом нуле. Flash Player 8
сохраняет внутренние нули и в старых SWF. FlashVM применяет к таким файлам
профиль Flash 7.

Проверяются чтение и запись классических полей MovieClip в смешанном регистре
через имя и через путь. Обычные объекты, `_root` и `_parent` в SWF 7/8
проверяются с учётом регистра.

Use the runner built with `FVM_BUILD_REFERENCE_RUNNER` to compare both SWF
versions without a network provider. To capture the same checks from an
original player, pass `--version 7` or `--version 8` and its command. The SWF
submits a bounded form trace to the test's loopback server and includes the
player's reported version in its output.

Режим `--runner` проверяет обе версии SWF без сетевого провайдера.
Для оригинального плеера укажите `--version 7` или `--version 8` и команду
запуска. SWF передаёт трассу на локальный сервер, включая версию плеера.

```sh
python3 scripts/test_avm1_player_reference.py --runner build/flashvm_reference_swf
python3 scripts/test_avm1_player_reference.py --version 8 --command wine /path/to/FlashPlayer.exe
```

[Literal reader](../src/core/string_pool.cpp) ·
[MovieClip aliases](../src/avm1/scope_keywords.cpp) ·
[Display properties](AVM1_DISPLAY_PROPERTIES.md)

## AVM1 resolver, local calls and Math

The player fixture also checks the inherited `__resolve` fallback, calls
through a function-local binding, and bounded `try`, `catch` and `finally`
blocks. The local binding supplies its storage object as `this`, including
when a property name contains colon or dot characters. `ASnative` supports
the AVM1 Math category. An unknown Math index returns a callable that coerces
its first two arguments and returns NaN.
FlashVM follows the Flash Player 8 resolver behavior when playing SWF 7
or 8. The original Flash Player 7 also masks an inherited resolver when the
stored value is a number or a MovieClip reference.

Режим `--semantics` проверяет наследование `__resolve`, объект `this` при
вызове функции из локальной переменной и границы `try`, `catch` и `finally`.
`ASnative` поддерживает категорию Math. Обработчик неизвестного индекса Math
выполняет числовое преобразование первых двух аргументов и возвращает NaN.

```sh
python3 scripts/test_avm1_player_reference.py --semantics --version 8 --command wine /path/to/FlashPlayer.exe
```

Use `--display` to check value coercion on valid and missing SetProperty
targets, and named and indexed focus and sound-buffer settings. This probe
records results through a loopback form. It runs without a URL provider in the
local reference runner. The same trace was compared with Flash Player 7.0.19
and 8.0.22.

Режим `--display` проверяет преобразование значений SetProperty для
существующего и отсутствующего клипа, а также именованные и индексные
настройки фокуса и звукового буфера. Трасса сверена с Flash Player 7.0.19
и 8.0.22. Локальный эталонный запуск обходится без обработчика URL.

## AVM1 string actions

In SWF 4 and 5, `chr` takes the low byte. `mbchr` uses the signed 32-bit
value to select one or two bytes and stops at a zero byte. For example,
`chr(8364)` produces one unit with value 172 and `mbchr(8364)` produces the
units 32 and 172. Length, substring, and the two ordinal actions support
byte-valued inputs in these files. In SWF 6–8, both character constructors
and both ordinal actions preserve the numeric value of a lone UTF-16
surrogate. Flash Player 7.0.19 and 8.0.22 agreed in these checks.

В SWF 4 и 5 команда `chr` использует младший байт. `mbchr` по знаковому
значению Int32 выбирает один или два байта и останавливается на нулевом
байте. Например, `chr(8364)` даёт единицу 172, а `mbchr(8364)` даёт
единицы 32 и 172. Команды длины, подстроки и чтения кода символа принимают
байтовые значения. В SWF 6–8 команды создания символа и чтения его кода
сохраняют числовое значение одиночного суррогата UTF-16. Flash Player
7.0.19 и 8.0.22 дали одинаковые результаты.

In SWF 5, `String.fromCharCode` wraps each argument to Uint16 and emits its
high byte when nonzero, followed by its low byte. In SWF 6–8, it emits a
UTF-16 unit for each argument. The first zero byte or unit ends the output
and the method still coerces subsequent arguments.

В SWF 5 метод `String.fromCharCode` приводит аргументы к Uint16, записывает
ненулевой старший байт и затем младший. В SWF 6–8 метод записывает единицу
UTF-16 на аргумент. Первый нулевой байт или нулевая единица завершает строку,
а метод продолжает преобразовывать последующие аргументы.

[Character operations](../src/avm1/handlers/string_operations.hpp) ·
[Generated SWF fixtures](../scripts/test_reference_runner.py) ·
[Interpreter and JIT comparison](../tests/jit_strings.cpp)

## Device-font fixtures

For reference movies with a TextField using a device font, supply a local
TrueType or OpenType face with `--device-font PATH`. The runner registers
the face before loading the root timeline. For the SWF 8 `typeof` fixture,
DejaVu Sans is sufficient. The runner requires a build with font support
to use this option. If the movie prints font metrics, use the face from the
reference environment.

Для SWF с системным шрифтом передайте путь к файлу TrueType или OpenType.
Шрифт регистрируется до загрузки корневой сцены. Для `typeof` из SWF 8
достаточно DejaVu Sans. Параметр доступен в сборках с поддержкой шрифтов.

```sh
flashvm_reference_swf --device-font /path/to/DejaVuSans.ttf --timeline 1 typeof/test.swf
```
