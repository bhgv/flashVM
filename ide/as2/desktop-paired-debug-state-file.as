// Copyright (c) 2026 bhgv
// EN: Route Save and Restore in Watch through the typed workspace file owner.
// RU: Направлять команды сохранения и восстановления через владельца файлов.


// EN: Send one immutable request; only the workspace owner opens or changes files.
// RU: Передать неизменяемый запрос; открывает и изменяет файлы владелец рабочего стола.
asinc function transferDesktopDebugState(path, saving, record, decode) {
    var operation = "L";
    var capacity = Math.max(256, path.length * 3 + 2);
    if (saving) {
        operation = "S";
        capacity = operation.length + path.length * 3 + record.length + 2;
    }
    var result = "!";
    if (capacity <= 65520 && path.indexOf("\n") < 0 && path.length <= 340) {
        var request = operation + path + "\n" + record;
        var reply = vfs.exec("/ide-debug-state", request, capacity);
        if (!saving && reply.length == 3 && reply[0] == 2) {
            var required = (reply[1] << 8) | reply[2];
            if (required > capacity && required <= 65001) {
                reply = vfs.exec("/ide-debug-state", request, required);
            }
        }
        if (reply.length && reply[0] == 0) {
            result = "k";
            if (!saving) {
                result = decode(reply.slice(1), String);
            }
        }
    }
    return result;
}


// EN: Display the result only while the same target still owns Watch.
// RU: Показать результат, пока окно Watch принадлежит той же цели.
runDesktopDebugStateFile = function(watch, path, saving, record) {
    watch.stateNote = "Reading debug state…";
    if (saving) {
        watch.stateNote = "Saving debug state…";
    }
    var task = _root.transferDesktopDebugState(path, saving, record, _root.desktopFrameUTF8Text);
    watch.stateTask = task;
    var accepted = task.onDone(function(reply) {
        var current = desktopWatch;
        if (watch.localEditor) {
            current = watch.localEditor.movieWatch;
        }
        if (current == watch && watch.stateTask == task) {
            watch.stateTask = false;
            watch.stateNote = "Cannot read this debug state file.";
            if (saving) {
                watch.stateNote = "Cannot save. Choose a new .fvmdebug file.";
                if (!reply.status && reply.value == "k") {
                    watch.stateNote = "Debug state saved.";
                }
            } else {
                if (!reply.status && reply.value.indexOf("k") == 0) {
                    var restored = _root.restoreDesktopDebugState(watch, reply.value.substr(1));
                    watch.stateNote = "Debug state restored.";
                    if (restored && !watch.localEditor) {
                        watch.stateNote = "Views restored. Breakpoint commands queued.";
                    }
                    if (!restored) {
                        watch.stateNote = "Debug state does not match this target or is damaged.";
                    }
                }
            }
            var shown = _root.refreshDesktopWatch(watch);
        }
    });
};


// EN: Capture the current view at Save and ask for an explicit state filename.
// RU: При сохранении зафиксировать текущий вид и запросить имя файла состояния.
chooseDesktopDebugState = function(watch, saving) {
    var pointsIncomplete = !watch.localEditor && desktopBreakpointPartial;
    if (pointsIncomplete) {
        watch.stateNote = "Target reported an incomplete breakpoint list.";
    }
    if (!pointsIncomplete && !watch.stateTask && !desktopFileDialog) {
        var title = "Restore debug state";
        var record = "";
        var initial = "";
        if (saving) {
            title = "Save debug state";
            record = _root.encodeDesktopDebugState(watch);
            initial = "debug.fvmdebug";
        }
        var dialog = _root.openDesktopFileDialog(title, "", saving, initial, function(path) {
            if (path) {
                if (saving && path.substr(path.length - 9) != ".fvmdebug") {
                    path = path + ".fvmdebug";
                }
                var queued = _root.runDesktopDebugStateFile(watch, path, saving, record);
            }
        });
        desktopFileDialog.exclusive = saving;
    }
};


// EN: Choose the movie and its symbols in the workspace, then submit their exact paths.
// RU: Выбрать ролик и символы в рабочей области и отправить точные пути.
chooseDesktopAttachedSymbols = function(watch) {
    var movie = _root.openDesktopFileDialog("Choose the matching SWF", "", false, "", function(swf) {
        if (swf && watch == desktopWatch) {
            var map = _root.openDesktopFileDialog("Choose the SWD", "", false, "", function(swd) {
                if (swd && watch == desktopWatch && swf.indexOf(String.fromCharCode(9)) < 0 &&
                    swd.indexOf(String.fromCharCode(9)) < 0) {
                    var sent = desktopChromeCommands.push([1, 57, swf + String.fromCharCode(9) + swd]);
                }
            });
        }
    });
};
