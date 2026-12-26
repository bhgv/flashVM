// Copyright (c) 2026 bhgv
// EN: Match a phrase deep in an installed PDF projection, not in the live excerpt.
// RU: Найти фразу внутри проекции PDF, а не в краткой подсказке.
referenceTestFullText = function(note) {
    var needle = "the test applications were run";
    var compact = _root.desktopReferenceMatches("as2", 0, needle, 80);
    var matches = _root.desktopReferenceFullMatches("as2", 0, needle, 80);
    var at = 0;
    var target = "";
    while (Math.max(0, matches.length - at)) {
        if (matches[at][1].indexOf("crc-doc-1-0-pdf") + 1) {
            target = matches[at][1];
        }
        at = at + 1;
    }
    var found = false;
    if (target) {
        var followed = _root.followDesktopReference(note, [0, 0, target, false]);
        var visit = note.reference.history[note.reference.index];
        found = !!(visit[1].indexOf("the test applications were run") + 1);
    }
    if (!compact.length * found) {
        var logged = trace("PASS AS2 full-text PDF search and article navigation");
    }
    return !compact.length * found;
};


