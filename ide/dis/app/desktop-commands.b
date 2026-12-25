# Copyright (c) 2026 bhgv
# EN: Dispatch desktop tools and editor commands to the relevant owners.
# RU: Передавать команды рабочего стола и редакторов соответствующим владельцам.


# EN: Execute command for desktop, or forward event to the focused pane. File, compiler and channel calls may block.
# RU: Выполнить command для desktop или передать event активному окну. Файлы, компилятор и каналы могут ждать.
applydesktopcommand(desktop: ref DesktopState, event: ref Uibridge->Message, command: ref DesktopCommand)
{
    codec := desktop.codec;
    panes := desktop.panes;
    desk := desktop.desk;
    mdi := desktop.mdi;
    windows := desktop.windows;
    shown := desktop.shown;
    layout := desktop.layout;
    membership := desktop.membership;

    index: int;
    if (desktop.paired && command.action >= Idetools->Recent && command.action < Idetools->Recent + 4) {
        command.openedworkspace = desktop.recentpaths[command.action - Idetools->Recent];
    }
    if (command.openedworkspace != "") {
        debugopen := event.kind == codec->Request && event.first == desk->ChromeOpen && event.second == 1;
        problem := activateworkspacefile(desktop, command.openedworkspace, debugopen);
        if (problem != "") {
            panecall(windows[1], panes->SetText, problem, nil);
        }
    } else if (command.action >= Idetools->Recent && command.action < Idetools->Recent + 4) {
        slot := command.action - Idetools->Recent;
        if (desktop.recentpaths[slot] != "") {
            result := panecall(windows[desktop.active - 1], panes->Open, desktop.recentpaths[slot], nil);
            panecall(windows[1], panes->SetText, "Recent Open status=" + string result.status, nil);
            if (result.status == Idecore->Ok) {
                desktop.recentpaths = desktop.recents->remember(desktop.recentpaths, result.path);
            }
        } else {
            panecall(windows[1], panes->SetText, "No recent file in this session slot.", nil);
        }
    } else if (command.action == Idetools->Undo || command.action == Idetools->Redo) {
        key := 90;
        if (command.action == Idetools->Redo) {
            key = 89;
        }
        panefocuslost(windows[desktop.active - 1], panes, codec);
        panecall(windows[desktop.active - 1], panes->Input, "",
            ref Uibridge->Message(codec->Key, 0, 17, 1, 0, 0, ""));
        panecall(windows[desktop.active - 1], panes->Input, "",
            ref Uibridge->Message(codec->Key, 0, key, 1, 0, 0, ""));
        panecall(windows[desktop.active - 1], panes->Input, "",
            ref Uibridge->Message(codec->Key, 0, key, 0, 0, 0, ""));
        panecall(windows[desktop.active - 1], panes->Input, "",
            ref Uibridge->Message(codec->Key, 0, 17, 0, 0, 0, ""));
        desktop.control = 0;
        desktop.shift = 0;
    } else if (command.action == Idetools->Find || command.action == Idetools->Replace) {
        current := panecall(windows[desktop.active - 1], panes->Snapshot, "", nil);
        if (current.kind == panes->Editor) {
            desktop.modal = command.action;
            desktop.replacing = 0;
            desktop.field = desktop.fields->create();
            desktop.request.operation = desk->Tool;
            desktop.request.window = command.action;
            desktop.view = deskcall(layout, desktop.request);
        }
    } else if (command.action == desk->CopySelection || command.action == desk->CutSelection ||
        command.action == desk->PasteSelection) {
        current := panecall(windows[desktop.active - 1], panes->Snapshot, "", nil);
        if (current.kind != panes->Editor && current.kind != panes->Vector) {
            panecall(windows[1], panes->SetText, "Session clipboard: select a source or vector editor first.", nil);
        } else {
            stored := clipcall(desktop.clipboard, desktop.clips->Get, 0, "");
            status := current.status;
            note := "";
            if (command.action == desk->PasteSelection) {
                copied := panecall(windows[desktop.active - 1], panes->PasteSelection, stored.text,
                    ref Uibridge->Message(codec->Request, 0, 0, current.revision,
                                         current.rangefirst, current.rangelast, ""));
                status = copied.status;
                if (stored.text == "") {
                    note = "Session clipboard: empty; source kept unchanged.";
                }
            } else {
                exported := panecall(windows[desktop.active - 1], panes->ExportSelection, "", nil);
                status = exported.status;
                if (exported.rangefirst == exported.rangelast) {
                    note = "Session clipboard: no selection; previous value kept.";
                }
                if (status == Idecore->Ok && exported.rangefirst != exported.rangelast) {
                    stored = clipcall(desktop.clipboard, desktop.clips->Put, stored.generation, exported.transfer);
                    status = stored.status;
                    if (stored.status == desktop.clips->Ok && command.action == desk->CutSelection) {
                        cut := panecall(windows[desktop.active - 1], panes->CutSelection, "",
                            ref Uibridge->Message(codec->Request, 0, 0, exported.revision,
                                                 exported.rangefirst, exported.rangelast, ""));
                        status = cut.status;
                    }
                }
            }
            if (status != 0) {
                note = "Session clipboard: command rejected; no source edit. Requires a fresh selection, valid Unicode and at most 64 KiB.";
            } else if (note == "") {
                verb := "Copied";
                if (command.action == desk->CutSelection) {
                    verb = "Cut";
                }
                if (command.action == desk->PasteSelection) {
                    verb = "Pasted";
                }
                note = "Session clipboard: " + verb + " " + string stored.bytes + " bytes inside this IDE.";
            }
            panecall(windows[1], panes->SetText, note, nil);
        }
    } else if (command.action == desk->CancelClose) {
        desktop.closing = 0;
    } else if (command.action == desk->CloseEditor) {
        if (command.filecommand != 0 && command.filecommand != desktop.view.focus) {
            desktop.request.operation = desk->Activate;
            desktop.request.ticket = desktop.view.ticket;
            desktop.request.window = command.filecommand;
            selected := deskcall(layout, desktop.request);
            if (selected.status != desk->Ok || selected.focus != command.filecommand) {
                return;
            }
            desktop.view = selected;
        }
        # A title button may target an inactive window. Change focus only
        # after layout admission and preserve every other document owner.
        if (desktop.view.focus != desktop.active) {
            panefocuslost(windows[desktop.active - 1], panes, codec);
            desktop.active = desktop.view.focus;
        }
        current := panecall(windows[desktop.active - 1], panes->Snapshot, "", nil);
        if (windows[desktop.active - 1] == desktop.localconsole && desktop.debugrebuilding) {
            panecall(windows[1], panes->SetText, "Wait for the current Dis rebuild before closing its console.", nil);
        } else if (current.kind != panes->Editor && current.kind != panes->Vector &&
            current.kind != panes->Debugger && current.kind != panes->Terminal) {
            panecall(windows[1], panes->SetText, "Help and build console stay open. Select an editor to close.",
                nil);
        } else if ((current.revision != current.saved || (desktop.paired &&
            (event.id == desk->UnflushedClose || (event.kind == codec->Key && event.second == desk->UnflushedClose)))) &&
            desktop.closing == 0 && !command.approved) {
            desktop.closing = desktop.active;
            panefocuslost(windows[desktop.active - 1], panes, codec);
            desktop.request.operation = desk->Tool;
            desktop.request.window = desk->CloseEditor;
            desktop.view = deskcall(layout, desktop.request);
        } else {
            if (current.kind == panes->Editor || current.kind == panes->Vector) {
                before := mdicall(membership, desktop.mdirevision, mdi->Snapshot, 0, 0);
                oldcontainer := before.containers[desktop.active - 1];
                removed := mdicall(membership, desktop.mdirevision, mdi->Remove, desktop.active, 0);
                if (removed.status != mdi->Ok) {
                    raise "fail: MDI document retirement";
                }
                desktop.mdirevision = removed.revision;
                if (oldcontainer != 0) {
                    remaining := 0;
                    for (member := 0; member < mdi->Limit; member++) {
                        remaining += removed.containers[member] == oldcontainer;
                    }
                    if (!remaining) {
                        dissolved := mdigroupcall(membership, desktop.mdirevision, mdi->Dissolve, 0, oldcontainer,
                            0);
                        desktop.mdirevision = dissolved.revision;
                    }
                }
            }
            # Consume the terminal acknowledgement before reusing the slot.
            if (windows[desktop.active - 1] == desktop.localconsole) {
                clearlocaldebug(desktop);
                desktop.debugedits = nil;
            } else if (windows[desktop.active - 1] == desktop.localeditor) {
                desktop.localeditor = nil;
            }
            panecall(windows[desktop.active - 1], panes->Shutdown, "", nil);
            windows[desktop.active - 1] = nil;
            shown[desktop.active - 1].kind = 0;
            if (desktop.debugpanes[ProfilePanel] == desktop.active) {
                desktop.profileorigin = nil;
            }
            for (panel := 0; panel < len desktop.debugpanes; panel++) {
                if (desktop.debugpanes[panel] == desktop.active) {
                    desktop.debugpanes[panel] = 0;
                }
            }
            desktop.request.operation = desk->Remove;
            desktop.request.window = desktop.active;
            desktop.view = deskcall(layout, desktop.request);
            desktop.active = desktop.view.focus;
            desktop.closing = 0;
        }
        desktop.control = 0;
        desktop.shift = 0;
    } else if (command.action == Idetools->ApplyScriptTest) {
        current := panecall(windows[desktop.active-1], panes->Snapshot, "", nil);
        saveobjectscript(desktop, desktop.active, current.revision, 1);
    } else if (command.action == desk->OpenFile && desktop.startpage) {
        desktop.modal = desk->OpenFile;
        desktop.filetarget = 0;
        desktop.field = desktop.fields->create();
        desktop.request.operation = desk->Tool;
        desktop.request.window = desk->OpenFile;
        desktop.view = deskcall(layout, desktop.request);
        desktop.fileticket = desktop.view.ticket;
    } else if (command.action == desk->OpenFile || command.action == desk->SaveFile ||
        command.action == Idetools->SaveAs) {
        current := panecall(windows[command.filecommand - 1], panes->Snapshot, "", nil);
        bound := librarydraftstate(desktop, command.filecommand);
        if (bound != nil) {
            if (command.action == desk->OpenFile) {
                objectnote(desktop, "Open files from the desktop or scene.", 0);
            } else {
                savelibrary(desktop, bound);
            }
        } else if (objectdraft(desktop, command.filecommand) != nil && command.action != desk->OpenFile) {
            saveobjectscript(desktop, command.filecommand, current.revision, 0);
        } else if (current.kind == panes->Editor || current.kind == panes->Vector) {
            if (current.kind == panes->Vector && command.action != desk->OpenFile &&
                !applyobjectdrafts(desktop, command.filecommand)) {
                return;
            }
            if (command.action == desk->SaveFile && current.path != "" && !desktop.shift) {
                result := panecall(windows[command.filecommand - 1], panes->Save, "", nil);
                panecall(windows[1], panes->SetText, "Save status=" + string result.status, nil);
                if (result.status == Idecore->Ok) {
                    remembersaved(desktop, result.path);
                }
            } else {
                desktop.modal = command.action;
                desktop.filetarget = command.filecommand;
                if (command.action == Idetools->SaveAs) {
                    desktop.modal = desk->SaveFile;
                }
                panecall(windows[command.filecommand - 1], panes->Input, "",
                    ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                desktop.field = desktop.fields->create();
                destination := current.path;
                if (destination == "") {
                    destination = desktop.draftnames[command.filecommand - 1];
                }
                desktop.fields->set(desktop.field, destination, 1);
                desktop.request.operation = desk->Tool;
                desktop.request.window = desktop.modal;
                desktop.view = deskcall(layout, desktop.request);
                desktop.fileticket = desktop.view.ticket;
            }
        }
    } else if (command.action == desk->GroupEditor || command.action == desk->DetachEditor) {
        current := panecall(windows[desktop.active - 1], panes->Snapshot, "", nil);
        if (current.kind == panes->Editor || current.kind == panes->Vector) {
            family := desktop.families[desktop.active - 1];
            before := mdicall(membership, desktop.mdirevision, mdi->Snapshot, 0, 0);
            target := 0;
            if (command.action == desk->GroupEditor) {
                if (!desktop.shift) {
                    for (group := 0; group < mdi->Limit; group++) {
                        if (before.tools[group] == family) {
                            target = group + 1;
                            break;
                        }
                    }
                }
                if (target == 0) {
                    for (group := 0; group < mdi->Limit; group++) {
                        if (before.tools[group] == 0) {
                            target = group + 1;
                            break;
                        }
                    }
                    if (target != 0) {
                        made := mdigroupcall(membership, desktop.mdirevision, mdi->Create, 0, target, family);
                        if (made.status != mdi->Ok) {
                            raise "fail: MDI container creation";
                        }
                        desktop.mdirevision = made.revision;
                    }
                }
            }
            if (command.action == desk->DetachEditor || target != 0) {
                operation := mdi->Join;
                if (target == 0) {
                    operation = mdi->Leave;
                }
                changed := mdigroupcall(membership, desktop.mdirevision, operation, desktop.active, target, 0);
                if (changed.status != mdi->Ok) {
                    raise "fail: MDI membership change";
                }
                desktop.mdirevision = changed.revision;
                desktop.request.operation = desk->SetContainer;
                desktop.request.window = desktop.active;
                desktop.request.phase = target;
                desktop.request.x = family;
                desktop.view = deskcall(layout, desktop.request);
                if (desktop.view.status != desk->Ok) {
                    raise "fail: MDI presentation change";
                }
                desktop.request.operation = desk->Select;
                desktop.request.window = desktop.active;
                desktop.view = deskcall(layout, desktop.request);
                old := before.containers[desktop.active - 1];
                if (old != 0 && old != target) {
                    used := 0;
                    for (document := 0; document < mdi->Limit; document++) {
                        used += changed.containers[document] == old;
                    }
                    if (!used) {
                        dissolved := mdigroupcall(membership, desktop.mdirevision, mdi->Dissolve, 0, old, 0);
                        desktop.mdirevision = dissolved.revision;
                    }
                }
            } else {
                panecall(windows[1], panes->SetText, "MDI container limit reached; document kept unchanged.", nil);
            }
        } else {
            panecall(windows[1], panes->SetText,
                "MDI/SDI applies to source and graphics documents; debugger panels stay independent.", nil);
        }
    } else if (command.action == Idetools->DebugProfile || command.action == Idetools->DebugTransport) {
        if (!desktop.profilepending) {
            desktop.profilepending = 1;
            desktop.profileorigin = windows[desktop.active - 1];
            requestprofile(desktop.debugger, desktop.session, desktop.profileanswers, desktop.paired,
                command.action);
        }
    } else if (command.action == Idetools->DebugRestart && desktop.localdebug == nil) {
        if (desktop.debugattached) {
            panecall(windows[1], panes->SetText, "Restart is available for programs launched by the IDE.", nil);
        } else {
            buildcommand(desktop, desktop.buildsource, Idetools->DebugBuffer);
        }
    } else if (command.action == Idetools->DebugRestart || command.action == Idetools->DebugStop ||
        command.action == desk->Debugger || command.action == Idetools->DebugWatch ||
        command.action == Idetools->DebugTaskSelect || command.action == Idetools->DebugFrameSelect ||
        command.action == Idetools->DebugFinish ||
        command.action == Idetools->DebugPauseAll || command.action == Idetools->DebugContinueAll ||
        command.action == Idetools->DebugSymbols || command.action == Idetools->DebugWatchPage ||
        command.action == Idetools->DebugWatchEdit ||
        command.action == Idetools->DebugDisOpIn || command.action == Idetools->DebugDisOpOver ||
        (command.action >= Idetools->DebugFlash && command.action <= Idetools->DebugDetach)) {
        if (desktop.debugqueued == 0) {
            desktop.debugqueuedorigin = windows[desktop.active - 1];
            desktop.debugqueued = command.action;
            desktop.debugqueuedpoint = command.debugpoint;
        } else if (desktop.debugcount < len desktop.debugpending) {
            tail := (desktop.debughead + desktop.debugcount) % len desktop.debugpending;
            desktop.debugpending[tail] = DeferredDebug(command.action, command.debugpoint, windows[desktop.active - 1]);
            desktop.debugcount++;
        }
    } else if (command.action == desk->NewEditor || command.action == desk->VectorEditor ||
        command.action == Idetools->NewLimboApplication || command.action == Idetools->NewAS3Application ||
        command.action == Idetools->OpenHelpExample ||
        (command.action >= Idetools->NewLimbo && command.action <= Idetools->NewAS3)) {
        created := 0;
        for (index = 0; index < len windows; index++) {
            if (windows[index] == nil) {
                kind := panes->Editor;
                if (command.action == desk->VectorEditor) {
                    kind = panes->Vector;
                }
                (draftname, initial) := applicationdraft(command.action, index + 1);
                if (command.action == Idetools->OpenHelpExample) {
                    initial = installedexamplesource(desktop, event.text);
                    if (initial == "") {
                        objectnote(desktop, frametext(desktop, "Help example source is unavailable.",
                            "Исходник примера справки недоступен."), 0);
                        break;
                    }
                    draftname = event.text + ".as3";
                }
                owner := panes->startnotified(kind, "", initial, desktop.notices, index + 1);
                if (owner == nil) {
                    panecall(windows[1], panes->SetText, "Cannot start an editor owner.", nil);
                    break;
                }
                family := sourcefamily(kind, "");
                desktop.draftnames[index] = draftname;
                if (command.action == Idetools->NewAS3Application || command.action == Idetools->OpenHelpExample) {
                    family = 3;
                }
                if (command.action >= Idetools->NewLimbo && command.action <= Idetools->NewAS3) {
                    suffix := array[] of {".b", ".as1", ".as2", ".as3"};
                    desktop.draftnames[index] = "Untitled" + string (index + 1) + suffix[command.action - Idetools->NewLimbo];
                    if (command.action != Idetools->NewLimbo) {
                        family = 3;
                    }
                }
                desktop.families[index] = family;
                registered := mdicall(membership, desktop.mdirevision, mdi->Register, index + 1, family);
                if (registered.status != mdi->Ok) {
                    raise "fail: new MDI registration";
                }
                desktop.mdirevision = registered.revision;
                windows[index] = owner;
                created = 1;
                panefocuslost(windows[desktop.active - 1], panes, codec);
                desktop.active = index + 1;
                desktop.control = 0;
                desktop.shift = 0;
                break;
            }
        }
        if (!created && index == len windows) {
            objectnote(desktop, frametext(desktop, "Desktop window limit reached.", "Достигнут предел числа окон."), 0);
        }
    } else if (command.action == Idetools->UseLimbo) {
        uselimbodraft(desktop);
    } else if (command.action == desk->Compile ||
        (command.action >= Idetools->RunBuffer && command.action <= Idetools->DebugBuffer) ||
        (command.action >= Idetools->BuildDiagnostic && command.action <= Idetools->BuildTerminal)) {
        source := desktop.buildsource;
        if (shown[desktop.active - 1].kind == panes->Vector) {
            source = 0;
        } else if (objectdraft(desktop, desktop.active) != nil) {
            source = desktop.active;
        }
        selected := 0;
        if (command.action == Idetools->BuildTerminal) {
            selected = shellwindow(panes, windows, shown, desktop.terminalnotices);
        } else {
            (target, opened) := buildcommand(desktop, source, command.action);
            selected = target;
            if (opened != "") {
                desktop.mdirevision = registersource(membership, desktop.mdirevision, selected, panes->Editor,
                    desktop.families, desktop.draftnames, opened);
                desktop.buildinclude = opened;
            } else if (selected != 0 && selected != source && shown[selected - 1].kind == panes->Editor) {
                desktop.buildinclude = shown[selected - 1].path;
            }
        }
        if (selected) {
            if (desktop.active != selected) {
                panefocuslost(windows[desktop.active - 1], panes, codec);
                desktop.control = 0;
                desktop.shift = 0;
            }
            desktop.active = selected;
            if (shown[desktop.active - 1].kind != 0) {
                desktop.request.operation = desk->Select;
                desktop.request.window = desktop.active;
                desktop.view = deskcall(layout, desktop.request);
                if (desktop.view.status == desk->Ok) {
                    desktop.active = desktop.view.focus;
                }
            }
        }
    } else if (command.action == desk->Help) {
        panefocuslost(windows[desktop.active - 1], panes, codec);
        desktop.active = 3;
        desktop.control = 0;
        desktop.shift = 0;
        desktop.request.operation = desk->Tool;
        desktop.request.window = desk->Help;
        desktop.view = deskcall(layout, desktop.request);
    } else if (command.action == desk->Quit) {
        desktop.finished = 1;
    } else if (event.kind == codec->Key || event.kind == codec->Text || event.kind == codec->Focus) {
        panecall(windows[desktop.active - 1], panes->Input, "", event);
    }
}


# EN: Supply a complete, runnable application without creating a workspace file.
# RU: Подготовить полное запускаемое приложение без записи файла в рабочую область.
applicationdraft(action, slot: int): (string, string)
{
    name := "Application" + string slot;
    if (action == Idetools->NewAS3Application) {
        return (name + ".as3",
            "package {\n    import flash.display.Sprite;\n\n    public final class " + name + " extends Sprite {\n" +
            "        public function " + name + "() {\n            super();\n" +
            "            this.graphics.beginFill(0x24b892);\n" +
            "            this.graphics.drawRect(20, 20, 160, 96);\n" +
            "            this.graphics.endFill();\n        }\n    }\n}\n");
    }
    if (action == Idetools->NewLimboApplication) {
        return (name + ".b",
            "implement " + name + ";\ninclude \"sys.m\";\n\n" + name + ": module {\n    init: fn();\n};\n\n" +
            "init()\n{\n    sys := load Sys Sys->PATH;\n    sys->print(\"" + name + " ready\\n\");\n}\n");
    }
    return ("", "");
}

# EN: Read a bounded example from the installed AS3 volume. A class identifier
# names one ZIP member; an invalid, missing, or unreadable member returns empty.
# RU: Прочитать пример ограниченного размера из тома AS3. Идентификатор класса
# задаёт один файл ZIP. При неверном имени или ошибке чтения вернуть пустую строку.
installedexamplesource(desktop: ref DesktopState, name: string): string
{
    for (i := 0; i < len name; i++) {
        c := name[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (i > 0 && c >= '0' && c <= '9'))) {
            return "";
        }
    }
    (status, source) := desktop.files->read(desktop.sys, "/ide-assets/help/as3/examples/as3/" + name + ".as3", 16384);
    if (status != Idefileops->Ok) {
        return "";
    }
    return source;
}
