// Copyright (c) 2026 bhgv
// EN: Admit search text, navigate suggestions and publish committed documentation queries.
// RU: Принимать запрос, выбирать подсказки и открывать результаты поиска.


// EN: Bound pasted/typed text at a complete Unicode scalar and keep spaces during editing.
// RU: Ограничить ввод целым символом Unicode, сохраняя пробелы при редактировании.
desktopReferenceInputText = function(text) {
    text = text.split("\r").join(" ").split("\n").join(" ").split("\t").join(" ");
    var right = Math.min(96, text.length);
    var last = text.charCodeAt(right - 1);
    right = right - !!Math.max(0, last - 55295) * !Math.max(0, last - 56319);
    return text.substr(0, right);
};


// EN: Trim a committed query for persistence and matching.
// RU: Удалить внешние пробелы в отправленном запросе для хранения и поиска.
desktopReferenceQuery = function(text) {
    text = _root.desktopReferenceInputText(text);
    var left = 0;
    var right = text.length;
    while (Math.max(0, right - left) * !(text.charCodeAt(left) - 32)) {
        left = left + 1;
    }
    while (Math.max(0, right - left) * !(text.charCodeAt(right - 1) - 32)) {
        right = right - 1;
    }
    return text.substring(left, right);
};


// EN: Remember one submitted query and retain its result list on the article history stack.
// RU: Запомнить отправленный запрос и сохранить результаты в истории статей.
submitDesktopReferenceQuery = function(note, query) {
    query = _root.desktopReferenceQuery(query);
    if (query) {
        var state = note.reference;
        var visit = state.history[state.index];
        var ru = visit[2];
        var remembered = _root.rememberDesktopReferenceQuery(query);
        var heading = ["Search results", "Результаты поиска"][ru];
        var page = ["# " + heading + "\n\n"];
        var matches = _root.desktopReferenceFullMatches(state.language, ru, query, 80);
        var at = 0;
        while (Math.max(0, matches.length - at)) {
            var row = matches[at];
            var included = page.push("- [" + row[0] + "](" + row[1] + ")\n");
            at = at + 1;
        }
        if (!at) {
            var empty = page.push(["No matching declaration or article.", "Совпадений в объявлениях и статьях нет."][ru]);
        }
        var closed = _root.closeDesktopReferenceSearch(note);
        visit[4] = note.pane.details.scroll;
        var appended = _root.pushDesktopReferenceVisit(state, heading + " · " + query, page.join(""), ru);
        var painted = _root.paintDesktopReference(note);
    }
};


// EN: Open an index completion or repeat a recent query, from keyboard or pointer.
// RU: Открыть подсказку индекса или повторить недавний запрос клавишей либо кликом.
chooseDesktopReferenceSuggestion = function(note, index) {
    var state = note.reference;
    var row = state.suggestions[index];
    if (row) {
        if (row[1]) {
            var query = _root.desktopReferenceQuery(state.query);
            var remembered = _root.rememberDesktopReferenceQuery(query);
            var closed = _root.closeDesktopReferenceSearch(note);
            state.history[state.index][4] = note.pane.details.scroll;
            var followed = _root.followDesktopReference(note, [0, 0, row[1], false]);
            var painted = _root.paintDesktopReference(note);
        } else {
            var submitted = _root.submitDesktopReferenceQuery(note, row[0]);
        }
    }
};


// EN: Move the highlight and keep the selected suggestion visible.
// RU: Сместить выделение и оставить выбранную подсказку видимой.
moveDesktopReferenceSuggestion = function(note, delta) {
    var state = note.reference;
    if (state.suggestions.length) {
        state.selected = Math.max(0, Math.min(state.suggestions.length - 1, state.selected + delta));
        state.suggestionTop = Math.max(0, state.selected - state.suggestionPage + 1,
            Math.min(state.selected, state.suggestionTop));
        var shown = _root.paintDesktopReferenceSearch(note);
    }
};


// EN: Consume committed text and search navigation while the local query field has focus.
// RU: Принимать ввод и навигацию поиска, пока активно локальное поле запроса.
handleDesktopReferenceKey = function(kind, code, phase, text, control) {
    var note = desktopReferenceSearch;
    if (note) {
        var state = note.reference;
        if (!(kind - 4) * !!text) {
            state.query = _root.desktopReferenceInputText(state.query + text);
            var updated = _root.updateDesktopReferenceSearch(note);
        }
        if (!(kind - 1) * phase) {
            if (!(code - 8) * !!state.query.length) {
                var previous = state.query.scalarCount() - 1;
                state.query = state.query.substr(0, Math.max(0, state.query.scalarOffset(previous)));
                var updated = _root.updateDesktopReferenceSearch(note);
            }
            if (!(code - 38) + !(code - 40)) {
                var moved = _root.moveDesktopReferenceSuggestion(note, 1 - 2 * !(code - 38));
            }
            if (!(code - 13)) {
                if (state.selected + 1) {
                    var opened = _root.chooseDesktopReferenceSuggestion(note, state.selected);
                } else {
                    var submitted = _root.submitDesktopReferenceQuery(note, state.query);
                }
            }
            if (!(code - 27)) {
                var closed = _root.closeDesktopReferenceSearch(note);
            }
        }
        var shown = _root.presentDesktopEditor(note.pane);
    }
    return !!note;
};
