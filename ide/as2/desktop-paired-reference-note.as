// Copyright (c) 2026 bhgv
// EN: Present a retained article, local navigation and bundled SVG in an IDE window.
// RU: Показывать статью, навигацию и встроенный SVG в окне IDE.


// EN: Bind the article's current page and optional illustration to the live note.
// RU: Привязать текущую страницу статьи и иллюстрацию к открытому окну.
paintDesktopReference = function(note) {
    var state = note.reference;
    var visit = state.history[state.index];
    if (!visit.pages) {
        visit.pages = _root.desktopReferenceMarkdown(visit[1], state.language, visit[2]);
    }
    var section = visit.pages[visit[3]];
    var pane = note.pane;
    pane.caption.text = visit[0];
    var figure = pane.getInstanceAtDepth(9);
    if (figure) {
        var removed = figure.removeMovieClip();
    }
    var top = 55;
    var width = pane._hitWidth;
    if (section.image) {
        figure = pane.createEmptyMovieClip("referenceFigure", 9);
        figure._x = 10;
        figure._y = top;
        var scale = Math.min(1, (width - 20) / section.image[0],
            Math.max(20, Math.min(100, pane._hitHeight - 100)) / section.image[1]);
        var painted = _root.drawDesktopTutorialImage(figure, section.image, 0, scale);
        top = top + Math.ceil(section.image[1] * scale) + 8;
    }
    var body = pane.details;
    body._y = top;
    body._height = Math.max(12, pane._hitHeight - top - 8);
    body.html = true;
    body.htmlText = section.html.join("");
    body.scroll = Math.max(1, Math.min(body.maxscroll, visit[4]));
    var navigation = _root.paintDesktopReferenceBar(state, pane, visit);
    if (!!desktopReferenceSearch * !(desktopReferenceSearch.id - note.id)) {
        var search = _root.paintDesktopReferenceSearch(note);
    }
};


// EN: Render valid history movements and article section controls in the note toolbar.
// RU: Нарисовать доступные переходы по истории и кнопки страниц статьи.
paintDesktopReferenceBar = function(state, pane, visit) {
    var bar = pane.createEmptyMovieClip("referenceBar", 8);
    bar._x = 8;
    bar._y = 28;
    var ru = visit[2];
    var width = pane._hitWidth;
    var searching = !!desktopReferenceSearch * !(desktopReferenceSearch.id - pane._desktopNote.id);
    var find = _root.paintDesktopSVGSceneButton(bar, 5, ["Find", "Поиск"][ru],
        [width - 63, 0, 46, 18], searching);
    if (state.index) {
        var back = _root.paintDesktopSVGSceneButton(bar, 1, ["← Back", "← Назад"][ru], [0, 0, 58, 18], false);
    }
    if (Math.max(0, state.history.length - state.index - 1)) {
        var forward = _root.paintDesktopSVGSceneButton(bar, 2, ["Forward →", "Вперёд →"][ru], [60, 0, 65, 18], false);
    }
    if (Math.max(0, visit.pages.length - 1)) {
        if (visit[3]) {
            var previous = _root.paintDesktopSVGSceneButton(bar, 3, "‹", [width - 135, 0, 17, 18], false);
        }
        var page = _root.desktopCodeText(bar, "page", 6, width - 118, 0, 29, 18, 2442964);
        page.text = (visit[3] + 1) + "/" + visit.pages.length;
        if (Math.max(0, visit.pages.length - visit[3] - 1)) {
            var next = _root.paintDesktopSVGSceneButton(bar, 4, "›", [width - 88, 0, 17, 18], false);
        }
    }
    if (state.message) {
        var status = _root.desktopCodeText(bar, "status", 7, 127, 0, Math.max(1, width - 265), 18, 2442964);
        status.text = state.message;
    }
};
