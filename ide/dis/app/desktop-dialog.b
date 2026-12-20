# Copyright (c) 2026 bhgv
# EN: Resolve desktop modal input, file selection and dirty close prompts.
# RU: Обрабатывать модальный ввод, выбор файлов и запрос закрытия с несохранёнными правками.


# EN: Route event to desktop's current dialog. Return one if the dialog handled or held the event.
# Filesystem and pane requests can block while the dialog owns input.
# RU: Передать event открытому диалогу desktop. Вернуть единицу, если диалог принял или задержал событие.
# Файловые запросы и обмен с окном могут ждать, пока диалог владеет вводом.
handledesktopdialog(desktop: ref DesktopState, event: ref Uibridge->Message): int
{
    codec := desktop.codec;
    panes := desktop.panes;
    desk := desktop.desk;
    windows := desktop.windows;

    if (desktop.closing != 0) {
        # Only explicit close/cancel controls may resolve this decision.
        # No keyboard edit, focus switch or new file may alter its target.
        if (event.kind == codec->Key && event.flags == 1 && event.code == 27) {
            desktop.closing = 0;
            desktop.request.operation = desk->Tool;
            desktop.request.window = 0;
            desktop.view = deskcall(desktop.layout, desktop.request);
            return 1;
        }
        # EN: Match the pinned confirmation card consumed by the layout owner.
        # RU: Сверить координаты закреплённого диалога владельца компоновки.
        left := desktop.width - desk->ConfirmInset;
        if (left < 84) {
            left = 84;
        }
        if (event.kind != codec->Request || event.code != desk->PointerEvent ||
            event.first < left + 8 || event.first >= desktop.width - Idetools->RightWidth - 16 ||
            event.second < desk->ConfirmButtonY ||
            event.second >= desk->ConfirmButtonY + desk->ConfirmButtonHeight) {
            return 1;
        }
    }
    if (desktop.modal != 0) {
        if (((desktop.modal >= desk->BoundsModal && desktop.modal <= desk->ImageImportModal) ||
            desktop.modal == desk->AppearanceModal || desktop.modal == desk->LayerNameModal ||
            desktop.modal == desk->SceneExportModal) &&
            handlevectorfield(desktop, event)) {
            return 1;
        }
        directsearch := 0;
        # EN/RU: Validate the complete edit once, on Enter / Проверить всё поле один раз при Enter.
        if (desktop.paired && event.kind == codec->Request && event.code == desk->FieldValue) {
            ticket := desktop.view.ticket;
            choosing := desktop.modal == desk->OpenFile || desktop.modal == desk->SaveFile;
            directsearch = event.first == 1 && (desktop.modal == Idetools->Find || desktop.modal == Idetools->Replace);
            if (choosing) {
                ticket = desktop.fileticket;
            }
            if (event.flags != ticket || (event.first != 0 && !directsearch) || event.second != 0) {
                return 1;
            }
            if (desktop.fields->set(desktop.field, event.text, 0) != desktop.fields->Ok) {
                if (choosing) {
                    send(codec, desktop.output, desk->FileFieldRefused, desktop.fileticket, 0, 0,
                        "Invalid workspace path.");
                } else if (directsearch) {
                    send(codec, desktop.output, desk->SearchField, ticket, 0, 1, "Enter up to 256 single-line characters.");
                }
                return 1;
            }
            event = ref Uibridge->Message(codec->Key, 0, 13, 1, 0, 0, "");
        }
        if (event.kind == codec->Key && event.flags == 1 && event.code == 27) {
            desktop.modal = 0;
            desktop.request.operation = desk->Tool;
            desktop.request.window = 0;
            desktop.view = deskcall(desktop.layout, desktop.request);
        } else if (event.kind == codec->Key && event.flags == 1 && event.code == 13) {
            if (desktop.modal == Idetools->Find || desktop.modal == Idetools->Replace) {
                if (desktop.modal == Idetools->Replace && !desktop.replacing) {
                    if (desktop.field.text != "") {
                        desktop.searchtext = desktop.field.text;
                        desktop.replacing = 1;
                        desktop.fields->set(desktop.field, "", 0);
                    }
                    return 1;
                }
                needle := desktop.field.text;
                replacement := "";
                operation := panes->FindText;
                if (desktop.modal == Idetools->Replace) {
                    operation = panes->ReplaceText;
                    needle = desktop.searchtext;
                    replacement = desktop.field.text;
                }
                if (!directsearch && desktop.textloaded[desktop.active - 1] != 0 &&
                    desktop.textloaded[desktop.active - 1] == desktop.textids[desktop.active - 1]) {
                    send(codec, desktop.output, desk->SourceSearch, desktop.view.ticket, desktop.active,
                        operation == panes->ReplaceText, needle + "\n" + replacement);
                } else {
                    current := panecall(windows[desktop.active - 1], panes->Snapshot, "", nil);
                    result := panecall(windows[desktop.active - 1], operation, needle,
                        ref Uibridge->Message(codec->Request, 0, 0, current.revision, 0, 0, replacement));
                    if (directsearch) {
                        report := "Search command was rejected.";
                        if (result.status == Idecore->NotFound) {
                            report = "No match.";
                        } else if (result.status == Idecore->Ok && operation == panes->FindText) {
                            report = "Match selected.";
                        } else if (result.status == Idecore->Ok) {
                            report = "Replacement applied.";
                        }
                        send(codec, desktop.output, desk->SearchField, desktop.view.ticket, 0, 0, report);
                    } else {
                        panecall(windows[1], panes->SetText, "Search status=" + string result.status, nil);
                    }
                }
                desktop.modal = 0;
                desktop.replacing = 0;
                desktop.request.operation = desk->Tool;
                desktop.request.window = 0;
                desktop.view = deskcall(desktop.layout, desktop.request);
                return 1;
            }
            if (desktop.modal == desk->OpenFile && desktop.filetarget == 0) {
                problem := activateworkspacefile(desktop, desktop.field.text, 0);
                if (problem != "") {
                    send(codec, desktop.output, desk->FileFieldRefused, desktop.fileticket, 0, 0, problem);
                    return 1;
                }
                desktop.modal = 0;
                desktop.request.operation = desk->Tool;
                desktop.request.window = 0;
                desktop.view = deskcall(desktop.layout, desktop.request);
                return 1;
            }
            operation := panes->Open;
            if (desktop.modal == desk->SaveFile) {
                operation = panes->Save;
            }
            result := panecall(windows[desktop.filetarget - 1], operation, desktop.field.text, nil);
            panecall(windows[1], panes->SetText, "File status=" + string result.status + " " + result.path, nil);
            if (result.status == Idecore->Ok) {
                if (operation == panes->Save || !desktop.paired) {
                    remembersaved(desktop, result.path);
                }
                desktop.modal = 0;
                desktop.request.operation = desk->Tool;
                desktop.request.window = 0;
                desktop.view = deskcall(desktop.layout, desktop.request);
            } else if (desktop.paired) {
                send(codec, desktop.output, desk->FileFieldRefused, desktop.fileticket, result.status, 0,
                    "Could not access this file.");
            }
        } else {
            desktop.fields->apply(desktop.policy, desktop.field, event, desktop.control, desktop.shift);
        }
        return 1;
    }
    return 0;
}


# EN: Open a vector field with the current shape or layer as its exact target.
# RU: Открыть поле векторного редактора для точного контура или слоя.
beginvectorfield(desktop: ref DesktopState, slot, operation: int)
{
    codec := desktop.codec;
    panes := desktop.panes;
    # EN: Keep the ordinary revision and selection binding for the six numeric and alignment controls.
    # RU: Сохранить привязку к выделению и ревизии для ввода чисел и выравнивания.
    field := "";
    if (operation >= 140 && operation <= 145) {
        field = "|" + string operation;
        operation = panes->ReadUnion;
    } else if (operation >= 150 && operation <= 155) {
        field = "|" + string operation;
        operation = panes->ReadBounds;
    }
    as3 := operation == panes->ExportSceneAS3;
    if (as3) {
        operation = panes->ReadSceneDestination;
    }
    result := panecall(desktop.windows[slot - 1], panes->VectorControl, "",
        ref Uibridge->Message(codec->Request, 0, operation, desktop.shown[slot - 1].revision, 0, 0, ""));
    if (result.status != Idecore->Ok) {
        return;
    }
    desktop.field = desktop.fields->create();
    path := result.transfer + field;

    if (as3) {
        path = "/scene-as3.swf";
    }
    desktop.fields->set(desktop.field, path, 1);
    desktop.modal = desktop.desk->AppearanceModal;
    if (operation >= panes->ReadBounds && operation <= panes->ReadIntersection) {
        desktop.modal = desktop.desk->BoundsModal + operation - panes->ReadBounds;
    } else if (operation >= panes->ReadFrameLabel && operation <= panes->ReadFrameMinimum) {
        desktop.modal = desktop.desk->LabelModal + operation - panes->ReadFrameLabel;
    } else if (operation == panes->ImportFrameSource || operation == panes->ExportFrameSource) {
        desktop.modal = desktop.desk->FrameImportModal + operation - panes->ImportFrameSource;
    } else if (operation == panes->ReadImageImport) {
        bindimageimport(desktop, result.transfer);
    } else if (operation == panes->ReadLayerName) {
        desktop.modal = desktop.desk->LayerNameModal;
    } else if (operation == panes->ReadSceneDestination) {
        desktop.modal = desktop.desk->SceneExportModal;
    }
    desktop.filetarget = slot;
    desktop.fieldrevision = result.revision;
    desktop.geometrybytes = nil;
    desktop.geometryused = 0;
    desktop.fieldindex = result.rangefirst;
    if (operation == panes->ReadSceneDestination) {
        desktop.fieldindex = as3;
    }
    desktop.request.operation = desktop.desk->Tool;
    desktop.request.window = 0;
    desktop.view = deskcall(desktop.layout, desktop.request);
    desktop.fileticket = desktop.view.ticket;
    desktop.refresh = 1;
}


# EN: Apply a complete vector field or consume input while its prompt owns the desk.
# RU: Применить всё векторное поле или принять ввод, пока диалог владеет столом.
handlevectorfield(desktop: ref DesktopState, event: ref Uibridge->Message): int
{
    codec := desktop.codec;
    panes := desktop.panes;
    desk := desktop.desk;
    if (event.kind == codec->Key && event.flags == 1 && event.code == 27) {
        desktop.geometrybytes = nil;
        return 0; # Ordinary modal cancellation / штатная отмена.
    }
    if (event.kind == codec->Request && event.code == desk->FieldValue &&
        event.flags == desktop.fileticket && event.first == 0 && event.second == 0) {
        if (desktop.modal == desk->SceneExportModal || desktop.modal == desk->FrameImportModal ||
            desktop.modal == desk->FrameExportModal || desktop.modal == desk->ImageImportModal) {
            problem := vectorfilefield(desktop, event.text);
            if (problem == "") {
                desktop.modal = 0;
                desktop.refresh = 1;
            } else {
                send(codec, desktop.output, desk->FileFieldRefused, desktop.fileticket, Idecore->Invalid, 0, problem);
            }
            return 1;
        }
        operation := panes->ApplyAppearance;
        conflict := "The selected contour changed. Reopen the appearance editor.";
        invalid := "Use #RRGGBB or -, width 0–32, and opacity 0–100.";
        if (desktop.modal >= desk->BoundsModal && desktop.modal <= desk->IntersectionModal) {
            operation = panes->ApplyBounds + desktop.modal - desk->BoundsModal;
            conflict = "The selected contour changed. Reopen the geometry editor.";
            invalid = "Choose other filled paths. Check the selection and boundary complexity.";
            if (operation == panes->ApplyBounds) {
                invalid = "Enter four integers X, Y, W, H inside the SVG workspace. Preserve flat axes.";
            }
        } else if (desktop.modal >= desk->LabelModal && desktop.modal <= desk->MinimumModal) {
            operation = panes->ApplyFrameLabel + desktop.modal - desk->LabelModal;
            conflict = "The timeline changed. Reopen this field.";
            invalid = "Use a unique frame label or clear the field.";
            if (operation == panes->ApplyFrameRate) {
                invalid = "Enter 1 to 60 FPS.";
            } else if (operation == panes->ApplyFrameMinimum) {
                invalid = "Enter 0 to 120 frames.";
            }
        } else if (desktop.modal == desk->LayerNameModal) {
            operation = panes->ApplyLayerName;
            conflict = "The selected layer changed. Reopen the rename dialog.";
            invalid = "Enter an unused layer name with up to 64 letters, digits, underscores, dots or hyphens.";
        }
        result := panecall(desktop.windows[desktop.filetarget - 1], panes->VectorControl, "",
            ref Uibridge->Message(codec->Request, 0, operation, desktop.fieldrevision,
                desktop.fieldindex, 0, event.text));
        if (result.status == Idecore->Ok) {
            desktop.modal = 0;
            desktop.refresh = 1;
        } else if (result.status == Idecore->Conflict) {
            send(codec, desktop.output, desk->FileFieldRefused, desktop.fileticket, result.status, 0,
                conflict);
        } else {
            send(codec, desktop.output, desk->FileFieldRefused, desktop.fileticket, result.status, 0,
                invalid);
        }
    }
    return 1;
}



# EN: Link the retained scene revision before creating an exclusive workspace output file.
# RU: Собрать закреплённую ревизию сцены до создания нового файла в рабочей области.
exportscenefile(desktop: ref DesktopState, path: string): string
{
    if (len path < 5 || path[len path - 4:] != ".swf") {
        return "Choose a new workspace path ending in .swf.";
    }
    (movie, problem) := linkcurrentvector(desktop, desktop.filetarget, desktop.fieldrevision, desktop.fieldindex);
    if (movie == nil) {
        return problem;
    }
    if (desktop.files->writebytes(desktop.sys, path, movie, 1) != desktop.files->Ok) {
        return "Could not create the SWF. Choose a new writable path.";
    }
    return "";
}


# EN: Read a frozen pane-owned plan and link it on the stock native path.
# RU: Прочитать неизменяемый план владельца окна и собрать его штатным линкером.
linkcurrentvector(desktop: ref DesktopState, slot, revision, as3: int): (array of byte, string)
{
    panes := desktop.panes;
    result := panecall(desktop.windows[slot - 1], panes->VectorControl, "",
        ref Uibridge->Message(desktop.codec->Request, 0, panes->ReadScenePlan, revision, as3*3, 0, ""));
    if (result.status != Idecore->Ok) {
        return (nil, result.transfer);
    }
    native := load Fircompiler Fircompiler->PATH;
    if (native == nil) {
        return (nil, "The native SWF linker is unavailable.");
    }
    if (as3) {
        return compileas3scene(desktop.sys, native, result.transfer);
    }
    (plan, problem) := compileexportactions(desktop.sys, native, result.transfer);
    if (problem != "") {
        return (nil, problem);
    }
    return native->scene(array of byte plan, Fircompiler->SceneCws);
}


# EN: Lend the linked snapshot to the existing isolated Test Movie owner.
# RU: Передать собранный снимок существующему отдельному владельцу Test Movie.
previewswfscene(desktop: ref DesktopState, slot, as3: int)
{
    source := desktop.shown[slot - 1];
    (movie, problem) := linkcurrentvector(desktop, slot, source.revision, as3);
    if (movie == nil) {
        panecall(desktop.windows[1], desktop.panes->SetText, problem, nil);
        return;
    }
    publishrun(desktop, 2, 0, source.path, "", nil, movie);
}


# EN: Split generated sprite bindings and exact UTF-8 bodies from a frozen SWF 9 plan.
# RU: Разделить сгенерированные привязки спрайтов и точные тела UTF-8 из плана SWF 9.
compileas3scene(sys: Sys, native: Fircompiler, plan: string): (array of byte, string)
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
    for (; lines != nil; lines = tl lines) {
        line := hd lines;
        if (len line > 2 && line[:2] == "Z ") {
            markers = line[2:];
            continue;
        }
        if (len line > 2 && line[:2] == "Y ") {
            (fields, words) := sys->tokenize(line, " ");
            if (fields != 4 && fields != 6) {
                return (nil, "Invalid MovieClip definition in the SWF 9 plan.");
            }
            name := hd tl words;
            code := hd tl tl words;
            source := "";
            if (code != "~") {
                decoded := framehexsource(array of byte (code + "\n"), 0);
                if (decoded == nil) {
                    return (nil, "Invalid AS3 source in " + name + ".");
                }
                source = string decoded;
            }
            markersForClip := hd tl tl tl words;
            methods := as3framecontrol(sys, name, markersForClip, source);
            if (fields == 6) {
                methods = as3buttoncontrol(name, int hd tl tl tl tl words, int hd tl tl tl tl tl words);
            }
            wrapped := "package { import flash.display.MovieClip; import flash.events.MouseEvent;" +
                " public final class " + name + " extends MovieClip { " + methods + " } }";
            inputs[count++] = ("/project/" + name + ".as3", array of byte wrapped);
            root += "private var type" + string count + ":" + name + ";\n";
            line = "Y " + name;
        }
        layout += line + "\n";
    }
    root += as3framecontrol(sys, "VectorScene", markers, "") + " } }";
    inputs[count++] = ("/project/VectorScene.swlp", array of byte layout);
    (status, movie, nil, diagnostic, nil, line, nil, nil, path, note) :=
        native->compileproject(0, 0, array of byte root, "/project/VectorScene.as3", inputs[:count]);
    if (status != Fircompiler->Ok) {
        if (note != "") {
            diagnostic = note;
        }
        if (line > 1 && path != "" && path != "/project/VectorScene.swlp") {
            line--;
        }
        return (nil, path + " line " + string line + " " + diagnostic);
    }
    return (movie, "");
}


# EN: Run an attached AS3 script before any stop declared for that same frame.
# RU: Выполнить код AS3 перед остановкой, объявленной для того же кадра.
as3framecontrol(sys: Sys, name, markers, source: string): string
{
    constructor := "public function " + name + "() { super();";
    methods := "";
    combined := 0;
    if (markers != "~") {
        (unused, frames) := sys->tokenize(markers, ",");
        for (; frames != nil; frames = tl frames) {
            frame := int hd frames;
            if (frame == 1 && source != "") {
                combined = 1;
            } else {
                constructor += " this.addFrameScript(" + string (frame-1) + ", this.halt);";
            }
        }
        methods += " private function halt():void { this.stop(); }";
    }
    if (source != "") {
        method := "script";
        if (combined) {
            method = "first";
            methods += " private function first():void { this.script(); this.stop(); }";
        }
        constructor += " this.addFrameScript(0, this." + method + ");";
        methods += " private function script():void {\n" + source + "\n}";
    }
    return constructor + " }" + methods;
}


# EN: Resolve the authored root or ancestor in the placed instance when clicked.
# RU: При щелчке найти заданный корень или предка размещённого экземпляра.
as3buttoncontrol(name: string, destination, parents: int): string
{
    constructor := "public function " + name + "() { super(); this.mouseChildren = false;" +
        " var button:* = this; button.buttonMode = true; this.addEventListener(MouseEvent.CLICK, this.jump); }";
    target := "button.parent";
    if (parents == -1) {
        target = "button.root";
    }
    method := " private function jump(event:MouseEvent):void { var button:* = this; var target:* = " + target + ";";
    for (i := 0; i < parents; i++) {
        method += " if (target != null) { target = target.parent; }";
    }
    return constructor + method + " if (target is MovieClip) { target.gotoAndStop(" + string destination + "); } }";
}


# EN: Resolve exact scene frame sources with the stock AVM1 frame compiler.
# Refuse the whole artifact on a diagnostic before opening an output path.
# RU: Собрать точные исходники кадров штатным компилятором кадров AVM1.
# При диагностике отклонить весь артефакт до открытия файла.
compileexportactions(sys: Sys, native: Fircompiler, plan: string): (string, string)
{
    (unused, lines) := sys->tokenize(plan, "\n");
    linked := "";
    for (; lines != nil; lines = tl lines) {
        line := hd lines;
        if (len line > 3 && line[:3] == "A @") {
            language := Fircompiler->AS2;
            start := 3;
            if (len line > 5 && line[:5] == "A @1 ") {
                language = Fircompiler->AS1;
                start = 5;
            }
            source := framehexsource(array of byte (line[start:] + "\n"), 0);
            if (source == nil) {
                return ("", "Invalid frame source in the scene.");
            }
            (status, actions, nil, diagnostic, nil, number, nil, nil, nil, note) :=
                native->compile(language, Fircompiler->Actions, 0, source, "");
            if (status != Fircompiler->Ok) {
                if (note != "") {
                    diagnostic = note;
                }
                return ("", "Frame script line " + string number + " " + diagnostic);
            }
            line = "A " + runhex(actions);
        }
        linked += line + "\n";
    }
    return (linked, "");
}
