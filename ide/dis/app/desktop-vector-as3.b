# Copyright (c) 2026 bhgv
# EN: Compile frame scripts and control methods for a frozen SWF 9 scene.
# RU: Компилировать скрипты кадров и методы управления неизменяемой сценой SWF 9.


# EN: Split generated sprite bindings and exact UTF-8 bodies from a frozen SWF 9 plan.
# RU: Разделить сгенерированные привязки спрайтов и точные тела UTF-8 из плана SWF 9.
compileas3scene(sys: Sys, native: Fircompiler, plan: string, debug: int): (array of byte, array of byte, string)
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
                return (nil, nil, "Invalid document timeline in the SWF 9 plan.");
            }
            markers = hd words;
            sources = hd tl words;
            continue;
        }
        if (len line > 2 && line[:2] == "Y ") {
            (fields, words) := sys->tokenize(line, " ");
            if (fields != 4 && fields != 6) {
                return (nil, nil, "Invalid MovieClip definition in the SWF 9 plan.");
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
                    return (nil, nil, "Invalid AS3 timeline source in " + name + ".");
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
        return (nil, nil, "Invalid AS3 source on the document timeline.");
    }
    authored += frames;
    root += methods + " } }";
    inputs[count++] = ("/project/VectorScene.swlp", array of byte layout);
    profile := 0;
    if (debug) {
        if (!authored) {
            return (nil, nil, "The scene has no AS3 frame source to debug.");
        }
        profile = Fircompiler->DebugScene;
    }
    (status, movie, symbols, diagnostic, nil, line, nil, nil, path, note) :=
        native->compileproject(0, profile, array of byte root, "/project/VectorScene.as3", inputs[:count]);
    if (status != Fircompiler->Ok) {
        if (note != "") {
            diagnostic = note;
        }
        return (nil, nil, path + " line " + string line + " " + diagnostic);
    }
    return (movie, symbols, "");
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
