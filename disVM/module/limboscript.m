# Copyright (c) 2026 bhgv
# EN: Typed, blocking diagnostics for shells launched by a desktop.
# RU: Типизированные уведомления об ошибках скриптов для оболочек рабочего стола.
Limboscript: module
{
    PATH: con "$Limboscript"; # Native service in hosted DisVM.
    Diagnostic, Edit, Transfer: con iota; # Event kind or an interrupted migration wait.

    # EN: Give the calling process and subsequent descendants a diagnostic
    # scope. Returns one on success. Call before spawning the shell or reader.
    # RU: Выделить вызывающей задаче и её будущим потомкам область диагностики.
    # Вернуть один при успехе. Вызывать перед запуском shell и читателя.
    listen: fn(): int;

    # EN: Wait for an error in the caller's inherited scope. Returns path,
    # one-based line, UTF-8 byte offset (or -1), byte length, zero-based
    # first/end columns (or -1), message and optional backtrace.
    # Empty path indicates cancellation or scope absence. Transfer with empty
    # path means the next recv continues waiting after the migration cut.
    # RU: Дождаться ошибки в унаследованной области. Результат включает путь,
    # строку от единицы, смещение UTF-8 (или -1), длину в байтах, начальный
    # и конечный столбцы от нуля (или -1), сообщение и стек вызовов.
    # Пустой путь означает отмену или отсутствие области. При Transfer следующий
    # recv продолжит ожидание после остановки для переноса. Ждёт только читатель.
    recv: fn(): (string, int, int, int, int, int, string, string, int);

    # EN: Request a code window for a canonical file in this shell's desktop scope.
    # Returns one when queued or zero when no desktop is listening or the queue is full.
    # RU: Запросить окно кода для канонического файла в области данных shell.
    # Вернуть один при постановке в очередь, ноль при отсутствии IDE или места.
    edit: fn(path: string): int;

    # EN: Resolve copied Limbo .sbl data for a module name and logical Dis PC.
    # Returns ASCII: line column path-hex function-hex offset:name-hex,... or nil.
    # A negative pc looks up line -pc and returns bounded "path-hex pc" rows.
    # RU: Разрешить копию .sbl по имени модуля и логическому Dis PC.
    # Результат ASCII: строка, столбец, hex пути и функции, имена смещений либо nil.
    # Отрицательный pc ищет строку -pc и возвращает ограниченный список «hex-пути pc».
    symbols: fn(data: array of byte, name: string, pc, instructions: int): string;

    # EN: Resolve the contiguous range for this PC's source line as "first end" (end exclusive).
    # RU: Разрешить диапазон строки этого PC как «начало конец» без правой границы.
    span: fn(data: array of byte, name: string, pc, instructions: int): string;

    # EN: Give the map's module-hex, extent and hex file list as "name count;file;...", or nil on mismatch.
    # A nil name and zero instructions discover the metadata of a declared unloaded image.
    # RU: Вернуть hex-модуля, число инструкций и hex-файлы в виде «имя число;файл;…» либо nil при несовпадении.
    # Для описанного, но ещё не загруженного модуля передаются nil и ноль.
    sources: fn(data: array of byte, name: string, instructions: int): string;

    # EN: Give the exact frame declarations at pc as "offset:kind:namehex;..." or nil.
    # RU: Вернуть объявления полей кадра по pc как «смещение:тип:hex-имени;…» либо nil.
    slots: fn(data: array of byte, name: string, pc, instructions: int): string;

    # EN: Start a compiled Dis entry from copied bytes as the caller's child.
    # Return one on launch or zero on rejection. Inherit the caller's namespace and I/O.
    # RU: Запустить Dis из копии байтов дочерней задачей. Вернуть один или ноль.
    # Дочерняя задача наследует пространство имён и ввод-вывод.
    run: fn(image: array of byte): int;

    # EN: Start a child with private descriptors 0, 1 and 2. Return its PID or zero.
    # RU: Запустить дочернюю задачу с отдельными дескрипторами 0, 1 и 2. Вернуть PID или ноль.
    runstdio: fn(image: array of byte, input, output, errors: int): int;

    # EN: Start a suspended local run with its compiled source map and stdio.
    # Return the child's decimal PID and private session key separated by a space.
    # RU: Запустить остановленную локальную задачу с картой исходников и stdio.
    # Вернуть PID и приватный ключ сеанса через пробел.
    rundebug: fn(image, symbols: array of byte, input, output, errors: int): string;

    # EN: Exchange a bounded debugger command for the supplied session key.
    # RU: Обменяться ограниченной командой отладчика по ключу сеанса.
    debugcmd: fn(key, command: string): string;

    # EN: Wait for a scope revision newer than after (zero reads the initial
    # revision). timeout is milliseconds, -1 blocks until change or cancellation.
    # Return positive revision, -1 on timeout, zero on close/refusal/cancellation.
    # RU: Ждать ревизию области после after (ноль читает начальную ревизию).
    # timeout в мс, -1 ждёт изменения/отмены. Ревизия, -1 срок, 0 закрытие/отказ.
    debugrecv: fn(key: string, after: big, timeout: int): big;
};
