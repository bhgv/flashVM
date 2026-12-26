// Copyright (c) 2026 bhgv
// EN: Follow reference links and retain per-window article history and scroll positions.
// RU: Переходить по ссылкам и хранить историю и прокрутку отдельно для каждого окна.


// EN: Append a visit, discarding the forward branch after a new navigation.
// RU: Добавить посещение, убрав ветку переходов вперёд при новом переходе.
pushDesktopReferenceVisit = function(state, title, page, ru) {
    var discarded = state.history.splice(state.index + 1, state.history.length);
    var added = state.history.push([title, page, ru, 0, 1]);
    state.index = added - 1;
};


// EN: Resolve an article link in the current locale, or copy/open an external address.
// RU: Разрешить ссылку на статью в текущем языке либо скопировать/открыть внешний адрес.
followDesktopReference = function(note, link) {
    var state = note.reference;
    var current = state.history[state.index];
    var target = link[2];
    var russian = current[2];
    state.message = "";
    if (!target.indexOf("open-example/")) {
        var queued = desktopChromeCommands.push([1, 76, target.substr(13)]);
        state.message = ["Opening editor", "Открытие редактора"][russian];
    } else {
        if (!target.indexOf("copy-code")) {
            var copied = _root.copyDesktopClipboard(link[3]);
            state.message = ["Copied in IDE", "В буфере IDE"][russian];
            if (copied) {
                state.message = ["Copied", "Скопировано"][russian];
            }
        } else {
            if (!target.indexOf("https://")) {
                var opened = hostInput.openHelpURL(target);
                if (!opened) {
                    var copied = _root.publishDesktopClipboard(target, 0);
                    state.message = ["Link in IDE clipboard", "Адрес в буфере IDE"][russian];
                }
            } else {
                var anchor = target.indexOf("#");
                if (anchor + 1) {
                    target = target.substr(0, anchor);
                }
                if (target.indexOf("/ru/") + 1) {
                    russian = 1;
                }
                if (target.indexOf("/en/") + 1) {
                    russian = 0;
                }
                if ( !target.indexOf("global/") + !target.indexOf("reference/") + !target.indexOf("tutorials/") + !target.indexOf("guides/") + !target.indexOf("examples/edit/")) {
                    var globalPage = _root.desktopHelpText(target);
                    if (globalPage) {
                        var title = globalPage.substring(2, globalPage.indexOf("\n"));
                        var added = _root.pushDesktopReferenceVisit(state, title, globalPage, russian);
                    } else {
                        state.message = ["Article unavailable", "Статья недоступна"][russian];
                    }
                } else {
                    var leaf = target.substr(target.lastIndexOf("/") + 1);
                    var name = leaf.split(".md")[0];
                    var locale = _root.desktopReferenceLocale(state.language, russian);
                    var article = _root.desktopReferenceArticle(locale, name, russian);
                    if (!article) {
                        article = _root.desktopHelpText("guides/" + leaf);
                        if (article) {
                            russian = 1 * !!(leaf.indexOf(".ru.md") + 1);
                            var end = article.indexOf("\n");
                            if ((end + 1) * !article.indexOf("# ")) {
                                name = article.substring(2, end);
                            }
                        }
                    }
                    if (!article) {
                        var entry = _root.desktopCodeBuiltinEntry(state.language, name);
                        if (entry) {
                            article = _root.desktopCodeHelpPage(state.language, entry, russian);
                        }
                    }
                    if (article) {
                        var added = _root.pushDesktopReferenceVisit(state, name, article, russian);
                    } else {
                        state.message = ["Article unavailable", "Статья недоступна"][russian];
                    }
                }
            }
        }
    }
};


// EN: Handle one press on the toolbar or on a scalar hit in the native TextField.
// RU: Обработать нажатие на панель либо на символ ссылки в нативном TextField.
pressDesktopReference = function(note, x, y) {
    var state = note.reference;
    var visit = state.history[state.index];
    var pane = note.pane;
    var bar = pane.referenceBar;
    var command = bar.getChildDepthAtPoint(x, y);
    var handled = false;
    visit[4] = pane.details.scroll;
    if (!!command * !(command - 5)) {
        var opened = _root.openDesktopReferenceSearch(note);
        handled = true;
    }
    if (command * Math.max(0, 5 - command)) {
        var closed = _root.closeDesktopReferenceSearch(desktopReferenceSearch);
        state.message = "";
        state.index = state.index + !(command - 2) - !(command - 1);
        if (!Math.max(0, 3 - command)) {
            visit[3] = visit[3] + !(command - 4) - !(command - 3);
            visit[4] = 1;
        }
        handled = true;
    }
    if (!command * !!pane.referenceSearch) {
        var depth = pane.referenceSearch.rows.getChildDepthAtPoint(x, y);
        var button = pane.referenceSearch.getChildDepthAtPoint(x, y);
        if (depth * !!state.suggestions.length) {
            var chosen = _root.chooseDesktopReferenceSuggestion(note, state.suggestionTop + depth - 1);
            handled = true;
        }
        if (!!button * !(button - 2)) {
            var submitted = _root.submitDesktopReferenceQuery(note, state.query);
            handled = true;
        }
        if (!handled) {
            var local = _root.desktopCodeLocal(pane.referenceSearch, x, y);
            handled = !Math.max(0, 0 - local.y) * !Math.max(0, local.y - pane.referenceSearch._height) *
                !Math.max(0, 0 - local.x) * !Math.max(0, local.x - pane.referenceSearch._width);
            if (!handled) {
                var closed = _root.closeDesktopReferenceSearch(note);
            }
        }
    }
    if (!handled) {
        var index = pane.getTextScalarAtPoint(3, x, y);
        var links = visit.pages[visit[3]].links;
        var at = 0;
        while (!handled * (index + 1) * Math.max(0, links.length - at)) {
            var row = links[at];
            if (!Math.max(0, row[0] - index) * Math.max(0, row[1] - index)) {
                var followed = _root.followDesktopReference(note, row);
                handled = true;
            }
            at = at + 1;
        }
    }
    if (handled) {
        var shown = _root.paintDesktopReference(note);
    }
    return handled;
};
