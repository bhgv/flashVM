# Copyright (c) 2026 bhgv
# EN: Serve portable frame compilation on a private executable-node request.
# RU: Компилировать действия кадра по отдельному запросу исполняемого узла.

FrameCompilePath: con "/ide-compile-frame"; # Execute-only service in the desktop session.
FrameCompileVersion: con 1;                 # Counted raw source bytes.
FrameCompileAS1: con '1';                  # Hex AS1 source for AVM1 actions.
FrameCheckAS3: con '3';                     # Hex AS3 source for validation in MovieClip scope.
FrameCompileHex: con 'H';                   # ASCII hex source followed by newline.
FrameCompileDebug: con 'D';                 # Decimal debug unit, newline, hex source, newline.
FrameDebugUnits: con 4095;                   # Numeric source labels of the debugger.
FrameCompileCapacity: con Fircompiler->MaxFrameActions+1; # Request/reply capacity including result byte.
FrameSourceLimit: con Fircompiler->MaxFrameSource;         # Source bytes before padding.
FrameCompileHeader: con 3;                   # Version followed by a big-endian source length.
FrameCompileResize: con 2;                   # Reply status carrying the required capacity.
FrameCacheSize: con 16;                      # Successful immutable source/reply pairs per desktop.

FrameCompile: adt
{
    source: array of byte; # Owned exact source, independent of the padded request.
    reply: array of byte;  # Owned successful AVM1 reply, never modified.
};


# EN: Select a cached reply by exact bytes, without Unicode normalization.
# RU: Найти сохранённый ответ по точным байтам без нормализации Unicode.
framecached(cache: array of FrameCompile, source: array of byte): array of byte
{
    for (index := 0; index < len cache; ++index) {
        prior := cache[index].source;
        if (len prior != len source) {
            continue;
        }
        for (at := 0; at < len source && prior[at] == source[at]; ++at) {
        }
        if (at == len source) {
            return cache[index].reply;
        }
    }
    return nil;
}


# EN: Format a failure as status byte, big-endian line (0 if unknown) and UTF-8.
# RU: Выдать отказ как байт статуса, номер строки (0 если неизвестен) и UTF-8.
framecompileerror(line: int, message: string): array of byte
{
    prefix := array[] of {byte 1, byte (line >> 8), byte line};
    text := array of byte message;
    result := array[len prefix + len text] of byte;
    result[0:] = prefix;
    result[len prefix:] = text;
    return result;
}


# EN: Convert one lowercase hex digit from a checked scene snapshot to its
# value, or return -1. This preserves UTF-8 bytes without interpreting them.
# RU: Преобразовать одну строчную hex-цифру из снимка в число либо вернуть -1.
# Байты UTF-8 при этом не интерпретируются.
framenibble(digit: int): int
{
    if (digit >= '0' && digit <= '9') {
        return digit - '0';
    }
    if (digit >= 'a' && digit <= 'f') {
        return digit - 'a' + 10;
    }
    return -1;
}


# EN: Decode the newline-terminated hex body at start. Ignore request padding
# after the terminator. Return owned exact source bytes or nil on malformed input.
# RU: Декодировать hex со start до перевода строки, игнорируя заполнение запроса
# после разделителя. Вернуть собственные байты либо nil при ошибке формата.
framehexsource(input: array of byte, start: int): array of byte
{
    for (end := start; end < len input && end <= 2 * FrameSourceLimit + start &&
        input[end] != byte '\n'; ++end) {
    }
    length := end - start;
    if (end == len input || input[end] != byte '\n' ||
        length < 2 || length > 2 * FrameSourceLimit || length % 2 != 0) {
        return nil;
    }
    result := array[length / 2] of byte;
    for (at := 0; at < len result; ++at) {
        high := framenibble(int input[start + 2 * at]);
        low := framenibble(int input[start + 1 + 2 * at]);
        if (high < 0 || low < 0) {
            return nil;
        }
        result[at] = byte ((high << 4) | low);
    }
    return result;
}


# EN: Parse a short decimal source ID. Return its value and the start of the hex body.
# RU: Прочитать короткий десятичный номер исходника. Вернуть номер и начало hex.
framedebugunit(input: array of byte): (int, int)
{
    unit := 0;
    for (offset := 1; offset < len input && offset <= 5 && unit <= FrameDebugUnits; ++offset) {
        digit := int input[offset];
        if (digit == '\n') {
            return (unit, offset + 1);
        }
        if (digit < '0' || digit > '9') {
            break;
        }
        unit = 10 * unit + digit - '0';
    }
    return (0, 0);
}


# EN: Check a clip method body in MovieClip scope using the native AS3 compiler.
# RU: Проверить тело метода в области MovieClip штатным компилятором AS3.
checkas3clipsource(native: Fircompiler, source: array of byte): array of byte
{
    (line, nil, nil, diagnostic) := as3clipdiagnostic(native, source);
    if (diagnostic != "") {
        return framecompileerror(line, diagnostic);
    }
    return array[] of {byte 0, byte 0}; # Typed check success without returning a movie.
}


# EN: Convert diagnostic locations in the generated method back to the original draft.
# RU: Перевести позиции диагностики сгенерированного метода в координаты черновика.
as3clipdiagnostic(native: Fircompiler, source: array of byte): (int, int, int, string)
{
    prefix := "package { import flash.display.MovieClip; public class ClipScript extends MovieClip { " +
        "public function ClipScript() { super(); } public function script():void {\n";
    wrapped := prefix + string source + "\n} } }";
    (status, nil, nil, diagnostic, nil, line, offset, length, nil, note) :=
        native->compile(Fircompiler->AS3, Fircompiler->Swf9, 0, array of byte wrapped, "");
    if (status == Fircompiler->Ok) {
        return (0, -1, 0, "");
    }
    if (note != "") {
        diagnostic = note;
    }
    offset -= len prefix; # ASCII prefix has exactly len prefix bytes / префикс ASCII.
    if (offset >= 0) {
        if (offset > len source) {
            offset = len source;
            length = 0;
        } else if (length > len source - offset) {
            length = len source - offset;
        }
    } else {
        offset = -1;
    }
    return (line - (line > 0), offset, length, diagnostic);
}


# EN: Compile an exact source prefix from immutable request bytes. A success
# byte precedes one checked AVM1 block. No project files or timelines are touched.
# RU: Скомпилировать точный префикс исходника из неизменного запроса. За байтом
# успеха следует проверенный AVM1. Файлы проекта и таймлайн не изменяются.
compileframe(native: Fircompiler, input: array of byte, cache: array of FrameCompile, slot: int): (array of byte, int)
{
    if (len input < FrameCompileHeader || len input > FrameCompileCapacity) {
        return (framecompileerror(0, "Invalid frame compiler request"), slot);
    }
    source: array of byte;
    unit := 0;
    language := Fircompiler->AS2;
    case int input[0] {
    FrameCompileVersion =>
        count := (int input[1] << 8) | int input[2];
        if (count < 1 || count > FrameSourceLimit || count > len input - FrameCompileHeader) {
            return (framecompileerror(0, "Frame source must contain 1 to 8192 bytes"), slot);
        }
        source = input[FrameCompileHeader:FrameCompileHeader+count];
    FrameCompileHex or FrameCompileAS1 or FrameCheckAS3 =>
        if (input[0] == byte FrameCompileAS1) {
            language = Fircompiler->AS1;
        } else if (input[0] == byte FrameCheckAS3) {
            language = Fircompiler->AS3;
        }
        source = framehexsource(input, 1);
        if (source == nil) {
            return (framecompileerror(0, "Invalid hex frame source"), slot);
        }
    FrameCompileDebug =>
        start: int;
        (unit, start) = framedebugunit(input);
        if (unit <= 0 || start >= len input) {
            return (framecompileerror(0, "Invalid debugger source unit"), slot);
        }
        source = framehexsource(input, start);
        if (source == nil) {
            return (framecompileerror(0, "Invalid debugger frame source"), slot);
        }
    * =>
        return (framecompileerror(0, "Invalid frame compiler request"), slot);
    }
    if (native == nil) {
        return (framecompileerror(0, "Frame compiler is unavailable"), slot);
    }
    target := Fircompiler->Actions;
    path := "";
    if (unit) {
        target = Fircompiler->DebugActions;
        path = string unit;
    } else if (language == Fircompiler->AS2) {
        cached := framecached(cache, source);
        if (cached != nil) {
            return (cached, slot);
        }
    }
    if (language == Fircompiler->AS3) {
        return (checkas3clipsource(native, source), slot);
    }
    (status, actions, nil, diagnostic, nil, line, nil, nil, nil, note) :=
        native->compile(language, target, 0, source, path);
    if (status != Fircompiler->Ok) {
        if (note != "") {
            diagnostic = note;
        }
        return (framecompileerror(line, diagnostic), slot);
    }
    if (len actions < 1 || len actions >= FrameCompileCapacity) {
        return (framecompileerror(0, "Compiled frame action exceeds the reply limit"), slot);
    }
    reply := array[len actions+1] of byte;
    reply[0] = byte 0;
    reply[1:] = actions;
    if (unit || language != Fircompiler->AS2) {
        return (reply, slot);
    }
    copy := array[len source] of byte;
    copy[0:] = source;
    cache[slot] = FrameCompile(copy, reply);
    return (reply, (slot + 1) % len cache);
}


# EN: Own the node and compiler in a separate Dis resident. The owner returns
# a startup PID, then each approved request receives its own fid-scoped reply.
# RU: Владеть узлом и компилятором в отдельном потоке Dis. Сначала вернуть PID,
# затем отвечать на каждый принятый запрос отдельно по его fid.
serveframecompiler(control: Processctl, ready: chan of int)
{
    sys := load Sys Sys->PATH;
    (available, nil) := sys->stat("/.execctl");
    exec := load Styxexec Styxexec->PATH;
    if (available < 0 || exec == nil) {
        ready <-= 0;
        return;
    }
    Node: import exec;
    native := load Fircompiler Fircompiler->PATH;
    exec->init();
    node: ref Node;
    {
        node = exec->publish(FrameCompilePath);
    } exception {
        * => ready <-= 0; return;
    }
    ready <-= control->pid();
    cache := array[FrameCacheSize] of FrameCompile;
    slot := 0;
    for (;;) {
        request := node.recv();
        if (request == nil) {
            return;
        }
        capacity := len request.bytes;
        if (capacity < FrameCompileHeader || capacity > FrameCompileCapacity) {
            node.refuse(request);
        } else {
            (reply, next) := compileframe(native, request.bytes, cache, slot);
            slot = next;
            size := len reply;
            if (size > capacity) {
                reply = array[] of {byte FrameCompileResize, byte (size >> 8), byte size};
            }
            node.reply(request, reply);
        }
    }
}


# EN: Report readiness of the independent provider or zero on startup failure.
# RU: Вернуть PID готового независимого сервиса либо ноль при ошибке запуска.
startframecompiler(control: Processctl): int
{
    ready := chan of int;
    spawn serveframecompiler(control, ready);
    return <-ready;
}
