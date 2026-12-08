# Copyright (c) 2026 bhgv
# EN: Exercise AVM1 breakpoint, single-step and resume on the actual paired player.
# RU: Проверка точки останова AVM1, одного шага и продолжения на штатном плеере.
implement Client;
include "sys.m";

Client: module { init: fn(); };
sys: Sys;
state: con "/rpc/.state";
upload: con "/rpc/.upload";


# EN: Read a new immutable .state snapshot through the served connection.
# RU: Прочитать новый неизменяемый снимок .state через обслуживаемое соединение.
snapshot(): string
{
    fd := sys->open(state, Sys->OREAD);
    data := array[4096] of byte;
    size := sys->read(fd, data, len data);
    if (size <= 0) {
        raise sys->sprint("read .state: %r");
    }
    return string data[0:size];
}


# EN: Return the value of a key with its equals sign, or an empty string if missing.
# RU: Получить значение ключа со знаком равенства либо пустую строку при отсутствии.
field(text, key: string): string
{
    (count, rows) := sys->tokenize(text, "\n");
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        if (len row >= len key && row[0:len key] == key) {
            return row[len key:];
        }
    }
    return "";
}


# EN: Submit one command through a fresh fid and require the expected result.
# RU: Передать одну команду через новый fid и проверить ожидаемый результат.
command(word: string, accept: int)
{
    fd := sys->open(state, Sys->OWRITE);
    data := array of byte (word + "\n");
    if (fd == nil) {
        raise sys->sprint("open .state: %r");
    }
    size := sys->write(fd, data, len data);
    if ((size == len data) != accept) {
        raise sys->sprint("unexpected result for %s: %d %r", word, size);
    }
}


# EN: Upload the local AVM1 test movie to the actual remote player.
# RU: Загрузить локальный тестовый фильм AVM1 в настоящий удалённый плеер.
loadmovie()
{
    fd := sys->open(upload, Sys->OWRITE);
    if (fd == nil) {
        raise sys->sprint("open upload: %r");
    }
    src := sys->open("debug.swf", Sys->OREAD);
    data := array[1024] of byte;
    size := sys->read(src, data[4:], len data - 4);
    if (size <= 0 || size >= len data - 4) {
        raise "debug movie is unavailable";
    }
    data[0] = byte (size >> 24);
    data[1] = byte (size >> 16);
    data[2] = byte (size >> 8);
    data[3] = byte size;
    if (sys->write(fd, data, size + 4) != size + 4) {
        raise sys->sprint("upload: %r");
    }
    fd = nil;
}


# EN: Wait for an actual callback stop at the next requested ID or fail with the last status.
# RU: Дождаться настоящей остановки следующего номера либо выдать последнее состояние.
stopped(expected: int): string
{
    text := "";
    for (attempt := 0; attempt < 100; ++attempt) {
        text = snapshot();
        if (field(text, "debug.state=") == "stopped" && int field(text, "debug.stop=") == expected) {
            return text;
        }
        sys->sleep(10);
    }
    raise "missing AVM1 breakpoint stop: " + text;
}


# EN: Check the real completed function row on the first new state fid after execution.
# RU: Проверить настоящую строку завершённой функции в новом снимке после исполнения.
profiled(text: string): int
{
    row := field(text, "profile.row.0=");
    (count, columns) := sys->tokenize(row, " ");
    if (count != 6 || hd columns != "avm1" || hd tl columns != "profileProbe") {
        return 0;
    }
    columns = tl tl tl columns;
    calls := big hd columns;
    total := big hd tl columns;
    longest := big hd tl tl columns;
    return field(text, "profile.enabled=") == "1" && field(text, "profile.sites=") == "1" &&
        calls >= big 2 && longest > big 0 && total >= longest;
}


# EN: Prove one named local, its scalar field and its self-reference share the
# same real snapshot identity. The frame reports the actual dispatch engine.
# RU: Проверить именованную переменную, скалярное поле и ссылку на себя под одним
# номером снимка. Кадр сообщает фактический движок.
checkwatch(text: string): string
{
    (nil, rows) := sys->tokenize(text, "\n");
    object := "";
    cycle := "";
    scalar := "";
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        if (len row < 12 || row[0:12] != "debug.watch=") {
            continue;
        }
        (count, parts) := sys->tokenize(row[12:], " ");
        if (count != 5) {
            raise "bad watch row: " + row;
        }
        owner := hd parts;
        target := hd tl parts;
        parts = tl tl tl parts;
        case hd parts {
        "76616c7565" =>
            if (owner == "f0") {
                object = target;
            }
        "73656c66" =>
            if (owner == target) {
                cycle = owner;
            }
        "6e756d626572" =>
            if (hd tl parts == "3731") {
                scalar = owner;
            }
        }
    }
    if (object == "" || object == "-" || cycle != object || scalar != object) {
        raise "missing copied watch data for the real AVM1 graph: " + text;
    }
    (count, frame) := sys->tokenize(field(text, "debug.frame.0="), " ");
    if (count != 3 || hd tl tl frame != "profileProbe") {
        raise "missing actual AVM1 watch frame: " + text;
    }
    return hd tl frame;
}


# EN: Require an actual stop on the expected SWD line and stack frame.
# RU: Проверить настоящую остановку на заданной строке SWD и в заданном кадре.
sourcestop(stop, line: int, name: string): string
{
    state := stopped(stop);
    if (field(state, "debug.line.control=") != "1" || field(state, "debug.line=") != string line ||
        field(state, "debug.function=") != name) {
        raise "unexpected source stop: " + state;
    }
    return state;
}


# EN: Read both scripts at an actual pause, including an unexecuted MovieClip source.
# RU: Прочитать оба скрипта на паузе, в том числе ещё не выполнявшийся исходник MovieClip.
checksources()
{
    fd := sys->open("/rpc/.debug-sources", Sys->OREAD);
    bytes := array[4096] of byte;
    if (fd == nil) {
        raise sys->sprint("open source snapshot: %r");
    }
    size := sys->readn(fd, bytes, len bytes);
    if (size <= 0) {
        raise sys->sprint("read source snapshot (%d): %r", size);
    }
    if (sys->open("/rpc/.debug-sources", Sys->OWRITE) != nil) {
        raise "source snapshot was writable";
    }
    (nil, rows) := sys->tokenize(string bytes[:size], "\n");
    first := "d0a1d186d0b5d0bdd0b02e617332 ";
    second := "4d6f766965436c69702d312f6672616d652d322e6173 ";
    if (len rows < 6 || len hd tl rows < len first || len hd tl tl rows < len second ||
        (hd tl rows)[:len first] != first || (hd tl tl rows)[:len second] != second ||
        hd rows != field(snapshot(), "debug.image=")) {
        raise "incomplete source index: " + string bytes[:size];
    }
}

# EN: Check true and false grouped conditions with actual data fields and an explicit return.
# RU: Проверить истинное и ложное условия с полями и фактическим результатом Return.
checkcondition(engine, filename: string)
{
    # EN/RU: $return == 7, and node.number > 70 && (node.self == node || false).
    returned := " 2472657475726e203d3d2037";
    members := " 6e6f64652e6e756d626572203e20373020262620286e6f64652e73656c66203d3d206e6f6465207c7c2066616c736529";
    command("break-line-if 9" + filename + returned, 1);
    command("break-line-if 9" + filename + " 6e6f64652e6765742829", 0); # node.get() is not a predicate.
    command("break-line-if 6" + filename + members, 1);
    if (field(snapshot(), "debug.point=") == "") {
        raise "conditional source points were not published";
    }
    command("continue 9", 1);
    result := sourcestop(10, 9, "profileProbe");
    if (int field(result, "debug.offset=") <= 0 || checkwatch(result) != engine) {
        raise "return condition fired before its operand was computed";
    }
    (nil, rows) := sys->tokenize(result, "\n");
    for (; rows != nil && hd rows != "debug.watch=f0 - number 2472657475726e 37"; rows = tl rows) {
    }
    if (rows == nil) {
        raise "return operand missing from Watch: " + result;
    }
    command("clear-line 9" + filename, 1);
    command("continue 10", 1);
    sourcestop(11, 6, "");
    command("clear-line 6" + filename, 1);
    command("continue 11", 1);
}

# EN: Stop before the first action, prove restricted I/O and stale-command rejection,
# step to the next action, then resume and verify playback retirement.
# RU: Остановиться до первого действия, проверить ограничения и устаревшие команды,
# сделать шаг и продолжить выполнение до завершения проверки.
init()
{
    sys = load Sys Sys->PATH;
    loadmovie();
    command("break 0", 0);
    command("debug", 1);
    command("break 0", 1);
    command("start", 1);
    first := stopped(1);
    if (field(first, "state=") != "debug" || field(first, "ticks=") != "0" ||
        field(first, "debug.offset=") != "0" || field(first, "debug.frame.0=") == "" ||
        field(first, "profile.enabled=") != "1" || field(first, "profile.sites=") != "0") {
        raise "invalid first stop: " + first;
    }
    if (field(first, "debug.symbols=") != "loaded" || field(first, "debug.line=") != "2" ||
        field(first, "debug.source.hex=") != "d0a1d186d0b5d0bdd0b02e617332") {
        raise "SWD state=" + field(first, "debug.symbols=") + " line=" + field(first, "debug.line=") +
            " source=" + field(first, "debug.source.hex=");
    }
    turns := field(first, "rpc.turns=");
    if (turns != "") {
        if (big turns <= big 0 || big field(first, "rpc.dispatch_ns=") <= big 0 ||
            field(first, "rpc.clients=") != "1" || field(first, "rpc.free_slots=") == "" ||
            field(first, "rpc.pending_io=") == "" ||
            field(first, "NATIVESTYXRPC_NAMED engine=registry ") == "") {
            raise "invalid paused transport profile: " + first;
        }
        sys->print("PASS paired StyxRPC state profile\n");
    }
    checksources();
    if (sys->open(upload, Sys->OWRITE) != nil) {
        raise "upload remained openable during an AVM1 activation";
    }
    command("restart", 0);
    command("clear 0", 1);
    command("continue 2", 0);
    command("step 1", 1);
    second := stopped(2);
    if (field(second, "ticks=") != "0" || int field(second, "debug.offset=") <= 0) {
        raise "single step did not reach the next action: " + second;
    }
    command("continue 1", 0);
    command("break 0 profileProbe", 1);
    # EN/RU: node.number < 0 must skip line three / ложное условие пропускает строку три.
    command("break-line-if 3 d0a1d186d0b5d0bdd0b02e617332 6e6f64652e6e756d626572203c2030", 1);
    command("continue 2", 1);
    engine := checkwatch(stopped(3));
    command("clear 0 profileProbe", 1);
    command("continue 3", 1);
    for (attempt := 0; attempt < 100; ++attempt) {
        current := snapshot();
        if (field(current, "state=") == "running" && int field(current, "ticks=") >= 1) {
            if (!profiled(current)) {
                raise "missing FlashVM live function timing: " + current;
            }
            command("pause", 1);
            break;
        }
        sys->sleep(10);
    }
    if (attempt == 100) {
        raise "player did not resume from the AVM1 stop";
    }

    # EN: Set a line in a paused movie, then step over and into real calls.
    # RU: Поставить точку на паузе, затем пройти через вызов и войти в функцию.
    loadmovie();
    command("debug", 1);
    filename := " d0a1d186d0b5d0bdd0b02e617332";
    workspace := " 2f776f726b73706163652f" + filename[1:]; # The same basename under /workspace.
    command("break-line 1" + workspace, 0);
    command("break-line 3 2", 0);
    # EN: Two offsets on one source line yield one confirmed marker.
    # RU: Два смещения одной строки дают один подтверждённый маркер.
    command("break-line 2" + filename, 1);
    command("break-line 2" + filename, 1);
    point := "debug.point=2 1" + filename;
    marked := snapshot();
    (nil, markers) := sys->tokenize(marked, "\n");
    seen := 0;
    for (; markers != nil; markers = tl markers) {
        if (hd markers == point) {
            ++seen;
        }
    }
    if (seen != 1) {
        raise "expected one marker for two mapped actions: " + marked;
    }
    command("clear-line 2" + filename, 1);
    command("break-line 3" + workspace, 1);
    command("break-line 3" + workspace, 1);
    command("start", 1);
    sourcestop(4, 3, "");
    command("clear-line 3" + filename, 1);
    if (field(snapshot(), "debug.point=") != "") {
        raise "cleared breakpoint still has a confirmed marker";
    }
    command("next-line 3", 0);
    command("next-line 4", 1);
    sourcestop(5, 4, "");
    command("step-line 5", 1);
    if (checkwatch(sourcestop(6, 9, "profileProbe")) != engine) {
        raise "source stepping changed the engine of profileProbe";
    }
    command("finish-line 5", 0);
    command("finish-line 6", 1);
    sourcestop(7, 4, "");
    command("next-line 7", 1);
    sourcestop(8, 5, "");
    # EN: An explicit source point still stops inside a call during Step Over.
    # RU: Явная точка срабатывает внутри вызова даже при шаге через него.
    command("break-line 9" + filename, 1);
    command("next-line 8", 1);
    sourcestop(9, 9, "profileProbe");
    checkcondition(engine, filename);

    loadmovie();
    command("debug", 1);
    # EN: The prior upload owns its slot until the remote fid is retired.
    # RU: Предыдущая загрузка держит слот до освобождения встречного fid.
    pending: ref Sys->FD;
    for (attempt = 0; attempt < 100 && pending == nil; ++attempt) {
        pending = sys->open(upload, Sys->OWRITE);
        if (pending == nil) {
            sys->sleep(10);
        }
    }
    if (pending == nil) {
        raise sys->sprint("open pending upload before stop: %r");
    }
    command("break 0", 1);
    command("start", 1);
    replacement := stopped(12);
    if (!profiled(replacement) || field(snapshot(), "debug.stop=") != "12") {
        raise "profiling changed a stopped activation or discarded process totals";
    }
    command("continue 2", 0);
    prefix := array[] of {byte 0, byte 0, byte 0, byte 1};
    count := sys->write(pending, prefix, len prefix);
    if (count >= 0) {
        raise sys->sprint("preopened upload accepted %d bytes during the stop", count);
    }
    # EN: Retire the paired transport while the replacement movie is stopped.
    # RU: Закрыть транспорт пары пока новый фильм остановлен.
    sys->print("PASS native FlashVM debugger dispatch=%s\n", engine);
}
