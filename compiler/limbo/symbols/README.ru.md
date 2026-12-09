# Карты исходников отладочных символов Limbo

Версия **0.1.25**. [English](README.md).

Библиотека на C99 с Coco/R читает таблицы символов Limbo `.sbl 2.1`.
Отладчик может получить диапазон исходника и имя функции по логическому PC Dis.

## Сборка и проверки

Явно укажите внешний host generator. Проверены bhgv/coco-r-C и C-output frontend [bhgv/coco-r-limbo](https://github.com/bhgv/coco-r-limbo):

```sh
cmake -S compiler/limbo/symbols -B build/sblmap \
  -DCOCOR_ROOT=/host/coco-r-limbo \
  -DCOCOR_EXECUTABLE=/host/coco-r-limbo/cocor
cmake --build build/sblmap
ctest --test-dir build/sblmap --output-on-failure
build/sblmap/sblmap program.sbl
```

[.atg](sblmap.atg) — авторитетный источник LF/CRLF framing и структуры module/file/PC с объявленными counts. C99 actions вызывают [проверяемый decoder](src/map.c). Generated files остаются в build; внешний scanner/runtime не копируется в Git. Namespace отделяет generated globals от других frontend libraries. Выполнение native Limbo generator и Limbo-реализация decoder этими проверками не приняты.

## Семантика prefix и вывода

Читаются header, имя модуля, count/имена файлов, PC count и один source span/group на logical Dis PC. Формат позиции: [file:][line.]position,[file:][line.]position, затем пробел и statement/block identity. Пропущенные file/line наследуются; stop position обновляет состояние следующего start. File IDs нумеруются с нуля; нулевые source line/column сохраняются как исходные неизвестные данные. Координаты редактора и nearest-line breakpoint rule не выдумываются.

Каждая строка должна завершаться переводом строки. Текстовые поля префикса ограничены 1023 байтами. Пределы составляют 4096 файлов, 262144 PC и 4 МиБ входа. Наибольшее число равно 2147483647. Имена файлов сохраняются побайтно, включая пробелы и табуляцию. Байт NUL отклоняется во всём вводе. `prefix_bytes` указывает сразу за таблицей PC или её нулевым счётчиком. Библиотека читает адреса входа и имена функций, если смогла пройти записи типов и объявлений. При недоступной таблице функций корректный префикс по-прежнему даёт координаты исходника.

CLI выводит tabular metadata module/files/pc/prefix, file rows и expanded entries. Имена файлов могут содержать tab: потребитель сохраняет остаток после первых двух разделителей. Exit 0 — map прочитана, 1 — parse/output failure, 2 — CLI/open/allocation setup error. Корректный prefix не доказывает корректность всего .sbl или соответствующего .dis.

## C API и владение

[Публичные C99 declarations](include/sblmap.h). Caller предоставляет доступные непересекающиеся input/output/optional error buffers. Parse использует общее generated state и требует внешней сериализации; API не reentrant. Успешная map владеет копиями строк/entries без заимствования input. Read-only queries не используют parser globals; owner исключает одновременный destroy. Библиотека не вызывает VM callbacks, Dis/FlashVM GC, sockets и filesystem reads.

| API | Контракт |
| --- | --- |
| [sblmap_parse](include/sblmap.h#L42) | Копирует ограниченный ввод и публикует новый *out только при SBL_OK. Прежней map продолжает владеть caller; optional error buffer очищается/записывается. INVALID/LIMIT/NOMEM/UNSUPPORTED сохраняют *out. |
| [sblmap_destroy](include/sblmap.h#L46) | Освобождает partial/complete map; null safe. Заимствованные views прекращают действие. |
| [sblmap_module](include/sblmap.h#L50) | Заимствует имя до destroy; null map даёт null. |
| [sblmap_files](include/sblmap.h#L54) | Число файлов; null даёт ноль. |
| [sblmap_file](include/sblmap.h#L58) | Заимствует spelling до destroy; неверные index/map дают null. |
| [sblmap_count](include/sblmap.h#L62) | Число logical PCs; null даёт ноль. |
| [sblmap_prefix_bytes](include/sblmap.h#L66) | Точная граница prefix; null даёт ноль. Tail не валидируется. |
| [sblmap_entry](include/sblmap.h#L70) | Копирует scalar source/group поля logical PC; неверные аргументы и NOT_FOUND сохраняют output. |
| [sblmap_function](sblmap_function.ru.md) | Заимствует имя функции или метода по логическому PC. |
| [sblmap_local](sblmap_local.ru.md) | Заимствует имя параметра или локальной переменной по байтовому смещению в кадре. |
| [sblmap_slot_type](sblmap_slot_type.ru.md) | Заимствует объявленный тип однозначного поля кадра. |
| [sblmap_resolve_type](sblmap_resolve_type.ru.md) | Разрешает индекс типа в той же карте символов. |
| [sblmap_find](include/sblmap.h#L83) | Первое точное совпадение start-file/start-line от first_pc; NOT_FOUND сохраняет output. Fuzzy/spanning-line selection нет. |

SBL_OK — успех; INVALID — неверный input/arguments, LIMIT — admission bound, NOMEM — allocation failure, UNSUPPORTED — header не 2.1, NOT_FOUND — отсутствие query result. При неверных аргументах diagnostic может быть пуст; status авторитетен. Scanner fatal paths преобразуются в API failures. Полная allocation-fault cleanup и LeakSanitizer этой серией не приняты.

## Доказательства и оставшаяся отладочная работа

17 Python-сценариев включают 4096 независимо сжатых spans, все prefix truncations, перенос file/line state, CRLF, неверные числа/punctuation, limits, NUL, opaque tail и file spellings. C embedding fixture проверяет владение через 64 failure/success resets, сохранение outputs и exact-line lookup. [Optional upstream writer test](tests/upstream_writer.py) компилирует настоящий body функции sblsrcconv upstream в bounded host harness и проверяет 4096 spans. Это не запуск полного upstream compiler/VM.

```sh
python3 compiler/limbo/symbols/tests/upstream_writer.py \
  --upstream /host/Inferno-OS-bhgv --tool /host/build/sblmap
```

[Upstream references](UPSTREAM.md) разделяет Dis debug services и wm/Tk presentation. [Направление компиляторов](COMPILER_DIRECTION.ru.md) фиксирует C/Limbo/CocoR и будущий AS. Следующие слои требуют полного symbol/type/local decoding, module identity/reload, адаптации имеющегося Dis control, channel transport, JIT mappings и настоящего target execution.

[Validation checkpoint / Проверки](VALIDATION.md).

## Запросы исходника для отладчика

[Реализация](src/queries.c) и [публичный C99 API](include/sblmap.h) работают с
неизменяемой картой без глобальных переменных парсера. Владелец удерживает карту
до завершения запросов и синхронизирует её уничтожение. Любая ошибка сохраняет
выходной PC. Файлы выбираются по числовому индексу таблицы: одинаковые базовые
имена в разных каталогах не смешиваются.

- `sblmap_position`: первый PC от `first_pc`, содержащий позицию. Координаты
  сравниваются лексикографически, обе границы включены; учитываются только
  упорядоченные диапазоны одного файла с ненулевыми строками. Столбец ноль допустим.
- `sblmap_breakpoint`: минимальная начальная строка в явно заданном включительном
  окне `[line, last_line]`, затем минимальный PC от `first_pc`. Равные границы
  отключают перенос вперёд. Это кандидат, а не установленная точка останова.
  Начало подходит и при обратном диапазоне или конце в другом файле.
- `sblmap_next_statement`: первый последующий PC с другим идентификатором группы,
  включая переходы через нулевой ID. Линейный просмотр карты не предсказывает
  переходы, циклы, вызовы и стек и не реализует выполнение Step/StepOver.

Утилита `sblquery` не меняет TSV-интерфейс прежней `sblmap`:

```sh
sblquery program.sbl position 0 12 4 0
sblquery program.sbl breakpoint 0 12 20 0
sblquery program.sbl statement 17
```

Результат — один десятичный логический PC. Коды завершения: 0 — найден,
3 — отсутствует, 1 — ошибка карты/запроса/вывода, 2 — аргументы или ввод файла.
Числа — десятичные uint32 без знаков, пробелов, хвостов и переполнения.
Единицы координат сохраняются от производителя. Запросы линейные с постоянной
дополнительной памятью; исходные файлы, устройства процессов и JIT-память не открывают.

Ветка Dis experiment сверена на коммите
[`72616af5`](https://github.com/bhgv/Inferno-OS-bhgv/commit/72616af5ccb7a89473596c2a1409c1f064bc9f6e).
Новые JIT остаются в upstream; этот патч их не переносит. Существующие
`Prog.step` и `Sym.srctopc` в `appl/lib/debug.b` служат ориентиром. Первый
наблюдает реальный стек и кадры, второй использует старую эвристику переноса
строки. Здесь окно переноса явно задаёт вызывающий код; полная совместимость
со старой эвристикой не заявляется. Управление исполнением требует адаптера Dis,
типизированных каналов, идентификации экземпляра модуля и отображений PC/кадров/JIT.
Такого адаптера, импорта VM, интерфейса IDE и полного компилятора в этой серии нет.

Направление компиляторов сохраняется: C99 и Limbo, парсеры на Coco/R `.atg`,
существующий порт [coco-r-limbo](https://github.com/bhgv/coco-r-limbo).
Проверяется его путь C-host/C-output; встроенные C-действия грамматики требуют
отдельной реализации на Limbo.
