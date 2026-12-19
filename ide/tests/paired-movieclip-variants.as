// Copyright (c) 2026 bhgv
// EN: Observe distinct profile workers and exact persistence on a selected MovieClip.
// RU: Проверить отдельные потоки профилей и точное сохранение выделенного MovieClip.

variantReopen = false; // EN/RU: Reopen saved sources without editing / открыть сохранённые исходники.
variantGroupSent = false; // EN/RU: One requested grouping / одна команда группировки.
variantPhase = 0;      // EN/RU: Ordered edit, save and reopen checks / порядок правки, записи и чтения.
variantIndex = 0;      // EN/RU: Profile being applied / применяемый профиль.
variantProfiles = [3, 1, 2]; // EN/RU: Context-menu choice then the other editors / выбор меню и остальные окна.
variantSource = ["", "trace(101);\n", "this._x = 123;\ntrace(\"AS2 Привет\");\n",
    "this.x = 130;\ntrace(\"AS3 Привет\");\n"]; // Exact UTF-8 test sources / точные исходники UTF-8.
variantStockTurn = onTerminalEvent; // EN/RU: Stock desktop dispatcher / штатный диспетчер.


// EN: Open and check each profile on the real worker. Use a fresh process for reopen.
// RU: Открыть и проверить каждый профиль в штатном потоке и повторно открыть в новом процессе.
onTerminalEvent = function() {
    var delay = _root.variantStockTurn();
    var editor = desktopSVG[1];
    if (editor.frame && !desktopOutgoing) {
        var world = _root.variantStep(editor);
    }
    if (delay <= 0 && variantPhase != 5) {
        delay = 15;
    }
    return delay;
};


// EN: Sequence worker acknowledgements before moving to the next edit or write.
// RU: Дождаться ответов потоков перед следующей правкой или записью.
variantStep = function(editor) {
    var previous = variantPhase;
    var language = variantProfiles[variantIndex];
    var draft = editor.clipDrafts[_root.desktopClipDraftKey(1, language)];
    var first = editor.clipDrafts[_root.desktopClipDraftKey(1, 3)];
    if (previous == 0) {
        if (variantReopen) {
            var entry = _root.desktopClipEntry(editor, 1);
            if (entry[3]) {
                var opened = _root.openDesktopClipSource(editor, 1, 3);
                variantPhase = 1;
            }
        } else {
            if (first.frame) {
                variantPhase = 1;
            } else {
                if (!variantGroupSent) {
                    variantGroupSent = true;
                    var queued = _root.queueDesktopEditorJob(editor, ["clipContext", 120, 130, 4], function(reply) {
                        var applied = _root.applyDesktopSVG(editor, reply);
                        var menu = _root.paintDesktopSVGClipMenu(editor, 100, 100);
                        var pressed = _root.routeDesktopSVGClipMenu(2, 1, 2, 140, 158);
                        var released = _root.routeDesktopSVGClipMenu(2, 1, 3, 140, 158);
                    });
                }
            }
        }
    }
    if (previous == 1 && first.frame) {
        variantPhase = 2;
    }
    if (previous == 2 && draft.frame) {
        var expected = variantSource[language];
        if (variantReopen) {
            variantPhase = 6;
            var snapshot = _root.queueDesktopEditorJob(draft, ["snapshot", 8192], function(reply) {
                if (!reply[3] || reply[2] != expected) {
                    var failed = _root.variantFail("wrong reopened source for " + draft.language);
                } else {
                    var completed = _root.variantAdvance(editor);
                }
            });
        } else {
            var typed = _root.handleDesktopClipWindowKey(draft, 4, 0, 0, expected, false);
            var apply = _root.applyDesktopClipSource(draft, false);
            variantPhase = 3;
        }
    }
    if (previous == 3 && !draft.applying) {
        if (draft.message != "Code applied") {
            var failed = _root.variantFail(draft.language + ": " + draft.message);
        } else {
            var completed = _root.variantAdvance(editor);
        }
    }
    if (previous == 4 && !editor.queue.length && !editor.pending &&
        editor.frame[6] == editor.synced && editor.base == editor.saved) {
        var finished = _root.variantQuit("PASS all MovieClip profiles saved independently");
    }
};


// EN: Finish this profile or request the stock SVG save once all three are accepted.
// RU: Завершить этот профиль или запросить штатное сохранение SVG после всех трёх.
variantAdvance = function(editor) {
    variantIndex = variantIndex + 1;
    variantPhase = 2;
    if (variantIndex == variantProfiles.length) {
        if (variantReopen) {
            var finished = _root.variantQuit("PASS all MovieClip profiles reopened independently");
        } else {
            var focus = _root.focusDesktopSVG(editor);
            var saving = _root.queueDesktopEditorKey(83, 1, true, true);
            variantPhase = 4;
        }
    } else {
        var opened = _root.openDesktopClipSource(editor, 1, variantProfiles[variantIndex]);
    }
};


// EN: Provide a fixture failure through the normal desktop trace output.
// RU: Передать причину отказа через обычную трассировку рабочего стола.
variantFail = function(message) {
    var finished = _root.variantQuit("FAIL MovieClip profiles " + message);
};


// EN: Finish the replay through the ordinary acknowledged desktop Quit.
// RU: Завершить проверку через обычную команду Quit с подтверждением.
variantQuit = function(message) {
    variantPhase = 5;
    var noted = trace(message);
    desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
};
