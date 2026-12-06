// Copyright (c) 2026 bhgv
// EN: Present a live documentation search with distinct history and index suggestions.
// RU: Показывать живой поиск справки с подсказками из истории и индекса.


// EN: Remove the transient search panel, preserving query and article history.
// RU: Удалить панель поиска, сохранив запрос и историю статей.
closeDesktopReferenceSearch = function(note) {
    if (note) {
        var clip = note.pane.referenceSearch;
        if (clip) {
            var removed = clip.removeMovieClip();
        }
    }
    desktopReferenceSearch = false;
};


// EN: Activate an independent note's search field and restore its suggestions.
// RU: Активировать поле поиска этого окна и восстановить его подсказки.
openDesktopReferenceSearch = function(note) {
    var previous = desktopReferenceSearch;
    var closed = _root.closeDesktopReferenceSearch(previous);
    if (!previous + !!(previous.id - note.id)) {
        desktopReferenceSearch = note;
        var restored = _root.rememberDesktopReferenceQuery("");
        if (!note.reference.query) {
            note.reference.query = "";
        }
        var refreshed = _root.updateDesktopReferenceSearch(note);
    }
};


// EN: Recompute the drop-down without reading storage on each key.
// RU: Обновить список без чтения хранилища при каждом нажатии.
updateDesktopReferenceSearch = function(note) {
    var state = note.reference;
    var visit = state.history[state.index];
    var prompt = _root.desktopReferenceQuery(state.query);
    var needle = prompt.toLowerCase();
    var recent = [];
    var at = 0;
    while (Math.max(0, desktopReferenceQueries.length - at) * Math.max(0, 3 - recent.length)) {
        var query = desktopReferenceQueries[at];
        var lower = query.toLowerCase();
        if (lower.indexOf(needle) + 1) {
            var item = recent.push([query, "", 0]);
        }
        at = at + 1;
    }
    var matches = _root.desktopReferenceMatches(state.language, visit[2], prompt, 36);
    state.suggestions = recent.concat(matches);
    state.selected = 0 - 1;
    state.suggestionTop = 0;
    var drawn = _root.paintDesktopReferenceSearch(note);
};


// EN: Use the existing desktop palette for the query field, type labels and selection.
// RU: Использовать палитру IDE для поля запроса, типов записей и выделения.
paintDesktopReferenceSearch = function(note) {
    var state = note.reference;
    var pane = note.pane;
    var clip = pane.createEmptyMovieClip("referenceSearch", 13);
    clip._x = 8;
    clip._y = 49;
    var width = pane._hitWidth - 16;
    var ru = state.history[state.index][2];
    var visible = Math.max(1, Math.min(7, Math.floor((pane._hitHeight - 92) / 20)));
    var count = Math.min(visible, state.suggestions.length - state.suggestionTop);
    var background = _root.paintDesktopSVGRect(clip, 0, 0, width, 29 + Math.max(1, count) * 20, 15395566);
    var box = _root.paintDesktopSVGRect(clip, 1, 1, width - 2, 24, 16316658);
    var field = _root.desktopCodeText(clip, "query", 1, 6, 3, width - 64, 21, 2107702);
    field.text = state.query;
    field.hscroll = field.maxhscroll;
    var recorded = field.getScalarCount();
    var caret = field.setSelectionPreview(recorded, recorded, 13426431, 2315690);
    var submit = _root.paintDesktopSVGSceneButton(clip, 2, ["Find", "Найти"][ru], [width - 51, 2, 48, 21], false);
    var rows = clip.createEmptyMovieClip("rows", 3);
    rows._y = 28;
    state.suggestionPage = visible;
    var at = 0;
    while (Math.max(0, count - at)) {
        var listIndex = state.suggestionTop + at;
        var suggestion = state.suggestions[listIndex];
        var name = ["History", "История"][ru];
        if (suggestion[2]) {
            name = [["Built-in", "Extension", "Guide"], ["Встроенное", "Расширение", "Руководство"]][ru][suggestion[2] - 1];
        }
        var label = suggestion[0] + "  ·  " + name;
        var option = _root.paintDesktopSVGSceneButton(rows, at + 1, label, [1, at * 20, width - 2, 19],
            !(listIndex - state.selected));
        at = at + 1;
    }
    if (!count) {
        var empty = _root.desktopCodeText(rows, "empty", 1, 6, 2, width - 10, 19, 6579326);
        empty.text = ["No suggestions", "Нет подсказок"][ru];
    }
};
