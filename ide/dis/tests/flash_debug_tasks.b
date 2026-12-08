# Copyright (c) 2026 bhgv
# EN: Exercise selected FlashVM worker stops through ordinary .state files.
# RU: Проверить остановки выбранных задач через обычные файлы .state.
implement Check;
include "sys.m";

Check: module { init: fn(); };
sys: Sys;
state: con "/rpc/.state";

# EN: Submit one complete command through its own fid.
# RU: Передать целую команду через отдельный fid.
command(text: string, accepted: int)
{
    file := sys->open(state, Sys->OWRITE);
    data := array of byte (text + "\n");
    if (file == nil || (sys->write(file, data, len data) == len data) != accepted) {
        raise sys->sprint("unexpected task command result for %s: %r", text);
    }
}


# EN: Read a detached status sample, including the selected task.
# RU: Прочитать независимый снимок с выбранной задачей.
snapshot(): string
{
    file := sys->open(state, Sys->OREAD);
    bytes := array[4096] of byte;
    if (file == nil || (size := sys->readn(file, bytes, len bytes)) <= 0) {
        raise sys->sprint("read FlashVM task state: %r");
    }
    return string bytes[:size];
}


# EN: Retrieve one complete field.
# RU: Получить значение целого поля.
field(sample, key: string): string
{
    (nil, rows) := sys->tokenize(sample, "\n");
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        if (len row >= len key && row[:len key] == key) {
            return row[len key:];
        }
    }
    return "";
}


# EN: Await a published stop in the exact worker.
# RU: Дождаться опубликованной остановки именно нужной задачи.
stopped(id, stop: string): string
{
    sample := "";
    for (attempt := 0; attempt < 150; ++attempt) {
        sample = snapshot();
        if (field(sample, "debug.target=") == id && field(sample, "debug.stop=") == stop &&
            field(sample, "debug.state=") == "stopped") {
            return sample;
        }
        sys->sleep(10);
    }
    raise "missing expected worker stop: " + sample;
}


# EN: Load the fixture from the local VFS before attaching to the paused timeline.
# RU: Загрузить тестовый ролик из VFS перед подключением к шкале.
upload()
{
    source := sys->open("tasks.swf", Sys->OREAD);
    dest := sys->open("/rpc/.upload", Sys->OWRITE);
    if (source == nil || dest == nil) {
        raise sys->sprint("open task fixture: %r");
    }
    (status, info) := sys->fstat(source);
    if (status < 0 || info.length <= big 0 || info.length > big 16384) {
        raise "invalid task fixture size";
    }
    size := int info.length;
    prefix := array[] of {byte (size >> 24), byte (size >> 16), byte (size >> 8), byte size};
    bytes := array[size] of byte;
    if (sys->readn(source, bytes, size) != size || sys->write(dest, prefix, len prefix) != len prefix) {
        raise sys->sprint("start task fixture upload: %r");
    }
    for (at := 0; at < size;) {
        sent := sys->write(dest, bytes[at:], size - at);
        if (sent <= 0) {
            raise sys->sprint("continue task fixture upload: %r");
        }
        at += sent;
    }
}


# EN: Set a conditional point on live workers and take a mapped line step.
# RU: Поставить условную точку на исполняющихся потоках и шагнуть по исходнику.
mappedworkers()
{
    # EN: Match only worker-a when its loop has already executed at least four times.
    # RU: Останавливать только worker-a, когда цикл выполнился хотя бы четыре раза.
    pathhex := "7461736b732e6173";
    title := "mapped AS task breakpoint";
    (exists, nil) := sys->stat("distinct-module");
    if (exists == 0) {
        pathhex = "6f746865722e6173";
        title = "exact source for identical AS task bodies";
    }
    command("break-line-if 9 " + pathhex +
        " 776f726b65724c6162656c203d3d2027776f726b65722d612720262620636f756e74203e3d2034", 1);
    selected := "";
    for (attempt := 0; attempt < 150 && selected == ""; ++attempt) {
        (nil, rows) := sys->tokenize(snapshot(), "\n");
        if (member("debug.task=1 s", rows) && member("debug.task=2 r", rows)) {
            selected = "1";
        } else if (member("debug.task=2 s", rows) && member("debug.task=1 r", rows)) {
            selected = "2";
        } else {
            sys->sleep(10);
        }
    }
    if (selected == "") {
        raise "no independent conditional worker stop: " + snapshot();
    }
    command("task " + selected, 1);
    first := stopped(selected, "1");
    if (field(first, "debug.line=") != "9" || field(first, "debug.source.hex=") != pathhex ||
        workerlabel(first) != "worker-a") {
        raise "incorrect conditional worker stop: " + first;
    }
    command("clear-line 9 " + pathhex, 1);
    command("step-line 1", 1);
    stepped := stopped(selected, "2");
    if (field(stepped, "debug.line=") != "8" || field(stepped, "debug.source.hex=") != pathhex) {
        raise "worker source step did not advance to the loop test: " + stepped;
    }
    (nil, frame) := sys->tokenize(field(stepped, "debug.frame.0="), " ");
    sys->print("PASS %s dispatch=%s\n", title, hd tl frame);
}


# EN: Wait for copied states of all three owners after a collective command.
# RU: Дождаться копий состояний всех трёх владельцев после общей команды.
groupstate(state: string)
{
    sample := "";
    for (i := 0; i < 200; ++i) {
        sample = snapshot();
        (nil, rows) := sys->tokenize(sample, "\n");
        if (member("debug.task=0 " + state, rows) && member("debug.task=1 " + state, rows) &&
            member("debug.task=2 " + state, rows)) {
            return;
        }
        sys->sleep(10);
    }
    raise "incomplete group debugger transition: " + sample;
}


# EN: Verify independent stops, token ownership and continued timeline ticks.
# RU: Проверить независимость остановок, номера и продолжающие идти такты шкалы.
init()
{
    sys = load Sys Sys->PATH;
    upload();
    command("debug", 1);
    command("start", 1);
    sample := "";
    for (at := 0; at < 150; ++at) {
        sample = snapshot();
        (nil, rows) := sys->tokenize(sample, "\n");
        if (member("debug.task=1 r", rows) && member("debug.task=2 r", rows)) {
            break;
        }
        sys->sleep(10);
    }
    if (at == 150) {
        raise "workers did not register: " + sample;
    }
    if (field(sample, "debug.symbols=") == "loaded") {
        mappedworkers();
        return;
    }
    command("task 99", 0);
    command("task 1", 1);
    command("interrupt-task 2", 0);
    command("interrupt-task 1", 1);
    first := stopped("1", "1");
    (count, frame) := sys->tokenize(field(first, "debug.frame.0="), " ");
    if (count < 2 || field(first, "debug.watch=") == "") {
        raise "worker frame or Watch is missing: " + first;
    }
    label := workerlabel(first);
    workerpage(first, "1", "1", label);
    engine := hd tl frame;
    sys->sleep(100);
    if (int field(stopped("1", "1"), "ticks=") <= int field(first, "ticks=")) {
        raise "stopping a worker also stopped the timeline";
    }
    command("step 1", 1);
    stopped("1", "2");
    command("task 2", 1);
    command("continue 2", 0);
    command("interrupt-task 2", 1);
    second := stopped("2", "3");
    if (label == workerlabel(second)) {
        raise "two workers published the same activation: " + second;
    }
    workerpage(second, "2", "3", workerlabel(second));
    command("task 1", 1);
    stopped("1", "2");
    command("continue 3", 0);
    command("next 2", 1);
    stopped("1", "4");
    command("continue 4", 1);
    command("task 0", 1);
    if (field(snapshot(), "debug.target=") != "0") {
        raise "the timeline did not regain selection";
    }
    command("task 2", 1);
    stopped("2", "3");
    command("pause-all", 1);
    groupstate("s");
    if (field(snapshot(), "debug.target=") != "2") {
        raise "group pause changed the selected worker";
    }
    command("continue-all", 1);
    groupstate("r");
    # Leave all three owners stopped when the test client disconnects.
    command("pause-all", 1);
    groupstate("s");
    sys->print("PASS independent AS task debugging dispatch=%s\n", engine);
}


# EN: Ask the selected held worker for its own object and reject a foreign task with the same token.
# RU: Запросить собственный объект выбранного потока и отклонить чужой поток с тем же номером.
workerpage(sample, id, stop, label: string)
{
    (nil, rows) := sys->tokenize(sample, "\n");
    object := "";
    for (; rows != nil; rows = tl rows) {
        (count, columns) := sys->tokenize(hd rows, " ");
        if (count == 5 && hd columns == "debug.watch=f0" && hd tl tl tl columns == "76616c756573") {
            object = (hd tl columns)[1:];
        }
    }
    if (object == "") {
        raise "missing worker object: " + sample;
    }
    command("watch-page 0 " + stop + " " + object + " 0", 0);
    command("watch-page " + id + " " + stop + " " + object + " 0", 1);
    expected := "776f726b65722d61";
    if (label == "worker-b") {
        expected = "776f726b65722d62";
    }
    (nil, cells) := sys->tokenize(field(snapshot(), "debug.watch.page="), " \t;");
    if (!member(expected, cells)) {
        raise "wrong worker's own fields: " + label;
    }
}


# EN: Require one worker's own argument in the copied Watch data.
# RU: Проверить собственный аргумент задачи в копии Watch.
workerlabel(sample: string): string
{
    (nil, fields) := sys->tokenize(sample, " \n");
    if (member("776f726b65722d61", fields)) {
        return "worker-a";
    }
    if (member("776f726b65722d62", fields)) {
        return "worker-b";
    }
    raise "missing copied worker argument: " + sample;
}


# EN: Check one complete status row.
# RU: Проверить одну целую строку состояния.
member(value: string, rows: list of string): int
{
    for (; rows != nil; rows = tl rows) {
        if (hd rows == value) {
            return 1;
        }
    }
    return 0;
}
