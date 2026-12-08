# Copyright (c) 2026 bhgv
# EN: Check both source maps through one mounted player and a real loadMovie.
# RU: Проверить две карты на одном подключении плеера с настоящим loadMovie.
implement Check;
include "sys.m";

Check: module { init: fn(); };
sys: Sys;
state: con "/rpc/.state";

# EN: Write one playback command or fail. / RU: Записать одну команду плеера.
command(text: string)
{
    file := sys->open(state, Sys->OWRITE);
    data := array of byte (text + "\n");
    if (file == nil || sys->write(file, data, len data) != len data) {
        raise sys->sprint("unexpected command result for %s: %r", text);
    }
}

# EN: Upload the main SWF. / RU: Загрузить основной SWF.
upload()
{
    file := sys->open("main.swf", Sys->OREAD);
    dest := sys->open("/rpc/.upload", Sys->OWRITE);
    if (file == nil || dest == nil) {
        raise sys->sprint("open main fixture: %r");
    }
    buffer := array[4096] of byte;
    count := sys->readn(file, buffer, len buffer);
    if (count <= 0 || count == len buffer) {
        raise "invalid main fixture length";
    }
    prefix := array[] of {byte (count >> 24), byte (count >> 16), byte (count >> 8), byte count};
    if (sys->write(dest, prefix, len prefix) != len prefix || sys->write(dest, buffer, count) != count) {
        raise sys->sprint("upload main fixture: %r");
    }
}

# EN: Read a complete bounded test snapshot. / RU: Прочитать снимок тестовой сессии.
read(path: string): string
{
    file := sys->open(path, Sys->OREAD);
    bytes := array[8192] of byte;
    if (file == nil || (count := sys->readn(file, bytes, len bytes)) <= 0 || count == len bytes) {
        raise sys->sprint("read %s: %r", path);
    }
    return string bytes[:count];
}

# EN: Read one state field. / RU: Прочитать одно поле состояния.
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

# EN: Wait for an exact stop token, source label and line.
# RU: Дождаться нужного номера остановки, имени исходника и строки.
stopped(token, path, line: string): string
{
    sample := "";
    for (attempt := 0; attempt < 300; ++attempt) {
        sample = read(state);
        if (field(sample, "debug.state=") == "stopped" && field(sample, "debug.stop=") == token) {
            if (field(sample, "debug.source.hex=") != path || field(sample, "debug.line=") != line) {
                raise "unexpected source position: " + sample;
            }
            return sample;
        }
        sys->sleep(10);
    }
    raise "missing expected source stop: " + sample;
}

# EN: Read a detached movie header while the timeline is stopped.
# RU: Прочитать заголовок снимка ролика на остановке шкалы.
movieheader(): list of string
{
    file := sys->open("/rpc/.debug-movie", Sys->OREAD);
    bytes := array[120] of byte;
    if (file == nil || (count := sys->read(file, bytes, len bytes)) <= 0) {
        raise sys->sprint("read stopped movie: %r");
    }
    end := 0;
    while (end < count && bytes[end] != byte '\n') {
        end++;
    }
    (size, header) := sys->tokenize(string bytes[:end], " ");
    if (size != 8) {
        raise "invalid movie header";
    }
    return header;
}

# EN: Stage the actual loaded movie and verify that the accepted map survives restart.
# RU: Передать уже загруженный ролик и проверить сохранение карты при перезапуске.
lateattach()
{
    command("debug");
    command("start");
    for (i := 0; i < 300 && field(read(state), "movies_loaded=") != "1"; ++i) {
        sys->sleep(10);
    }
    if (field(read(state), "movies_loaded=") != "1") {
        raise "the child movie was not loaded before adding symbols";
    }
    command("pause");
    generation := field(read(state), "debug.image=");
    swf := readbytes("/assets/loaded.swf");
    swd := readbytes("/assets/loaded.swd");
    command("symbols-begin " + generation + " " + string (len swf + len swd));
    command("symbols-bytes " + generation + " 0 " + hex(swf));
    command("symbols-bytes " + generation + " " + string len swf + " " + hex(swd));
    command("symbols-commit " + generation + " " + string len swf);
    if (field(read(state), "debug.image=") == generation) {
        raise "adding late symbols did not update the catalog generation";
    }
    upload();
    command("debug");
}


# EN: Read one fixture's exact bytes. / RU: Прочитать точные байты одного файла.
readbytes(path: string): array of byte
{
    file := sys->open(path, Sys->OREAD);
    bytes := array[640] of byte;
    if (file == nil || (count := sys->readn(file, bytes, len bytes)) <= 0 || count == len bytes) {
        raise "invalid pair bytes";
    }
    return bytes[:count];
}


# EN: Encode one upload fragment. / RU: Закодировать фрагмент загрузки.
hex(bytes: array of byte): string
{
    digits := "0123456789abcdef";
    text := "";
    for (i := 0; i < len bytes; ++i) {
        n := int bytes[i];
        text[len text] = digits[n >> 4];
        text[len text] = digits[n & 15];
    }
    return text;
}


# EN: Set independent points from one catalog and step in both movies.
# RU: Поставить независимые точки из одного каталога и шагнуть в обоих SWF.
init()
{
    sys = load Sys Sys->PATH;
    upload();
    if (sys->open("/attach-late", Sys->OREAD) != nil) {
        lateattach();
    }
    (count, rows) := sys->tokenize(read("/rpc/.debug-sources"), "\n");
    if (count < 5) {
        raise "missing attached files";
    }
    (nil, primary) := sys->tokenize(hd tl rows, " ");
    (nil, imported) := sys->tokenize(hd tl tl rows, " ");
    mainfile := hd primary;
    childfile := hd imported;
    s := "2f2e7377642f";
    if (mainfile != "4d61696e2e6173" || len childfile < len s || childfile[:len s] != s) {
        raise "colliding paths were not disambiguated";
    }
    command("debug");
    command("break-line 1 " + mainfile);
    command("break-line 1 " + childfile);
    command("start");
    stopped("1", mainfile, "1");
    header := movieheader();
    if (hd tl header != "1") {
        raise "movie snapshot lost the stop token";
    }
    view := sys->open("/rpc/.debug-movie", Sys->OWRITE);
    bytes := array of byte ("scene " + hd header + " 1 1 0");
    if (view == nil || sys->write(view, bytes, len bytes) != len bytes) {
        raise "movie view command failed";
    }
    changed := movieheader();
    if (hd tl tl changed != "1" || hd tl changed != "1") {
        raise "movie view command moved the stop or lost its acknowledgement";
    }
    command("step-line 1");
    stopped("2", mainfile, "2");
    command("continue 2");
    stopped("3", childfile, "1");
    command("step-line 3");
    sample := stopped("4", childfile, "2");
    (nil, frame) := sys->tokenize(field(sample, "debug.frame.0="), " ");
    sys->print("PASS main and loaded SWD dispatch=%s\n", hd tl frame);
}
