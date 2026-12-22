# Copyright (c) 2026 bhgv
# EN: Resolve pointer gestures and key shortcuts against the current desktop view.
# RU: Обрабатывать жесты указателя и клавиатурные сокращения по текущему снимку рабочего стола.


# EN: Convert value's raw uint32 hit word to the signed offset used by the toolbar and text hit tests.
# RU: Преобразовать сырое значение value из uint32 в знаковое смещение для панели и проверки попадания в текст.
signedoffset(value: int): int
{
    number := big value;
    if (number >= big 16r80000000) {
        number -= big 16r100000000;
    }
    return int number;
}


# EN: Route pointer or key event using desktop's current view. Set command for actions to run after input handling.
# Return one when the event was consumed. Calls to pane and layout owners may block.
# RU: Обработать event указателя или клавиатуры по текущему снимку desktop. Заполнить command для следующего действия.
# Вернуть единицу при обработанном событии. Вызовы владельцев окон и раскладки могут ждать.
resolvedesktopinput(desktop: ref DesktopState, event: ref Uibridge->Message, command: ref DesktopCommand): int
{
    codec := desktop.codec;
    panes := desktop.panes;
    desk := desktop.desk;
    windows := desktop.windows;
    shown := desktop.shown;
    layout := desktop.layout;

    if (event.kind == codec->Request && event.code == desk->SceneKeyDrop) {
        handledkeydrop(desktop, event);
        return 1;
    }
    if (event.kind == codec->Request && event.code == desk->PointerEvent &&
        (len array of byte event.text == 32 || len array of byte event.text == 40)) {
        (phaseok, phase) := codec->parseword(array of byte event.text, 0);
        (codeok, code) := codec->parseword(array of byte event.text, 8);
        (hitok, hit) := codec->parseword(array of byte event.text, 16);
        (offsetok, offset) := codec->parseword(array of byte event.text, 24);
        offset = signedoffset(offset);
        if (len array of byte event.text == 40 && ((phase != 1 && phase != 3) || code != 1 ||
            (phase == 3 && (hit != desktop.drawing || desktop.drawing == 0)))) {
            return 1;
        }
        if (phaseok && codeok && hitok && offsetok && desktop.paired && code == desk->PalettePress &&
            phase == 1 && len array of byte event.text == 32) {
            previous := desktop.view.ticket;
            previousdrawer := desktop.view.drawer;
            desktop.request.operation = desk->Pointer;
            desktop.request.ticket = event.flags;
            desktop.request.x = event.first;
            desktop.request.y = event.second;
            desktop.request.phase = desk->PalettePhase;
            desktop.view = deskcall(layout, desktop.request);
            if (desktop.view.status == desk->Ok && desktop.view.ticket != previous && event.flags == previous &&
                (previousdrawer == 0 || desktop.tools->palette(previousdrawer)) &&
                (desktop.view.drawer == 0 || desktop.tools->palette(desktop.view.drawer))) {
                desktop.palettebase = previous;
                desktop.paletteticket = desktop.view.ticket;
                desktop.paletteprevious = previousdrawer;
            }
            desktop.refresh = 0; # A palette changes no pane owners or snapshots.
            return 1;
        }
        if (phaseok && codeok && hitok && offsetok &&
            (code == 1 || code == 4 || code == 5 || code == 6 || code == 7 || code == 8 || code == 9 ||
            code == 10 || code == 12 || code == desk->ContactCancel)) {
            if (code == 12 && event.flags == desktop.view.ticket && hit >= 1 && hit <= len windows &&
                windows[hit-1] != nil && shown[hit-1].kind == panes->Vector && offset == -21) {
                if (desktop.paired) {
                    desktop.request.operation = desk->PaneHit;
                    desktop.request.ticket = event.flags;
                    desktop.request.window = hit;
                    desktop.request.x = event.first;
                    desktop.request.y = event.second;
                    admitted := deskcall(layout, desktop.request);
                    if (admitted.status != desk->Ok) {
                        return 1;
                    }
                }
                panecall(windows[hit-1],panes->VectorControl,"",
                    ref Uibridge->Message(codec->Request,0,23,shown[hit-1].revision,0,0,""));
                return 1;
            }
            if ((code == 4 || code == 5 || code == 8 || code == 9) && event.flags == desktop.view.ticket &&
                hit >= 1 &&
                hit <= len windows && windows[hit-1] != nil && offset >= 0 && offset <= 601600 &&
                shown[hit-1].kind == panes->Vector) {
                command := 21;
                if (code == 5 || code == 9) {
                    command = 22;
                }
                panecall(windows[hit-1],panes->VectorControl,"",
                    ref Uibridge->Message(codec->Request,0,command,shown[hit-1].revision,
                        offset % 1001,offset / 1001,""));
                return 1;
            }
            if (code == desk->ContactCancel) {
                if (desktop.pointing != 0) {
                    panecall(windows[desktop.pointing-1], panes->CancelPointer, "", nil);
                    desktop.pointing = 0;
                }
                if (desktop.drawing != 0) {
                    panecall(windows[desktop.drawing-1], panes->CancelPointer, "", nil);
                    desktop.drawing = 0;
                }
                desktop.request.operation = desk->Cancel;
                desktop.view = deskcall(layout, desktop.request);
                return 1;
            }
            if (desktop.drawing != 0 && code != 1) {
                panecall(windows[desktop.drawing-1], panes->CancelPointer, "", nil);
                desktop.drawing = 0;
            }
            if (code == 1 && hit >= 1 && hit <= len windows && windows[hit-1] != nil &&
                shown[hit-1].kind == panes->Vector && desktop.pointing != 0) {
                panecall(windows[desktop.pointing-1], panes->CancelPointer, "", nil);
                desktop.pointing = 0;
            }
            if (code == 1 && (desktop.drawing != 0 || (hit >= 1 && hit <= len windows &&
                windows[hit-1] != nil && shown[hit-1].kind == panes->Vector))) {
                if (event.flags != desktop.view.ticket || hit < 1 || hit > len windows ||
                    windows[hit-1] == nil || shown[hit-1].kind != panes->Vector ||
                    offset < -(panes->ExportSceneAS3 + 1) || offset == -1 || offset > 601600 ||
                        (desktop.drawing != 0 && desktop.drawing != hit)) {
                    if (desktop.drawing != 0) {
                        panecall(windows[desktop.drawing-1], panes->CancelPointer, "", nil);
                        desktop.drawing = 0;
                    }
                    return 1;
                }
                desktop.request.operation = desk->TextHit;
                if (desktop.paired && offset == -21) {
                    desktop.request.operation = desk->PaneHit;
                }
                desktop.request.ticket = event.flags;
                desktop.request.window = hit;
                desktop.request.x = event.first;
                desktop.request.y = event.second;
                admitted := desktop.view;
                if (phase == 1) {
                    admitted = deskcall(layout, desktop.request);
                }
                if (admitted.status != desk->Ok || (phase != 1 && desktop.drawing != hit)) {
                    return 1;
                }
                if (offset < -1) {
                    if (desktop.drawing != 0) {
                        panecall(windows[desktop.drawing-1], panes->CancelPointer, "", nil);
                        desktop.drawing = 0;
                        return 1;
                    }
                    if (phase == 1) {
                        if (desktop.active != hit) {
                            panefocuslost(windows[desktop.active-1], panes, codec);
                        }
                        desktop.active = hit;
                        desktop.request.operation = desk->Activate;
                        desktop.view = deskcall(layout, desktop.request);
                        operation := -offset - 1;
                        if (operation == panes->ReadAppearance || operation == panes->ReadLayerName ||
                            operation == panes->ReadSceneDestination || operation == panes->ExportSceneAS3) {
                            beginvectorfield(desktop, hit, operation);
                        } else if (operation == panes->PreviewScene || operation == panes->PreviewSceneAS3) {
                            previewswfscene(desktop, hit, operation == panes->PreviewSceneAS3);
                        } else {
                            panecall(windows[hit-1], panes->VectorControl, "",
                                ref Uibridge->Message(codec->Request, 0, operation, shown[hit-1].revision, 0, 0, ""));
                        }
                    }
                    return 1;
                }
                if (phase == 1) {
                    if (desktop.active != hit) {
                        panefocuslost(windows[desktop.active-1], panes, codec);
                    }
                    desktop.active = hit;
                    desktop.drawing = hit;
                    desktop.request.operation = desk->Activate;
                    desktop.view = deskcall(layout, desktop.request);
                }
                desktop.drawx = offset % 1001;
                desktop.drawy = offset / 1001;
                result := panecall(windows[hit-1], panes->Draw, "",
                    ref Uibridge->Message(codec->Request, event.id, phase, shown[hit-1].revision,
                        offset % 1001, offset / 1001, event.text[32:]));
                if (phase == 1 && len array of byte event.text == 40) {
                    (tokenok, token) := codec->parseword(array of byte event.text, 32);
                    if (tokenok) {
                        desktop.host->inkadmit(token, result.status == Idecore->Ok);
                    }
                }
                if (phase == 3 || result.status != Idecore->Ok) {
                    panecall(windows[hit-1], panes->CancelPointer, "", nil);
                    desktop.drawing = 0;
                }
                return 1;
            }
            desktop.request.ticket = event.flags;
            desktop.request.operation = desk->Pointer;
            desktop.request.x = event.first;
            desktop.request.y = event.second;
            desktop.request.phase = phase;
            if (code == 6 || code == 7) {
                desktop.request.phase += 4 * (code - 4);
            }
            if (code == 8 || code == 9 || code == 10) {
                desktop.request.phase = code - 4;
            }
            if (code == 4 || code == 5) {
                # Native same-direction bursts carry2..16 packet steps in
                # private phases18..32. Legacy pointer phases0..3 stay one.
                steps := 1;
                if (phase >= 18 && phase <= 32) {
                    steps = phase - 16;
                } else if (phase < 0 || phase > 3) {
                    return 1;
                }
                desktop.request.operation = desk->Scroll;
                desktop.request.y = event.second;
                if (event.first < 80 || event.first >= desktop.width - Idetools->RightWidth) {
                    desktop.request.operation = desk->RailScroll;
                    desktop.request.window = 2;
                    if (event.first >= desktop.width - Idetools->RightWidth) {
                        desktop.request.window = 3;
                    }
                }
                desktop.request.x = steps * 120;
                if (code == 4) {
                    desktop.request.x = -steps * 120;
                }
            }
            if (phase == 2 && desktop.pointing == 0 && (code == 1 || code == 6 || code == 7)) {
                desktop.refresh = 0;
            }
            previousdrawer := desktop.view.drawer;
            desktop.view = deskcall(layout, desktop.request);
            command.action = desktop.view.action;
            desktop.pointercredit = desktop.paired && code == 1 && phase >= 1 && phase <= 3 &&
                desktop.view.status == desk->Ok && command.action == 0 && len array of byte event.text == 32;
            command.approved = command.action == desk->CloseEditor && previousdrawer == desk->CloseEditor &&
                phase == 1 && code == 1 && event.second >= desk->ConfirmButtonY &&
                event.second < desk->ConfirmButtonY + desk->ConfirmButtonHeight;
            # Native glyph geometry proposes an offset. Layout independently
            # admits its pane, and that pane checks the shown source revision.
            placed := 0;
            if (desktop.view.status == desk->Ok && code == 1 && hit >= 1 && hit <= len windows &&
                windows[hit - 1] != nil && shown[hit - 1].kind == panes->Editor && desktop.closing == 0) {
                prefix := len caption(shown[hit - 1], hit) + 1;
                if (offset >= prefix && offset <= prefix + len shown[hit - 1].body &&
                    (phase == 1 || desktop.pointing == hit)) {
                    desktop.request.operation = desk->TextHit;
                    desktop.request.ticket = desktop.view.ticket;
                    desktop.request.window = hit;
                    admitted := deskcall(layout, desktop.request);
                    if (admitted.status == desk->Ok) {
                        extend := desktop.shift;
                        if (phase == 1) {
                            if (desktop.active != hit) {
                                panefocuslost(windows[desktop.active - 1], panes, codec);
                                desktop.active = hit;
                                desktop.control = 0;
                                desktop.shift = 0;
                            }
                            desktop.request.operation = desk->Activate;
                            desktop.request.window = hit;
                            desktop.view = deskcall(layout, desktop.request);
                            desktop.pointing = hit;
                        }
                        result := panecall(windows[hit - 1], panes->Place, "",
                            ref Uibridge->Message(codec->Request, 0, phase, shown[hit - 1].revision,
                                shown[hit - 1].first + offset - prefix, extend, ""));
                        placed = result.status == Idecore->Ok;
                    }
                }
            }
            if (desktop.pointing != 0 && (!placed || phase == 3 || code != 1)) {
                panecall(windows[desktop.pointing - 1], panes->CancelPointer, "", nil);
                desktop.pointing = 0;
            }
            if (placed) {
                return 1;
            }
            if (command.action == desk->Focus) {
                panefocuslost(windows[desktop.active - 1], panes, codec);
                desktop.active = desktop.view.focus;
                desktop.control = 0;
                desktop.shift = 0;
                return 1;
            }
        } else if (desktop.pointing != 0) {
            panecall(windows[desktop.pointing - 1], panes->CancelPointer, "", nil);
            desktop.pointing = 0;
        }
    } else if (event.kind == codec->Key && event.flags == 1) {
        if (event.code == 112) {
            panefocuslost(windows[desktop.active - 1], panes, codec);
            desktop.active = 3;
            desktop.control = 0;
            desktop.shift = 0;
            desktop.request.operation = desk->Tool;
            desktop.request.window = desk->Help;
            desktop.view = deskcall(layout, desktop.request);
            return 1;
        }
        if (event.code == 27) {
            desktop.closing = 0;
            desktop.request.operation = desk->Tool;
            desktop.request.window = 0;
            desktop.view = deskcall(layout, desktop.request);
            return 1;
        }
        if (event.code == 118) {
            command.action = desk->Compile;
        } else if (desktop.control && event.code == 83) {
            command.action = desk->SaveFile;
        } else if (desktop.control && event.code == 70) {
            command.action = Idetools->Find;
        } else if (desktop.control && event.code == 72) {
            command.action = Idetools->Replace;
        } else if (desktop.control && event.code == 79) {
            command.action = desk->OpenFile;
        } else if (desktop.control && event.code == 78) {
            command.action = desk->NewEditor;
            if (desktop.shift) {
                command.action = desk->VectorEditor;
            }
        } else if (desktop.control && event.code == 71) {
            command.action = desk->GroupEditor;
        } else if (desktop.control && event.code == 68 && shown[desktop.active - 1].kind != panes->Terminal) {
            command.action = desk->DetachEditor;
        } else if (desktop.control && event.code == 67) {
            command.action = desk->CopySelection;
        } else if (desktop.control && event.code == 88) {
            command.action = desk->CutSelection;
        } else if (desktop.control && event.code == 86) {
            command.action = desk->PasteSelection;
        } else if (desktop.control && event.code == 87) {
            command.action = desk->CloseEditor;
        } else if (event.code == 119) {
            command.action = Idetools->BuildDiagnostic;
        }
    }
    return 0;
}



# EN: Resolve one retained frame-grid release through the frontmost vector owner.
# RU: Передать отпускание в сетке кадров верхнему владельцу векторного окна.
handledkeydrop(desktop: ref DesktopState, event: ref Uibridge->Message)
{
    codec := desktop.codec;
    panes := desktop.panes;
    desk := desktop.desk;
    data := array of byte event.text;
    if (!desktop.paired || desktop.modal != 0 || desktop.closing != 0 ||
        event.flags != desktop.view.ticket || len data != 40) {
        return;
    }
    (slotok, slot) := codec->parseword(data, 0);
    (revisionok, revision) := codec->parseword(data, 8);
    (sourceok, source) := codec->parseword(data, 16);
    (targetok, target) := codec->parseword(data, 24);
    (modeok, mode) := codec->parseword(data, 32);
    if (!slotok || !revisionok || !sourceok || !targetok || !modeok || mode < 0 || mode > 2 ||
        slot < 1 || slot > len desktop.windows || desktop.windows[slot-1] == nil ||
        desktop.shown[slot-1].kind != panes->Vector || desktop.shown[slot-1].revision != revision) {
        return;
    }
    desktop.request.operation = desk->TextHit;
    desktop.request.window = slot;
    desktop.request.ticket = event.flags;
    desktop.request.x = event.first;
    desktop.request.y = event.second;
    admitted := deskcall(desktop.layout, desktop.request);
    if (admitted.status != desk->Ok) {
        return;
    }
    if (desktop.active != slot) {
        panefocuslost(desktop.windows[desktop.active-1], panes, codec);
    }
    desktop.active = slot;
    desktop.request.operation = desk->Activate;
    desktop.view = deskcall(desktop.layout, desktop.request);
    panecall(desktop.windows[slot-1], panes->VectorControl, "",
        ref Uibridge->Message(codec->Request, 0, panes->SceneKeyMove + mode, revision, source, target, ""));
}


# EN: A floating control is addressed to its owner, never to the pane underneath it.
# RU: Адресовать команду плавающей панели владельцу, а не окну под ней.
palettecommand(desktop: ref DesktopState, event: ref Uibridge->Message)
{
    codec := desktop.codec;
    panes := desktop.panes;
    desk := desktop.desk;
    data := array of byte event.text;
    op := event.second;
    frames := op >= panes->SceneKeyMove && op <= panes->SceneSeek;
    paint := op >= panes->DrawFillColor && op <= panes->DrawBrushTip;
    transform := op == panes->TransformSelection || op == panes->TransformDuplicate;
    if (event.flags != desktop.view.ticket || len data != 16 + frames*16 + paint*8 + transform*24 ||
        desktop.drawing || desktop.modal || desktop.closing) {
        return;
    }
    (slotok, slot) := codec->parseword(data, 0);
    (revisionok, revision) := codec->parseword(data, 8);
    if (!slotok || !revisionok || slot < 1 || slot > len desktop.windows ||
        desktop.windows[slot-1] == nil || desktop.shown[slot-1].kind != panes->Vector ||
        desktop.shown[slot-1].revision != revision) {
        return;
    }
    source := 0;
    target := 0;
    row := 0;
    if (frames) {
        (a, first) := codec->parseword(data, 16);
        (b, last) := codec->parseword(data, 24);
        if (!a || !b) {
            return;
        }
        source = first;
        target = last;
    } else if (transform) {
        (a, packed) := codec->parseword(data, 16);
        (b, first) := codec->parseword(data, 24);
        (c, second) := codec->parseword(data, 32);
        if (!a || !b || !c || packed < 0 || packed >= 54 || first < 0 || second < 0 ||
            first > 2000000 || second > 2000000) {
            return;
        }
        row = packed;
        source = first;
        target = second;
    } else if (paint) {
        (valid, value) := codec->parseword(data, 16);
        if (!valid) {
            return;
        }
        source = value;
    } else if (op >= 110 && op <= 137 && op % 10 < 8) {
        row = 1 + op % 10;
        if (op < 120) {
            op = panes->SceneLayerNext;
        } else if (op < 130) {
            op = panes->SceneLayerVisibility;
        } else {
            op = panes->SceneLayerLock;
        }
    } else if (!((op >= 1 && op <= 19) || (op >= 24 && op <= panes->ReadAppearance) ||
        (op >= panes->SceneOnion && op <= panes->ReadLayerName) || op == panes->SceneLayerDelete ||
        op == panes->ReadSceneDestination || (op >= panes->PreviewScene && op <= panes->ExportSceneAS3) ||
        (op >= panes->ReadBounds && op <= panes->ReadIntersection) ||
        (op >= 140 && op <= 145) || (op >= 150 && op <= 155) || op == panes->CreateTimeline || op == panes->ReadImageImport || op == 20 || op == 23)) {
        return;
    }
    wasactive := desktop.active == slot;
    if (!wasactive) {
        desktop.request.operation = desk->Activate;
        desktop.request.ticket = event.flags;
        desktop.request.window = slot;
        next := deskcall(desktop.layout, desktop.request);
        if (next.status != desk->Ok) {
            return;
        }
        panefocuslost(desktop.windows[desktop.active-1], panes, codec);
        desktop.active = slot;
        desktop.view = next;
    }
    if (op == panes->ReadImageImport) {
        beginimagefield(desktop, slot);
    } else if (op == panes->ReadLayerName || op == panes->ReadAppearance ||
        (op >= panes->ReadBounds && op <= panes->ReadIntersection) || (op >= 140 && !paint && !transform)) {
        beginvectorfield(desktop, slot, op);
    } else if (op == panes->ReadSceneDestination || op == panes->ExportSceneAS3 ||
        op == panes->PreviewScene || op == panes->PreviewSceneAS3) {
        if (librarydraftstate(desktop, slot) == nil) {
            if (op == panes->PreviewScene || op == panes->PreviewSceneAS3) {
                previewswfscene(desktop, slot, op == panes->PreviewSceneAS3);
                if (desktop.snapshotmode == "paired-as3" && wasactive) {
                    # The frozen test starts without changing the displayed scene.
                    # Снимок запускается без изменений в показанной сцене.
                    desktop.refresh = 0;
                    desktop.pointercredit = 1;
                    return;
                }
            } else {
                beginvectorfield(desktop, slot, op);
            }
        }
    } else {
        panecall(desktop.windows[slot-1], panes->VectorControl, "",
            ref Uibridge->Message(codec->Request, row, op, revision, source, target, ""));
    }
    desktop.refresh = 1;
}
