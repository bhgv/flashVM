// Copyright (c) 2026 bhgv
// EN: Observe source and include indexes in an unnamed Limbo editor.
// RU: Проверить индексы исходника и включений в неназванном редакторе Limbo.

includeTestPhase = 0; // EN/RU: Open, type, observe. / Создать, ввести, проверить.
includeTestLimit = getTimer() + 18000; // EN/RU: Millisecond deadline. / Срок в миллисекундах.
includeTestText = "include \"unavailable.m\";\ninclude \"local.m\";\ncount := 1;\ninclude \"sys.m\""; // Incomplete final directive. / Незавершённое включение.


// EN: Check whether detached tag rows contain name, independent of order.
// RU: Проверить наличие имени в записях индекса независимо от порядка.
includeTestTag = function(rows, name) {
    var at = 0;
    var matched = false;
    while (at < rows.length && !matched) {
        matched = rows[at][0] == name;
        at = at + 1;
    }
    return matched;
};


// EN: Type an incomplete include, then inspect the same editor after all worker replies.
// RU: Ввести незавершённое включение и проверить тот же редактор после ответов потоков.
pollPairedLimboIncludes = function() {
    var editor = desktopEditors[desktopEditorActive];
    if (includeTestPhase == 0 && desktopReady && !desktopOpen) {
        var created = desktopChromeCommands.push([1, 28, ""]);
        includeTestPhase = 1;
    }
    if (includeTestPhase == 1 && editor.frame && editor.language == "limbo" && !editor.path) {
        var typed = _root.queueDesktopEditorJob(editor, ["key", 0, false, false, includeTestText], false);
        includeTestPhase = 2;
    }
    if (includeTestPhase == 2 && editor.frame[2] == includeTestText &&
        editor.codeTagRevision == editor.frame[6] && !editor.symbolJob.task && !editor.symbolJob.pending.length &&
        editor.codeIncludes.length == 2 && _root.includeTestTag(editor.codeTags, "count")) {
        var local = editor.codeIncludes[0];
        var standard = editor.codeIncludes[1];
        if (local[0] == "/local.m" && _root.includeTestTag(local[1], "LocalTail")) {
            if (standard[0] == "/ide-assets/limbo-sdk/sys.m" && _root.includeTestTag(standard[1], "Sys")) {
                trace("PASS unsaved Limbo include from the embedded SDK");
                includeTestPhase = 3;
            }
            if (standard[0] == "/sys.m" && _root.includeTestTag(standard[1], "ProjectSys")) {
                trace("PASS unsaved Limbo include from the workspace");
                includeTestPhase = 3;
            }
        }
    }
    if ((includeTestPhase == 3 || getTimer() > includeTestLimit) && !desktopOpen && !desktopOutgoing) {
        if (includeTestPhase != 3) {
            trace("FAIL Limbo include phase " + includeTestPhase + " / " + editor.codeIncludes.length +
                " / tags " + editor.codeTags.length + " / revision " + editor.codeTagRevision + " / " + editor.frame[6] +
                " / pending " + editor.symbolJob.pending.length + " / admitted " + editor.symbolJob.admitted);
        }
        var quit = desktopChromeCommands.push([1, 7, ""]);
    } else {
        var timer = setTimeout(_root.pollPairedLimboIncludes, 60);
    }
};

includeTestTimer = setTimeout(_root.pollPairedLimboIncludes, 60); // EN/RU: First observation. / Первый опрос.
