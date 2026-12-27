# Copyright (c) 2026 bhgv
# EN: Compile frame scripts and control methods for a frozen SWF 9 scene.
# RU: Компилировать скрипты кадров и методы управления неизменяемой сценой SWF 9.


# EN: Split generated sprite bindings and exact UTF-8 bodies from a frozen SWF 9 plan.
# RU: Разделить сгенерированные привязки спрайтов и точные тела UTF-8 из плана SWF 9.
SceneBuildLocation: adt {
    clip, frame: int;       # Authored timeline and frame / авторский таймлайн и кадр.
    source: string;        # Exact compiled draft / точный черновик сборки.
    line, offset, span: int; # Source-local coordinates / координаты в исходнике.
};

compileas3scene(sys: Sys, native: Fircompiler, plan: string, debug: int): (array of byte, array of byte, string, ref SceneBuildLocation)
{
    (unused, lines) := sys->tokenize(plan, "\n");
    classes := 0;
    for (pending := lines; pending != nil; pending = tl pending) {
        row := hd pending;
        if (len row > 2 && row[:2] == "Y ") {
            classes++;
        }
    }
    inputs := array[classes+1] of (string, array of byte);
    count := 0;
    root := "package { import flash.display.MovieClip; public final class VectorScene extends MovieClip {\n";
    layout := "";
    markers := "~";
    sources := "~";
    authored := 0;
    for (; lines != nil; lines = tl lines) {
        line := hd lines;
        if (len line > 2 && line[:2] == "Z ") {
            (fields, words) := sys->tokenize(line[2:], " ");
            if (fields != 2) {
                return (nil, nil, "Invalid document timeline in the SWF 9 plan.", nil);
            }
            markers = hd words;
            sources = hd tl words;
            continue;
        }
        if (len line > 2 && line[:2] == "Y ") {
            (fields, words) := sys->tokenize(line, " ");
            if (fields != 4 && fields != 6) {
                return (nil, nil, "Invalid MovieClip definition in the SWF 9 plan.", nil);
            }
            name := hd tl words;
            code := hd tl tl words;
            methods := "";
            if (fields == 6) {
                methods = as3buttoncontrol(name, int hd tl tl tl tl words, int hd tl tl tl tl tl words);
            } else {
                frames: int;
                (methods, frames) = as3framecontrol(sys, name, hd tl tl tl words, code);
                if (methods == "") {
                    return (nil, nil, "Invalid AS3 timeline source in " + name + ".", nil);
                }
                authored += frames;
            }
            wrapped := "package { import flash.display.MovieClip; import flash.events.MouseEvent;" +
                " public final class " + name + " extends MovieClip { " + methods + " } }";
            inputs[count++] = ("/project/" + name + ".as3", array of byte wrapped);
            root += "private var type" + string count + ":" + name + ";\n";
            line = "Y " + name;
        }
        layout += line + "\n";
    }
    (methods, frames) := as3framecontrol(sys, "VectorScene", markers, sources);
    if (methods == "") {
        return (nil, nil, "Invalid AS3 source on the document timeline.", nil);
    }
    authored += frames;
    root += methods + " } }";
    inputs[count++] = ("/project/VectorScene.swlp", array of byte layout);
    profile := 0;
    if (debug) {
        if (!authored) {
            return (nil, nil, "The scene has no AS3 frame source to debug.", nil);
        }
        profile = Fircompiler->DebugScene;
    }
    (status, movie, symbols, diagnostic, nil, line, offset, span, path, note) :=
        native->compileproject(0, profile, array of byte root, "/project/VectorScene.as3", inputs[:count]);
    if (status != Fircompiler->Ok) {
        if (note != "") {
            diagnostic = note;
        }
        generated := array of byte root;
        clip := 0;
        if (path != "/project/VectorScene.as3") {
            generated = nil;
            for (p := 0; p < count - 1; p++) {
                (name, body) := inputs[p];
                if (name == path) {
                    clip = vectorclassclip(name);
                    if (clip > 0) {
                        generated = body;
                    }
                    break;
                }
            }
        }
        location := as3scenelocation(sys, generated, clip, line, offset, span);
        if (location == nil && path == "") {
            # EN/RU: Some syntax failures contain only an anonymous parser location.
            # Некоторые синтаксические ошибки содержат позицию без имени исходника.
            line = as3syntaxline(diagnostic);
            location = confirmscenesyntax(sys, native, array of byte root, 0, line);
            for (p := 0; p < count - 1 && line > 0; p++) {
                (name, body) := inputs[p];
                clip = vectorclassclip(name);
                if (clip > 0) {
                    confirmed := confirmscenesyntax(sys, native, body, clip, line);
                    if (confirmed != nil) {
                        if (location != nil) {
                            location = nil;
                            break;
                        }
                        location = confirmed;
                    }
                }
            }
        }
        if (location != nil) {
            diagnostic = "Frame " + string location.frame + ", line " + string location.line + " " + diagnostic;
        } else if (path != "") {
            diagnostic = path + " line " + string line + " " + diagnostic;
        }
        return (nil, nil, diagnostic, location);
    }
    return (movie, symbols, "", nil);
}


# EN: Register one callback for each authored script or stop. A frame's
# wrapper calls stop after its script, including after an explicit return.
# RU: Зарегистрировать по обработчику на скрипт или остановку. Обёртка
# останавливает кадр после скрипта, в том числе после явного return.
as3framecontrol(sys: Sys, name, markers, sources: string): (string, int)
{
    constructor := "public function " + name + "() { super();";
    methods := "";
    stops := array[121] of {* => 0};
    count := 0;
    previous := 0;
    if (markers != "~") {
        (unused, frames) := sys->tokenize(markers, ",");
        for (; frames != nil; frames = tl frames) {
            frame := int hd frames;
            if (frame < 1 || frame >= len stops) {
                return ("", 0);
            }
            stops[frame] = 1;
        }
    }
    if (sources != "~") {
        (unused, frames) := sys->tokenize(sources, ",");
        for (; frames != nil; frames = tl frames) {
            (fields, words) := sys->tokenize(hd frames, ":");
            if (fields != 2) {
                return ("", 0);
            }
            frame := int hd words;
            if (frame <= previous || frame >= len stops) {
                return ("", 0);
            }
            previous = frame;
            bytes := framehexsource(array of byte (hd tl words + "\n"), 0);
            if (bytes == nil) {
                return ("", 0);
            }
            script := "script" + string frame;
            method := script;
            # EN/RU: A counted comment bounds authored text / комментарий задаёт точный размер кода.
            methods += " private function " + script + "():void {\n// @fvm-frame " +
                string frame + " " + string len bytes + "\n" + string bytes + "\n}";
            if (stops[frame]) {
                method = "first" + string frame;
                methods += " private function " + method + "():void { this." + script + "(); this.stop(); }";
                stops[frame] = 0;
            }
            constructor += " this.addFrameScript(" + string (frame-1) + ", this." + method + ");";
            count++;
        }
    }
    halt := 0;
    for (frame := 1; frame < len stops; frame++) {
        if (stops[frame]) {
            constructor += " this.addFrameScript(" + string (frame-1) + ", this.halt);";
            halt = 1;
        }
    }
    if (halt) {
        methods += " private function halt():void { this.stop(); }";
    }
    return (constructor + " }" + methods, count);
}


# EN: Read only compiler-generated frame headers. Jump over counted bodies, so a comment
# in an authored script cannot be mistaken for another source unit.
# RU: Читать только заголовки кадров сборщика. Пропускать тела по длине, чтобы
# комментарий в черновике не мог быть принят за следующую единицу исходника.
as3scenelocation(sys: Sys, generated: array of byte, clip, line, offset, span: int): ref SceneBuildLocation
{
    marker := array of byte "// @fvm-frame ";
    row := 1;
    for (first := 0; first < len generated; ) {
        end := first;
        while (end < len generated && generated[end] != byte '\n') {
            end++;
        }
        if (end-first > len marker && string generated[first:first+len marker] == string marker) {
            (count, parts) := sys->tokenize(string generated[first+len marker:end], " ");
            if (count != 2 || end == len generated) {
                return nil;
            }
            frame := int hd parts;
            size := int hd tl parts;
            first = end + 1;
            if (frame < 1 || size < 1 || size > len generated - first) {
                return nil;
            }
            end = first + size;
            bodyline := row + 1;
            localrow := 1;
            for (at := first; at <= end; at++) {
                if (at == end || generated[at] == byte '\n') {
                    if (bodyline == line) {
                        localoffset := -1;
                        if (offset >= first && offset <= end && span >= 0 && span <= end-offset) {
                            localoffset = offset-first;
                        }
                        return ref SceneBuildLocation(clip, frame, string generated[first:end], localrow, localoffset, span);
                    }
                    bodyline++;
                    localrow++;
                }
            }
            row = bodyline - 1;
            first = end;
            continue;
        }
        first = end + 1;
        row++;
    }
    return nil;
}


# EN: Only names assigned by the SWL scene planner address authored clips.
# RU: Авторские клипы адресуются только именами, выданными планировщиком SWL.
vectorclassclip(name: string): int
{
    if (len name > 23 && name[:19] == "/project/VectorClip" && name[len name-4:] == ".as3") {
        return int name[19:len name-4];
    }
    return 0;
}


# EN: Read the anonymous syntax record written by the parser, when present.
# RU: Разобрать синтаксическую ошибку парсера без имени исходника.
as3syntaxline(diagnostic: string): int
{
    if (len diagnostic < 10 || diagnostic[:7] != "source:") {
        return 0;
    }
    (row, tail) := tabsplit(diagnostic[7:], ':');
    if (tail == "" || int row <= 0 || row != string int row) {
        return 0;
    }
    (nil, tail) = tabsplit(tail, ' ');
    if (len tail > 9 && tail[:9] == " syntax E") {
        return int row;
    }
    return 0;
}


# EN: Independently confirm a candidate script before marking an anonymous error.
# RU: Независимо подтвердить скрипт перед отметкой ошибки без имени исходника.
confirmscenesyntax(sys: Sys, native: Fircompiler, generated: array of byte, clip, line: int): ref SceneBuildLocation
{
    if (line <= 0) {
        return nil;
    }
    location := as3scenelocation(sys, generated, clip, line, -1, 0);
    if (location == nil) {
        return nil;
    }
    (row, offset, span, diagnostic) := as3clipdiagnostic(native, array of byte location.source);
    if (row != location.line || as3syntaxline(diagnostic) <= 0) {
        return nil;
    }
    location.offset = offset;
    location.span = span;
    return location;
}
