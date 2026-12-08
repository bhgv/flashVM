// Copyright (c) 2026 bhgv
// EN: Route admitted native text and keys into the active AS editor queue.
// RU: Направлять нативный текст и клавиши в очередь активного редактора AS.


// EN: Return the focused editor available for input while the desktop is busy.
// RU: Найти активный редактор, доступный для ввода, пока desktop занят.
activeDesktopEditor = function() {
    var editor = desktopEditors[desktopEditorActive];
    var dialog = desktopFront.getInstanceAtDepth(7).item57;
    if (!!dialog + !!desktopMenuOpen) {
        editor = false;
    }
    return editor;
};


// EN: Consume native source input, forwarding only workspace shortcuts.
// RU: Принять ввод исходника, пересылая лишь команды рабочего пространства.
handleDesktopEditorKey = function(editor, kind, code, phase, text, control) {
    var handled = false;
    if (editor) {
        handled = true;
        if (!(kind - 4)) {
            if (text) {
                var typed = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, text], false);
            }
        } else {
            if (phase * (code - 16) * (code - 17)) {
                var navigation = ",8,9,13,33,34,35,36,37,38,39,40,46,";
                var edit = navigation.indexOf("," + code + ",") + 1;
                if (edit + control * (!(code - 65) + !(code - 90) + !(code - 89))) {
                    var queued = _root.queueDesktopEditorJob(editor, ["key", code, control, desktopEditorShift, ""], false);
                } else {
                    if (control * (!(code - 67) + !(code - 88))) {
                        var copied = _root.queueDesktopEditorJob(editor, ["copy", !(code - 88)], false);
                    } else {
                        if (control * !(code - 86)) {
                            var pasted = _root.queueDesktopEditorJob(editor, ["paste"], false);
                        } else {
                            var workspace = ",68,70,71,72,78,79,83,87,";
                            handled = !(control * (workspace.indexOf("," + code + ",") + 1) +
                                !(code - 27) + !(code - 112) + !(code - 118) + !(code - 119));
                        }
                    }
                }
            }
        }
    }
    return handled;
};


// EN: Encode a single non-editor key. Modifier bits can accompany a source
// shortcut instead of sending each physical modifier over UniBus.
// RU: Закодировать клавишу рабочего пространства. Модификаторы команды исходника
// передаются вместе с ней, без отдельных событий UniBus для каждой клавиши.
queueDesktopEditorKey = function(code, phase, control, source) {
    var mods = 0;
    if (source) {
        mods = 1 + !!control + 2 * desktopEditorShift;
        // EN/RU: Reserve input for a pending dialog / Сохранить ввод для будущего диалога.
        var dialogs = ",70,72,79,83,";
        if (phase * control * (dialogs.indexOf("," + code + ",") + 1)) {
            desktopEditorInputHeld = true;
        }
    }
    desktopOutgoing = "fvd1:0000000400000000" + _root.desktopEditorWord(code) +
        _root.desktopEditorWord(phase) + _root.desktopEditorWord(mods) + "00000000";
};


// EN/RU: Route one admitted key by local focus / Направить принятую клавишу по локальному фокусу.
dispatchDesktopFocusedKey = function(kind, code, phase, text, control) {
    if (!(kind - 1) * !(code - 16)) {
        desktopEditorShift = !!phase;
    }
    var terminal = _root.activeDesktopShell();
    var svg = _root.activeDesktopSVG();
    var consumed = desktopWelcome || (!desktopFileDialog && !desktopMenuOpen &&
        (_root.handleDesktopDebugConditionKey(kind, code, phase, text, control) ||
        _root.handleDesktopSymbolSearchKey(kind, code, phase, text, control)));
    if (!consumed) {
        consumed = _root.handleDesktopReferenceKey(kind, code, phase, text, control);
    }
    if (!consumed * !!desktopFileDialog) {
        consumed = _root.handleDesktopFileKey(kind, code, phase, text, control);
    }
    if (!consumed * !desktopFileDialog) {
        if (desktopLibraryRemoval) {
            consumed = _root.handleDesktopLibraryRemovalKey(kind, code, phase);
        } else {
            if (!(kind - 1) * !(code - 79) * !!phase * control * !desktopField * !desktopClipMenu) {
                var opened = _root.openDesktopWorkspaceFile();
                consumed = true;
            }
        }
        if (!consumed * !desktopLibraryRemoval * !terminal) {
            consumed = _root.handleDesktopMovieDebugKey(svg, kind, code, phase, control);
        }
        if (!consumed * !desktopLibraryRemoval) {
            consumed = _root.dispatchDesktopCodeToolKey(terminal, svg, kind, code, phase, control);
            if (!consumed) {
                consumed = _root.dispatchDesktopEditorFocus(terminal, svg, kind, code, phase, text, control);
            }
        }
    }
    return consumed;
};


// EN: Let the focused code pane claim navigation before close or workspace shortcuts.
// RU: Дать активному окну кода принять навигацию до закрытия и команд стола.
dispatchDesktopCodeToolKey = function(terminal, svg, kind, code, phase, control) {
    var handled = false;
    if (!terminal * !desktopField * !desktopMenuOpen * !desktopClipMenu * !desktopTutorialFocused) {
        var editor = _root.activeDesktopEditor();
        if (svg) {
            editor = false;
        }
        if (desktopClipFocus) {
            editor = desktopClipFocus;
        }
        if (!!editor * !editor.closed) {
            if (!!editor.codeHelp * !(kind - 1) * !(code - 27) * phase) {
                var closed = _root.closeDesktopCodeHelp(editor, true);
                handled = true;
            } else {
                handled = _root.handleDesktopCodeCompletionKey(editor, kind, code, phase, control);
            }
        }
    }
    return handled;
};


// EN/RU: Route keys after a modal library review / направить клавиши после окна удаления.
dispatchDesktopEditorFocus = function(terminal, svg, kind, code, phase, text, control) {
    var consumed = false;
    if (desktopField) {
        consumed = _root.handleDesktopFieldKey(kind, code, phase, text, control);
    } else {
        if (desktopTutorialFocused * !!desktopTutorialPane * !desktopMenuOpen) {
            consumed = _root.handleDesktopTutorialKey(kind, code, phase, control);
        } else {
            if (desktopClipMenu) {
                if (!(kind - 1) * !(code - 27) * !!phase) {
                    var dismissed = _root.closeDesktopSVGClipMenu(true);
                }
                consumed = true;
            } else {
                if (!!desktopClipFocus * !desktopMenuOpen * !desktopFront.getInstanceAtDepth(7).item57) {
                    consumed = _root.handleDesktopClipWindowKey(desktopClipFocus, kind, code, phase, text, control);
                } else {
                    consumed = _root.dispatchDesktopDocumentKey(terminal, svg, kind, code, phase, text, control);
                }
            }
        }
    }
    return consumed;
};


// EN/RU: Route nonmodal keys by document focus / Направить немодальные клавиши в документ.
dispatchDesktopDocumentKey = function(terminal, svg, kind, code, phase, text, control) {
    var consumed = false;
    if (terminal) {
        consumed = _root.handleDesktopShellKey(terminal, kind, code, phase, text, control);
    } else {
        if (svg) {
            consumed = _root.handleDesktopSVGKey(svg, kind, code, phase, text, control);
        } else {
            var editor = _root.activeDesktopEditor();
            consumed = _root.handleDesktopEditorKey(editor, kind, code, phase, text, control);
        }
    }
    return consumed;
};


// EN: Accept only head-of-line text or key events while Dis is busy. Keep the
// first workspace key as a barrier and leave its successors in the native queue.
// RU: При занятом Dis принимать только текст или клавишу в голове очереди.
// Первую команду рабочего пространства отложить, следующие события оставить в SDL.
drainDesktopEditorKeys = function() {
    var editor = _root.activeDesktopEditor();
    var terminal = _root.activeDesktopShell();
    var svg = _root.activeDesktopSVG();
    var local = !!editor + !!terminal + !!svg + !!desktopField + desktopTutorialFocused * !!desktopTutorialPane +
        !!desktopClipFocus + !!desktopClipMenu;
    var quota = 24 * !!local * !desktopEditorDeferred * !desktopEditorInputHeld;
    var ready = false;
    while (quota) {
        var kind = hostInput.take(4);
        if (!kind) {
            kind = hostInput.take(1);
        }
        if (kind) {
            var code = hostInput.get("code");
            var phase = hostInput.get("phase");
            var control = hostInput.get("control");
            var consumed = _root.dispatchDesktopFocusedKey(kind, code, phase, hostInput.get("text"), control);
            if (!consumed) {
                desktopEditorDeferred = [code, phase, control];
                quota = 1;
            }
            if (desktopEditorInputHeld) {
                quota = 1;
            }
            ready = true;
        } else {
            quota = 1;
        }
        quota = quota - 1;
    }
    return ready;
};
